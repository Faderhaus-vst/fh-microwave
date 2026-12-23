#pragma once

#include <juce_dsp/juce_dsp.h>

/** Die sechs Modi in der Reihenfolge des `mode`-Parameters (SPEC §3). */
enum class Mode
{
    clipper = 0,
    fastDist,
    tubeAmp,
    thermalClip,
    blackout,
    wavefold,

    numModes
};

inline constexpr int numModes = (int) Mode::numModes;

/**
    Alle Parameter in Klartext-Einheiten: dB als dB, Hz als Hz, Prozent als
    0…1, Choice als Index. Bewusst NICHT normalisiert - die Modi sollen keine
    Parameter-Ranges kennen muessen.

    Ein gemeinsames Struct fuer alle Modi statt einer Vererbungshierarchie:
    das Kopieren ist trivial, es allokiert nichts, und der Aufrufer muss nicht
    wissen, welcher Modus gerade laeuft.
*/
struct ModeParams
{
    int   mode        = (int) Mode::clipper;
    float preGainDb   = 12.0f;              // modusuebergreifend (SPEC §2)

    // Modus 1 · Clipper
    float clipThresholdDb = -6.0f;
    float clipMix         = 1.0f;
    float clipOutputDb    = 0.0f;
    int   clipCurve       = 0;              // 0 = Soft, 1 = Hard

    // Modus 2 · Fast Dist
    float fdThres = 0.5f;
    float fdMix   = 1.0f;
    float fdPost  = 1.0f;
    int   fdType  = 0;                      // 0 = A, 1 = B

    // Modus 3 · Tube Amp
    float taHeat   = 0.5f;
    float taBias   = 0.5f;
    float taToneDb = 0.0f;
    int   taClass  = 0;                     // 0 = A, 1 = AB

    // Modus 4 · Thermal Clip
    float tcDetail   = 0.21f;
    float tcLowCutHz = 317.0f;
    float tcSub      = 0.5f;
    int   tcCurve    = 0;                   // 0 = Hard, 1 = Soft

    // Modus 5 · Blackout
    float boDetail   = 0.347f;
    float boLowCutHz = 317.0f;
    float boCrush    = 1.0f;
    int   boCurve    = 0;                   // 0 = Hard, 1 = Soft

    // Modus 6 · Wavefold
    float wfFold   = 0.45f;
    float wfSquash = 0.6f;
    float wfKick   = 0.8f;
    int   wfShape  = 0;                     // 0 = Sine, 1 = Tri
};

/**
    Ein Verzerrer-Modus. Bekommt das Signal bereits nach dem Pre-Gain und gibt
    es fertig verarbeitet zurueck - Dry/Wet und Ausgangspegel liegen beim Modus,
    weil nicht jeder Modus beides hat.

    Vertrag:
    - `prepare` darf allokieren, `reset`, `setParameters` und `process` nicht.
    - `reset` muss echtzeitsicher sein: der Host ruft es beim Moduswechsel
      mitten im Audio-Thread auf.
    - `getLatencySamples` muss zwischen zwei `prepare`-Aufrufen konstant sein.
*/
class ModeProcessor
{
public:
    virtual ~ModeProcessor() = default;

    virtual void prepare (double sampleRate, int maxBlock, int numChannels) = 0;
    virtual void reset() = 0;
    virtual int  getLatencySamples() const = 0;
    virtual void setParameters (const ModeParams&, bool snap) = 0;
    virtual void process (juce::AudioBuffer<float>&) = 0;
};
