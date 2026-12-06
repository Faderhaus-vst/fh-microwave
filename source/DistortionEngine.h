#pragma once

#include "ModeProcessor.h"

/**
    Modus-Host: haelt alle fuenf Modi, das modusuebergreifende Pre-Gain, den
    Crossfade beim Umschalten und den Latenz-Angleich.

    Bewusst frei von jeder AudioProcessor-Abhaengigkeit — die komplette
    Signalkette laesst sich so im Konsolen-Test messen, worauf der
    Verifikationsplan aus SPEC §6 aufbaut.

    Latenz: alle Modi melden dieselbe Zahl nach aussen, naemlich das Maximum
    ueber alle Modi. Modi mit kuerzerem Weg werden auf dieses Maximum
    verzoegert. Ein Moduswechsel aendert die Latenz dadurch nicht — sonst
    verliert jede DAW-Kompensation den Anschluss.
*/
class DistortionEngine
{
public:
    DistortionEngine();

    void prepare (double sampleRate, int maximumBlockSize, int numChannels);
    void reset();

    void setParameters (const ModeParams& newParams, bool snap = false);

    /** Gesamtlatenz nach aussen: Maximum ueber alle Modi. */
    int getLatencySamples() const noexcept { return reportedLatency; }

    /** Wie stark dieser Modus verzoegert wird, um das Maximum zu erreichen. */
    int getModePadSamples (int modeIndex) const noexcept;

    /** true, solange ein Moduswechsel noch blendet. */
    bool isSwitching() const noexcept { return switching; }

    void process (juce::AudioBuffer<float>& buffer);

private:
    using FlatDelay = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>;
    using Smoothed  = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    static constexpr double smoothingSeconds  = 0.020;
    static constexpr double crossfadeSeconds  = 0.020;

    struct Slot
    {
        std::unique_ptr<ModeProcessor> mode;
        FlatDelay pad;
        int padSamples = 0;
    };

    void applyPreGain (juce::AudioBuffer<float>&, int numChannels, int numSamples);
    void applyPad (Slot&, juce::AudioBuffer<float>&, int numChannels, int numSamples);

    std::array<Slot, (size_t) numModes> slots;

    juce::AudioBuffer<float> fadeBuffer;    // zweiter Signalweg waehrend des Wechsels
    Smoothed preGain, crossfade;

    ModeParams params;

    int  activeMode      = (int) Mode::clipper;
    int  outgoingMode    = (int) Mode::clipper;
    bool switching       = false;
    int  primeRemaining  = 0;               // Vorlauf, bis die neue Pipeline gefuellt ist

    int  reportedLatency  = 0;
    int  preparedChannels = 0;
    bool prepared         = false;
    bool snapNextUpdate   = true;
};
