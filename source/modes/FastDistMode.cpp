#include "FastDistMode.h"

void FastDistMode::prepare (double sampleRate, int maxBlock, int numChannels)
{
    preparedChannels = juce::jmax (1, numChannels);
    const auto blockSize = (size_t) juce::jmax (1, maxBlock);

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) preparedChannels,
        oversamplingStages,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        true, true);

    oversampling->initProcessing (blockSize);
    oversampling->reset();

    latencySamples = juce::roundToInt (oversampling->getLatencyInSamples());

    dryBuffer.setSize (preparedChannels, (int) blockSize, false, true, true);

    dryDelay.prepare ({ sampleRate, (juce::uint32) blockSize, (juce::uint32) preparedChannels });
    dryDelay.setMaximumDelayInSamples (juce::jmax (1, latencySamples + 8));
    dryDelay.setDelay ((float) latencySamples);

    mix .reset (sampleRate, smoothingSeconds);
    post.reset (sampleRate, smoothingSeconds);

    // Thres und die Typ-Blende wirken im ueberabgetasteten Bereich.
    thres    .reset (sampleRate * oversamplingFactor, smoothingSeconds);
    typeBlend.reset (sampleRate * oversamplingFactor, smoothingSeconds);

    prepared       = true;
    snapNextUpdate = true;
}

void FastDistMode::reset()
{
    if (! prepared)
        return;

    oversampling->reset();
    dryDelay.reset();
    dryBuffer.clear();

    thres    .setCurrentAndTargetValue (thres    .getTargetValue());
    mix      .setCurrentAndTargetValue (mix      .getTargetValue());
    post     .setCurrentAndTargetValue (post     .getTargetValue());
    typeBlend.setCurrentAndTargetValue (typeBlend.getTargetValue());
}

void FastDistMode::setParameters (const ModeParams& p, bool snap)
{
    const auto s          = juce::jlimit (0.0f, 1.0f, p.fdThres);
    const auto mixClamped = juce::jlimit (0.0f, 1.0f, p.fdMix);
    const auto postValue  = juce::jmax (0.0f, p.fdPost);
    const auto typeTarget = p.fdType == 0 ? 0.0f : 1.0f;

    if (snap || snapNextUpdate)
    {
        thres    .setCurrentAndTargetValue (s);
        mix      .setCurrentAndTargetValue (mixClamped);
        post     .setCurrentAndTargetValue (postValue);
        typeBlend.setCurrentAndTargetValue (typeTarget);
        snapNextUpdate = false;
    }
    else
    {
        thres    .setTargetValue (s);
        mix      .setTargetValue (mixClamped);
        post     .setTargetValue (postValue);
        typeBlend.setTargetValue (typeTarget);
    }
}

void FastDistMode::process (juce::AudioBuffer<float>& buffer)
{
    jassert (prepared);

    const int numChannels = juce::jmin (buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                        (size_t) numChannels,
                                        (size_t) numSamples);

    auto upBlock = oversampling->processSamplesUp (block);

    const auto upSamples = (int) upBlock.getNumSamples();
    const bool blending  = typeBlend.isSmoothing();
    const bool isTypeB   = typeBlend.getTargetValue() > 0.5f;

    for (int n = 0; n < upSamples; ++n)
    {
        const float s = thres.getNextValue();

        // SPEC §4: ein Regler fuer Einsatzpunkt und Staerke.
        const float T = 1.0f - 0.95f * s;
        const float k = 0.5f + 3.5f * s;

        if (blending)
        {
            const float w = typeBlend.getNextValue();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float x = upBlock.getSample (ch, n);
                const float a = shapeA (x, T, k);
                const float b = shapeB (x, T, k);

                upBlock.setSample (ch, n, a + w * (b - a));
            }
        }
        else if (isTypeB)
        {
            for (int ch = 0; ch < numChannels; ++ch)
                upBlock.setSample (ch, n, shapeB (upBlock.getSample (ch, n), T, k));
        }
        else
        {
            for (int ch = 0; ch < numChannels; ++ch)
                upBlock.setSample (ch, n, shapeA (upBlock.getSample (ch, n), T, k));
        }
    }

    oversampling->processSamplesDown (block);

    for (int n = 0; n < numSamples; ++n)
    {
        const float m  = mix.getNextValue();
        const float pg = post.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            dryDelay.pushSample (ch, dryBuffer.getSample (ch, n));

            const float dry = dryDelay.popSample (ch);
            const float wet = buffer.getSample (ch, n);

            buffer.setSample (ch, n, (dry + m * (wet - dry)) * pg);
        }
    }
}
