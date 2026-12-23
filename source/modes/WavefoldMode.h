#pragma once

#include "../ModeProcessor.h"
#include "../dsp/Biquad.h"

/**
    Modus 6 · Wavefold — gefaltete Drums mit sauberer Kick (SPEC §4).

    Drei Schritte, die sonst drei Plugins brauchen:

    1. **Kick heraushalten.** Eine Linkwitz-Riley-Weiche 8. Ordnung bei 120 Hz trennt
       den Bass ab. So steil, weil Pre-Gain, Fold und Squash jeden Rest im
       oberen Weg um bis zu 70 dB anheben. `wfKick` blendet, wie viel davon an der Faltung vorbeigeht; der
       saubere Anteil laeuft ohne Pre-Gain und bekommt bis +6 dB bei 55 Hz.
    2. **Falten statt abschneiden.** Was ueber die Kante geht, klappt um und
       laeuft zurueck. `wfFold` legt bis 18 dB auf das Pre-Gain drauf.
       Sine: sin(u), rund. Tri: Dreieckfaltung, scharfkantig, metallischer.
       Je mehr Fold, desto kaputter das Ganze: die Faltung wird schief (gerade
       Obertoene, wie eine Membran am Anschlag), die Hoehen gehen zurueck, und
       auch die Kick saettigt, bleibt aber einstimmig statt zu falten.
    3. **Ueberkomprimieren.** `wfSquash` zieht jeden Schlag auf denselben Pegel:
       leise hoch, laute runter, stereogekoppelt.

    8x Oversampling um die Faltung, alles andere laeuft mit der Hostrate.
*/
class WavefoldMode : public ModeProcessor
{
public:
    void prepare (double sampleRate, int maxBlock, int numChannels) override;
    void reset() override;
    int  getLatencySamples() const override { return latencySamples; }
    void setParameters (const ModeParams&, bool snap) override;
    void process (juce::AudioBuffer<float>&) override;

    /** Dreieckfaltung: Identitaet bis |u| = 1, danach Umkehr an jeder Kante. */
    static float foldTriangle (float u) noexcept;

    /** Runde Faltung. Steigung 1 im Kleinsignal, Kante bei |u| = pi/2. */
    static float foldSine (float u) noexcept { return std::sin (u); }

    /** Linear bis 0.8, darueber weich gegen 1. Faengt Kick + Faltung gemeinsam. */
    static float ceiling (float x) noexcept;

    /** Saettigung der Kick. drive 1 ist linear, darueber waechst der Bauch:
        leise Anteile kommen hoch, die Spitze bleibt bei der Eingangsspitze um 0.5. */
    static float saturateKick (float x, float drive) noexcept;

private:
    using FlatDelay = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>;
    using Smoothed  = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    static constexpr size_t oversamplingStages = 3;      // 2^3 = 8x
    static constexpr int    oversamplingFactor = 1 << oversamplingStages;
    static constexpr double smoothingSeconds   = 0.020;

    static constexpr float crossoverHz   = 120.0f;
    static constexpr float kickHz        = 55.0f;
    static constexpr float kickQ         = 0.9f;
    static constexpr float kickBoostDb   = 6.0f;
    static constexpr float foldRangeDb   = 18.0f;
    static constexpr float foldBias      = 0.35f;        // Schieflage bei Fold 100 %
    static constexpr float darkHz        = 6500.0f;      // Tiefpass, bei Fold 100 % voll im Weg
    static constexpr float kickDriveMax  = 6.0f;
    static constexpr float squashTarget  = 0.5f;         // -6 dBFS
    static constexpr float maxBoostDb    = 24.0f;
    static constexpr float envelopeFloor = 0.001f;       // -60 dBFS, darunter kein Anheben

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> kickBuffer;
    FlatDelay kickDelay;

    // Linkwitz-Riley 8. Ordnung: Butterworth 4. Ordnung, zweimal hintereinander
    std::array<BiquadFilter, 4> lowPass, highPass;
    BiquadFilter kickPeak, dark;
    OnePoleHighPass dcBlock;

    Smoothed foldGain, foldSkew, shapeBlend;                       // laufen ueberabgetastet
    Smoothed squash, kick, cleanGain, kickDrive, dirt;   // laufen mit der Hostrate

    float envelope    = 0.0f;
    float attackCoeff = 0.0f, releaseCoeff = 0.0f;

    int  latencySamples   = 0;
    int  preparedChannels = 0;
    bool prepared         = false;
    bool snapNextUpdate   = true;
};
