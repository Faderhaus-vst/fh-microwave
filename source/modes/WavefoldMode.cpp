#include "WavefoldMode.h"

float WavefoldMode::foldTriangle (float u) noexcept
{
    const float t = (u + 1.0f) * 0.25f;
    const float f = t - std::floor (t);          // 0…1 ueber eine volle Periode
    return f < 0.5f ? 4.0f * f - 1.0f : 3.0f - 4.0f * f;
}

float WavefoldMode::ceiling (float x) noexcept
{
    constexpr float knee = 0.8f, room = 1.0f - knee;
    const float a = std::abs (x);

    if (a <= knee)
        return x;

    return std::copysign (knee + room * std::tanh ((a - knee) / room), x);
}

float WavefoldMode::saturateKick (float x, float drive) noexcept
{
    const float d = drive - 1.0f;

    if (d <= 0.0f)
        return x;

    // Mischung aus linear und tanh; normiert, damit |x| = 0.5 dort bleibt, wo es ist.
    const float w = juce::jmin (1.0f, d);
    const float k = 2.0f * d;
    const float shaped = 0.5f * std::tanh (k * x) / std::tanh (0.5f * k);

    return x + w * (shaped - x);
}

void WavefoldMode::prepare (double sampleRate, int maxBlock, int numChannels)
{
    preparedChannels = juce::jmax (1, numChannels);
    const int blockSize = juce::jmax (1, maxBlock);

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) preparedChannels,
        oversamplingStages,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        true, true);

    oversampling->initProcessing ((size_t) blockSize);
    oversampling->reset();

    latencySamples = juce::roundToInt (oversampling->getLatencyInSamples());

    kickBuffer.setSize (preparedChannels, blockSize, false, true, true);

    kickDelay.prepare ({ sampleRate, (juce::uint32) blockSize, (juce::uint32) preparedChannels });
    kickDelay.setMaximumDelayInSamples (juce::jmax (1, latencySamples + 8));
    kickDelay.setDelay ((float) latencySamples);

    for (size_t i = 0; i < lowPass.size(); ++i)
    {
        const float q = i % 2 == 0 ? 0.54119610f : 1.30656296f;     // Butterworth 4. Ordnung

        lowPass[i] .prepare (preparedChannels);
        highPass[i].prepare (preparedChannels);
        lowPass[i] .setCoeffs (biquad::lowPass  (sampleRate, crossoverHz, q));
        highPass[i].setCoeffs (biquad::highPass (sampleRate, crossoverHz, q));
    }

    kickPeak.prepare (preparedChannels);
    dark.prepare (preparedChannels);
    dark.setCoeffs (biquad::lowPass (sampleRate, darkHz, 0.6f));
    kickPeak.setCoeffs (biquad::peak (sampleRate, kickHz, kickBoostDb, kickQ));

    dcBlock.prepare (sampleRate, preparedChannels, 10.0f);

    foldSkew  .reset (sampleRate * oversamplingFactor, smoothingSeconds);
    foldGain  .reset (sampleRate * oversamplingFactor, smoothingSeconds);
    shapeBlend.reset (sampleRate * oversamplingFactor, smoothingSeconds);

    for (auto* s : { &squash, &kick, &cleanGain, &kickDrive, &dirt })
        s->reset (sampleRate, smoothingSeconds);

    // 1 ms laesst dem Anschlag seinen Klick, 120 ms holen die Ausklaenge hoch.
    attackCoeff  = 1.0f - (float) std::exp (-1.0 / (0.001 * sampleRate));
    releaseCoeff = 1.0f - (float) std::exp (-1.0 / (0.120 * sampleRate));
    envelope     = 0.0f;

    prepared       = true;
    snapNextUpdate = true;
}

void WavefoldMode::reset()
{
    if (! prepared)
        return;

    oversampling->reset();
    kickDelay.reset();
    kickBuffer.clear();

    for (auto& f : lowPass)   f.reset();
    for (auto& f : highPass)  f.reset();

    kickPeak.reset();
    dark.reset();

    dcBlock.reset();
    envelope = 0.0f;

    for (auto* s : { &foldGain, &foldSkew, &shapeBlend, &squash, &kick, &cleanGain, &kickDrive, &dirt })
        s->setCurrentAndTargetValue (s->getTargetValue());
}

void WavefoldMode::setParameters (const ModeParams& p, bool snap)
{
    const auto fold = juce::jlimit (0.0f, 1.0f, p.wfFold);

    const std::pair<Smoothed*, float> targets[] =
    {
        { &foldGain,   juce::Decibels::decibelsToGain (foldRangeDb * fold) },
        { &foldSkew,   foldBias * fold },
        { &dirt,       fold },
        { &kickDrive,  1.0f + (kickDriveMax - 1.0f) * fold },
        { &shapeBlend, p.wfShape == 0 ? 0.0f : 1.0f },
        { &squash,     juce::jlimit (0.0f, 1.0f, p.wfSquash) },
        { &kick,       juce::jlimit (0.0f, 1.0f, p.wfKick) },
        // Der Host hat das Pre-Gain schon angewendet; die Kick soll es nicht sehen.
        { &cleanGain,  juce::Decibels::decibelsToGain (-p.preGainDb) },
    };

    for (const auto& [smoother, value] : targets)
    {
        if (snap || snapNextUpdate)
            smoother->setCurrentAndTargetValue (value);
        else
            smoother->setTargetValue (value);
    }

    snapNextUpdate = false;
}

void WavefoldMode::process (juce::AudioBuffer<float>& buffer)
{
    jassert (prepared);

    const int numChannels = juce::jmin (buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    // --- 1. Weiche: Bass zur Seite, Rest (und der nicht geschuetzte Bass) in die Faltung
    for (int n = 0; n < numSamples; ++n)
    {
        const float k = kick.getNextValue();
        const float c = cleanGain.getNextValue();
        const float drive = kickDrive.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float low  = buffer.getSample (ch, n);
            float high = low;

            for (auto& f : lowPass)   low  = f.processSample (ch, low);
            for (auto& f : highPass)  high = f.processSample (ch, high);

            const float clean = low * c;
            const float boosted = clean + k * (kickPeak.processSample (ch, clean) - clean);
            kickBuffer.setSample (ch, n, k * saturateKick (boosted, drive));
            buffer   .setSample (ch, n, high + (1.0f - k) * low);
        }
    }

    // --- 2. Faltung, ueberabgetastet
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                        (size_t) numChannels, (size_t) numSamples);
    auto up = oversampling->processSamplesUp (block);
    const auto upSamples = (int) up.getNumSamples();

    const bool blending = shapeBlend.isSmoothing();
    const bool triangle = shapeBlend.getTargetValue() > 0.5f;

    for (int n = 0; n < upSamples; ++n)
    {
        const float g = foldGain.getNextValue();
        const float b = foldSkew.getNextValue();
        const float w = blending ? shapeBlend.getNextValue() : 0.0f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            // f(b) wird abgezogen, damit Stille trotz Schieflage Stille bleibt.
            const float u = up.getSample (ch, n) * g + b;

            if (blending)
            {
                const float s = foldSine (u) - foldSine (b);
                const float t = foldTriangle (u) - foldTriangle (b);
                up.setSample (ch, n, s + w * (t - s));
            }
            else
                up.setSample (ch, n, triangle ? foldTriangle (u) - foldTriangle (b) : foldSine (u) - foldSine (b));
        }
    }

    oversampling->processSamplesDown (block);

    // --- 3. Squash, saubere Kick dazu, gemeinsame Decke
    const float maxBoost = juce::Decibels::decibelsToGain (maxBoostDb);

    for (int n = 0; n < numSamples; ++n)
    {
        const float s = squash.getNextValue();
        const float d = dirt.getNextValue();

        float peak = 0.0f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float y = dcBlock.processSample (ch, buffer.getSample (ch, n));
            y += d * (dark.processSample (ch, y) - y);
            buffer.setSample (ch, n, y);
            peak = juce::jmax (peak, std::abs (y));
        }

        envelope += (peak > envelope ? attackCoeff : releaseCoeff) * (peak - envelope);

        // Unter dem Boden faellt die Anhebung wieder: Pausen bleiben leise.
        const float quiet = juce::jmin (1.0f, envelope / envelopeFloor);
        const float full  = juce::jmin (maxBoost, squashTarget / juce::jmax (envelope, 1.0e-6f));
        const float gain  = s > 0.0f ? std::pow (full > 1.0f ? 1.0f + (full - 1.0f) * quiet : full, s) : 1.0f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            kickDelay.pushSample (ch, kickBuffer.getSample (ch, n));
            buffer.setSample (ch, n, ceiling (buffer.getSample (ch, n) * gain + kickDelay.popSample (ch)));
        }
    }
}
