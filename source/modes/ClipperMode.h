#pragma once

#include "../ModeProcessor.h"

/**
    Modus 1 · Clipper — unveraendert aus Phase 1 uebernommen.

    Dry-Abgriff hinter dem Pre-Gain (das der Host schon angewendet hat),
    4x Oversampling um den Clipper, latenzkompensierter Dry-Pfad,
    Ausgangspegel am Ende.

    Der Rechenweg ist bitgenau der aus Phase 1. Neu ist allein, dass ein
    Kurvenwechsel jetzt ueber 20 ms blendet statt umzuschalten — solange die
    Kurve steht, laeuft exakt derselbe Zweig wie vorher.
*/
class ClipperMode : public ModeProcessor
{
public:
    void prepare (double sampleRate, int maxBlock, int numChannels) override;
    void reset() override;
    int  getLatencySamples() const override { return latencySamples; }
    void setParameters (const ModeParams&, bool snap) override;
    void process (juce::AudioBuffer<float>&) override;

private:
    using FlatDelay = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>;
    using Smoothed  = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    static constexpr size_t oversamplingStages = 2;      // 2^2 = 4x
    static constexpr int    oversamplingFactor = 1 << oversamplingStages;
    static constexpr double smoothingSeconds   = 0.020;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> dryBuffer;
    FlatDelay dryDelay;

    Smoothed threshold, mix, outputGain, curveBlend;   // curveBlend: 0 = Soft, 1 = Hard

    int  latencySamples   = 0;
    int  preparedChannels = 0;
    bool prepared         = false;
    bool snapNextUpdate   = true;
};
