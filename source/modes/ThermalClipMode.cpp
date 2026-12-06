#include "ThermalClipMode.h"

void ThermalClipMode::prepare (double sampleRate, int maxBlock, int numChannels)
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

    const auto osRate = sampleRate * oversamplingFactor;

    subLowPass .prepare (sampleRate, preparedChannels, SweepableFilter::Type::lowPass);
    subHighPass.prepare (sampleRate, preparedChannels, SweepableFilter::Type::highPass);
    subShape   .prepare (sampleRate, preparedChannels, SweepableFilter::Type::lowPass);

    subLowPass .update (subLowPassHz);
    subHighPass.update (subHighPassHz);
    subShape   .update (subShapeHz);

    residHighPass.prepare (osRate, preparedChannels, SweepableFilter::Type::highPass);
    residLowPass .prepare (osRate, preparedChannels, SweepableFilter::Type::lowPass);
    residLowPass .update (residLowPassHz);

    toneShelf.prepare (sampleRate, preparedChannels, ShelfFilter::Type::high);

    subGain   .reset (sampleRate, smoothingSeconds);
    level     .reset (sampleRate, smoothingSeconds);
    detail    .reset (osRate, smoothingSeconds);
    curveBlend.reset (osRate, smoothingSeconds);

    lastLowCutHz = -1.0f;

    prepared       = true;
    snapNextUpdate = true;
}

void ThermalClipMode::reset()
{
    if (! prepared)
        return;

    oversampling->reset();

    subLowPass.reset();
    subHighPass.reset();
    subShape.reset();
    residHighPass.reset();
    residLowPass.reset();
    toneShelf.reset();

    subGain   .setCurrentAndTargetValue (subGain   .getTargetValue());
    detail    .setCurrentAndTargetValue (detail    .getTargetValue());
    level     .setCurrentAndTargetValue (level     .getTargetValue());
    curveBlend.setCurrentAndTargetValue (curveBlend.getTargetValue());
}

void ThermalClipMode::setParameters (const ModeParams& p, bool snap)
{
    const auto sub    = juce::jlimit (0.0f, 1.0f, p.tcSub);
    const auto det    = juce::jlimit (0.0f, 1.0f, p.tcDetail);
    const auto lowCut = juce::jlimit (20.0f, 20000.0f, p.tcLowCutHz);

    // SPEC §4: beide EQ-Werte kommen als FL-Gain-Parameter 0..1 herein.
    const auto toneNorm  = (-(sub) * 4.0f) / 8.0f + 0.5f;
    const auto levelNorm = (2.0f * sub * det) / 8.0f + 0.5f;

    pendingLowCutHz = lowCut;
    pendingToneDb   = fl::flGainToDb (toneNorm);

    const auto subValue   = fl::tension (sub, subTension);
    const auto detValue   = fl::tension (det, detailTension) * detailScale;
    const auto levelValue = juce::Decibels::decibelsToGain (fl::flGainToDb (levelNorm));
    const auto curveValue = p.tcCurve == 0 ? 0.0f : 1.0f;   // 0 = Hard, 1 = Soft

    if (snap || snapNextUpdate)
    {
        subGain   .setCurrentAndTargetValue (subValue);
        detail    .setCurrentAndTargetValue (detValue);
        level     .setCurrentAndTargetValue (levelValue);
        curveBlend.setCurrentAndTargetValue (curveValue);
        snapNextUpdate = false;
    }
    else
    {
        subGain   .setTargetValue (subValue);
        detail    .setTargetValue (detValue);
        level     .setTargetValue (levelValue);
        curveBlend.setTargetValue (curveValue);
    }
}

void ThermalClipMode::process (juce::AudioBuffer<float>& buffer)
{
    jassert (prepared);

    const int numChannels = juce::jmin (buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    // Filterkoeffizienten nur anfassen, wenn sich etwas bewegt hat.
    if (! juce::approximatelyEqual (pendingLowCutHz, lastLowCutHz))
    {
        lastLowCutHz = pendingLowCutHz;
        residHighPass.update (pendingLowCutHz);
    }

    // toneShelf bringt seine eigene Aenderungserkennung mit.
    toneShelf.update (pendingLowCutHz, pendingToneDb);

    // ---- Sub-Pfad, vor dem Clipper (SPEC §4) --------------------------------
    for (int n = 0; n < numSamples; ++n)
    {
        const float g = subGain.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float x = buffer.getSample (ch, n);

            float sub = subLowPass .processSample (ch, x);
            sub       = subHighPass.processSample (ch, sub);
            sub       = subShape   .processSample (ch, sub);

            buffer.setSample (ch, n, x + g * sub);
        }
    }

    // ---- Clipper, Delta und Rueckfuehrung, ueberabgetastet ------------------
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                        (size_t) numChannels,
                                        (size_t) numSamples);

    auto upBlock = oversampling->processSamplesUp (block);

    const auto upSamples = (int) upBlock.getNumSamples();

    for (int n = 0; n < upSamples; ++n)
    {
        const float k = detail.getNextValue();
        const float w = curveBlend.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float xc = upBlock.getSample (ch, n);

            float c = 0.0f;

            if (w < 1.0f)
                c += (1.0f - w) * juce::jlimit (-1.0f, 1.0f, xc);

            if (w > 0.0f)
                c += w * fl::fruitySoftClip (xc, innerThres, innerPost);

            const float d = xc - c;

            float r = residHighPass.processSample (ch, d);
            r       = residLowPass .processSample (ch, r);

            upBlock.setSample (ch, n, c + kDeltaSign * k * r);
        }
    }

    oversampling->processSamplesDown (block);

    // ---- Tone, Pegel und Ausgangsstufe --------------------------------------
    for (int n = 0; n < numSamples; ++n)
    {
        const float lv = level.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float y = toneShelf.processSample (ch, buffer.getSample (ch, n)) * lv;

            y = fl::fruitySoftClip (y, outputThres, outputPost);

            buffer.setSample (ch, n, juce::jlimit (-1.0f, 1.0f, y));
        }
    }
}
