#include "ClipperMode.h"

void ClipperMode::prepare (double sampleRate, int maxBlock, int numChannels)
{
    preparedChannels = juce::jmax (1, numChannels);
    const auto blockSize = (size_t) juce::jmax (1, maxBlock);

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) preparedChannels,
        oversamplingStages,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        true,    // maximale Qualitaet
        true);   // ganzzahlige Latenz -> Dry-Pfad kommt mit reiner Integer-Verzoegerung aus

    oversampling->initProcessing (blockSize);
    oversampling->reset();

    latencySamples = juce::roundToInt (oversampling->getLatencyInSamples());

    dryBuffer.setSize (preparedChannels, (int) blockSize, false, true, true);

    dryDelay.prepare ({ sampleRate, (juce::uint32) blockSize, (juce::uint32) preparedChannels });
    dryDelay.setMaximumDelayInSamples (juce::jmax (1, latencySamples + 8));
    dryDelay.setDelay ((float) latencySamples);

    outputGain.reset (sampleRate, smoothingSeconds);
    mix       .reset (sampleRate, smoothingSeconds);
    curveBlend.reset (sampleRate, smoothingSeconds);

    // Der Clipper laeuft im ueberabgetasteten Bereich, also muss seine
    // Glaettung auch mit der hoeheren Rate rechnen, damit 20 ms 20 ms bleiben.
    threshold.reset (sampleRate * oversamplingFactor, smoothingSeconds);

    prepared       = true;
    snapNextUpdate = true;
}

void ClipperMode::reset()
{
    if (! prepared)
        return;

    oversampling->reset();
    dryDelay.reset();
    dryBuffer.clear();

    threshold .setCurrentAndTargetValue (threshold .getTargetValue());
    mix       .setCurrentAndTargetValue (mix       .getTargetValue());
    outputGain.setCurrentAndTargetValue (outputGain.getTargetValue());
    curveBlend.setCurrentAndTargetValue (curveBlend.getTargetValue());
}

void ClipperMode::setParameters (const ModeParams& p, bool snap)
{
    const auto thresholdLin = juce::Decibels::decibelsToGain (p.clipThresholdDb);
    const auto outputLin    = juce::Decibels::decibelsToGain (p.clipOutputDb);
    const auto mixClamped   = juce::jlimit (0.0f, 1.0f, p.clipMix);
    const auto curveTarget  = p.clipCurve == 0 ? 0.0f : 1.0f;

    if (snap || snapNextUpdate)
    {
        threshold .setCurrentAndTargetValue (thresholdLin);
        mix       .setCurrentAndTargetValue (mixClamped);
        outputGain.setCurrentAndTargetValue (outputLin);
        curveBlend.setCurrentAndTargetValue (curveTarget);
        snapNextUpdate = false;
    }
    else
    {
        threshold .setTargetValue (thresholdLin);
        mix       .setTargetValue (mixClamped);
        outputGain.setTargetValue (outputLin);
        curveBlend.setTargetValue (curveTarget);
    }
}

void ClipperMode::process (juce::AudioBuffer<float>& buffer)
{
    jassert (prepared);

    const int numChannels = juce::jmin (buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    // Dry-Abgriff: der Host hat das Pre-Gain bereits angewendet.
    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                        (size_t) numChannels,
                                        (size_t) numSamples);

    auto upBlock = oversampling->processSamplesUp (block);

    const auto upSamples = (int) upBlock.getNumSamples();

    if (curveBlend.isSmoothing())
    {
        // Nur waehrend des Kurvenwechsels: beide Kurven rechnen und blenden.
        for (int n = 0; n < upSamples; ++n)
        {
            const float T = juce::jmax (threshold.getNextValue(), 1.0e-7f);
            const float w = curveBlend.getNextValue();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float x    = upBlock.getSample (ch, n);
                const float soft = T * std::tanh (x / T);
                const float hard = juce::jlimit (-T, T, x);

                upBlock.setSample (ch, n, soft + w * (hard - soft));
            }
        }
    }
    else if (curveBlend.getTargetValue() > 0.5f)
    {
        for (int n = 0; n < upSamples; ++n)
        {
            const float T = juce::jmax (threshold.getNextValue(), 1.0e-7f);

            for (int ch = 0; ch < numChannels; ++ch)
                upBlock.setSample (ch, n, juce::jlimit (-T, T, upBlock.getSample (ch, n)));
        }
    }
    else
    {
        for (int n = 0; n < upSamples; ++n)
        {
            const float T = juce::jmax (threshold.getNextValue(), 1.0e-7f);

            for (int ch = 0; ch < numChannels; ++ch)
                upBlock.setSample (ch, n, T * std::tanh (upBlock.getSample (ch, n) / T));
        }
    }

    oversampling->processSamplesDown (block);

    for (int n = 0; n < numSamples; ++n)
    {
        const float m  = mix.getNextValue();
        const float og = outputGain.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            dryDelay.pushSample (ch, dryBuffer.getSample (ch, n));

            const float dry = dryDelay.popSample (ch);
            const float wet = buffer.getSample (ch, n);

            // dry + m * (wet - dry): bei m = 0 exakt dry, bei m = 1 exakt wet.
            buffer.setSample (ch, n, (dry + m * (wet - dry)) * og);
        }
    }
}
