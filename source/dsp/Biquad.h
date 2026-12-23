#pragma once

#include <juce_dsp/juce_dsp.h>

/**
    Ein Biquad mit Zustand pro Kanal, bewusst von Hand statt ueber
    juce::dsp::IIR.

    Grund: `IIR::Coefficients::makeLowShelf` und Verwandte legen ein
    ReferenceCountedObject an, also eine Allokation. Die Filterfrequenzen sind
    hier aber automatisierbar (`tcLowCut`, `boLowCut`), die Koeffizienten
    muessten also pro Block neu entstehen - im Audio-Thread nicht erlaubt.
    Diese Variante rechnet in feste Felder und allokiert nie.

    Jede Instanz haelt ihren eigenen Zustand pro Kanal. Wer zwei getrennte
    Ketten filtert, braucht zwei Instanzen - geteilter Zustand klingt fast
    richtig und ist spaeter kaum zu finden.
*/
struct BiquadCoeffs
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
};

namespace biquad
{
/** RBJ-Cookbook. `q` ist die Guete, `slope` bei den Shelves der S-Parameter. */
BiquadCoeffs lowPass   (double sampleRate, float freqHz, float q = 0.70710678f);
BiquadCoeffs highPass  (double sampleRate, float freqHz, float q = 0.70710678f);
BiquadCoeffs lowShelf  (double sampleRate, float freqHz, float gainDb, float slope = 1.0f);
BiquadCoeffs peak      (double sampleRate, float freqHz, float gainDb, float q);
BiquadCoeffs highShelf (double sampleRate, float freqHz, float gainDb, float slope = 1.0f);
} // namespace biquad

class BiquadFilter
{
public:
    /** Allokiert den Zustand. Nur ausserhalb des Audio-Threads aufrufen. */
    void prepare (int numChannels)
    {
        state.assign ((size_t) juce::jmax (1, numChannels), {});
        reset();
    }

    void reset() noexcept
    {
        for (auto& s : state)
            s = {};
    }

    void setCoeffs (const BiquadCoeffs& c) noexcept { coeffs = c; }

    /** Transposed Direct Form II - gutmuetig, wenn sich Koeffizienten aendern. */
    float processSample (int channel, float x) noexcept
    {
        auto& s = state[(size_t) channel];

        const float y = coeffs.b0 * x + s.z1;
        s.z1 = coeffs.b1 * x - coeffs.a1 * y + s.z2;
        s.z2 = coeffs.b2 * x - coeffs.a2 * y;

        return y;
    }

    int getNumChannels() const noexcept { return (int) state.size(); }

private:
    struct State { float z1 = 0.0f, z2 = 0.0f; };

    BiquadCoeffs coeffs;
    std::vector<State> state;
};

/**
    Hochpass 1. Ordnung — der Koppelkondensator aus Modus 3 (SPEC §4).
    Ausschliesslich dort verwendet: die Modi 4 und 5 arbeiten bewusst mit
    Gleichanteil, der sich erst in ihrer Summe aufhebt.
*/
class OnePoleHighPass
{
public:
    void prepare (double sampleRate, int numChannels, float freqHz)
    {
        const auto w = juce::MathConstants<float>::twoPi * freqHz / (float) sampleRate;
        a = 1.0f / (1.0f + w);

        state.assign ((size_t) juce::jmax (1, numChannels), {});
        reset();
    }

    void reset() noexcept
    {
        for (auto& s : state)
            s = {};
    }

    float processSample (int channel, float x) noexcept
    {
        auto& s = state[(size_t) channel];

        const float y = a * (s.yPrev + x - s.xPrev);
        s.xPrev = x;
        s.yPrev = y;

        return y;
    }

private:
    struct State { float xPrev = 0.0f, yPrev = 0.0f; };

    float a = 1.0f;
    std::vector<State> state;
};
