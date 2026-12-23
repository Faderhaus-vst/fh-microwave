#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DistortionEngine.h"
#include "PbI18nParams.h"

class MicrowaveAudioProcessor : public juce::AudioProcessor
{
public:
    MicrowaveAudioProcessor();
    ~MicrowaveAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** Der Bypass ist ein eigener Parameter, damit die Taste im Editor ihn per
        Attachment schalten kann. Der Host bekommt ihn als seinen Bypass. */
    juce::AudioProcessorParameter* getBypassParameter() const override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

    /**
        Geglaetteter Spitzenwert des Ausgangs, 0 bis 1, fuer die Grafik.

        Der einzige Wert, den der Garraum aus dem Audio-Thread braucht - Modus,
        Pre-Gain und Heat kennt der Editor ohnehin aus seinen Attachments.
        Relaxed genuegt: es geht um eine Anzeige, nicht um Synchronisation, und
        ein um einen Block veralteter Wert faellt bei 30 Bildern je Sekunde
        niemandem auf. Der Audio-Thread schreibt nur, der Renderthread liest nur.
    */
    std::atomic<float> displayLevel { 0.0f };

private:
    /** Alle Parameterzeiger an einem Ort - processBlock liest nur noch Atomics. */
    struct RawParams
    {
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* preGain = nullptr;

        std::atomic<float>* clipThreshold = nullptr;
        std::atomic<float>* clipMix = nullptr;
        std::atomic<float>* clipOutput = nullptr;
        std::atomic<float>* clipCurve = nullptr;

        std::atomic<float>* fdThres = nullptr;
        std::atomic<float>* fdMix = nullptr;
        std::atomic<float>* fdPost = nullptr;
        std::atomic<float>* fdType = nullptr;

        std::atomic<float>* taHeat = nullptr;
        std::atomic<float>* taBias = nullptr;
        std::atomic<float>* taTone = nullptr;
        std::atomic<float>* taClass = nullptr;

        std::atomic<float>* tcDetail = nullptr;
        std::atomic<float>* tcLowCut = nullptr;
        std::atomic<float>* tcSub = nullptr;
        std::atomic<float>* tcCurve = nullptr;

        std::atomic<float>* boDetail = nullptr;
        std::atomic<float>* boLowCut = nullptr;
        std::atomic<float>* boCrush = nullptr;
        std::atomic<float>* boCurve = nullptr;

        std::atomic<float>* wfFold = nullptr;
        std::atomic<float>* wfSquash = nullptr;
        std::atomic<float>* wfKick = nullptr;
        std::atomic<float>* wfShape = nullptr;

        std::atomic<float>* bypass = nullptr;
    };

    DistortionEngine engine;
    RawParams raw;

    // Eigener Bypass (Taste im Editor): trockenes Signal um die Latenz der
    // Engine verzoegert, Umschalten mit 20 ms Ueberblendung.
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 1 << 16 };
    juce::AudioBuffer<float> dryBuffer;
    juce::SmoothedValue<float> bypassMix;

    bool  firstBlockAfterPrepare = true;
    int   currentProgram         = 0;
    float levelDecayPerBlock     = 0.9f;

    pb::HostLanguageUpdate hostLanguage;   // nach apvts: neue Namen an den Host nach einem Sprachwechsel

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MicrowaveAudioProcessor)
};
