#pragma once

#include "../ModeProcessor.h"

/**
    Modus 2 · Turbo — Nachbau von Fruity Fast Dist (SPEC §4).

    THRES regelt laut Image-Line-Handbuch Einsatzpunkt *und* Staerke in einem
    Regler, deshalb haengen T und k beide an demselben Wert.

    Die beiden Kurven A und B sind eine Annaeherung (SPEC §6, Annahme 6) - das
    Handbuch sagt nur "nach Gehoer waehlen". Sie stehen bewusst als zwei
    getrennte Inline-Funktionen da, damit der A/B-Vergleich sie einzeln
    korrigieren kann.

    Der Dry-Abgriff liegt wie in Modus 1 hinter dem Pre-Gain und wird um die
    Oversampling-Latenz verzoegert, sonst kaemmt der Mix-Regler.
*/
class FastDistMode : public ModeProcessor
{
public:
    void prepare (double sampleRate, int maxBlock, int numChannels) override;
    void reset() override;
    int  getLatencySamples() const override { return latencySamples; }
    void setParameters (const ModeParams&, bool snap) override;
    void process (juce::AudioBuffer<float>&) override;

    /** Typ A: weicher, betont gerade Harmonische. */
    static float shapeA (float x, float T, float k) noexcept
    {
        return T * std::tanh (k * x / T) / std::tanh (k);
    }

    /** Typ B: haerteres Knie, mehr ungerade Harmonische. */
    static float shapeB (float x, float T, float k) noexcept
    {
        const float u  = x / T;
        const float e  = 2.0f * k;
        return T * u / std::pow (1.0f + std::pow (std::abs (u), e), 1.0f / e);
    }

private:
    using FlatDelay = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>;
    using Smoothed  = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    static constexpr size_t oversamplingStages = 2;      // 2^2 = 4x
    static constexpr int    oversamplingFactor = 1 << oversamplingStages;
    static constexpr double smoothingSeconds   = 0.020;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> dryBuffer;
    FlatDelay dryDelay;

    Smoothed thres, mix, post, typeBlend;   // typeBlend: 0 = A, 1 = B

    int  latencySamples   = 0;
    int  preparedChannels = 0;
    bool prepared         = false;
    bool snapNextUpdate   = true;
};
