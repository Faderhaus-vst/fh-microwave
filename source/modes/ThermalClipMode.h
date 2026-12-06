#pragma once

#include "../ModeProcessor.h"
#include "../dsp/ToneStack.h"
#include "../dsp/FlEmulation.h"

/**
    Modus 4 · Deep Heat — Rekonstruktion des Patcher-Presets Thermal Clip 1.2
    (Outer Lives), SPEC §4.

    Prinzip: was der Clipper abschneidet (d = x - clip(x)) wird bandbegrenzt und
    dosiert zurueckgemischt. Ein Sub-Pfad geht dem Clipper voraus.

    Jede der sechs Filterstellen haelt ihre eigene Instanz mit Zustand pro Kanal.
    Geteilter Zustand klingt fast richtig und ist spaeter kaum zu finden.

    Kein DC-Blocker in diesem Modus - der gehoert nach SPEC §4 allein zu Modus 3.
*/
class ThermalClipMode : public ModeProcessor
{
public:
    void prepare (double sampleRate, int maxBlock, int numChannels) override;
    void reset() override;
    int  getLatencySamples() const override { return latencySamples; }
    void setParameters (const ModeParams&, bool snap) override;
    void process (juce::AudioBuffer<float>&) override;

private:
    using Smoothed = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    static constexpr size_t oversamplingStages = 3;      // 2^3 = 8x
    static constexpr int    oversamplingFactor = 1 << oversamplingStages;
    static constexpr double smoothingSeconds   = 0.020;

    // Aus dem Preset gelesen (SPEC §4, Annahme 5): das Residuum wird
    // subtrahiert, was die Mitten dort absenkt, wo die Clipping-Artefakte
    // sitzen. Zeigt der A/B-Vergleich +1, ist es diese eine Zeile.
    static constexpr float kDeltaSign = -1.0f;

    static constexpr float subLowPassHz    = 96.0f;
    static constexpr float subHighPassHz   = 31.0f;
    static constexpr float subShapeHz      = 790.0f;
    static constexpr float residLowPassHz  = 790.0f;

    static constexpr float subTension    = -15.2f;
    static constexpr float detailTension = 18.4f;
    static constexpr float detailScale   = 1.25f;

    // SPEC §4 notiert die Soft-Clipper-Werte als Anteil, fl::fruitySoftClip
    // erwartet Rohwerte 0..127 (Annahme 7).
    static constexpr float innerThres  = 1.0f;                      // 1/127
    static constexpr float innerPost   = fl::fullScale;             // 127/127
    static constexpr float outputThres = 15.0f;                     // 15/127
    static constexpr float outputPost  = 0.94f * fl::fullScale;     // 0.94

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    // Sub-Pfad, Basisband
    SweepableFilter subLowPass, subHighPass, subShape;

    // Residuum-Bandpass, ueberabgetastet
    SweepableFilter residHighPass, residLowPass;

    // Tone, Basisband
    ShelfFilter toneShelf;

    Smoothed subGain, detail, level, curveBlend;   // curveBlend: 0 = Hard, 1 = Soft

    float lastLowCutHz = -1.0f;

    int  latencySamples   = 0;
    int  preparedChannels = 0;
    bool prepared         = false;
    bool snapNextUpdate   = true;

    float pendingLowCutHz = 317.0f;
    float pendingToneDb   = 0.0f;
};
