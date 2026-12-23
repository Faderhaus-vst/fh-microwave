#include "Biquad.h"

namespace
{
/** Normiert die RBJ-Rohkoeffizienten auf a0 = 1. */
BiquadCoeffs normalise (double b0, double b1, double b2, double a0, double a1, double a2)
{
    const auto inv = 1.0 / a0;

    return { (float) (b0 * inv), (float) (b1 * inv), (float) (b2 * inv),
             (float) (a1 * inv), (float) (a2 * inv) };
}

/** Haelt die Frequenz sicher unter Nyquist, damit tan() nicht kippt. */
double safeOmega (double sampleRate, float freqHz)
{
    const auto f = juce::jlimit (10.0, sampleRate * 0.49, (double) freqHz);
    return 2.0 * juce::MathConstants<double>::pi * f / sampleRate;
}
} // namespace

namespace biquad
{
BiquadCoeffs lowPass (double sampleRate, float freqHz, float q)
{
    const auto w     = safeOmega (sampleRate, freqHz);
    const auto cosw  = std::cos (w);
    const auto alpha = std::sin (w) / (2.0 * juce::jmax (0.05, (double) q));

    const auto b1 = 1.0 - cosw;

    return normalise (b1 * 0.5, b1, b1 * 0.5,
                      1.0 + alpha, -2.0 * cosw, 1.0 - alpha);
}

BiquadCoeffs highPass (double sampleRate, float freqHz, float q)
{
    const auto w     = safeOmega (sampleRate, freqHz);
    const auto cosw  = std::cos (w);
    const auto alpha = std::sin (w) / (2.0 * juce::jmax (0.05, (double) q));

    const auto b0 = (1.0 + cosw) * 0.5;

    return normalise (b0, -(1.0 + cosw), b0,
                      1.0 + alpha, -2.0 * cosw, 1.0 - alpha);
}

BiquadCoeffs lowShelf (double sampleRate, float freqHz, float gainDb, float slope)
{
    const auto A    = std::pow (10.0, (double) gainDb / 40.0);
    const auto w    = safeOmega (sampleRate, freqHz);
    const auto cosw = std::cos (w);
    const auto sinw = std::sin (w);
    const auto s    = juce::jlimit (0.1, 2.0, (double) slope);
    const auto beta = sinw * std::sqrt ((A * A + 1.0) * (1.0 / s - 1.0) + 2.0 * A);

    const auto ap1 = A + 1.0, am1 = A - 1.0;

    return normalise (A * (ap1 - am1 * cosw + beta),
                      2.0 * A * (am1 - ap1 * cosw),
                      A * (ap1 - am1 * cosw - beta),
                      ap1 + am1 * cosw + beta,
                      -2.0 * (am1 + ap1 * cosw),
                      ap1 + am1 * cosw - beta);
}

BiquadCoeffs peak (double sampleRate, float freqHz, float gainDb, float q)
{
    const auto A     = std::pow (10.0, (double) gainDb / 40.0);
    const auto w     = safeOmega (sampleRate, freqHz);
    const auto cosw  = std::cos (w);
    const auto alpha = std::sin (w) / (2.0 * juce::jmax (0.05, (double) q));

    return normalise (1.0 + alpha * A, -2.0 * cosw, 1.0 - alpha * A,
                      1.0 + alpha / A, -2.0 * cosw, 1.0 - alpha / A);
}

BiquadCoeffs highShelf (double sampleRate, float freqHz, float gainDb, float slope)
{
    const auto A    = std::pow (10.0, (double) gainDb / 40.0);
    const auto w    = safeOmega (sampleRate, freqHz);
    const auto cosw = std::cos (w);
    const auto sinw = std::sin (w);
    const auto s    = juce::jlimit (0.1, 2.0, (double) slope);
    const auto beta = sinw * std::sqrt ((A * A + 1.0) * (1.0 / s - 1.0) + 2.0 * A);

    const auto ap1 = A + 1.0, am1 = A - 1.0;

    return normalise (A * (ap1 + am1 * cosw + beta),
                      -2.0 * A * (am1 + ap1 * cosw),
                      A * (ap1 + am1 * cosw - beta),
                      ap1 - am1 * cosw + beta,
                      2.0 * (am1 - ap1 * cosw),
                      ap1 - am1 * cosw - beta);
}
} // namespace biquad
