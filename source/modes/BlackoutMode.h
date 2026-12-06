#pragma once

#include "../ModeProcessor.h"
#include "../dsp/ToneStack.h"
#include "../dsp/FlEmulation.h"

/**
    Modus 5 · Blackout — Rekonstruktion von Solar Eclipse 1.8 (Outer Lives),
    umbenannt. SPEC §4.

    Gleiches Delta-Prinzip wie Modus 4, aber nach Polaritaet getrennt und ueber
    Kreuz injiziert: das Residuum der positiven Spitzen landet in der negativen
    Halbwelle und umgekehrt.

    Bewusst ohne DC-Blocker. Die beiden Ketten arbeiten auf halbwellen-
    gleichgerichteten Signalen mit kraeftigem Gleichanteil - das ist im Preset so
    und hebt sich erst in der Summe a + b auf. Ein "sicherheitshalber"
    eingebauter Hochpass pro Kette wuerde genau den Charakter zerstoeren.
*/
class BlackoutMode : public ModeProcessor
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

    static constexpr float detailTension = 3.1f;
    static constexpr float detailScale   = 1.25f;

    static constexpr float colorHighHz = 2730.0f;
    static constexpr float colorLowHz  =  571.0f;

    // Annahme 7: §4 notiert als Anteil, fl::fruitySoftClip erwartet Rohwerte.
    static constexpr float clipThres = 1.0f;             // 1/127
    static constexpr float clipPost  = fl::fullScale;    // 1.0


    /**
        Der Color-EQ einer Kette. Zwei Ketten heisst zwei Instanzen - bei Stereo
        also vier unabhaengige Filterzustaende, nicht zwei geteilte.
    */
    struct ColorEq
    {
        ShelfFilter high, low;

        void prepare (double sampleRate, int numChannels)
        {
            high.prepare (sampleRate, numChannels, ShelfFilter::Type::high);
            low .prepare (sampleRate, numChannels, ShelfFilter::Type::low);
        }

        void reset() { high.reset(); low.reset(); }

        void update (float highDb, float lowDb)
        {
            high.update (colorHighHz, highDb);
            low .update (colorLowHz,  lowDb);
        }

        float processSample (int channel, float x) noexcept
        {
            return low.processSample (channel, high.processSample (channel, x));
        }
    };

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    SweepableFilter residHighPass;
    ColorEq chainA, chainB;          // A = negative Haelfte, B = positive Haelfte

    Smoothed detail, level, curveBlend;   // curveBlend: 0 = Hard, 1 = Soft

    float pendingLowCutHz = 317.0f;
    float pendingHighDb   = 0.0f;
    float pendingLowDb    = 0.0f;
    float lastLowCutHz    = -1.0f;

    int  latencySamples   = 0;
    int  preparedChannels = 0;
    bool prepared         = false;
    bool snapNextUpdate   = true;
};
