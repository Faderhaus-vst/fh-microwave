#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Paint.h"
#include "Garraum.h"

/**
    Die Geraete: fuenf aus dem Design-Handoff (referenz/1-Clipper.html bis
    5-Blackout.html), dazu Wavefold (SPEC §7, ohne Handoff entstanden). Jedes Geraet hat eigenes Gehaeuse, eigene Tuer, eigenes
    Bedienfeld und eigene Schriften; die Bedienelemente sitzen ueberall an
    (fast) derselben Stelle.

    Was sich nie bewegt (Gehaeuse, Tuer, Bedienfeldgrund, Knopfkoerper, feste
    Beschriftungen), wird einmal je Modus in ein Bild gerendert, inklusive der
    Texturen mit ihren Mischmodi. Laufend gezeichnet werden nur Zeiger, Bogen,
    Werte, Display, Lampen und der Garraum.
*/
namespace device
{
inline constexpr int numDevices = 6;

using R = juce::Rectangle<float>;

struct Layout
{
    R door, window;          // Fenster = Garraum in Editor-Koordinaten
    float windowRadius = 0;
    R display;
    R prev, next;
    float modeRowY = 0, modeRowH = 0;
    R switchRow;             // ganze Zeile (Beschriftung + Schalter)
    juce::Point<float> switchSize;
    R knobs[3];              // Knopfflaeche
    R cells[3];              // Zelle (fuer Beschriftung und Wert)
    float labelY = 0, valueY = 0, labelH = 12, valueH = 12;
    R big;                   // Pre-Gain-Feld (134 bzw. 132)
    float bigLabelY = 0;
    R preset, bypass;
    garraum::Interior interior;
    garraum::Symbol symbol;
};

const Layout& layout (int mode);

/** Gehaeuse, Tuer, Bedienfeld, Knopfkoerper und feste Beschriftung. */
juce::Image renderStatic (int mode, float scale);

/** Was ueber dem Garraum liegt: Lochblech, Innenschatten, Glasreflex, Risse.
    Fensterkoordinaten. */
juce::Image renderWindowOverlay (int mode, float scale);

struct PanelState
{
    juce::String line1, line2;
    bool bypass = false;
    bool switchRight = false;
    float knob[3] {};           // Anteil 0..1 (wie der Regler, also mit Skew)
    juce::String knobText[3];
    float preGain = 0;          // Anteil 0..1
    juce::String preGainText;   // "+6.0"
    juce::String presetText;
    float time = 0;             // fuer das Flackern im Blackout-Display
    bool prevDown = false, nextDown = false;
};

/** Alles Bewegliche im Bedienfeld. */
void drawPanel (juce::Graphics&, int mode, const PanelState&);

/** Die Grillspirale im Turbo-Garraum (Fensterkoordinaten). */
void drawCoil (juce::Graphics&, int mode, float time, bool active);

/** Zweite Displayzeile wie im Entwurf. */
juce::String statusLine (int mode, bool switchRight, double preGainDb, double k1, double k2, double k3);

/** Kurzname eines Presets fuers Display ("05 SCHNELL"). */
juce::String presetLabel (int index);

/** Echtes Minuszeichen, wenn die Schrift es hat. */
juce::String minus();
}
