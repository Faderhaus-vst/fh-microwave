#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <initializer_list>
#include <vector>

/**
    Kleine Werkzeugkiste, um die CSS-Vorlagen aus dem Design-Handoff in JUCE
    nachzubauen: Verlaeufe mit CSS-Winkeln, elliptische Radialverlaeufe,
    Kegelverlaeufe (pro Pixel), Mischmodi fuer Texturen und Schrift mit
    Zeichenabstand und Leuchten.

    Alle Masse sind Entwurfs-Pixel (860 x 480). Bilder werden mit einem
    Skalierungsfaktor angelegt (2 fuer Retina), die Pixelfunktionen rechnen
    selbst um.
*/
namespace paint
{
using juce::Colour;
using juce::Rectangle;

/** "#rrggbb". */
Colour hex (const char* text);
/** rgba(r,g,b,a) mit a in 0..1. */
inline Colour rgba (int r, int g, int b, float a)
{
    return Colour ((juce::uint8) r, (juce::uint8) g, (juce::uint8) b, a);
}
/** CSS "transparent". */
inline Colour clear() { return Colour (0x00000000); }

struct Stop { float pos; Colour colour; };

/** Normalisiert Stopps wie CSS: "transparent" uebernimmt den Farbton des
    Nachbarn (CSS mischt vormultipliziert, JUCE nicht). */
std::vector<Stop> fixStops (std::initializer_list<Stop> stops);

/** Farbe eines Verlaufs an Position t (Einheit wie die Stopps). */
Colour sample (const std::vector<Stop>& stops, float t);

/** CSS linear-gradient(angle, ...) ueber einem Rechteck. 180 Grad = von oben
    nach unten, Stopps in 0..1. */
juce::ColourGradient linear (float cssAngleDeg, Rectangle<float> box, std::initializer_list<Stop> stops);

/** Wie linear(), Stopps in Pixeln entlang der Verlaufslinie. */
juce::ColourGradient linearPx (float cssAngleDeg, Rectangle<float> box, std::initializer_list<Stop> stopsPx);

/** Halbachsen fuer CSS "ellipse farthest-corner at cx cy" in einem Kasten. */
juce::Point<float> ellipseFarthestCorner (Rectangle<float> box, juce::Point<float> centre);
/** Radius fuer CSS "circle farthest-corner". */
float circleFarthestCorner (Rectangle<float> box, juce::Point<float> centre);

/** Fuellt `area` mit einem elliptischen Radialverlauf (Stopps 0..1 auf die Halbachsen). */
void fillEllipse (juce::Graphics&, const juce::Path& area, juce::Point<float> centre,
                  juce::Point<float> radii, std::initializer_list<Stop> stops, float opacity = 1.0f);

/** Kreisfoermiger Radialverlauf, Stopps in Pixeln. */
void fillCirclePx (juce::Graphics&, const juce::Path& area, juce::Point<float> centre,
                   std::initializer_list<Stop> stopsPx, float opacity = 1.0f);

// ── Formen ──────────────────────────────────────────────────────────────────

juce::Path roundRect (Rectangle<float> r, float radius);
juce::Path circle (juce::Point<float> c, float radius);

// ── Pixelarbeit ─────────────────────────────────────────────────────────────

struct Px { float r = 0, g = 0, b = 0, a = 0; };   // nicht vormultipliziert, 0..1

inline Px px (Colour c) { return { c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue(), c.getFloatAlpha() }; }

/** Ruft fn(x, y) in Entwurfspixeln fuer jeden Bildpunkt in `area` auf und legt
    das Ergebnis normal ueber das Bild. Mit 2x2-Ueberabtastung. */
void shade (juce::Image&, float scale, Rectangle<float> area,
            const std::function<Px (float x, float y)>& fn, bool supersample = true);

/** Winkel wie CSS conic-gradient: 0 Grad oben, im Uhrzeigersinn, 0..360. */
float conicAngle (float dx, float dy);

/** Farbe eines (wiederholenden) Kegelverlaufs. Stopps in Grad. */
Colour conic (const std::vector<Stop>& stopsDeg, float angleDeg, bool repeating);

enum class Blend { normal, multiply, screen, overlay, softLight };

/** Textur entpackt als Fliesskommawerte (nicht vormultipliziert). */
struct Texture
{
    int w = 0, h = 0;
    std::vector<float> rgba;

    static Texture fromImage (const juce::Image&);
    void sample (float u, float v, float* out4) const;   // bilinear, kachelnd
};

/** Eine kachelbare Textur ueber ein Bild legen. Nur gedeckte Pixel werden
    veraendert, die Deckung bleibt (mix-blend-mode innerhalb eines Kastens).
    `tile` ist die Kachelgroesse, `offset` die CSS background-position, beides
    relativ zur oberen linken Ecke `origin` des Kastens. `mask` liefert eine
    Zusatzdeckung je Entwurfspunkt. */
void applyTexture (juce::Image& target, float scale, Rectangle<float> area,
                   const Texture&, Blend, float opacity,
                   juce::Point<float> origin, juce::Point<float> tile, juce::Point<float> offset = {},
                   const std::function<float (float x, float y)>& mask = {});

/** Vorhandene Pixel mit einem Mischmodus und einer festen Farbe verrechnen. */
void blendColour (juce::Image& target, float scale, Rectangle<float> area, Blend,
                  const std::function<Px (float x, float y)>& fn);

// ── Schatten ────────────────────────────────────────────────────────────────

/** CSS box-shadow aussen (ohne spread; dafuer die Form selbst vergroessern). */
void dropShadow (juce::Graphics&, const juce::Path& shape, Colour, float blur,
                 juce::Point<float> offset = {});

/** CSS box-shadow inset (mit spread). `shrunk` ist die Form, die den Schatten
    wirft - meist die Form selbst, versetzt und um `spread` verkleinert. */
void insetShadow (juce::Graphics&, const juce::Path& shape, const juce::Path& caster,
                  Colour, float blur, juce::Point<float> offset = {});

/** Kontur innen (inset 0 0 0 w). */
void insetRing (juce::Graphics&, const juce::Path& shape, Colour, float width);

/** Kontur aussen um ein abgerundetes Rechteck (0 0 0 w). */
void outerRing (juce::Graphics&, Rectangle<float> r, float radius, Colour, float width);

/** Inset-Linie oben (inset 0 1px 0 colour) bzw. unten (dy < 0). */
void insetEdge (juce::Graphics&, const juce::Path& shape, Colour, float dy);

// ── Schrift ─────────────────────────────────────────────────────────────────

struct TextStyle
{
    juce::Font font { juce::FontOptions{} };
    float tracking = 0.0f;        // CSS letter-spacing in px
    Colour colour;
    float fauxBold = 0.0f;        // Strich in px (Orbitron gibt es nur als variable Schrift)
};

float textWidth (const juce::String&, const TextStyle&);
juce::Path textPath (const juce::String&, const TextStyle&, float x, float baseline);

/** Zeichnet Text, gibt die Breite zurueck. */
float drawText (juce::Graphics&, const juce::String&, const TextStyle&, float x, float baseline,
                float opacity = 1.0f);

/** Text mit text-shadow 0 0 blur glow. */
void drawGlowText (juce::Graphics&, const juce::String&, const TextStyle&, float x, float baseline,
                   Colour glow, float blur, float opacity = 1.0f);

/** Weiches Leuchten um einen Pfad. */
void glowPath (juce::Graphics&, const juce::Path&, Colour, float blur);

/** Baseline einer CSS-Zeile mit Oberkante `top` und line-height. */
float baselineFor (const juce::Font&, float top, float lineHeight);

/** Kleiner Chevron/Dreieck wie in den SVGs des Handoffs (Box 12 x 12). */
void drawChevron (juce::Graphics&, Rectangle<float> box12, bool right, Colour, float stroke,
                  bool squareCaps = false);
void drawTriangle (juce::Graphics&, Rectangle<float> box12, bool right, Colour);
void drawDropdownArrow (juce::Graphics&, Rectangle<float> box10, Colour, bool roundCaps = true);
}
