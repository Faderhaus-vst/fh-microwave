#include "Presets.h"
#include "ParameterIDs.h"

namespace presets
{
const Preset all[] =
{
    // --- Modus 1 · Clipper --------------------------------------------------
    // Thresh (dB) · Mix (%) · Out (dB) · Soft/Hard
    { "Auftauen",        0,  6.0f,  -3.0f,  45.0f,   0.0f, 0 },
    { "Aufwaermen",      0, 14.0f,  -9.0f, 100.0f,  -1.0f, 0 },
    { "Verkohlt",        0, 26.0f, -22.0f, 100.0f,  10.0f, 1 },

    // --- Modus 2 · Turbo ------------------------------------------------
    // Thres (%) · Mix (%) · Post (%) · Typ A/B
    { "Aufbacken",       1,  5.0f,  15.0f,  60.0f, 100.0f, 0 },
    { "Schnellstufe",    1, 10.0f,  35.0f, 100.0f,  85.0f, 0 },
    { "Grillfunktion",   1, 18.0f,  55.0f, 100.0f, 100.0f, 1 },

    // --- Modus 3 · Tube Amp -------------------------------------------------
    // Heat (%) · Bias (%) · Tone (dB) · Class A/AB
    { "Vorheizen",       2,  8.0f,  25.0f,  50.0f,   0.0f, 0 },
    { "Umluft",          2, 15.0f,  55.0f,  45.0f,   2.0f, 1 },
    { "Oberhitze",       2, 22.0f,  85.0f,  65.0f,   4.0f, 0 },

    // --- Modus 4 · Deep Heat ---------------------------------------------
    // Detail (%) · Low Cut (Hz) · Sub (%) · Hard/Soft
    { "Warmhalten",      3,  7.0f,  15.0f, 600.0f,  20.0f, 0 },
    { "Kruste",          3, 14.0f,  45.0f, 420.0f,  35.0f, 0 },
    { "Kerntemperatur",  3, 20.0f,  80.0f, 180.0f,  70.0f, 1 },

    // --- Modus 5 · Blackout -------------------------------------------------
    // Detail (%) · Low Cut (Hz) · Crush (%) · Hard/Soft
    { "Spannungsabfall", 4, 11.0f,  25.0f, 500.0f,  85.0f, 0 },
    { "Sicherung raus",  4, 16.0f,  40.0f, 317.0f,  60.0f, 0 },
    { "Kurzschluss",     4, 26.0f,  85.0f,  90.0f,  15.0f, 1 },

    // --- Modus 6 · Wavefold -------------------------------------------------
    // Fold (%) · Squash (%) · Kick (%) · Sine/Tri
    { "Backpapier",      5,  6.0f,  25.0f,  35.0f, 100.0f, 0 },
    { "Popcorn",         5, 12.0f,  45.0f,  80.0f,  80.0f, 0 },
    { "Alufolie",        5, 18.0f,  75.0f, 100.0f,  60.0f, 1 },
    // An Klangbild-Messungen dreier Songs ausgerichtet (SPEC §4): Stampf-Drums, Acid-Synth, Sirene + 808
    { "Kartoffelstampfer", 5, 20.0f, 50.0f,  90.0f,  80.0f, 1 },
    { "Essigsaeure",     5, 20.0f,  30.0f,  90.0f,  60.0f, 1 },
    { "Rauchmelder",     5,  8.0f,  30.0f,  90.0f, 100.0f, 0 },
};

const int count = (int) (sizeof (all) / sizeof (all[0]));

const Ids& idsFor (int mode)
{
    static const Ids table[numModes] =
    {
        { pid::clipThreshold, pid::clipMix,  pid::clipOutput, pid::clipCurve },
        { pid::fdThres,       pid::fdMix,    pid::fdPost,     pid::fdType    },
        { pid::taHeat,        pid::taBias,   pid::taTone,     pid::taClass   },
        { pid::tcDetail,      pid::tcLowCut, pid::tcSub,      pid::tcCurve   },
        { pid::boDetail,      pid::boLowCut, pid::boCrush,    pid::boCurve   },
        { pid::wfFold,        pid::wfSquash, pid::wfKick,     pid::wfShape   },
    };

    return table[(size_t) juce::jlimit (0, numModes - 1, mode)];
}

void fill (const Preset& p, ModeParams& out)
{
    out = {};
    out.mode      = juce::jlimit (0, numModes - 1, p.mode);
    out.preGainDb = p.preGainDb;

    switch (out.mode)
    {
        case 0:
            out.clipThresholdDb = p.knob1;
            out.clipMix         = p.knob2 * 0.01f;
            out.clipOutputDb    = p.knob3;
            out.clipCurve       = p.toggle;
            break;

        case 1:
            out.fdThres = p.knob1 * 0.01f;
            out.fdMix   = p.knob2 * 0.01f;
            out.fdPost  = p.knob3 * 0.01f;
            out.fdType  = p.toggle;
            break;

        case 2:
            out.taHeat   = p.knob1 * 0.01f;
            out.taBias   = p.knob2 * 0.01f;
            out.taToneDb = p.knob3;
            out.taClass  = p.toggle;
            break;

        case 3:
            out.tcDetail   = p.knob1 * 0.01f;
            out.tcLowCutHz = p.knob2;
            out.tcSub      = p.knob3 * 0.01f;
            out.tcCurve    = p.toggle;
            break;

        case 4:
            out.boDetail   = p.knob1 * 0.01f;
            out.boLowCutHz = p.knob2;
            out.boCrush    = p.knob3 * 0.01f;
            out.boCurve    = p.toggle;
            break;

        default:
            out.wfFold   = p.knob1 * 0.01f;
            out.wfSquash = p.knob2 * 0.01f;
            out.wfKick   = p.knob3 * 0.01f;
            out.wfShape  = p.toggle;
            break;
    }
}
} // namespace presets
