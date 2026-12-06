#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../ParameterIDs.h"

/**
    Was pro Modus an der Oberflaeche wechselt: Beschriftung, Parameterbindung und
    Wertformat. Die Bedienelemente bleiben an derselben Stelle (SPEC §7).
*/
namespace modeskin
{
enum class Format
{
    decibels,     // eine Dezimale mit Vorzeichen:  +21.3 dB
    percent,      // ganzzahlig:                    100 %
    frequency,    // unter 1 kHz "317 Hz", darueber "1.25 kHz"
    bias          // wie percent, dazu COLD / HOT
};

juce::String formatValue (double value, Format);

struct Knob
{
    const char* label;
    const char* paramID;
    Format      format;
};

struct ModeSkin
{
    const char* name;                 // VFD-Zeile 1
    const char* flipLabels[2];
    const char* flipParam;
    Knob        knobs[3];
};

extern const ModeSkin modes[5];

/** Zweite VFD-Zeile: Schalterstellung, Pre-Gain und der wichtigste Wert. */
juce::String vfdStatus (int mode, bool flipRight, double preGainDb,
                        double knob1, double knob2, double knob3);
}
