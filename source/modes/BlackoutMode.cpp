#include "BlackoutMode.h"

void BlackoutMode::prepare (double sampleRate, int maxBlock, int numChannels)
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

    residHighPass.prepare (osRate, preparedChannels, SweepableFilter::Type::highPass);
    chainA.prepare (osRate, preparedChannels);
    chainB.prepare (osRate, preparedChannels);

    detail    .reset (osRate, smoothingSeconds);
    level     .reset (osRate, smoothingSeconds);
    curveBlend.reset (osRate, smoothingSeconds);

    lastLowCutHz = -1.0f;

    prepared       = true;
    snapNextUpdate = true;
}

void BlackoutMode::reset()
{
    if (! prepared)
        return;

    oversampling->reset();
    residHighPass.reset();
    chainA.reset();
    chainB.reset();

    detail    .setCurrentAndTargetValue (detail    .getTargetValue());
    level     .setCurrentAndTargetValue (level     .getTargetValue());
    curveBlend.setCurrentAndTargetValue (curveBlend.getTargetValue());
}

void BlackoutMode::setParameters (const ModeParams& p, bool snap)
{
    const auto det    = juce::jlimit (0.0f, 1.0f, p.boDetail);
    const auto cr     = juce::jlimit (0.0f, 1.0f, p.boCrush);
    const auto lowCut = juce::jlimit (20.0f, 20000.0f, p.boLowCutHz);

    // SPEC §4: weniger Crush = dunkler UND lauter. Das ist der eigentliche
    // Charakter des Reglers, nicht nur EQ - der Pegelanstieg treibt die
    // Begrenzung der beiden Ausgangsketten weiter.
    pendingLowCutHz = lowCut;
    pendingHighDb   = fl::flGainToDb (cr * 0.5f);
    pendingLowDb    = fl::flGainToDb (0.165f + cr / 3.0f);

    const auto detValue   = fl::tension (det, detailTension) * detailScale;
    const auto levelValue = juce::Decibels::decibelsToGain (fl::flGainToDb (-cr / 3.0f + 0.83f));
    const auto curveValue = p.boCurve == 0 ? 0.0f : 1.0f;   // 0 = Hard, 1 = Soft

    if (snap || snapNextUpdate)
    {
        detail    .setCurrentAndTargetValue (detValue);
        level     .setCurrentAndTargetValue (levelValue);
        curveBlend.setCurrentAndTargetValue (curveValue);
        snapNextUpdate = false;
    }
    else
    {
        detail    .setTargetValue (detValue);
        level     .setTargetValue (levelValue);
        curveBlend.setTargetValue (curveValue);
    }
}

void BlackoutMode::process (juce::AudioBuffer<float>& buffer)
{
    jassert (prepared);

    const int numChannels = juce::jmin (buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (! juce::approximatelyEqual (pendingLowCutHz, lastLowCutHz))
    {
        lastLowCutHz = pendingLowCutHz;
        residHighPass.update (pendingLowCutHz);
    }

    // Beide Ketten bekommen denselben Frequenzgang, aber getrennten Zustand.
    chainA.update (pendingHighDb, pendingLowDb);
    chainB.update (pendingHighDb, pendingLowDb);

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                        (size_t) numChannels,
                                        (size_t) numSamples);

    auto upBlock = oversampling->processSamplesUp (block);

    const auto upSamples = (int) upBlock.getNumSamples();

    for (int n = 0; n < upSamples; ++n)
    {
        const float k  = detail.getNextValue();
        const float lv = level.getNextValue();
        const float w  = curveBlend.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float x = upBlock.getSample (ch, n);

            float c = 0.0f;

            if (w < 1.0f)
                c += (1.0f - w) * juce::jlimit (-1.0f, 1.0f, x);

            if (w > 0.0f)
                c += w * fl::fruitySoftClip (x, clipThres, clipPost);

            const float d = x - c;
            const float r = residHighPass.processSample (ch, k * d);

            // Ueber Kreuz: das Residuum der positiven Spitzen geht in die
            // negative Haelfte und umgekehrt.
            const float rPos = juce::jmax (0.0f, r);
            const float rNeg = juce::jmin (0.0f, r);

            const float a = juce::jlimit (-1.0f, 0.0f,
                                          chainA.processSample (ch, juce::jmin (0.0f, x) + rPos) * lv);
            const float b = juce::jlimit (0.0f, 1.0f,
                                          chainB.processSample (ch, juce::jmax (0.0f, x) + rNeg) * lv);

            // a liegt in [-1, 0], b in [0, +1] - die Summe ist damit
            // konstruktionsbedingt auf +-1 begrenzt. Dass der Modus dort landet,
            // sobald er arbeitet, ist die Bauart aus dem Preset und kein Fehler.
            upBlock.setSample (ch, n, a + b);
        }
    }

    oversampling->processSamplesDown (block);
}
