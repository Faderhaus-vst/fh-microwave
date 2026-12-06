#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Paint.h"

/**
    Der gemeinsame Garraum aller fuenf Geraete (Handoff: referenz/Garraum.html).

    Innenraum als Kasten, Glasdrehteller in der Perspektive des Entwurfs
    (rotateX 71 Grad, perspective 720 px, Ursprung 50 % / 20 %), darauf die
    Sounddatei als Papierkarte, die mit dem Pre-Gain gluehen, brennen und
    zerfallen kann.

    Die Perspektive wird nicht angenaehert, sondern exakt gerechnet: alles,
    was flach auf dem Teller liegt, wird in Tellerkoordinaten in ein kleines
    Bild gezeichnet und dann pro Bildschirmpixel ueber die umgekehrte
    Projektion abgetastet. Was vom Teller hochsteht (Lappen, Flammen), wird
    aus 3D-Punkten projiziert.

    Deterministisch: Zeit und Drehwinkel kommen als Parameter, nie von der Uhr.
*/
namespace garraum
{
enum class Interior { steel, enamel, black };
enum class Symbol { square, triangle, circle, hexagon, bar };

struct State
{
    float preGainDb = 0.0f;   // 0..30
    bool  active = true;      // Bypass aus
    float time = 0.0f;        // Sekunden, fuer Flackern und Pulsieren
    float spinDeg = 0.0f;     // Drehwinkel des Tellers
};

/** Die Formeln aus renderVals(), einzeln pruefbar. */
struct Burn
{
    float f, heat, burn, mid, ash;
    bool gone;
    static Burn from (float preGainDb);
};

class Renderer
{
public:
    /** Baut die statischen Teile (Waende, Teller) fuer diese Groesse. */
    void setup (int width, int height, Interior, Symbol, float scale = 2.0f);

    /** Zeichnet den Garraum mit Ursprung oben links in Entwurfspixeln. */
    void render (juce::Graphics&, const State&);

    juce::Point<float> project (float x, float y, float h = 0.0f) const;

private:
    void buildBackground();
    void buildCardBase();
    void renderCard (const State&, const Burn&);
    void renderPlateLayer (const State&, const Burn&);
    void warp (const juce::Image& src, juce::Rectangle<float> srcPlate, float srcScale,
               float rotationDeg, float h, juce::Image& dst, bool clearFirst);

    int w = 0, h = 0;
    float scale = 2.0f;
    Interior interior = Interior::steel;
    Symbol symbol = Symbol::square;

    juce::Image background;     // Waende + Teller (statisch)
    juce::Image sootTop;        // Russ an der Decke, Deckkraft je Bild
    juce::Image cardBase;       // Papier ohne Brand, 132 x 166
    juce::Image card;           // Papier mit Brand, je Bild
    juce::Image plateLayer;     // Karte + Asche in Tellerkoordinaten
    juce::Image warped;         // projiziert, Bildschirmkoordinaten

    paint::Texture grain, soot;
};

/** Lineare Keyframes mit ease-in-out je Abschnitt, wie CSS-Animationen. */
float keyframes (float time, float period, bool alternate, float delay,
                 std::initializer_list<std::pair<float, float>> frames);
}
