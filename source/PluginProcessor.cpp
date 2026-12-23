#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterIDs.h"
#include "Presets.h"

namespace
{
using Attributes = juce::AudioParameterFloatAttributes;

// Namen sind Schlüssel des Wörterbuchs (Strings.cpp, Kit I18N.md): der Host sieht sie in der aktuellen
// Sprache. IDs und Auswahl-Einträge bleiben, gespeicherte Projekte laden unverändert.
auto floatParam (const char* id, const char* nameKey,
                 juce::NormalisableRange<float> range, float def, const char* label)
{
    return std::make_unique<pb::Translated<juce::AudioParameterFloat>> (
        juce::ParameterID { id, 1 }, nameKey, range, def, Attributes().withLabel (label));
}

auto choiceParam (const char* id, const char* nameKey, const juce::StringArray& choices)
{
    return std::make_unique<pb::Translated<juce::AudioParameterChoice>> (juce::ParameterID { id, 1 }, nameKey, choices, 0);
}

juce::NormalisableRange<float> percentRange()
{
    return { 0.0f, 100.0f, 0.1f };
}

/** 20 Hz … 20 kHz mit logarithmischem Gefuehl: Reglermitte auf der geometrischen Mitte. */
juce::NormalisableRange<float> lowCutRange()
{
    juce::NormalisableRange<float> r { 20.0f, 20000.0f, 1.0f };
    r.setSkewForCentre (632.0f);
    return r;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout MicrowaveAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (choiceParam (pid::mode, "param.mode", { "Clipper", "Turbo", "Tube Amp", "Deep Heat", "Blackout", "Wavefold" }));

    // Skew so gewaehlt, dass die Reglermitte auf dem Default von +12 dB liegt.
    juce::NormalisableRange<float> preGainRange { 0.0f, 30.0f, 0.01f };
    preGainRange.setSkewForCentre (12.0f);
    layout.add (floatParam (pid::preGain, "param.preGain", preGainRange, 12.0f, "dB"));

    // --- Modus 1 · Clipper ---
    layout.add (floatParam (pid::clipThreshold, "param.clipThreshold", { -36.0f, 0.0f, 0.01f }, -6.0f, "dB"));
    layout.add (floatParam (pid::clipMix,       "param.clipMix",       percentRange(),         100.0f, "%"));
    layout.add (floatParam (pid::clipOutput,    "param.clipOutput",    { -24.0f, 12.0f, 0.01f }, 0.0f, "dB"));
    layout.add (choiceParam (pid::clipCurve, "param.clipCurve", { "Soft", "Hard" }));

    // --- Modus 2 · Turbo ---
    layout.add (floatParam (pid::fdThres, "param.fdThres", percentRange(),  50.0f, "%"));
    layout.add (floatParam (pid::fdMix,   "param.fdMix",   percentRange(), 100.0f, "%"));
    layout.add (floatParam (pid::fdPost,  "param.fdPost",  percentRange(), 100.0f, "%"));
    layout.add (choiceParam (pid::fdType, "param.fdType", { "A", "B" }));

    // --- Modus 3 · Tube Amp ---
    layout.add (floatParam (pid::taHeat, "param.taHeat", percentRange(), 50.0f, "%"));
    layout.add (floatParam (pid::taBias, "param.taBias", percentRange(), 50.0f, "%"));
    layout.add (floatParam (pid::taTone, "param.taTone", { -6.0f, 6.0f, 0.01f }, 0.0f, "dB"));
    layout.add (choiceParam (pid::taClass, "param.taClass", { "A", "AB" }));

    // --- Modus 4 · Deep Heat ---
    layout.add (floatParam (pid::tcDetail, "param.tcDetail", percentRange(), 21.0f, "%"));
    layout.add (floatParam (pid::tcLowCut, "param.tcLowCut", lowCutRange(), 317.0f, "Hz"));
    layout.add (floatParam (pid::tcSub,    "param.tcSub",    percentRange(), 50.0f, "%"));
    layout.add (choiceParam (pid::tcCurve, "param.tcCurve", { "Hard", "Soft" }));

    // --- Modus 5 · Blackout ---
    layout.add (floatParam (pid::boDetail, "param.boDetail", percentRange(), 34.7f, "%"));
    layout.add (floatParam (pid::boLowCut, "param.boLowCut", lowCutRange(), 317.0f, "Hz"));
    layout.add (floatParam (pid::boCrush,  "param.boCrush",  percentRange(), 100.0f, "%"));
    layout.add (choiceParam (pid::boCurve, "param.boCurve", { "Hard", "Soft" }));

    // Eigener Bypass, damit die Taste im Editor ihn ueber ein Attachment schalten
    // kann. Steht hinter den Modi 1 bis 5, die Reihenfolge der anderen bleibt.
    layout.add (std::make_unique<pb::Translated<juce::AudioParameterBool>> (juce::ParameterID { pid::bypass, 1 }, "kit.bypass", false,
                                                                            pb::translatedOnOff()));

    // --- Modus 6 · Wavefold --- hinter dem Bypass, damit alle bisherigen Plaetze bleiben.
    layout.add (floatParam (pid::wfFold,   "param.wfFold",   percentRange(), 45.0f, "%"));
    layout.add (floatParam (pid::wfSquash, "param.wfSquash", percentRange(), 60.0f, "%"));
    layout.add (floatParam (pid::wfKick,   "param.wfKick",   percentRange(), 80.0f, "%"));
    layout.add (choiceParam (pid::wfShape, "param.wfShape", { "Sine", "Tri" }));

    return layout;
}

MicrowaveAudioProcessor::MicrowaveAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      hostLanguage (*this)
{
    raw.mode          = apvts.getRawParameterValue (pid::mode);
    raw.preGain       = apvts.getRawParameterValue (pid::preGain);

    raw.clipThreshold = apvts.getRawParameterValue (pid::clipThreshold);
    raw.clipMix       = apvts.getRawParameterValue (pid::clipMix);
    raw.clipOutput    = apvts.getRawParameterValue (pid::clipOutput);
    raw.clipCurve     = apvts.getRawParameterValue (pid::clipCurve);

    raw.fdThres       = apvts.getRawParameterValue (pid::fdThres);
    raw.fdMix         = apvts.getRawParameterValue (pid::fdMix);
    raw.fdPost        = apvts.getRawParameterValue (pid::fdPost);
    raw.fdType        = apvts.getRawParameterValue (pid::fdType);

    raw.taHeat        = apvts.getRawParameterValue (pid::taHeat);
    raw.taBias        = apvts.getRawParameterValue (pid::taBias);
    raw.taTone        = apvts.getRawParameterValue (pid::taTone);
    raw.taClass       = apvts.getRawParameterValue (pid::taClass);

    raw.tcDetail      = apvts.getRawParameterValue (pid::tcDetail);
    raw.tcLowCut      = apvts.getRawParameterValue (pid::tcLowCut);
    raw.tcSub         = apvts.getRawParameterValue (pid::tcSub);
    raw.tcCurve       = apvts.getRawParameterValue (pid::tcCurve);

    raw.boDetail      = apvts.getRawParameterValue (pid::boDetail);
    raw.boLowCut      = apvts.getRawParameterValue (pid::boLowCut);
    raw.boCrush       = apvts.getRawParameterValue (pid::boCrush);
    raw.boCurve       = apvts.getRawParameterValue (pid::boCurve);

    raw.wfFold        = apvts.getRawParameterValue (pid::wfFold);
    raw.wfSquash      = apvts.getRawParameterValue (pid::wfSquash);
    raw.wfKick        = apvts.getRawParameterValue (pid::wfKick);
    raw.wfShape       = apvts.getRawParameterValue (pid::wfShape);

    raw.bypass        = apvts.getRawParameterValue (pid::bypass);
}

juce::AudioProcessorParameter* MicrowaveAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (pid::bypass);
}

void MicrowaveAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Abklingen auf etwa 300 ms bezogen auf die Blocklaenge
    const auto blocksPerSecond = sampleRate / juce::jmax (1, samplesPerBlock);
    levelDecayPerBlock = std::exp (-1.0f / juce::jmax (1.0f, (float) blocksPerSecond * 0.3f));

    engine.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    setLatencySamples (engine.getLatencySamples());
    firstBlockAfterPrepare = true;

    const auto channels = juce::jmax (1, getTotalNumOutputChannels());
    dryDelay.prepare ({ sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), (juce::uint32) channels });
    dryDelay.setMaximumDelayInSamples (juce::jmax (1, engine.getLatencySamples() + 1));
    dryDelay.setDelay ((float) engine.getLatencySamples());
    dryDelay.reset();
    dryBuffer.setSize (channels, juce::jmax (1, samplesPerBlock));
    bypassMix.reset (sampleRate, 0.02);
    bypassMix.setCurrentAndTargetValue (raw.bypass->load() >= 0.5f ? 1.0f : 0.0f);
}

void MicrowaveAudioProcessor::releaseResources()
{
    engine.reset();
}

void MicrowaveAudioProcessor::reset()
{
    engine.reset();
}

bool MicrowaveAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

void MicrowaveAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    ModeParams p;
    p.mode      = (int) raw.mode->load();
    p.preGainDb = raw.preGain->load();

    p.clipThresholdDb = raw.clipThreshold->load();
    p.clipMix         = raw.clipMix->load() * 0.01f;
    p.clipOutputDb    = raw.clipOutput->load();
    p.clipCurve       = (int) raw.clipCurve->load();

    p.fdThres = raw.fdThres->load() * 0.01f;
    p.fdMix   = raw.fdMix->load()   * 0.01f;
    p.fdPost  = raw.fdPost->load()  * 0.01f;
    p.fdType  = (int) raw.fdType->load();

    p.taHeat   = raw.taHeat->load() * 0.01f;
    p.taBias   = raw.taBias->load() * 0.01f;
    p.taToneDb = raw.taTone->load();
    p.taClass  = (int) raw.taClass->load();

    p.tcDetail   = raw.tcDetail->load() * 0.01f;
    p.tcLowCutHz = raw.tcLowCut->load();
    p.tcSub      = raw.tcSub->load() * 0.01f;
    p.tcCurve    = (int) raw.tcCurve->load();

    p.boDetail   = raw.boDetail->load() * 0.01f;
    p.boLowCutHz = raw.boLowCut->load();
    p.boCrush    = raw.boCrush->load() * 0.01f;
    p.boCurve    = (int) raw.boCurve->load();

    p.wfFold   = raw.wfFold->load()   * 0.01f;
    p.wfSquash = raw.wfSquash->load() * 0.01f;
    p.wfKick   = raw.wfKick->load()   * 0.01f;
    p.wfShape  = (int) raw.wfShape->load();

    engine.setParameters (p, firstBlockAfterPrepare);
    firstBlockAfterPrepare = false;

    // Trockenes Signal fuer den Bypass, um die Latenz der Engine verzoegert.
    // Die Engine laeuft auch im Bypass weiter, damit das Zurueckschalten
    // keinen Sprung im Filterzustand hat.
    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = juce::jmin (buffer.getNumChannels(), dryBuffer.getNumChannels());
    bypassMix.setTargetValue (raw.bypass->load() >= 0.5f ? 1.0f : 0.0f);
    const bool needDry = bypassMix.isSmoothing() || bypassMix.getTargetValue() > 0.0f;

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize (dryBuffer.getNumChannels(), numSamples, false, false, true);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const auto* in = buffer.getReadPointer (ch);
        auto* dry = dryBuffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            dryDelay.pushSample (ch, in[i]);
            dry[i] = dryDelay.popSample (ch);
        }
    }

    engine.process (buffer);

    if (needDry)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const auto k = bypassMix.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* out = buffer.getWritePointer (ch);
                out[i] = out[i] * (1.0f - k) + dryBuffer.getSample (ch, i) * k;
            }
        }
    }

    // Pegel fuer die Grafik. Schnell hoch, langsam runter - so bleibt das Bild
    // ruhig, ohne dass Transienten verschluckt werden. Keine Allokation, kein
    // Lock, ein einziger relaxed-Store.
    auto peak = 0.0f;

    for (int ch = 0; ch < getTotalNumOutputChannels(); ++ch)
        peak = juce::jmax (peak, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));

    const auto previous = displayLevel.load (std::memory_order_relaxed);
    const auto decayed  = previous * levelDecayPerBlock;

    displayLevel.store (juce::jlimit (0.0f, 1.0f, juce::jmax (peak, decayed)),
                        std::memory_order_relaxed);
}

int MicrowaveAudioProcessor::getNumPrograms() { return presets::count; }
int MicrowaveAudioProcessor::getCurrentProgram() { return currentProgram; }

const juce::String MicrowaveAudioProcessor::getProgramName (int index)
{
    // Name ist Schlüssel (bisheriger deutscher Name), angezeigt in der aktuellen Sprache; gespeichert wird der Index
    return juce::isPositiveAndBelow (index, presets::count) ? pb::tr (presets::all[index].name)
                                                            : juce::String();
}

void MicrowaveAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, presets::count))
        return;

    currentProgram = index;

    const auto& preset = presets::all[index];
    const auto& ids = presets::idsFor (preset.mode);

    // Ueber setValueNotifyingHost, damit Host, Automation und Oberflaeche
    // dieselbe Aenderung sehen wie bei einem Reglerzug.
    auto write = [this] (const char* id, float displayValue)
    {
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
            p->setValueNotifyingHost (p->convertTo0to1 (displayValue));
    };

    write (pid::mode,    (float) preset.mode);
    write (pid::preGain, preset.preGainDb);
    write (ids.knob1,    preset.knob1);
    write (ids.knob2,    preset.knob2);
    write (ids.knob3,    preset.knob3);
    write (ids.toggle,   (float) preset.toggle);
}

juce::AudioProcessorEditor* MicrowaveAudioProcessor::createEditor()
{
    return new MicrowaveAudioProcessorEditor (*this);
}

void MicrowaveAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MicrowaveAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MicrowaveAudioProcessor();
}
