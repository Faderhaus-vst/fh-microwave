#include "TubeAmpMode.h"

void TubeAmpMode::prepare (double sampleRate, int maxBlock, int numChannels)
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

    for (auto* b : { &ctrlBias, &ctrlPNeg, &ctrlSag, &ctrlOffsetA, &ctrlGainA, &ctrlGainB })
        b->setSize (preparedChannels, blockSize, false, true, true);

    ctrlCrossover.assign ((size_t) blockSize, 0.0f);
    ctrlBlend    .assign ((size_t) blockSize, 0.0f);

    envelope.assign ((size_t) preparedChannels, 0.0f);

    attackCoeff  = 1.0f - std::exp (-1.0f / (attackSeconds  * (float) sampleRate));
    releaseCoeff = 1.0f - std::exp (-1.0f / (releaseSeconds * (float) sampleRate));

    dcBlocker.prepare (sampleRate, preparedChannels, dcBlockerHz);
    tone.prepare (sampleRate, preparedChannels, toneCentreHz);
    lastToneDb = 1000.0f;

    heat      .reset (sampleRate, smoothingSeconds);
    bias      .reset (sampleRate, smoothingSeconds);
    toneDb    .reset (sampleRate, smoothingSeconds);
    classBlend.reset (sampleRate, smoothingSeconds);

    prepared       = true;
    snapNextUpdate = true;
}

void TubeAmpMode::reset()
{
    if (! prepared)
        return;

    oversampling->reset();
    dcBlocker.reset();
    tone.reset();

    std::fill (envelope.begin(), envelope.end(), 0.0f);

    heat      .setCurrentAndTargetValue (heat      .getTargetValue());
    bias      .setCurrentAndTargetValue (bias      .getTargetValue());
    toneDb    .setCurrentAndTargetValue (toneDb    .getTargetValue());
    classBlend.setCurrentAndTargetValue (classBlend.getTargetValue());
}

void TubeAmpMode::setParameters (const ModeParams& p, bool snap)
{
    const auto h          = juce::jlimit (0.0f, 1.0f, p.taHeat);
    const auto b          = juce::jlimit (0.0f, 1.0f, p.taBias);
    const auto t          = juce::jlimit (-6.0f, 6.0f, p.taToneDb);
    const auto classTarget = p.taClass == 0 ? 0.0f : 1.0f;

    if (snap || snapNextUpdate)
    {
        heat      .setCurrentAndTargetValue (h);
        bias      .setCurrentAndTargetValue (b);
        toneDb    .setCurrentAndTargetValue (t);
        classBlend.setCurrentAndTargetValue (classTarget);
        snapNextUpdate = false;
    }
    else
    {
        heat      .setTargetValue (h);
        bias      .setTargetValue (b);
        toneDb    .setTargetValue (t);
        classBlend.setTargetValue (classTarget);
    }
}

void TubeAmpMode::computeControlSignals (const juce::AudioBuffer<float>& input,
                                         int numChannels, int numSamples)
{
    for (int n = 0; n < numSamples; ++n)
    {
        const float h  = heat.getNextValue();
        const float bv = bias.getNextValue();

        // SPEC §4: kalt = Kerbe im Nulldurchgang
        const float xo = 0.06f * (1.0f - bv);
        const float b0 = (bv - 0.5f) * 0.4f;

        ctrlCrossover[(size_t) n] = xo;
        ctrlBlend    [(size_t) n] = classBlend.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            // Huellkurve auf |x| nach dem Pre-Gain, pro Kanal
            auto& env = envelope[(size_t) ch];
            const float mag  = std::abs (input.getSample (ch, n));
            const float coef = mag > env ? attackCoeff : releaseCoeff;
            env += (mag - env) * coef;

            const float E = juce::jlimit (0.0f, 1.0f, env);

            const float b    = b0 - 0.35f * h * E;      // Bias driftet unter Last
            const float pNeg = juce::jmax (1.2f, 4.0f - 2.0f * h * E);

            ctrlBias.setSample (ch, n, b);
            ctrlPNeg.setSample (ch, n, pNeg);

            // Versorgungseinbruch -> Kompression
            ctrlSag.setSample (ch, n, 1.0f / (1.0f + 1.5f * h * E));

            // Class A ist am Arbeitspunkt DC-kompensiert
            ctrlOffsetA.setSample (ch, n, shape (b, pPos, pNeg));

            // Auto-Gain: Kleinsignal-Steigung am Arbeitspunkt numerisch bestimmen
            // und herausnormieren, damit Heat und Bias den Klang aendern und
            // nicht die Lautstaerke. Fuer beide Klassen, damit der Wechsel
            // dazwischen blenden kann.
            const auto slopeAt = [pNeg] (float op)
            {
                const float up   = shape (op + slopeEpsilon, pPos, pNeg);
                const float down = shape (op - slopeEpsilon, pPos, pNeg);
                return (up - down) / (2.0f * slopeEpsilon);
            };

            ctrlGainA.setSample (ch, n, 1.0f / juce::jmax (0.05f, slopeAt (b)));
            ctrlGainB.setSample (ch, n, 1.0f / juce::jmax (0.05f, slopeAt (b + xo)));
        }
    }
}

void TubeAmpMode::process (juce::AudioBuffer<float>& buffer)
{
    jassert (prepared);

    const int numChannels = juce::jmin (buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    computeControlSignals (buffer, numChannels, numSamples);

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                        (size_t) numChannels,
                                        (size_t) numSamples);

    auto upBlock = oversampling->processSamplesUp (block);

    const auto upSamples = (int) upBlock.getNumSamples();

    for (int n = 0; n < upSamples; ++n)
    {
        const int   bi = juce::jmin (n / oversamplingFactor, numSamples - 1);
        const float xo = ctrlCrossover[(size_t) bi];
        const float w  = ctrlBlend[(size_t) bi];

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float x    = upBlock.getSample (ch, n);
            const float b    = ctrlBias.getSample (ch, bi);
            const float pNeg = ctrlPNeg.getSample (ch, bi);

            float y = 0.0f;

            if (w < 1.0f)
            {
                // Class A · Single-Ended
                const float a = (shape (x + b, pPos, pNeg) - ctrlOffsetA.getSample (ch, bi))
                                * ctrlGainA.getSample (ch, bi);
                y = a * (1.0f - w);
            }

            if (w > 0.0f)
            {
                // Class AB · Gegentakt, die geraden Harmonischen heben sich auf
                const float ab = 0.5f * (shape ( x + b + xo, pPos, pNeg)
                                       - shape (-x + b + xo, pPos, pNeg))
                                 * ctrlGainB.getSample (ch, bi);
                y += ab * w;
            }

            upBlock.setSample (ch, n, y * ctrlSag.getSample (ch, bi));
        }
    }

    oversampling->processSamplesDown (block);

    // Tone erst neu rechnen, wenn sich der Wert wirklich bewegt hat.
    toneDb.skip (numSamples);
    const float toneTarget = toneDb.getCurrentValue();

    if (! juce::approximatelyEqual (toneTarget, lastToneDb))
    {
        lastToneDb = toneTarget;
        tone.setGainDb (toneTarget);
    }

    for (int n = 0; n < numSamples; ++n)
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float blocked = dcBlocker.processSample (ch, buffer.getSample (ch, n));
            buffer.setSample (ch, n, tone.processSample (ch, blocked));
        }
}
