#pragma once

#include "../ModeProcessor.h"
#include "../dsp/ToneStack.h"

/**
    Modus 3 · Tube Amp — thermisches Clipping einer 12AX7-Vorstufe (SPEC §4).

    Der Kern ist, dass der Arbeitspunkt nicht fest steht: unter Last driftet der
    Bias negativ und die Versorgung sackt ein. Beides haengt an einer Huellkurve
    mit 40 ms Attack und 900 ms Release, die pro Kanal im Basisband laeuft.

    Die Huellkurve und alles, was von ihr abhaengt - Arbeitspunkt, Knie der
    negativen Halbwelle, Sag, Auto-Gain - werden einmal pro Basisband-Sample
    bestimmt und ueber die acht ueberabgetasteten Samples gehalten. Sie aendern
    sich im Millisekundenbereich; sie achtfach zu berechnen waere verschenkt.

    Kein Mix und kein Master in diesem Modus: Platz 2 ist Bias, den Pegel haelt
    das Auto-Gain konstant.
*/
class TubeAmpMode : public ModeProcessor
{
public:
    void prepare (double sampleRate, int maxBlock, int numChannels) override;
    void reset() override;
    int  getLatencySamples() const override { return latencySamples; }
    void setParameters (const ModeParams&, bool snap) override;
    void process (juce::AudioBuffer<float>&) override;

    /** Asymmetrischer Shaper: das Knie haengt vom Vorzeichen ab. */
    static float shape (float u, float kneePos, float kneeNeg) noexcept
    {
        const float p = u >= 0.0f ? kneePos : kneeNeg;
        return u / std::pow (1.0f + std::pow (std::abs (u), p), 1.0f / p);
    }

private:
    using Smoothed = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    static constexpr size_t oversamplingStages = 3;      // 2^3 = 8x
    static constexpr int    oversamplingFactor = 1 << oversamplingStages;
    static constexpr double smoothingSeconds   = 0.020;

    static constexpr float  pPos            = 1.5f;      // SPEC §4
    static constexpr float  attackSeconds   = 0.040f;
    static constexpr float  releaseSeconds  = 0.900f;
    static constexpr float  dcBlockerHz     = 20.0f;     // Koppelkondensator
    static constexpr float  toneCentreHz    = 1000.0f;
    static constexpr float  slopeEpsilon    = 1.0e-3f;   // fuer die numerische Ableitung

    void computeControlSignals (const juce::AudioBuffer<float>& input,
                                int numChannels, int numSamples);

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    // Steuergroessen pro Basisband-Sample. Was pro Kanal verschieden ist, liegt
    // im AudioBuffer; was fuer alle Kanaele gilt, im Vektor.
    juce::AudioBuffer<float> ctrlBias, ctrlPNeg, ctrlSag, ctrlOffsetA;
    juce::AudioBuffer<float> ctrlGainA, ctrlGainB;
    std::vector<float> ctrlCrossover, ctrlBlend;

    std::vector<float> envelope;         // Huellkurvenzustand pro Kanal
    float attackCoeff = 0.0f, releaseCoeff = 0.0f;

    OnePoleHighPass dcBlocker;
    TiltEq tone;
    float lastToneDb = 1000.0f;

    Smoothed heat, bias, toneDb, classBlend;   // classBlend: 0 = A, 1 = AB

    int  latencySamples   = 0;
    int  preparedChannels = 0;
    bool prepared         = false;
    bool snapNextUpdate   = true;
};
