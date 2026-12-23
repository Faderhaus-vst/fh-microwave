#include "DistortionEngine.h"
#include "modes/ClipperMode.h"
#include "modes/FastDistMode.h"
#include "modes/TubeAmpMode.h"
#include "modes/ThermalClipMode.h"
#include "modes/BlackoutMode.h"
#include "modes/WavefoldMode.h"

DistortionEngine::DistortionEngine()
{
    slots[(size_t) Mode::clipper]    .mode = std::make_unique<ClipperMode>();
    slots[(size_t) Mode::fastDist]   .mode = std::make_unique<FastDistMode>();
    slots[(size_t) Mode::tubeAmp]    .mode = std::make_unique<TubeAmpMode>();
    slots[(size_t) Mode::thermalClip].mode = std::make_unique<ThermalClipMode>();
    slots[(size_t) Mode::blackout]   .mode = std::make_unique<BlackoutMode>();
    slots[(size_t) Mode::wavefold]   .mode = std::make_unique<WavefoldMode>();
}

void DistortionEngine::prepare (double sampleRate, int maximumBlockSize, int numChannels)
{
    preparedChannels = juce::jmax (1, numChannels);
    const int blockSize = juce::jmax (1, maximumBlockSize);

    // Alle Modi vorbereiten, nicht erst beim Umschalten (SPEC §2) - sonst
    // allokiert der Moduswechsel im Audio-Thread.
    reportedLatency = 0;

    for (auto& s : slots)
    {
        s.mode->prepare (sampleRate, blockSize, preparedChannels);
        reportedLatency = juce::jmax (reportedLatency, s.mode->getLatencySamples());
    }

    for (auto& s : slots)
    {
        s.padSamples = reportedLatency - s.mode->getLatencySamples();

        s.pad.prepare ({ sampleRate, (juce::uint32) blockSize, (juce::uint32) preparedChannels });
        s.pad.setMaximumDelayInSamples (juce::jmax (1, s.padSamples + 8));
        s.pad.setDelay ((float) s.padSamples);
    }

    fadeBuffer.setSize (preparedChannels, blockSize, false, true, true);

    preGain  .reset (sampleRate, smoothingSeconds);
    crossfade.reset (sampleRate, crossfadeSeconds);
    crossfade.setCurrentAndTargetValue (1.0f);

    switching      = false;
    primeRemaining = 0;
    outgoingMode   = activeMode;

    prepared       = true;
    snapNextUpdate = true;
}

void DistortionEngine::reset()
{
    if (! prepared)
        return;

    for (auto& s : slots)
    {
        s.mode->reset();
        s.pad.reset();
    }

    fadeBuffer.clear();

    preGain.setCurrentAndTargetValue (preGain.getTargetValue());
    crossfade.setCurrentAndTargetValue (1.0f);

    switching      = false;
    primeRemaining = 0;
    outgoingMode   = activeMode;
}

int DistortionEngine::getModePadSamples (int modeIndex) const noexcept
{
    if (! juce::isPositiveAndBelow (modeIndex, numModes))
        return 0;

    return slots[(size_t) modeIndex].padSamples;
}

void DistortionEngine::setParameters (const ModeParams& newParams, bool snap)
{
    params = newParams;

    const auto preGainLin  = juce::Decibels::decibelsToGain (params.preGainDb);
    const int  wantedMode  = juce::jlimit (0, numModes - 1, params.mode);

    if (snap || snapNextUpdate)
    {
        preGain.setCurrentAndTargetValue (preGainLin);
        snapNextUpdate = false;

        activeMode   = wantedMode;
        outgoingMode = wantedMode;
        switching    = false;
        crossfade.setCurrentAndTargetValue (1.0f);

        slots[(size_t) activeMode].mode->reset();
        slots[(size_t) activeMode].pad.reset();
        slots[(size_t) activeMode].mode->setParameters (params, true);
        return;
    }

    preGain.setTargetValue (preGainLin);

    if (wantedMode != activeMode)
    {
        // Beim Wechsel: der bisherige Modus blendet aus, der neue startet frisch.
        // Waehrend des Vorlaufs laeuft der neue Modus schon mit, wird aber noch
        // mit Gewicht 0 gemischt - so ist seine Pipeline gefuellt, bevor er
        // hoerbar wird, und der Wechsel bekommt keine Delle.
        outgoingMode = switching ? outgoingMode : activeMode;
        activeMode   = wantedMode;
        switching    = true;

        slots[(size_t) activeMode].mode->reset();
        slots[(size_t) activeMode].pad.reset();
        slots[(size_t) activeMode].mode->setParameters (params, true);

        primeRemaining = reportedLatency;
        crossfade.setCurrentAndTargetValue (0.0f);
        crossfade.setTargetValue (1.0f);
    }
    else
    {
        slots[(size_t) activeMode].mode->setParameters (params, false);
    }

    if (switching)
        slots[(size_t) outgoingMode].mode->setParameters (params, false);
}

void DistortionEngine::applyPreGain (juce::AudioBuffer<float>& buffer, int numChannels, int numSamples)
{
    // Sample-aussen, Kanal-innen: alle Kanaele bekommen denselben Gain-Wert.
    for (int n = 0; n < numSamples; ++n)
    {
        const float g = preGain.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer (ch)[n] *= g;
    }
}

void DistortionEngine::applyPad (Slot& s, juce::AudioBuffer<float>& buffer,
                                 int numChannels, int numSamples)
{
    if (s.padSamples <= 0)
        return;

    for (int n = 0; n < numSamples; ++n)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            s.pad.pushSample (ch, buffer.getSample (ch, n));
            buffer.setSample (ch, n, s.pad.popSample (ch));
        }
    }
}

void DistortionEngine::process (juce::AudioBuffer<float>& buffer)
{
    jassert (prepared);

    const int numChannels = juce::jmin (buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    applyPreGain (buffer, numChannels, numSamples);

    auto& incoming = slots[(size_t) activeMode];

    if (! switching)
    {
        incoming.mode->process (buffer);
        applyPad (incoming, buffer, numChannels, numSamples);
        return;
    }

    // Wechsel laeuft: derselbe Eingang geht durch beide Modi.
    auto& outgoing = slots[(size_t) outgoingMode];

    juce::AudioBuffer<float> fadeView (fadeBuffer.getArrayOfWritePointers(),
                                       numChannels, numSamples);

    for (int ch = 0; ch < numChannels; ++ch)
        fadeView.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    outgoing.mode->process (buffer);
    applyPad (outgoing, buffer, numChannels, numSamples);

    incoming.mode->process (fadeView);
    applyPad (incoming, fadeView, numChannels, numSamples);

    for (int n = 0; n < numSamples; ++n)
    {
        float w = 0.0f;

        if (primeRemaining > 0)
            --primeRemaining;              // Vorlauf: der neue Modus bleibt stumm gewichtet
        else
            w = crossfade.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float oldSample = buffer.getSample (ch, n);
            const float newSample = fadeView.getSample (ch, n);

            buffer.setSample (ch, n, oldSample + w * (newSample - oldSample));
        }
    }

    if (primeRemaining <= 0 && ! crossfade.isSmoothing())
    {
        // Fertig geblendet: den alten Modus stilllegen, damit er beim naechsten
        // Aufruf nicht mitrechnet und sauber startet.
        switching = false;

        if (outgoingMode != activeMode)
        {
            outgoing.mode->reset();
            outgoing.pad.reset();
        }

        outgoingMode = activeMode;
    }
}
