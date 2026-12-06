#pragma once

#include <cmath>

/**
    Nachbildungen von FL-Studio-Verhalten, an einer Stelle gekapselt (SPEC §5).

    Alle vier Funktionen sind ANNAHMEN (SPEC §6, Punkte 1-4) und stehen bewusst
    hier, damit der A/B-Vergleich sie einzeln korrigieren kann, ohne einen
    einzigen Modus anzufassen.
*/
namespace fl
{
/** FL-Tension-Kurve. Reine Reglerkennlinie, kein Klangalgorithmus. (Annahme 1) */
inline float tension (float v, float t)
{
    if (std::abs (t) < 1.0e-6f)
        return v;

    const float k = t / 25.0f;                       // t = ±50 -> k = ±2
    return (1.0f - std::exp (-k * v)) / (1.0f - std::exp (-k));
}

/** FL Parametric EQ 2: Frequenz-Parameter 0..1 -> 20 Hz .. 20 kHz. (Annahme 3) */
inline float flFreqToHz (float v) { return 20.0f * std::pow (10.0f, 3.0f * v); }
inline float flHzToParam (float f) { return std::log10 (f / 20.0f) / 3.0f; }

/** FL Parametric EQ 2: Gain-Parameter 0..1 -> -18 .. +18 dB, 0.5 = 0 dB. (Annahme 2) */
inline float flGainToDb (float g) { return (g - 0.5f) * 36.0f; }

/**
    Fruity Soft Clipper, Naeherung. (Annahme 4)

    `thres` und `post` sind die ROHWERTE des Originals, Bereich 0..127 - so wie
    die Formel in SPEC §5 sie erwartet. SPEC §4 notiert die Werte teils als
    Bruch (`1/127`, `15/127`), teils als Anteil (`0.94`); die Modi rechnen das
    an der Aufrufstelle in Rohwerte um und benennen sie dort. Siehe Annahme 7.
*/
inline float fruitySoftClip (float x, float thres, float post)
{
    const float drive = 1.0f + 8.0f * (1.0f - thres / 127.0f);
    return std::tanh (drive * x) / std::tanh (drive) * (post / 127.0f);
}

/** Vollausschlag des Originals - macht `0.94f * fl::fullScale` an der
    Aufrufstelle lesbar, statt eine nackte 127 im Code stehen zu lassen. */
inline constexpr float fullScale = 127.0f;
} // namespace fl
