#pragma once

#include "ModeProcessor.h"

/**
    Werks-Presets. Namen aus der Kuechenwelt, musikalisch brauchbar zuerst.

    Die Werte stehen in den Einheiten, die auch an der Oberflaeche stehen - dB
    als dB, Prozent als Prozent, Hertz als Hertz. So laesst sich die Tabelle
    lesen, ohne im Kopf zu normalisieren, und sie taugt fuer beide Seiten: der
    Processor schreibt sie ueber den APVTS, der Test schickt sie direkt durch
    die Engine.
*/
namespace presets
{
struct Preset
{
    const char* name;
    int   mode;           // 0..4
    float preGainDb;
    float knob1, knob2, knob3;   // die drei kleinen Regler, in Anzeigeeinheiten
    int   toggle;                // Kippschalter, 0 oder 1
};

/** Die IDs der vier modusabhaengigen Parameter. */
struct Ids
{
    const char* knob1;
    const char* knob2;
    const char* knob3;
    const char* toggle;
};

extern const Preset all[];
extern const int    count;

const Ids& idsFor (int mode);

/** Traegt ein Preset in ModeParams ein, in den Einheiten der Engine. */
void fill (const Preset&, ModeParams&);
}
