#include "Devices.h"
#include "Fonts.h"
#include "PbI18n.h"

using namespace paint;
using juce::Point;

namespace device
{
// ═══ Masse (aus den Referenzdateien abgeleitet) ════════════════════════════
namespace
{
Layout makeLayout (int mode)
{
    Layout l;
    switch (mode)
    {
        case 1: // Turbo: Bedienfeld 640,18 202x444, Innenabstand 16/13
        {
            l.door = { 18, 18, 606, 444 };
            l.window = { 48, 48, 500, 350 }; l.windowRadius = 32;
            const float x0 = 653, w = 176;
            l.display = { x0, 34, w, 58 };
            l.modeRowY = 100; l.modeRowH = 24;
            l.prev = { x0, 100, 36, 24 }; l.next = { x0 + w - 36, 100, 36, 24 };
            l.switchRow = { x0, 132, w, 24 }; l.switchSize = { 54, 24 };
            const float cw = (w - 8) / 3;
            for (int i = 0; i < 3; ++i)
            {
                l.cells[i] = { x0 + (float) i * (cw + 4), 164, cw, 74 };
                l.knobs[i] = { l.cells[i].getCentreX() - 22, 164, 44, 44 };
            }
            l.labelY = 164 + 44 + 3; l.valueY = l.labelY + 12 + 3;
            l.big = { x0 + w / 2 - 67, 246, 134, 134 }; l.bigLabelY = 246 + 134 + 2;
            l.preset = { x0, 416, w - 8 - 66, 30 }; l.bypass = { x0 + w - 66, 416, 66, 30 };
            l.interior = garraum::Interior::enamel; l.symbol = garraum::Symbol::triangle;
            break;
        }
        case 2: // Tube Amp: 638,16 206x448, Innenabstand 14/13, Abstand 9
        {
            l.door = { 16, 16, 610, 448 };
            l.window = { 51, 47, 504, 362 }; l.windowRadius = 0;
            const float x0 = 651, w = 180;
            l.display = { x0 - 2, 30, w + 4, 58 };
            l.modeRowY = 97; l.modeRowH = 22;
            l.prev = { x0, 97, 30, 22 }; l.next = { x0 + w - 30, 97, 30, 22 };
            l.switchRow = { x0, 128, w, 22 }; l.switchSize = { 46, 22 };
            const float cw = (w - 8) / 3;
            for (int i = 0; i < 3; ++i)
            {
                l.cells[i] = { x0 + (float) i * (cw + 4), 159, cw, 68 };
                l.knobs[i] = { l.cells[i].getCentreX() - 21, 159, 42, 42 };
            }
            l.labelH = 11; l.valueH = 11;
            l.labelY = 159 + 42 + 2; l.valueY = l.labelY + 11 + 2;
            l.big = { x0 + w / 2 - 66, 236, 132, 132 }; l.bigLabelY = 236 + 132 - 4;
            l.preset = { x0, 420, w - 8 - 80, 30 }; l.bypass = { x0 + w - 80, 420, 80, 30 };
            l.interior = garraum::Interior::enamel; l.symbol = garraum::Symbol::circle;
            break;
        }
        case 3: // Deep Heat: 638,20 202x440, Innenabstand 14/12/18
        {
            l.door = { 20, 20, 604, 440 };
            l.window = { 48, 48, 548, 352 }; l.windowRadius = 12;
            const float x0 = 650, w = 178;
            l.display = { x0, 34, w, 56 };
            l.modeRowY = 98; l.modeRowH = 24;
            l.prev = { x0, 98, 36, 24 }; l.next = { x0 + w - 36, 98, 36, 24 };
            l.switchRow = { x0, 134, w, 22 }; l.switchSize = { 46, 26 };
            const float cw = (w - 4) / 3;
            for (int i = 0; i < 3; ++i)
            {
                l.cells[i] = { x0 + (float) i * (cw + 2), 164, cw, 74 };
                l.knobs[i] = { l.cells[i].getCentreX() - 22, 164, 44, 44 };
            }
            l.labelY = 164 + 44 + 3; l.valueY = l.labelY + 12 + 3;
            l.big = { x0 + w / 2 - 67, 246, 134, 134 }; l.bigLabelY = 246 + 134 + 2;
            l.preset = { x0, 412, w - 7 - 66, 30 }; l.bypass = { x0 + w - 66, 412, 66, 30 };
            l.interior = garraum::Interior::steel; l.symbol = garraum::Symbol::hexagon;
            break;
        }
        default: // Clipper, Blackout und Wavefold: 638,16 206x448, Innenabstand 14/12
        {
            l.door = { 16, 16, 610, 448 };
            l.window = { 50, 48, 500, 362 }; l.windowRadius = 6;
            const float x0 = 650, w = 182;
            l.display = { x0, 30, w, 58 };
            l.modeRowY = 96; l.modeRowH = 24;
            l.prev = { x0, 96, 36, 24 }; l.next = { x0 + w - 36, 96, 36, 24 };
            l.switchRow = { x0, 128, w, 22 }; l.switchSize = { 52, 22 };
            const float cw = (w - 8) / 3;
            for (int i = 0; i < 3; ++i)
            {
                l.cells[i] = { x0 + (float) i * (cw + 4), 158, cw, 74 };
                l.knobs[i] = { l.cells[i].getCentreX() - 22, 158, 44, 44 };
            }
            l.labelY = 158 + 44 + 3; l.valueY = l.labelY + 12 + 3;
            l.big = { x0 + w / 2 - 67, 240, 134, 134 }; l.bigLabelY = 240 + 134 + 2;
            l.preset = { x0, 420, w - 8 - 66, 30 }; l.bypass = { x0 + w - 66, 420, 66, 30 };
            l.interior = mode == 4 ? garraum::Interior::black : garraum::Interior::steel;
            l.symbol = mode == 4 ? garraum::Symbol::bar : garraum::Symbol::square;
            if (mode == 5)
            {
                l.windowRadius = 30;
                l.interior = garraum::Interior::enamel;
                l.symbol = garraum::Symbol::wave;
            }
            break;
        }
    }
    return l;
}

// ── Schriftstile je Geraet ──────────────────────────────────────────────────
struct Theme
{
    TextStyle label, labelOn, value, preset;
    TextStyle line1, line2, byp;
    Colour line1Glow; float line1Blur = 6;
    Colour presetGlow; float presetBlur = 0;
    TextStyle bypassText;
    Colour ledOn, ledOff, ledGlow;
    Colour arc, arcGlow;
    Colour ring;
    Colour scaleText;   // "0" / "30"
    Colour pointer, pointerGlow;
};

Theme theme (int mode)
{
    Theme t;
    switch (mode)
    {
        case 0:
            t.label    = { fonts::barlow (600, 10), 1.6f, hex ("#8f99a2") };
            t.labelOn  = { fonts::barlow (600, 10), 1.6f, hex ("#d8eef5") };
            t.value    = { fonts::shareTech (10), 0, hex ("#6fd8f2") };
            t.preset   = { fonts::shareTech (11), 0.5f, hex ("#7fe9ff") };
            t.line1    = { fonts::shareTech (21), 3, hex ("#7fe9ff") };
            t.line1Glow = rgba (80, 220, 255, 0.7f);
            t.line2    = { fonts::shareTech (10), 0, hex ("#58c6e0") };
            t.byp      = { fonts::shareTech (9), 0, hex ("#7fe9ff") };
            t.bypassText = { fonts::barlow (700, 10), 1.2f, hex ("#d8eef5") };
            t.ledOn = hex ("#53e2ff"); t.ledOff = hex ("#0d2a33"); t.ledGlow = rgba (83, 226, 255, 0.8f);
            t.arc = hex ("#3fd0f0"); t.arcGlow = rgba (80, 220, 255, 0.9f);
            t.ring = hex ("#6f7b84"); t.scaleText = hex ("#8f99a2");
            t.pointer = hex ("#0c7e9c"); t.pointerGlow = rgba (60, 210, 255, 0.8f);
            break;
        case 1:
        {
            const auto o85 = fonts::orbitron (8.5f);
            t.label    = { fonts::barlow (700, 10), 1.4f, hex ("#a9b0b8") };
            t.labelOn  = { fonts::barlow (700, 10), 1.4f, hex ("#ffffff") };
            t.value    = { o85, 0.5f, hex ("#ff5a4a"), fonts::orbitronWeight (600, 8.5f) };
            t.preset   = { o85, 0.6f, hex ("#ff4a3d"), fonts::orbitronWeight (600, 8.5f) };
            t.line1    = { fonts::orbitron (18), 3, hex ("#ff3b2b"), fonts::orbitronWeight (800, 18) };
            t.line1Glow = rgba (255, 40, 20, 0.8f);
            t.line2    = { fonts::orbitron (8), 0.4f, hex ("#e0382a"), fonts::orbitronWeight (600, 8) };
            t.byp      = { fonts::orbitron (8), 0, hex ("#ff3b2b"), fonts::orbitronWeight (800, 8) };
            t.bypassText = { fonts::barlow (700, 10), 1.2f, hex ("#1d2125") };
            t.ledOn = hex ("#ff3326"); t.ledOff = hex ("#4a1310"); t.ledGlow = rgba (255, 50, 30, 0.8f);
            t.arc = hex ("#ff3326"); t.arcGlow = rgba (255, 60, 40, 0.9f);
            t.ring = hex ("#c3c9cf"); t.scaleText = hex ("#a9b0b8");
            t.pointer = hex ("#ff3326"); t.pointerGlow = rgba (255, 50, 30, 0.9f);
            break;
        }
        case 2:
            t.label    = { fonts::barlow (700, 9.5f), 1.3f, hex ("#2b2218") };
            t.labelOn  = t.label;
            t.value    = { fonts::shareTech (9.5f), 0, hex ("#4a3d2c") };
            t.preset   = { fonts::shareTech (11), 0, hex ("#ffae55") };
            t.presetGlow = rgba (255, 140, 40, 0.7f); t.presetBlur = 5;
            t.line1    = { fonts::shareTech (21), 3, hex ("#ffb052") };
            t.line1Glow = rgba (255, 140, 40, 0.75f);
            t.line2    = { fonts::shareTech (10), 0, hex ("#f0973a") };
            t.byp      = { fonts::shareTech (9), 0, hex ("#ffb052") };
            t.bypassText = { fonts::barlow (700, 10), 1.4f, hex ("#2b2218") };
            t.ledOn = hex ("#ffb04a"); t.ledOff = hex ("#5a2a0c"); t.ledGlow = rgba (255, 160, 60, 0.85f);
            t.scaleText = hex ("#2b2218");
            t.pointer = hex ("#f2e8d2");
            break;
        case 3:
            t.label    = { fonts::barlow (700, 10), 1.4f, hex ("#b7bdc2") };
            t.labelOn  = { fonts::barlow (700, 10), 1.4f, hex ("#ffffff") };
            t.value    = { fonts::vt323 (13), 0, hex ("#ff9a2e") };
            t.preset   = { fonts::vt323 (15), 0, hex ("#ff9a2e") };
            t.presetGlow = rgba (255, 140, 30, 0.7f); t.presetBlur = 5;
            t.line1    = { fonts::vt323 (28), 2, hex ("#ffa438") };
            t.line1Glow = rgba (255, 140, 30, 0.8f);
            t.line2    = { fonts::vt323 (15), 0, hex ("#ff9a2e") };
            t.byp      = { fonts::vt323 (14), 0, hex ("#ffa438") };
            t.bypassText = { fonts::barlow (800, 10), 1.2f, hex ("#f0f2f3") };
            t.ledOn = hex ("#ffa438"); t.ledOff = hex ("#3a2006"); t.ledGlow = rgba (255, 160, 50, 0.85f);
            t.ring = hex ("#d9dee2"); t.scaleText = hex ("#b7bdc2");
            t.pointer = hex ("#ffffff");
            break;
        case 5:
            t.label    = { fonts::barlow (700, 10), 1.4f, hex ("#4c5f5a") };
            t.labelOn  = { fonts::barlow (700, 10), 1.4f, hex ("#17302c") };
            t.value    = { fonts::shareTech (10), 0, hex ("#a8321c") };
            t.preset   = { fonts::shareTech (11), 0, hex ("#8dffc4") };
            t.presetGlow = rgba (70, 255, 160, 0.6f); t.presetBlur = 5;
            t.line1    = { fonts::shareTech (21), 3, hex ("#9dffcd") };
            t.line1Glow = rgba (70, 255, 160, 0.75f);
            t.line2    = { fonts::shareTech (10), 0, hex ("#63dba2") };
            t.byp      = { fonts::shareTech (9), 0, hex ("#9dffcd") };
            t.bypassText = { fonts::barlow (700, 10), 1.2f, hex ("#17302c") };
            t.ledOn = hex ("#ff5436"); t.ledOff = hex ("#5e1c10"); t.ledGlow = rgba (255, 90, 50, 0.85f);
            t.arc = hex ("#e2492b"); t.arcGlow = rgba (240, 90, 50, 0.55f);
            t.ring = hex ("#7d8f89"); t.scaleText = hex ("#4c5f5a");
            t.pointer = hex ("#d9401f");
            break;
        default:
            t.label    = { fonts::barlow (700, 10), 1.4f, hex ("#948a82") };
            t.labelOn  = { fonts::barlow (700, 10), 1.4f, hex ("#d9cfc6") };
            t.value    = { fonts::shareTech (10), 0, hex ("#ff5a48") };
            t.preset   = { fonts::shareTech (11), 0, hex ("#ff4a3a") };
            t.line1    = { fonts::shareTech (21), 3, hex ("#ff3b2a") };
            t.line1Glow = rgba (255, 40, 20, 0.7f);
            t.line2    = { fonts::shareTech (10), 0, hex ("#e0402f") };
            t.byp      = { fonts::shareTech (9), 0, hex ("#ff3b2a") };
            t.bypassText = { fonts::barlow (700, 10), 1.2f, hex ("#d9cfc6") };
            t.ledOn = hex ("#ff3b2a"); t.ledOff = hex ("#3a0c08"); t.ledGlow = rgba (255, 50, 30, 0.85f);
            t.arc = hex ("#ff3b2a"); t.arcGlow = rgba (255, 50, 30, 0.9f);
            t.ring = hex ("#5c524c"); t.scaleText = hex ("#948a82");
            t.pointer = hex ("#ff3b2a"); t.pointerGlow = rgba (255, 50, 30, 0.9f);
            break;
    }
    return t;
}

const char* switchLabels[numDevices][2] = { { "Soft", "Hard" }, { "A", "B" }, { "A", "AB" }, { "Hard", "Soft" }, { "Hard", "Soft" }, { "Sine", "Tri" } };
const char* knobLabels[numDevices][3] = { { "Thresh", "Mix", "Out" }, { "Thres", "Mix", "Post" }, { "Heat", "Bias", "Tone" },
                                 { "Detail", "Low Cut", "Sub" }, { "Detail", "Low Cut", "Crush" },
                                          { "Fold", "Squash", "Kick" } };

// ── Text-Hilfen ─────────────────────────────────────────────────────────────
float lineBox (const juce::Font& f) { return f.getAscent() + f.getDescent(); }

void textCentred (juce::Graphics& g, const juce::String& s, const TextStyle& st, float cx, float top, float lineH, float opacity = 1)
{
    const auto w = textWidth (s, st);
    drawText (g, s, st, cx - (w - st.tracking) * 0.5f, baselineFor (st.font, top, lineH), opacity);
}

void textLeft (juce::Graphics& g, const juce::String& s, const TextStyle& st, float x, float top, float lineH)
{
    drawText (g, s, st, x, baselineFor (st.font, top, lineH));
}

/** Text an der Unterkante eines Kastens (CSS bottom:..., line-height normal). */
float textAtBottom (juce::Graphics& g, const juce::String& s, const TextStyle& st, float x, float bottom)
{
    return drawText (g, s, st, x, bottom - st.font.getDescent());
}

// ═══ Leinwand fuer die statischen Teile ════════════════════════════════════
struct Shadow { Colour c; float blur = 0; Point<float> off {}; float spread = 0; };
struct Tex
{
    const Texture* t; Blend mode; float opacity; Point<float> tile; Point<float> offset {};
    std::function<float (float, float)> mask {};
};

class Canvas
{
public:
    Canvas (float sc, int w = 860, int h = 480)
        : s (sc),
          img (juce::Image::ARGB, juce::roundToInt ((float) w * sc), juce::roundToInt ((float) h * sc), true, juce::SoftwareImageType()),
          layer (juce::Image::ARGB, img.getWidth(), img.getHeight(), true, juce::SoftwareImageType())
    {}

    float s;
    juce::Image img, layer;

    template <typename Fn> void draw (Fn&& fn)
    {
        juce::Graphics g (img);
        g.addTransform (juce::AffineTransform::scale (s));
        fn (g);
    }

    void outer (juce::Graphics& g, R r, float rad, const std::vector<Shadow>& shadows)
    {
        for (auto it = shadows.rbegin(); it != shadows.rend(); ++it)
        {
            const auto p = roundRect (r.translated (it->off.x, it->off.y).expanded (it->spread), rad + it->spread);
            if (it->blur <= 0.5f) { g.setColour (it->c); g.fillPath (p); }
            else dropShadow (g, p, it->c, it->blur);
        }
    }

    void box (R r, float rad, const std::vector<Shadow>& outerShadows,
              const std::function<void (juce::Graphics&, R, const juce::Path&)>& background,
              const std::vector<Shadow>& insets, const std::vector<Tex>& texes,
              const std::function<void (juce::Graphics&, R, const juce::Path&)>& overlay = {})
    {
        draw ([&] (juce::Graphics& g) { outer (g, r, rad, outerShadows); });

        const auto px = (r.expanded (2) * s).getSmallestIntegerContainer().getIntersection (layer.getBounds());
        layer.clear (px);
        const auto shape = roundRect (r, rad);
        {
            juce::Graphics lg (layer);
            lg.addTransform (juce::AffineTransform::scale (s));
            background (lg, r, shape);
            for (auto it = insets.rbegin(); it != insets.rend(); ++it)
            {
                const auto caster = roundRect (r.translated (it->off.x, it->off.y).reduced (it->spread), juce::jmax (0.0f, rad - it->spread));
                insetShadow (lg, shape, caster, it->c, it->blur);
            }
        }
        for (const auto& t : texes)
            applyTexture (layer, s, r, *t.t, t.mode, t.opacity, r.getTopLeft(), t.tile, t.offset, t.mask);
        if (overlay)
        {
            juce::Graphics lg (layer);
            lg.addTransform (juce::AffineTransform::scale (s));
            lg.reduceClipRegion (shape);
            overlay (lg, r, shape);
        }
        juce::Graphics g (img);
        g.drawImage (layer, px.getX(), px.getY(), px.getWidth(), px.getHeight(), px.getX(), px.getY(), px.getWidth(), px.getHeight());
    }
};

auto fillGrad (juce::ColourGradient grad)
{
    return [grad] (juce::Graphics& g, R, const juce::Path& p) { g.setGradientFill (grad); g.fillPath (p); };
}

// ── Kreisfoermige Flaechen pro Pixel ────────────────────────────────────────
using Shader = std::function<Colour (float x, float y)>;   // x/y relativ zur Kreismitte

/** Kreis mit Kantenglaettung ueber die 2x2-Abtastung. */
void shadeCircle (Canvas& cv, Point<float> c, float r, const Shader& fn)
{
    shade (cv.img, cv.s, { c.x - r - 1, c.y - r - 1, r * 2 + 2, r * 2 + 2 }, [&] (float x, float y)
    {
        const auto dx = x - c.x, dy = y - c.y;
        if (dx * dx + dy * dy > r * r)
            return Px {};
        return px (fn (dx, dy));
    });
}

/** CSS conic-gradient (nicht wiederholend), Stopps in Prozent. */
Shader conicPct (std::initializer_list<Stop> pct)
{
    std::vector<Stop> st;
    for (auto s : fixStops (pct)) st.push_back ({ s.pos * 360.0f, s.colour });
    return [st] (float dx, float dy) { return conic (st, conicAngle (dx, dy), false); };
}

/** repeating-conic mit harten Kanten, Stopps in Grad. */
Shader repeatingConic (std::initializer_list<Stop> deg, float fromDeg = 0)
{
    const auto st = fixStops (deg);
    return [st, fromDeg] (float dx, float dy) { return conic (st, conicAngle (dx, dy) - fromDeg, true); };
}

/** radial-gradient(at fx fy, ...) im Kasten des Kreises (Stopps 0..1, ellipse farthest-corner). */
Shader radialAt (float diameter, float fx, float fy, std::initializer_list<Stop> stops)
{
    const auto st = fixStops (stops);
    const R box (0, 0, diameter, diameter);
    const Point<float> c (diameter * fx, diameter * fy);
    const auto radii = ellipseFarthestCorner (box, c);
    return [st, c, radii, diameter] (float dx, float dy)
    {
        const auto x = dx + diameter * 0.5f - c.x, y = dy + diameter * 0.5f - c.y;
        return sample (st, std::sqrt ((x / radii.x) * (x / radii.x) + (y / radii.y) * (y / radii.y)));
    };
}

/** radial-gradient(circle, ...) mit Pixelstopps, Mitte. */
Shader radialPx (std::initializer_list<Stop> px)
{
    const auto st = fixStops (px);
    return [st] (float dx, float dy) { return sample (st, std::sqrt (dx * dx + dy * dy)); };
}

/** Mehrere Lagen wie CSS background (erste oben). */
Shader layers (std::vector<Shader> list)
{
    return [list] (float dx, float dy)
    {
        Px acc;
        for (auto it = list.rbegin(); it != list.rend(); ++it)
        {
            const auto c = px ((*it) (dx, dy));
            const auto a = c.a + acc.a * (1 - c.a);
            if (a <= 0) continue;
            acc = { (c.r * c.a + acc.r * acc.a * (1 - c.a)) / a, (c.g * c.a + acc.g * acc.a * (1 - c.a)) / a,
                    (c.b * c.a + acc.b * acc.a * (1 - c.a)) / a, a };
        }
        return Colour::fromFloatRGBA (acc.r, acc.g, acc.b, acc.a);
    };
}

void circleShadow (Canvas& cv, Point<float> c, float r, Colour col, float blur, Point<float> off, float spread = 0)
{
    cv.draw ([&] (juce::Graphics& g)
    {
        const auto p = circle (c + off, r + spread);
        if (blur <= 0.5f) { g.setColour (col); g.fillPath (p); }
        else dropShadow (g, p, col, blur);
    });
}

void circleInset (Canvas& cv, Point<float> c, float r, Colour col, float blur, Point<float> off, float spread = 0)
{
    cv.draw ([&] (juce::Graphics& g) { insetShadow (g, circle (c, r), circle (c + off, juce::jmax (0.0f, r - spread)), col, blur); });
}

/** Lochblech: in jeder Kachel ein runder, offener Punkt, darum dunkel. */
void mesh (Canvas& cv, R area, float cell, float open, float edge, Colour dark, const juce::Path& clip)
{
    juce::Image m (juce::Image::ARGB, cv.img.getWidth(), cv.img.getHeight(), true, juce::SoftwareImageType());
    shade (m, cv.s, area, [&] (float x, float y)
    {
        const auto lx = std::fmod (x - area.getX(), cell) - cell * 0.5f;
        const auto ly = std::fmod (y - area.getY(), cell) - cell * 0.5f;
        const auto d = std::sqrt (lx * lx + ly * ly);
        const auto k = juce::jlimit (0.0f, 1.0f, (d - open) / (edge - open));
        return Px { dark.getFloatRed(), dark.getFloatGreen(), dark.getFloatBlue(), dark.getFloatAlpha() * k };
    }, true);
    cv.draw ([&] (juce::Graphics& g)
    {
        g.reduceClipRegion (clip);
        g.drawImage (m, { 0, 0, (float) cv.img.getWidth() / cv.s, (float) cv.img.getHeight() / cv.s });
    });
}

// ── Ring mit Skalenstrichen und die festen Masse des Pre-Gain-Feldes ────────
void tickRing (Canvas& cv, R big, Colour colour, float widthDeg)
{
    const auto c = big.getCentre();
    shade (cv.img, cv.s, big, [&] (float x, float y)
    {
        const auto dx = x - c.x, dy = y - c.y;
        const auto d = std::sqrt (dx * dx + dy * dy);
        // Maske: 59..60 ein, 66..67 aus
        const auto radial = juce::jlimit (0.0f, 1.0f, d - 59.0f) * juce::jlimit (0.0f, 1.0f, 67.0f - d);
        if (radial <= 0) return Px {};
        auto a = conicAngle (dx, dy) + 137.0f;
        if (a >= 360.0f) a -= 360.0f;
        if (a > 274.0f) return Px {};
        const auto rel = std::fmod (a - 1.0f + 13.5f * 10, 13.5f);   // Start bei -136 Grad
        if (rel > widthDeg) return Px {};
        auto p = px (colour);
        p.a *= radial;
        return p;
    });
}

// ═══ Die Geraete ═════════════════════════════════════════════════════
const Texture& T (const char* n)
{
    const juce::String s (n);
    if (s == "brushed") return textures::brushed();
    if (s == "grain") return textures::grain();
    if (s == "scratches") return textures::scratches();
    if (s == "smudge") return textures::smudge();
    return textures::soot();
}

void brand (juce::Graphics& g, int mode, const Layout& l)
{
    switch (mode)
    {
        case 0:
        {
            TextStyle a { fonts::barlow (700, 11), 3, hex ("#9aa3ab") };
            TextStyle b { fonts::barlow (500, 11), 2, hex ("#6d757c") };
            const auto bottom = l.door.getBottom() - 14;
            const auto x = l.door.getX() + 36;
            const auto w = textAtBottom (g, "MICROWAVE ", a, x, bottom);
            textAtBottom (g, juce::String::fromUTF8 ("\xc2\xb7 INOX 800 W"), b, x + w, bottom);
            break;
        }
        case 1:
        {
            TextStyle a { fonts::barlow (700, 11), 3, hex ("#dfe4e8") };
            TextStyle b { fonts::orbitron (9), 1.5f, hex ("#ff4a3d"), fonts::orbitronWeight (800, 9) };
            TextStyle c { fonts::barlow (600, 10), 2, hex ("#98a1a9") };
            const auto rowH = juce::jmax (lineBox (a.font), lineBox (b.font), lineBox (c.font));
            const auto top = l.door.getBottom() - 18 - rowH;
            auto x = l.door.getX() + 34;
            auto item = [&] (const juce::String& s, const TextStyle& st, bool italic)
            {
                const auto h = lineBox (st.font);
                const auto base = top + (rowH - h) * 0.5f + st.font.getAscent();
                const auto w = textWidth (s, st);
                if (italic)
                {
                    juce::Graphics::ScopedSaveState ss (g);
                    g.addTransform (juce::AffineTransform::shear (-0.2f, 0).translated (0.2f * base, 0));
                    drawText (g, s, st, x, base);
                }
                else
                    drawText (g, s, st, x, base);
                x += w + 8;
            };
            item ("MICROWAVE", a, false);
            item ("TURBO GRILL", b, true);
            item ("900 W", c, false);
            break;
        }
        case 2:
        {
            TextStyle logo { fonts::pacifico (15), 0, hex ("#f3e7cc") };
            TextStyle sub { fonts::barlow (600, 10), 2.5f, hex ("#ead9b8") };
            // Zeile 22 px hoch, Unterkante 8 px ueber der Tuerkante; beide auf gemeinsamer Grundlinie
            const auto top = l.door.getBottom() - 8 - 22;
            const auto base = baselineFor (logo.font, top, 22);
            const auto x = l.door.getX() + 34;
            {
                TextStyle shadow = logo; shadow.colour = rgba (0, 0, 0, 0.5f);
                drawText (g, "Microwave", shadow, x, base + 1);
            }
            const auto w = drawText (g, "Microwave", logo, x, base);
            drawText (g, juce::String::fromUTF8 ("TUBE DELUXE \xc2\xb7 700 W"), sub, x + w + 10, base);
            break;
        }
        case 3:
        {
            TextStyle a { fonts::barlow (800, 12), 3, hex ("#3a4046") };
            TextStyle b { fonts::barlow (600, 10), 2, hex ("#4f565c") };
            TextStyle c { fonts::barlow (700, 10), 2, hex ("#4f565c") };
            const auto bottom = l.door.getBottom() - 17;
            const auto base = bottom - a.font.getDescent();
            const auto x = l.door.getX() + 30;
            const auto w = drawText (g, "MICROWAVE ", a, x, base);
            drawText (g, "GASTRO PRO", b, x + w, base);
            const auto wr = textWidth ("1800 W", c);
            drawText (g, "1800 W", c, l.door.getRight() - 30 - wr, bottom - c.font.getDescent());
            break;
        }
        case 5:
        {
            TextStyle logo { fonts::pacifico (17), 0, hex ("#f7f1e0") };
            TextStyle sub { fonts::barlow (600, 10), 2.5f, hex ("#bfe3d6") };
            const auto top = l.door.getBottom() - 9 - 24;
            const auto base = baselineFor (logo.font, top, 24);
            const auto x = l.door.getX() + 36;
            {
                TextStyle shadow = logo; shadow.colour = rgba (0, 0, 0, 0.45f);
                drawText (g, "Microwave", shadow, x, base + 1);
            }
            const auto w = drawText (g, "Microwave", logo, x, base);
            drawText (g, juce::String::fromUTF8 ("WAVEFOLD \xc2\xb7 750 W"), sub, x + w + 12, base);
            break;
        }
        default:
        {
            TextStyle a { fonts::barlow (700, 11), 3, hex ("#6e655f") };
            TextStyle dim = a; dim.colour = hex ("#3a3431");
            TextStyle b { fonts::barlow (500, 11), 2, hex ("#4f4743") };
            const auto bottom = l.door.getBottom() - 14;
            const auto base = bottom - a.font.getDescent();
            auto x = l.door.getX() + 36;
            x += drawText (g, "MICR", a, x, base);
            x += drawText (g, "OWA", dim, x, base);
            x += drawText (g, "VE ", a, x, base);
            drawText (g, juce::String::fromUTF8 ("\xc2\xb7 BLACKOUT \xc2\xb7 ??? W"), b, x, base);
            break;
        }
    }
}

void staticLabels (juce::Graphics& g, int mode, const Layout& l, const Theme& t)
{
    // "MODE n / 5" / "MODUS n / 5" mittig zwischen den Tasten (Sprache: Editor rendert die Bilder nach dem Wechsel neu)
    textCentred (g, pb::tr ("label.mode", mode + 1), t.label,
                 (l.prev.getRight() + l.next.getX()) * 0.5f, l.modeRowY + (l.modeRowH - t.label.font.getHeight()) * 0.0f
                     + (l.modeRowH - l.labelH) * 0.5f, l.labelH);

    for (int i = 0; i < 3; ++i)
        textCentred (g, juce::String (knobLabels[mode][i]).toUpperCase(), t.label, l.cells[i].getCentreX(), l.labelY, l.labelH);

    if (mode != 2)
    {
        // 0 und 30 am Pre-Gain-Feld
        TextStyle st = t.value; st.colour = t.scaleText;
        const float inset = mode == 3 ? 4.0f : 6.0f, left = mode == 3 ? 10.0f : 12.0f, right = mode == 3 ? 6.0f : 8.0f;
        textLeft (g, "0", st, l.big.getX() + left, l.big.getBottom() - inset - 12, 12);
        textLeft (g, "30", st, l.big.getRight() - right - textWidth ("30", st) + st.tracking, l.big.getBottom() - inset - 12, 12);
    }
}

// Kleine Knoepfe ────────────────────────────────────────────────────────────
void smallKnob (Canvas& cv, int mode, int index, R k)
{
    const auto c = k.getCentre();
    const auto r = k.getWidth() * 0.5f;
    switch (mode)
    {
        case 0:
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.6f), 6, { 0, 3 });
            circleShadow (cv, c, r, hex ("#000000"), 0, {}, 1);
            shadeCircle (cv, c, r, repeatingConic ({ { 0, hex ("#8d949a") }, { 4, hex ("#8d949a") }, { 4, hex ("#d9dde0") }, { 8, hex ("#d9dde0") } }));
            shadeCircle (cv, c, r - 4, conicPct ({ { 0, hex ("#c9cdd1") }, { 0.12f, hex ("#f4f5f6") }, { 0.25f, hex ("#a9afb4") }, { 0.38f, hex ("#eceef0") },
                                                   { 0.5f, hex ("#a3a9ae") }, { 0.63f, hex ("#f0f1f2") }, { 0.75f, hex ("#b0b5ba") }, { 0.88f, hex ("#f5f6f7") }, { 1, hex ("#c9cdd1") } }));
            circleInset (cv, c, r - 4, rgba (255, 255, 255, 0.9f), 1, { 0, 1 });
            circleInset (cv, c, r - 4, rgba (0, 0, 0, 0.3f), 3, { 0, -2 });
            break;
        case 1:
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.7f), 6, { 0, 4 });
            circleShadow (cv, c, r, hex ("#000000"), 0, {}, 1);
            shadeCircle (cv, c, r, repeatingConic ({ { 0, hex ("#121315") }, { 5, hex ("#121315") }, { 5, hex ("#26292c") }, { 10, hex ("#26292c") } }));
            circleShadow (cv, c, r - 7, rgba (0, 0, 0, 0.6f), 2, { 0, 1 });
            shadeCircle (cv, c, r - 7, radialAt (30, 0.35f, 0.30f, { { 0, hex ("#ffffff") }, { 0.2f, hex ("#dfe3e6") }, { 0.6f, hex ("#9aa1a8") }, { 1, hex ("#6d747b") } }));
            break;
        case 2:
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.5f), 5, { 0, 4 });
            circleShadow (cv, c, r, hex ("#3a3a3a"), 0, {}, 1);
            shadeCircle (cv, c, r, layers ({ radialPx ({ { 16, clear() }, { 16.5f, rgba (0, 0, 0, 0.35f) }, { 18, clear() } }),
                                             conicPct ({ { 0, hex ("#8d9397") }, { 0.12f, hex ("#eef0f0") }, { 0.25f, hex ("#7f858a") }, { 0.38f, hex ("#e4e6e7") },
                                                         { 0.5f, hex ("#7a8085") }, { 0.63f, hex ("#eaecec") }, { 0.75f, hex ("#858b90") }, { 0.88f, hex ("#f2f3f3") }, { 1, hex ("#8d9397") } }) }));
            circleShadow (cv, c, r - 7, rgba (0, 0, 0, 0.6f), 2, { 0, 1 });
            shadeCircle (cv, c, r - 7, radialAt (28, 0.4f, 0.3f, { { 0, hex ("#4a3c30") }, { 0.75f, hex ("#1e160e") } }));
            circleInset (cv, c, r - 7, rgba (255, 255, 255, 0.15f), 0, { 0, 1 });
            break;
        case 3:
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.7f), 7, { 0, 5 });
            circleShadow (cv, c, r, hex ("#000000"), 0, {}, 1);
            shadeCircle (cv, c, r, layers ({ radialPx ({ { 17, clear() }, { 17.5f, hex ("#0b0c0d") }, { 19, hex ("#0b0c0d") }, { 19.5f, clear() } }),
                                             repeatingConic ({ { 0, hex ("#9aa1a7") }, { 1.4f, hex ("#9aa1a7") }, { 1.4f, clear() }, { 27, clear() } }, -135),
                                             radialAt (44, 0.4f, 0.3f, { { 0, hex ("#3a3d40") }, { 0.7f, hex ("#0e0f10") } }) }));
            circleShadow (cv, c, r - 9, rgba (0, 0, 0, 0.8f), 3, { 0, 2 });
            shadeCircle (cv, c, r - 9, repeatingConic ({ { 0, hex ("#1a1b1d") }, { 6, hex ("#1a1b1d") }, { 6, hex ("#2e3134") }, { 12, hex ("#2e3134") } }));
            circleInset (cv, c, r - 9, rgba (255, 255, 255, 0.15f), 0, { 0, 1 });
            break;
        case 5:
            // Bakelit in Elfenbein: griffiger Rand, gewoelbte Kappe, Chromring dazwischen
            circleShadow (cv, c, r, rgba (60, 45, 20, 0.5f), 6, { 0, 4 });
            circleShadow (cv, c, r, hex ("#8d8468"), 0, {}, 1);
            shadeCircle (cv, c, r, repeatingConic ({ { 0, hex ("#d8ccad") }, { 7.5f, hex ("#d8ccad") }, { 7.5f, hex ("#f7f0dc") }, { 15, hex ("#f7f0dc") } }));
            circleShadow (cv, c, r - 5, rgba (60, 45, 20, 0.55f), 2, { 0, 1 });
            shadeCircle (cv, c, r - 5, conicPct ({ { 0, hex ("#9aa3a3") }, { 0.12f, hex ("#f7f9f9") }, { 0.25f, hex ("#8a9393") }, { 0.38f, hex ("#eef1f1") },
                                                   { 0.5f, hex ("#848d8d") }, { 0.63f, hex ("#f3f5f5") }, { 0.75f, hex ("#8f9898") }, { 0.88f, hex ("#f8fafa") }, { 1, hex ("#9aa3a3") } }));
            shadeCircle (cv, c, r - 7, radialAt (30, 0.38f, 0.28f, { { 0, hex ("#fffdf4") }, { 0.55f, hex ("#f0e6cc") }, { 1, hex ("#cfc19c") } }));
            circleInset (cv, c, r - 7, rgba (255, 255, 255, 0.9f), 1, { 0, 1 });
            break;
        default:
        {
            const bool melt = index == 1;
            juce::AffineTransform t;
            if (melt)
                t = juce::AffineTransform::translation (-c.x, -c.y).scaled (1.0f, 0.9f)
                        .followedBy (juce::AffineTransform::shear (std::tan (juce::degreesToRadians (-6.0f)), 0))
                        .translated (c.x, c.y);
            // geschmolzen: ungleichmaessige Rundung und verzogen – als Pfad mit Transformation
            juce::Path body;
            if (melt)
            {
                const auto x = k.getX(), y = k.getY(), w = k.getWidth(), h = k.getHeight();
                // border-radius 50% 50% 46% 54% / 50% 48% 58% 52%
                body.startNewSubPath (x + w * 0.5f, y);
                body.cubicTo (x + w * (0.5f + 0.5f * 0.552f), y, x + w, y + h * 0.48f * (1 - 0.552f), x + w, y + h * 0.48f);
                body.cubicTo (x + w, y + h * (0.48f + 0.58f * 0.552f * 0.9f), x + w * (1 - 0.46f * (1 - 0.552f)), y + h, x + w * 0.54f, y + h);
                body.cubicTo (x + w * 0.54f * (1 - 0.552f), y + h, x, y + h * (1 - 0.52f * (1 - 0.552f)), x, y + h * 0.48f);
                body.cubicTo (x, y + h * 0.5f * (1 - 0.552f), x + w * 0.5f * (1 - 0.552f), y, x + w * 0.5f, y);
                body.closeSubPath();
                body.applyTransform (t);
            }
            else
                body = circle (c, r);

            cv.draw ([&] (juce::Graphics& g)
            {
                dropShadow (g, body, rgba (0, 0, 0, 0.8f), 6, { 0, 4 });
                g.setColour (juce::Colours::black);
                g.strokePath (body, juce::PathStrokeType (2.0f));
            });
            const auto outerS = radialAt (44, 0.4f, 0.3f, { { 0, hex ("#3a3330") }, { 0.7f, hex ("#0d0b0a") } });
            const auto innerS = layers ({ radialAt (34, 0.6f, 0.7f, { { 0, rgba (110, 60, 30, 0.35f) }, { 0.6f, clear() } }),
                                          radialAt (34, 0.4f, 0.3f, { { 0, hex ("#2a2421") }, { 0.75f, hex ("#0b0908") } }) });
            const auto inv = t.inverted();
            shade (cv.img, cv.s, body.getBounds().expanded (1), [&] (float x, float y)
            {
                if (! body.contains (x, y)) return Px {};
                auto p = Point<float> (x, y);
                if (melt) p = p.transformedBy (inv);
                const auto dx = p.x - c.x, dy = p.y - c.y;
                const auto d = std::sqrt (dx * dx + dy * dy);
                return px (d <= r - 5 ? innerS (dx, dy) : outerS (dx, dy));
            });
            break;
        }
    }
}

// Pre-Gain-Feld ─────────────────────────────────────────────────────────────
void bigKnobBody (Canvas& cv, int mode, R big)
{
    const auto c = big.getCentre();
    switch (mode)
    {
        case 0:
        {
            tickRing (cv, big, hex ("#6f7b84"), 1.6f);
            const auto r = 47.0f;
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.7f), 14, { 0, 8 });
            circleShadow (cv, c, r, hex ("#000000"), 0, {}, 1);
            shadeCircle (cv, c, r, repeatingConic ({ { 0, hex ("#7d848a") }, { 3, hex ("#7d848a") }, { 3, hex ("#d3d7da") }, { 6, hex ("#d3d7da") } }));
            shadeCircle (cv, c, r - 6, conicPct ({ { 0, hex ("#c3c8cc") }, { 0.12f, hex ("#f6f7f8") }, { 0.25f, hex ("#a2a8ad") }, { 0.38f, hex ("#e9ecee") },
                                                   { 0.5f, hex ("#9ca2a7") }, { 0.63f, hex ("#eef0f1") }, { 0.75f, hex ("#aab0b5") }, { 0.88f, hex ("#f6f7f8") }, { 1, hex ("#c3c8cc") } }));
            circleInset (cv, c, r - 6, rgba (255, 255, 255, 0.9f), 2, { 0, 2 });
            circleInset (cv, c, r - 6, rgba (0, 0, 0, 0.3f), 6, { 0, -4 });
            break;
        }
        case 1:
        {
            tickRing (cv, big, hex ("#c3c9cf"), 1.6f);
            const auto r = 49.0f;
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.75f), 14, { 0, 8 });
            circleShadow (cv, c, r, hex ("#000000"), 0, {}, 1);
            const auto far = r * 1.41421f;
            shadeCircle (cv, c, r, layers ({ radialPx ({ { 0, hex ("#2a2d30") }, { far * 0.58f, hex ("#2a2d30") }, { far * 0.59f, clear() } }),
                                             conicPct ({ { 0, hex ("#8f969d") }, { 0.12f, hex ("#f2f4f6") }, { 0.25f, hex ("#7d848b") }, { 0.38f, hex ("#e6e9ec") },
                                                         { 0.5f, hex ("#7a8188") }, { 0.63f, hex ("#eef0f2") }, { 0.75f, hex ("#858c93") }, { 0.88f, hex ("#f4f6f7") }, { 1, hex ("#8f969d") } }) }));
            circleShadow (cv, c, 32, hex ("#0a0b0c"), 0, {}, 2);
            shadeCircle (cv, c, 32, radialAt (64, 0.4f, 0.3f, { { 0, hex ("#3d4246") }, { 0.7f, hex ("#141618") } }));
            circleInset (cv, c, 32, rgba (255, 255, 255, 0.15f), 2, { 0, 2 });
            break;
        }
        case 2:
        {
            // Zeitschaltuhr: Strichskala 0..30, ab 20 rot
            cv.draw ([&] (juce::Graphics& g)
            {
                for (int i = 0; i <= 30; ++i)
                {
                    const auto deg = -135.0f + 9.0f * (float) i;
                    const bool major = i % 5 == 0;
                    const auto len = major ? 5.0f : 3.0f;
                    const auto colour = deg >= 45.0f ? hex ("#a3300f") : hex ("#2b2218");
                    juce::Path tick;
                    tick.addRectangle (-0.5f, -50.0f, 1.0f, len);
                    g.setColour (colour);
                    g.fillPath (tick, juce::AffineTransform::rotation (juce::degreesToRadians (deg)).translated (c));
                }
                for (int i = 0; i <= 6; ++i)
                {
                    const auto deg = -135.0f + 45.0f * (float) i;
                    const auto a = juce::degreesToRadians (deg);
                    const Point<float> p (c.x + 60.0f * std::sin (a), c.y - 60.0f * std::cos (a));
                    TextStyle st { fonts::barlow (700, 10), 0, i >= 4 ? hex ("#a3300f") : hex ("#2b2218") };
                    textCentred (g, juce::String (i * 5), st, p.x, p.y - 5, 10);
                }
            });
            const auto r = 40.0f;
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.5f), 10, { 0, 7 });
            circleShadow (cv, c, r, hex ("#3a3a3a"), 0, {}, 1);
            shadeCircle (cv, c, r, layers ({ radialPx ({ { 22, clear() }, { 22.5f, rgba (0, 0, 0, 0.3f) }, { 24, clear() } }),
                                             conicPct ({ { 0, hex ("#8d9397") }, { 0.12f, hex ("#f4f5f5") }, { 0.25f, hex ("#7f858a") }, { 0.38f, hex ("#eceeee") },
                                                         { 0.5f, hex ("#7a8085") }, { 0.63f, hex ("#f0f1f1") }, { 0.75f, hex ("#858b90") }, { 0.88f, hex ("#f6f7f7") }, { 1, hex ("#8d9397") } }) }));
            circleShadow (cv, c, 28, rgba (0, 0, 0, 0.6f), 3, { 0, 2 });
            shadeCircle (cv, c, 28, radialAt (56, 0.4f, 0.3f, { { 0, hex ("#4a3c30") }, { 0.75f, hex ("#1e160e") } }));
            circleInset (cv, c, 28, rgba (255, 255, 255, 0.15f), 0, { 0, 1 });
            break;
        }
        case 3:
        {
            tickRing (cv, big, hex ("#d9dee2"), 1.8f);
            const auto r = 49.0f;
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.8f), 14, { 0, 9 });
            circleShadow (cv, c, r, hex ("#000000"), 0, {}, 1);
            shadeCircle (cv, c, r, repeatingConic ({ { 0, hex ("#121314") }, { 4, hex ("#121314") }, { 4, hex ("#2c2f32") }, { 8, hex ("#2c2f32") } }));
            circleShadow (cv, c, 39, rgba (0, 0, 0, 0.8f), 4, { 0, 2 });
            shadeCircle (cv, c, 39, radialAt (78, 0.4f, 0.3f, { { 0, hex ("#45494d") }, { 0.7f, hex ("#151617") } }));
            circleInset (cv, c, 39, rgba (255, 255, 255, 0.18f), 2, { 0, 2 });
            break;
        }
        case 5:
        {
            tickRing (cv, big, hex ("#5f736d"), 1.6f);
            const auto r = 47.0f;
            circleShadow (cv, c, r, rgba (60, 45, 20, 0.5f), 14, { 0, 8 });
            circleShadow (cv, c, r, hex ("#8d8468"), 0, {}, 1);
            shadeCircle (cv, c, r, repeatingConic ({ { 0, hex ("#d8ccad") }, { 5, hex ("#d8ccad") }, { 5, hex ("#f7f0dc") }, { 10, hex ("#f7f0dc") } }));
            circleShadow (cv, c, r - 6, rgba (60, 45, 20, 0.5f), 3, { 0, 2 });
            shadeCircle (cv, c, r - 6, radialAt (82, 0.38f, 0.28f, { { 0, hex ("#fffdf4") }, { 0.6f, hex ("#f1e7ce") }, { 1, hex ("#cdbf9a") } }));
            circleInset (cv, c, r - 6, rgba (255, 255, 255, 0.95f), 2, { 0, 2 });
            // Chromkappe in der Mitte
            circleShadow (cv, c, 17, rgba (60, 45, 20, 0.55f), 3, { 0, 2 });
            shadeCircle (cv, c, 17, conicPct ({ { 0, hex ("#9aa3a3") }, { 0.12f, hex ("#fbfcfc") }, { 0.25f, hex ("#838c8c") }, { 0.38f, hex ("#eff2f2") },
                                                { 0.5f, hex ("#7d8686") }, { 0.63f, hex ("#f5f7f7") }, { 0.75f, hex ("#8a9393") }, { 0.88f, hex ("#fbfcfc") }, { 1, hex ("#9aa3a3") } }));
            circleInset (cv, c, 17, rgba (0, 0, 0, 0.25f), 3, { 0, -2 });
            break;
        }
        default:
        {
            tickRing (cv, big, hex ("#5c524c"), 1.6f);
            const auto r = 47.0f;
            circleShadow (cv, c, r, rgba (0, 0, 0, 0.85f), 14, { 0, 8 });
            circleShadow (cv, c, r, hex ("#000000"), 0, {}, 1);
            shadeCircle (cv, c, r, radialAt (94, 0.4f, 0.3f, { { 0, hex ("#3a3330") }, { 0.75f, hex ("#0b0908") } }));
            shadeCircle (cv, c, 40, layers ({ radialAt (80, 0.7f, 0.75f, { { 0, rgba (120, 60, 25, 0.4f) }, { 0.55f, clear() } }),
                                              radialAt (80, 0.4f, 0.3f, { { 0, hex ("#2c2522") }, { 0.75f, hex ("#0a0807") } }) }));
            circleInset (cv, c, 40, rgba (255, 255, 255, 0.08f), 2, { 0, 2 });
            break;
        }
    }
}

// Tueren, Gehaeuse, Bedienfeld ──────────────────────────────────────────────
void handle (Canvas& cv, R r, float rad, const std::vector<Shadow>& outer, juce::ColourGradient grad,
             const Texture* tex, Blend mode, Point<float> tile)
{
    cv.box (r, rad, outer, fillGrad (grad), {}, tex != nullptr ? std::vector<Tex> { { tex, mode, 1.0f, tile } } : std::vector<Tex> {});
}

void renderDevice (Canvas& cv, int mode)
{
    const auto& l = layout (mode);
    const R all (0, 0, 860, 480);
    const auto t = theme (mode);

    switch (mode)
    {
        case 0:
        {
            cv.box (all, 14, {}, fillGrad (linear (180, all, { { 0, hex ("#e4e7ea") }, { 0.4f, hex ("#c6cbcf") }, { 1, hex ("#a7adb2") } })),
                    { { hex ("#ffffff"), 0, { 0, 1 } }, { rgba (0, 0, 0, 0.3f), 0, { 0, -2 } }, { hex ("#7c8287"), 0, {}, 1 } },
                    { { &T ("brushed"), Blend::overlay, 0.41f, { 512, 256 } }, { &T ("grain"), Blend::overlay, 0.12f, { 256, 256 } },
                      { &T ("scratches"), Blend::screen, 0.19f, { 512, 512 } }, { &T ("smudge"), Blend::softLight, 0.28f, { 620, 620 }, { 140, 60 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (90, r, { { 0, rgba (0, 0, 0, 0.12f) }, { 0.06f, clear() }, { 0.94f, clear() }, { 1, rgba (0, 0, 0, 0.12f) } }));
                        g.fillRect (r);
                        g.setGradientFill (linear (180, r, { { 0, rgba (255, 255, 255, 0.35f) }, { 0.04f, clear() } }));
                        g.fillRect (r);
                    });
            cv.box (l.door, 8, { { hex ("#000000"), 0, {}, 1 }, { rgba (0, 0, 0, 0.35f), 8, { 0, 4 } } },
                    fillGrad (linear (160, l.door, { { 0, hex ("#1e2124") }, { 0.6f, hex ("#0c0d0f") }, { 1, hex ("#121416") } })),
                    { { rgba (255, 255, 255, 0.14f), 0, { 0, 1 } } },
                    { { &T ("grain"), Blend::overlay, 0.10f, { 256, 256 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (115, r, { { 0, rgba (255, 255, 255, 0.12f) }, { 0.34f, rgba (255, 255, 255, 0.03f) }, { 0.35f, clear() },
                                                             { 0.68f, clear() }, { 0.69f, rgba (255, 255, 255, 0.05f) }, { 0.84f, clear() } }));
                        g.fillRect (r);
                    });
            const R h (l.door.getX() + 556, l.door.getY() + 48, 22, 352);
            handle (cv, h, 11, { { hex ("#000000"), 0, {}, 1 }, { rgba (0, 0, 0, 0.7f), 6, { -3, 0 } } },
                    linear (90, h, { { 0, hex ("#6c7278") }, { 0.35f, hex ("#e9ecee") }, { 0.6f, hex ("#bfc4c8") }, { 1, hex ("#7a8086") } }),
                    &T ("brushed"), Blend::overlay, { 40, 256 });
            const R panel (638, 16, 206, 448);
            cv.box (panel, 8, { { hex ("#000000"), 0, {}, 1 } },
                    fillGrad (linear (180, panel, { { 0, hex ("#181b1e") }, { 1, hex ("#0b0d0f") } })),
                    { { rgba (255, 255, 255, 0.12f), 0, { 0, 1 } } }, {},
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (160, r, { { 0, rgba (255, 255, 255, 0.07f) }, { 0.4f, clear() } }));
                        g.fillRect (r);
                    });
            break;
        }
        case 1:
        {
            cv.box (all, 30, {}, fillGrad (linear (180, all, { { 0, hex ("#f3f5f7") }, { 0.3f, hex ("#c7ccd2") }, { 0.52f, hex ("#9ca3ab") }, { 0.7f, hex ("#b8bec5") }, { 1, hex ("#8d949c") } })),
                    { { hex ("#ffffff"), 0, { 0, 2 } }, { rgba (0, 0, 0, 0.25f), 0, { 0, -3 } }, { hex ("#5d646b"), 0, {}, 1 } },
                    { { &T ("grain"), Blend::overlay, 0.25f, { 180, 180 } }, { &T ("smudge"), Blend::softLight, 0.33f, { 700, 700 }, { 300, 40 } },
                      { &T ("scratches"), Blend::screen, 0.14f, { 400, 400 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (180, r, { { 0, rgba (255, 255, 255, 0.5f) }, { 0.03f, clear() } }));
                        g.fillRect (r);
                        g.setGradientFill (linear (90, r, { { 0, rgba (0, 0, 0, 0.15f) }, { 0.05f, clear() }, { 0.95f, clear() }, { 1, rgba (0, 0, 0, 0.15f) } }));
                        g.fillRect (r);
                    });
            cv.box (l.door, 24, { { hex ("#d6dbe0"), 0, {}, 3 }, { hex ("#6c737a"), 0, {}, 4 }, { rgba (0, 0, 0, 0.35f), 10, { 0, 6 } } },
                    fillGrad (linear (160, l.door, { { 0, hex ("#2c3238") }, { 0.55f, hex ("#0f1215") }, { 1, hex ("#1b1f23") } })),
                    { { rgba (255, 255, 255, 0.18f), 0, { 0, 1 } } },
                    { { &T ("grain"), Blend::overlay, 0.11f, { 256, 256 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (110, r, { { 0, rgba (255, 255, 255, 0.16f) }, { 0.3f, rgba (255, 255, 255, 0.04f) }, { 0.31f, clear() },
                                                             { 0.66f, clear() }, { 0.67f, rgba (255, 255, 255, 0.07f) }, { 0.82f, clear() } }));
                        g.fillRect (r);
                    });
            const R h (l.door.getX() + 550, l.door.getY() + 80, 28, 284);
            handle (cv, h, 14, { { hex ("#2a2e32"), 0, {}, 1 }, { rgba (0, 0, 0, 0.6f), 8, { -4, 2 } } },
                    linear (90, h, { { 0, hex ("#5d646b") }, { 0.3f, hex ("#ffffff") }, { 0.55f, hex ("#b9c0c6") }, { 0.7f, hex ("#f2f4f6") }, { 1, hex ("#6f767d") } }),
                    nullptr, Blend::normal, {});
            const R panel (640, 18, 202, 444);
            cv.box (panel, 22, { { hex ("#2a2e32"), 0, {}, 1 } },
                    fillGrad (linear (180, panel, { { 0, hex ("#3d4349") }, { 0.6f, hex ("#1f2327") }, { 1, hex ("#2a2f34") } })),
                    { { rgba (255, 255, 255, 0.2f), 0, { 0, 1 } } },
                    { { &T ("grain"), Blend::overlay, 0.19f, { 200, 200 } } });
            break;
        }
        case 2:
        {
            cv.box (all, 9, {}, fillGrad (linear (180, all, { { 0, hex ("#f4eddd") }, { 0.3f, hex ("#e8dfcb") }, { 0.7f, hex ("#e0d6c0") }, { 1, hex ("#cdc2ab") } })),
                    { { hex ("#ffffff"), 0, { 0, 1 } }, { rgba (0, 0, 0, 0.2f), 0, { 0, -2 } }, { hex ("#9a8e78"), 0, {}, 1 } },
                    { { &T ("grain"), Blend::multiply, 0.09f, { 160, 160 } }, { &T ("smudge"), Blend::multiply, 0.07f, { 700, 700 }, { 400, 0 } },
                      { &T ("soot"), Blend::multiply, 0.04f, { 900, 900 } }, { &T ("scratches"), Blend::multiply, 0.14f, { 512, 512 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (90, r, { { 0, rgba (90, 70, 40, 0.18f) }, { 0.04f, clear() }, { 0.96f, clear() }, { 1, rgba (90, 70, 40, 0.18f) } }));
                        g.fillRect (r);
                        g.setGradientFill (linear (180, r, { { 0, rgba (255, 255, 255, 0.6f) }, { 0.03f, clear() }, { 0.96f, clear() }, { 1, rgba (90, 70, 40, 0.25f) } }));
                        g.fillRect (r);
                        // Lueftungsschlitze oben rechts
                        g.setColour (hex ("#7a6e58").withAlpha (0.7f));
                        for (float x = 660; x < 824; x += 14)
                            g.fillRect (x, 6.0f, juce::jmin (10.0f, 824.0f - x), 4.0f);
                    });
            cv.box (l.door, 5, { { hex ("#120c06"), 0, {}, 1 }, { rgba (0, 0, 0, 0.2f), 0, { 3, 0 } } },
                    fillGrad (linear (180, l.door, { { 0, hex ("#3a2c20") }, { 0.5f, hex ("#21180f") }, { 1, hex ("#2a1f15") } })),
                    { { rgba (255, 255, 255, 0.14f), 0, { 0, 1 } }, { rgba (0, 0, 0, 0.6f), 0, { 0, -1 } } },
                    { { &T ("grain"), Blend::overlay, 0.19f, { 220, 220 } } });
            // Holzdekor-Leiste unten in der Tuer
            {
                const R wood (l.door.getX(), l.door.getBottom() - 40, l.door.getWidth(), 40);
                juce::Path doorClip = roundRect (l.door, 5);
                juce::Image tmp (juce::Image::ARGB, cv.img.getWidth(), cv.img.getHeight(), true, juce::SoftwareImageType());
                {
                    juce::Graphics g (tmp);
                    g.addTransform (juce::AffineTransform::scale (cv.s));
                    g.reduceClipRegion (doorClip);
                    g.setGradientFill (linear (180, wood, { { 0, hex ("#7a4e2c") }, { 1, hex ("#5a361c") } }));
                    g.fillRect (wood);
                    for (float x = wood.getX(); x < wood.getRight(); x += 21)
                    {
                        g.setColour (rgba (0, 0, 0, 0.14f));        g.fillRect (x, wood.getY(), 2.0f, 40.0f);
                        g.setColour (rgba (255, 210, 150, 0.05f));  g.fillRect (x + 8, wood.getY(), 1.0f, 40.0f);
                    }
                    g.setColour (rgba (255, 220, 170, 0.25f));
                    g.fillRect (wood.getX(), wood.getY(), wood.getWidth(), 1.0f);
                }
                applyTexture (tmp, cv.s, wood, T ("brushed"), Blend::overlay, 0.44f, wood.getTopLeft(), { 700, 256 });
                cv.draw ([&] (juce::Graphics& g) { g.drawImage (tmp, all); });
            }
            // Fensterrahmen mit 3 px Innenabstand
            {
                const R frame (l.door.getX() + 32, l.door.getY() + 28, 510, 368);
                cv.draw ([&] (juce::Graphics& g)
                {
                    const auto p = roundRect (frame, 3);
                    g.setColour (rgba (255, 255, 255, 0.08f));
                    g.fillPath (p, juce::AffineTransform::translation (0, 1));
                    g.setGradientFill (linear (180, frame, { { 0, hex ("#0e0a06") }, { 1, hex ("#1a130c") } }));
                    g.fillPath (p);
                    insetShadow (g, p, roundRect (frame.translated (0, 2), 3), rgba (0, 0, 0, 0.9f), 4);
                });
            }
            cv.draw ([&] (juce::Graphics& g)
            {
                g.reduceClipRegion (roundRect (l.door, 5));
                g.setGradientFill (linear (118, l.door, { { 0, rgba (255, 255, 255, 0.10f) }, { 0.28f, rgba (255, 255, 255, 0.025f) }, { 0.29f, clear() },
                                                          { 0.72f, clear() }, { 0.73f, rgba (255, 255, 255, 0.04f) }, { 0.86f, clear() } }));
                g.fillRect (l.door);
                // Griffmulde
                const R h (l.door.getX() + 566, l.door.getY() + 128, 20, 160);
                const auto p = roundRect (h, 3);
                g.setColour (rgba (255, 255, 255, 0.08f));
                g.fillPath (p, juce::AffineTransform::translation (1, 0));
                g.setGradientFill (linear (90, h, { { 0, hex ("#120c06") }, { 0.4f, hex ("#3a2c20") }, { 1, hex ("#1a120a") } }));
                g.fillPath (p);
                insetShadow (g, p, roundRect (h.translated (2, 0), 3), rgba (0, 0, 0, 0.9f), 3);
            });
            const R panel (638, 16, 206, 448);
            cv.box (panel, 5, { { hex ("#6e6555"), 0, {}, 1 } },
                    fillGrad (linear (180, panel, { { 0, hex ("#d6d0c2") }, { 0.6f, hex ("#bdb5a4") }, { 1, hex ("#cbc4b3") } })),
                    { { rgba (255, 255, 255, 0.6f), 0, { 0, 1 } } },
                    { { &T ("brushed"), Blend::overlay, 0.44f, { 512, 256 } }, { &T ("scratches"), Blend::multiply, 0.17f, { 400, 400 } },
                      { &T ("smudge"), Blend::multiply, 0.07f, { 500, 500 }, { -150, 120 } } });
            break;
        }
        case 3:
        {
            cv.box (all, 6, {}, fillGrad (linear (180, all, { { 0, hex ("#e6e9eb") }, { 0.45f, hex ("#b4bbc1") }, { 1, hex ("#9aa1a8") } })),
                    { { hex ("#ffffff"), 0, { 0, 2 } }, { rgba (0, 0, 0, 0.3f), 0, { 0, -3 } }, { hex ("#5d646a"), 0, {}, 1 } },
                    { { &T ("brushed"), Blend::overlay, 0.50f, { 512, 256 } }, { &T ("scratches"), Blend::screen, 0.25f, { 512, 512 } },
                      { &T ("smudge"), Blend::multiply, 0.10f, { 600, 600 } },
                      { &T ("soot"), Blend::multiply, 0.07f, { 800, 800 }, { 200, 0 }, [] (float, float y) { return juce::jlimit (0.0f, 1.0f, 1.0f - y / 144.0f); } } },
                    [] (juce::Graphics& g, R, const juce::Path&)
                    {
                        auto rivet = [&] (float x, float y, float d)
                        {
                            const R r (x, y, d, d);
                            g.setColour (rgba (0, 0, 0, 0.5f));
                            g.fillEllipse (r.translated (0, 1));
                            const Point<float> c (x + d * 0.35f, y + d * 0.3f);
                            fillEllipse (g, circle (r.getCentre(), d * 0.5f), c, ellipseFarthestCorner (r, c),
                                         { { 0, hex ("#ffffff") }, { 0.6f, hex ("#9ca3a9") }, { 1, hex ("#6a7177") } });
                        };
                        rivet (6, 6, 10); rivet (844, 6, 10); rivet (6, 464, 10); rivet (844, 464, 10);
                        rivet (425, 4, 8); rivet (425, 468, 8);
                    });
            cv.box (l.door, 16, { { hex ("#5d646a"), 0, {}, 1 }, { rgba (0, 0, 0, 0.35f), 10, { 0, 5 } } },
                    fillGrad (linear (180, l.door, { { 0, hex ("#d7dce0") }, { 1, hex ("#a3aab0") } })),
                    { { hex ("#ffffff"), 0, { 0, 1 } } },
                    { { &T ("brushed"), Blend::overlay, 0.52f, { 512, 256 }, { 100, 0 } }, { &T ("scratches"), Blend::screen, 0.22f, { 512, 512 }, { 200, 100 } },
                      { &T ("smudge"), Blend::multiply, 0.11f, { 512, 512 } } });
            cv.draw ([&] (juce::Graphics& g)
            {
                outerRing (g, l.window, l.windowRadius, hex ("#ffffff"), 1);
                // Griffleiste unten
                const R h (l.door.getX() + 222, l.door.getBottom() - 16 - 18, 160, 18);
                const auto p = roundRect (h, 9);
                g.setColour (hex ("#ffffff"));
                g.fillPath (p, juce::AffineTransform::translation (0, 1));
                g.setGradientFill (linear (180, h, { { 0, hex ("#5b6268") }, { 1, hex ("#2a2e32") } }));
                g.fillPath (p);
                insetShadow (g, p, roundRect (h.translated (0, 3), 9), rgba (0, 0, 0, 0.7f), 4);
            });
            const R panel (638, 20, 202, 440);
            cv.box (panel, 6, { { hex ("#000000"), 0, {}, 1 } },
                    fillGrad (linear (180, panel, { { 0, hex ("#26292c") }, { 1, hex ("#17191b") } })),
                    { { rgba (255, 255, 255, 0.12f), 0, { 0, 1 } } },
                    { { &T ("grain"), Blend::overlay, 0.22f, { 180, 180 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        // Warnstreifen unten
                        const R s (r.getX(), r.getBottom() - 7, r.getWidth(), 7);
                        juce::Graphics::ScopedSaveState ss (g);
                        g.reduceClipRegion (s.toNearestInt());
                        g.setColour (hex ("#141414"));
                        g.fillRect (s);
                        g.setColour (hex ("#f2c200"));
                        const auto period = 14.0f * std::sqrt (2.0f);
                        for (float x = s.getX() - 20; x < s.getRight() + 20; x += period)
                        {
                            juce::Path band;
                            const auto w = 7.0f * std::sqrt (2.0f);
                            band.startNewSubPath (x, s.getBottom());
                            band.lineTo (x + w, s.getBottom());
                            band.lineTo (x + w + 7, s.getY());
                            band.lineTo (x + 7, s.getY());
                            band.closeSubPath();
                            g.fillPath (band);
                        }
                    });
            break;
        }
        case 5:
        {
            // Diner der Fuenfziger: mintgruene Emaille, dunkle Tuer im Chromrahmen, Bedienfeld in Creme
            cv.box (all, 34, {}, fillGrad (linear (180, all, { { 0, hex ("#c9ecdf") }, { 0.35f, hex ("#9ed3c2") }, { 0.75f, hex ("#86c1af") }, { 1, hex ("#6ca896") } })),
                    { { hex ("#f4fffb"), 0, { 0, 2 } }, { rgba (0, 40, 30, 0.28f), 0, { 0, -3 } }, { hex ("#4b7a6c"), 0, {}, 1 } },
                    { { &T ("grain"), Blend::overlay, 0.12f, { 200, 200 } }, { &T ("smudge"), Blend::softLight, 0.30f, { 700, 700 }, { 220, 60 } },
                      { &T ("scratches"), Blend::screen, 0.10f, { 512, 512 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (180, r, { { 0, rgba (255, 255, 255, 0.55f) }, { 0.035f, clear() } }));
                        g.fillRect (r);
                        g.setGradientFill (linear (90, r, { { 0, rgba (0, 50, 40, 0.18f) }, { 0.05f, clear() }, { 0.95f, clear() }, { 1, rgba (0, 50, 40, 0.18f) } }));
                        g.fillRect (r);
                    });
            const auto chrome = [] (R r)
            {
                return linear (180, r, { { 0, hex ("#ffffff") }, { 0.22f, hex ("#c3cccc") }, { 0.48f, hex ("#6f7979") }, { 0.54f, hex ("#e9eeee") }, { 0.8f, hex ("#aab4b4") }, { 1, hex ("#f2f5f5") } });
            };
            const auto rim = l.door.expanded (2);
            cv.box (rim, 28, { { hex ("#40695d"), 0, {}, 1 }, { rgba (0, 40, 30, 0.4f), 9, { 0, 5 } } }, fillGrad (chrome (rim)), {}, {});
            const auto door = l.door.reduced (4);
            cv.box (door, 22, { { hex ("#123a34"), 0, {}, 1 } },
                    fillGrad (linear (165, door, { { 0, hex ("#2f7468") }, { 0.55f, hex ("#174a42") }, { 1, hex ("#205a50") } })),
                    { { rgba (255, 255, 255, 0.22f), 0, { 0, 1 } } },
                    { { &T ("grain"), Blend::overlay, 0.12f, { 256, 256 } } },
                    [] (juce::Graphics& g, R r, const juce::Path&)
                    {
                        g.setGradientFill (linear (112, r, { { 0, rgba (255, 255, 255, 0.16f) }, { 0.3f, rgba (255, 255, 255, 0.04f) }, { 0.31f, clear() },
                                                             { 0.68f, clear() }, { 0.69f, rgba (255, 255, 255, 0.06f) }, { 0.83f, clear() } }));
                        g.fillRect (r);
                    });
            // Chromzierrahmen um das Fenster
            const auto bezel = l.window.expanded (5);
            cv.box (bezel, l.windowRadius + 5, { { hex ("#0c2b26"), 0, {}, 1 }, { rgba (0, 0, 0, 0.5f), 5, { 0, 3 } } }, fillGrad (chrome (bezel)), {}, {});
            // Buegelgriff
            const R h (l.door.getX() + 558, l.door.getY() + 92, 22, 264);
            handle (cv, h, 11, { { hex ("#0c2b26"), 0, {}, 1 }, { rgba (0, 0, 0, 0.6f), 7, { -3, 2 } } },
                    linear (90, h, { { 0, hex ("#6e7878") }, { 0.28f, hex ("#ffffff") }, { 0.52f, hex ("#aeb8b8") }, { 0.72f, hex ("#f4f7f7") }, { 1, hex ("#7a8484") } }),
                    nullptr, Blend::normal, {});
            const R panel (638, 16, 206, 448);
            cv.box (panel, 24, { { hex ("#e9eeee"), 0, {}, 2 }, { hex ("#40695d"), 0, {}, 3 } },
                    fillGrad (linear (180, panel, { { 0, hex ("#fbf5e4") }, { 0.6f, hex ("#eee4ca") }, { 1, hex ("#e2d6b8") } })),
                    { { hex ("#ffffff"), 0, { 0, 1 } }, { rgba (90, 70, 30, 0.25f), 3, { 0, -1 } } },
                    { { &T ("grain"), Blend::multiply, 0.06f, { 180, 180 } }, { &T ("smudge"), Blend::multiply, 0.05f, { 500, 500 }, { -120, 90 } } });
            break;
        }
        default:
        {
            cv.box (all, 12, {}, fillGrad (linear (180, all, { { 0, hex ("#3a3431") }, { 0.5f, hex ("#2a2523") }, { 1, hex ("#1e1a18") } })),
                    { { rgba (255, 255, 255, 0.08f), 0, { 0, 1 } }, { rgba (0, 0, 0, 0.4f), 0, { 0, -2 } }, { hex ("#000000"), 0, {}, 1 } },
                    { { &T ("soot"), Blend::normal, 0.52f, { 420, 420 } }, { &T ("grain"), Blend::overlay, 0.28f, { 200, 200 } },
                      { &T ("scratches"), Blend::screen, 0.17f, { 400, 400 } } },
                    [] (juce::Graphics& g, R r, const juce::Path& p)
                    {
                        fillEllipse (g, p, { r.getWidth() * 0.30f, 0 }, { 260, 120 }, { { 0, rgba (0, 0, 0, 0.85f) }, { 0.7f, clear() } });
                        fillEllipse (g, p, { r.getWidth() * 0.62f, 0 }, { 200, 90 }, { { 0, rgba (0, 0, 0, 0.75f) }, { 0.7f, clear() } });
                        fillEllipse (g, p, { r.getWidth() * 0.78f, r.getHeight() }, { 140, 60 }, { { 0, rgba (120, 70, 40, 0.35f) }, { 0.7f, clear() } });
                        fillEllipse (g, p, { r.getWidth() * 0.12f, r.getHeight() * 0.86f }, { 180, 70 }, { { 0, rgba (95, 60, 35, 0.3f) }, { 0.7f, clear() } });
                    });
            cv.box (l.door, 8, { { hex ("#000000"), 0, {}, 1 }, { rgba (0, 0, 0, 0.5f), 8, { 0, 4 } } },
                    fillGrad (linear (160, l.door, { { 0, hex ("#1a1715") }, { 0.6f, hex ("#0a0908") }, { 1, hex ("#110f0e") } })),
                    { { rgba (255, 255, 255, 0.05f), 0, { 0, 1 } } },
                    { { &T ("soot"), Blend::normal, 0.44f, { 380, 380 }, { 120, 0 } } });
            const R h (l.door.getX() + 556, l.door.getY() + 48, 22, 352);
            handle (cv, h, 11, { { hex ("#000000"), 0, {}, 1 }, { rgba (0, 0, 0, 0.8f), 6, { -3, 0 } } },
                    linear (90, h, { { 0, hex ("#2e2926") }, { 0.35f, hex ("#7a716b") }, { 0.6f, hex ("#4a433f") }, { 1, hex ("#221e1c") } }),
                    &T ("soot"), Blend::normal, { 120, 120 });
            const R panel (638, 16, 206, 448);
            cv.box (panel, 8, { { hex ("#000000"), 0, {}, 1 } },
                    fillGrad (linear (180, panel, { { 0, hex ("#1d1917") }, { 1, hex ("#0c0a09") } })),
                    { { rgba (255, 255, 255, 0.06f), 0, { 0, 1 } } },
                    { { &T ("soot"), Blend::normal, 0.39f, { 360, 360 }, { -100, 0 } }, { &T ("scratches"), Blend::screen, 0.11f, { 360, 360 } } });
            break;
        }
    }

    // Garraum-Fenster: Grund (wird vom Garraum ueberdeckt, nur fuer die Ecken)
    cv.draw ([&] (juce::Graphics& g)
    {
        g.setColour (juce::Colours::black);
        g.fillPath (roundRect (l.window, l.windowRadius));
        brand (g, mode, l);
        staticLabels (g, mode, l, t);
    });

    for (int i = 0; i < 3; ++i)
        smallKnob (cv, mode, i, l.knobs[i]);
    bigKnobBody (cv, mode, l.big);
}
}

const Layout& layout (int mode)
{
    static const Layout all[numDevices] = { makeLayout (0), makeLayout (1), makeLayout (2), makeLayout (3), makeLayout (4), makeLayout (5) };
    return all[juce::jlimit (0, numDevices - 1, mode)];
}

juce::Image renderStatic (int mode, float scale)
{
    Canvas cv (scale);
    renderDevice (cv, juce::jlimit (0, numDevices - 1, mode));
    return cv.img;
}

juce::Image renderWindowOverlay (int mode, float scale)
{
    const auto& l = layout (mode);
    const auto W = l.window.getWidth(), H = l.window.getHeight();
    Canvas cv (scale, juce::roundToInt (W), juce::roundToInt (H));
    const R box (0, 0, W, H);
    const auto shape = roundRect (box, l.windowRadius);

    // Glasreflex der Tuer, in Fensterkoordinaten umgerechnet
    auto doorReflex = [&] (juce::Graphics& g, float angle, std::initializer_list<Stop> stops)
    {
        const auto door = l.door.translated (-l.window.getX(), -l.window.getY());
        g.setGradientFill (linear (angle, door, stops));
        g.fillRect (box);
    };

    switch (mode)
    {
        case 0:
            mesh (cv, box, 4, 1.15f, 1.6f, rgba (6, 7, 8, 0.43f), shape);
            cv.draw ([&] (juce::Graphics& g)
            {
                insetRing (g, shape, juce::Colours::black, 2);
                insetShadow (g, shape, roundRect (box.translated (0, 10), l.windowRadius), rgba (0, 0, 0, 0.6f), 24);
                g.reduceClipRegion (shape);
                doorReflex (g, 115, { { 0, rgba (255, 255, 255, 0.12f) }, { 0.34f, rgba (255, 255, 255, 0.03f) }, { 0.35f, clear() },
                                      { 0.68f, clear() }, { 0.69f, rgba (255, 255, 255, 0.05f) }, { 0.84f, clear() } });
            });
            break;
        case 1:
            mesh (cv, box, 4, 1.15f, 1.6f, rgba (10, 6, 4, 0.45f), shape);
            cv.draw ([&] (juce::Graphics& g)
            {
                insetRing (g, shape, juce::Colours::black, 2);
                insetShadow (g, shape, roundRect (box.translated (0, 10), l.windowRadius), rgba (0, 0, 0, 0.55f), 24);
                g.reduceClipRegion (shape);
                doorReflex (g, 110, { { 0, rgba (255, 255, 255, 0.16f) }, { 0.3f, rgba (255, 255, 255, 0.04f) }, { 0.31f, clear() },
                                      { 0.66f, clear() }, { 0.67f, rgba (255, 255, 255, 0.07f) }, { 0.82f, clear() } });
            });
            break;
        case 2:
            mesh (cv, box, 3, 1.0f, 1.45f, rgba (10, 7, 4, 0.46f), shape);
            cv.draw ([&] (juce::Graphics& g)
            {
                insetShadow (g, shape, roundRect (box.translated (0, 8), 0), rgba (0, 0, 0, 0.55f), 20);
                g.reduceClipRegion (shape);
                doorReflex (g, 118, { { 0, rgba (255, 255, 255, 0.10f) }, { 0.28f, rgba (255, 255, 255, 0.025f) }, { 0.29f, clear() },
                                      { 0.72f, clear() }, { 0.73f, rgba (255, 255, 255, 0.04f) }, { 0.86f, clear() } });
            });
            break;
        case 3:
            mesh (cv, box, 4, 1.1f, 1.6f, rgba (12, 6, 3, 0.45f), shape);
            cv.draw ([&] (juce::Graphics& g)
            {
                insetRing (g, shape, hex ("#111111"), 3);
                insetShadow (g, shape, roundRect (box.translated (0, 10), l.windowRadius), rgba (0, 0, 0, 0.55f), 24);
                g.reduceClipRegion (shape);
                g.setGradientFill (linear (108, box, { { 0, rgba (255, 255, 255, 0.12f) }, { 0.3f, rgba (255, 255, 255, 0.03f) }, { 0.31f, clear() },
                                                       { 0.7f, clear() }, { 0.71f, rgba (255, 255, 255, 0.06f) }, { 0.84f, clear() } }));
                g.fillRect (box);
            });
            break;
        case 5:
            mesh (cv, box, 4, 1.15f, 1.6f, rgba (6, 18, 15, 0.44f), shape);
            cv.draw ([&] (juce::Graphics& g)
            {
                insetRing (g, shape, hex ("#06120f"), 2);
                insetShadow (g, shape, roundRect (box.translated (0, 10), l.windowRadius), rgba (0, 0, 0, 0.55f), 24);
                g.reduceClipRegion (shape);
                doorReflex (g, 112, { { 0, rgba (255, 255, 255, 0.16f) }, { 0.3f, rgba (255, 255, 255, 0.04f) }, { 0.31f, clear() },
                                      { 0.68f, clear() }, { 0.69f, rgba (255, 255, 255, 0.06f) }, { 0.83f, clear() } });
            });
            break;
        default:
        {
            mesh (cv, box, 4, 1.1f, 1.6f, rgba (5, 4, 3, 0.51f), shape);
            cv.draw ([&] (juce::Graphics& g)
            {
                insetRing (g, shape, juce::Colours::black, 2);
                insetShadow (g, shape, roundRect (box.translated (0, 10), l.windowRadius), rgba (0, 0, 0, 0.7f), 24);
            });
            // Russ am Scheibenrand: innen frei, aussen dicht (radial 30 % -> 80 %)
            {
                const Point<float> c (W * 0.5f, H * 0.6f);
                const auto radii = ellipseFarthestCorner (box, c);
                const auto& soot = T ("soot");
                shade (cv.img, cv.s, box, [&] (float x, float y)
                {
                    const auto dx = (x - c.x) / radii.x, dy = (y - c.y) / radii.y;
                    const auto d = std::sqrt (dx * dx + dy * dy);
                    const auto m = juce::jlimit (0.0f, 1.0f, (d - 0.3f) / 0.5f);
                    if (m <= 0 || ! shape.contains (x, y)) return Px {};
                    float t[4];
                    soot.sample (x * (float) soot.w / 300.0f, y * (float) soot.h / 300.0f, t);
                    return Px { t[0], t[1], t[2], t[3] * 0.30f * m };
                }, false);
            }
            cv.draw ([&] (juce::Graphics& g)
            {
                g.reduceClipRegion (shape);
                g.setGradientFill (linear (115, box, { { 0, rgba (255, 255, 255, 0.06f) }, { 0.32f, clear() }, { 0.7f, clear() },
                                                       { 0.71f, rgba (255, 255, 255, 0.03f) }, { 0.84f, clear() } }));
                g.fillRect (box);
                // Sprung in der Scheibe
                juce::Path crack;
                crack.startNewSubPath (392, 50); crack.lineTo (358, 98); crack.lineTo (372, 136); crack.lineTo (334, 176);
                crack.startNewSubPath (358, 98); crack.lineTo (414, 120); crack.lineTo (456, 104);
                crack.startNewSubPath (372, 136); crack.lineTo (428, 166);
                crack.startNewSubPath (334, 176); crack.lineTo (314, 222);
                crack.startNewSubPath (334, 176); crack.lineTo (374, 206);
                const auto sx = W / 500.0f, sy = H / 362.0f;
                g.setColour (rgba (255, 255, 255, 0.3f));
                g.strokePath (crack, juce::PathStrokeType (1.0f), juce::AffineTransform::scale (sx, sy));
                juce::Path chip;
                chip.startNewSubPath (392, 50); chip.lineTo (386, 58);
                g.setColour (rgba (255, 255, 255, 0.55f));
                g.strokePath (chip, juce::PathStrokeType (1.5f), juce::AffineTransform::scale (sx, sy));
            });
            break;
        }
    }
    return cv.img;
}

void drawCoil (juce::Graphics& g, int mode, float time, bool active)
{
    if (mode != 1 || ! active)
        return;
    const auto& l = layout (mode);
    const auto W = l.window.getWidth(), H = l.window.getHeight();
    const R coil (W * 0.24f, H * 0.13f, W * 0.52f, 12);
    const auto glow = garraum::keyframes (time, 2.4f, true, 0, { { 0, 0.75f }, { 1, 1.0f } });
    const auto p = roundRect (coil, 6);

    g.beginTransparencyLayer (glow);
    dropShadow (g, roundRect (coil.expanded (8), 14), rgba (255, 90, 30, 0.25f), 24, { 0, 6 });
    dropShadow (g, roundRect (coil.expanded (4), 10), rgba (255, 90, 30, 0.55f), 14);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p);
        g.setColour (hex ("#a31f08"));
        g.fillRect (coil);
        g.setColour (hex ("#ff5a1f"));
        for (float x = coil.getX(); x < coil.getRight(); x += 10)
            g.fillRect (x, coil.getY(), 6.0f, coil.getHeight());
    }
    g.endTransparencyLayer();
}

// ═══ Bewegliches im Bedienfeld ═════════════════════════════════════════════
namespace
{
void button (juce::Graphics& g, int mode, R r, bool right, bool down)
{
    if (down)
        r = r.translated (0, 1);
    const auto shape = [&] (float rad) { return roundRect (r, rad); };
    switch (mode)
    {
        case 0:
        {
            const auto p = shape (5);
            dropShadow (g, p, rgba (0, 0, 0, 0.8f), 2, { 0, 1 });
            g.setGradientFill (linear (180, r, { { 0, hex ("#3a4046") }, { 1, hex ("#22262a") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.18f), 1);
            drawChevron (g, r.withSizeKeepingCentre (12, 12), right, hex ("#cfe6ee"), 1.8f);
            break;
        }
        case 1:
        {
            const auto p = shape (12);
            dropShadow (g, p, rgba (0, 0, 0, 0.6f), 3, { 0, 2 });
            outerRing (g, r, 12, hex ("#3b4045"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#f2f4f6") }, { 0.55f, hex ("#aab1b8") }, { 1, hex ("#cdd2d7") } })); g.fillPath (p);
            insetEdge (g, p, hex ("#ffffff"), 1);
            drawChevron (g, r.withSizeKeepingCentre (12, 12), right, hex ("#22262a"), 1.8f);
            break;
        }
        case 2:
        {
            const auto p = shape (2);
            if (! down) { g.setColour (hex ("#1a120a")); g.fillPath (p, juce::AffineTransform::translation (0, 2)); }
            outerRing (g, r, 2, hex ("#1a120a"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#5a4a3a") }, { 1, hex ("#3a2e22") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.15f), 1);
            drawTriangle (g, r.withSizeKeepingCentre (10, 10), right, hex ("#efe6d4"));
            break;
        }
        case 3:
        {
            const auto p = shape (3);
            if (! down) { g.setColour (hex ("#0a0b0c")); g.fillPath (p, juce::AffineTransform::translation (0, 2)); }
            outerRing (g, r, 3, hex ("#000000"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#3b3f43") }, { 1, hex ("#25282b") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.15f), 1);
            drawChevron (g, r.withSizeKeepingCentre (12, 12), right, hex ("#f0f2f3"), 2.0f, true);
            break;
        }
        case 5:
        {
            const auto p = shape (12);
            dropShadow (g, p, rgba (60, 45, 20, 0.55f), 3, { 0, 2 });
            outerRing (g, r, 12, hex ("#8d8468"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#fffdf5") }, { 1, hex ("#dccfae") } })); g.fillPath (p);
            insetEdge (g, p, hex ("#ffffff"), 1);
            drawChevron (g, r.withSizeKeepingCentre (12, 12), right, hex ("#d9401f"), 2.0f);
            break;
        }
        default:
        {
            const auto p = shape (4);
            outerRing (g, r, 4, hex ("#000000"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#2a2522") }, { 1, hex ("#151210") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.08f), 1);
            drawChevron (g, r.withSizeKeepingCentre (12, 12), right, hex ("#cfc4ba"), 1.8f);
            break;
        }
    }
}

void display (juce::Graphics& g, int mode, const Layout& l, const Theme& t, const PanelState& st)
{
    const auto r = l.display;
    float rad = 4;
    switch (mode) { case 1: rad = 12; break; case 2: rad = 2; break; case 3: rad = 3; break; case 5: rad = 14; break; default: break; }
    const auto p = roundRect (r, rad);

    // Rahmen und Grund
    switch (mode)
    {
        case 0: outerRing (g, r, rad, hex ("#2a3036"), 1); g.setColour (hex ("#05161b")); g.fillPath (p); break;
        case 1: outerRing (g, r, rad, hex ("#000000"), 1);
                g.setGradientFill (linear (180, r, { { 0, hex ("#220606") }, { 1, hex ("#120202") } })); g.fillPath (p); break;
        case 2: g.setColour (rgba (255, 255, 255, 0.5f)); g.fillPath (p, juce::AffineTransform::translation (0, 1));
                outerRing (g, r, rad, hex ("#3a2e22"), 1);
                g.setGradientFill (linear (180, r, { { 0, hex ("#1e140c") }, { 1, hex ("#0c0804") } })); g.fillPath (p); break;
        case 3: outerRing (g, r, rad, hex ("#3a3e42"), 3); outerRing (g, r, rad, hex ("#000000"), 1);
                g.setColour (hex ("#140a02")); g.fillPath (p); break;
        case 5: outerRing (g, r, rad, hex ("#c9d1d1"), 2); outerRing (g, r, rad, hex ("#25332f"), 1);
                g.setGradientFill (linear (180, r, { { 0, hex ("#06201a") }, { 1, hex ("#03110d") } })); g.fillPath (p); break;
        default: outerRing (g, r, rad, hex ("#2a2420"), 1); g.setColour (hex ("#0d0302")); g.fillPath (p); break;
    }
    const float insetBlur = mode == 2 ? 5.0f : 6.0f;
    const float insetAlpha = mode == 0 || mode == 1 ? 0.9f : 0.95f;
    insetShadow (g, p, roundRect (r.translated (0, 2), rad), rgba (0, 0, 0, insetAlpha), insetBlur);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (p);

    const float padX = mode == 1 || mode == 5 ? 12.0f : mode == 3 ? 9.0f : 10.0f;
    const float padY = mode == 3 ? 7.0f : 8.0f;
    const float lh1 = mode == 3 ? 24.0f : 23.0f;
    const auto top1 = r.getY() + padY;
    const auto base1 = baselineFor (t.line1.font, top1, lh1);

    float flicker = 1.0f;
    if (mode == 4)
    {
        const auto ph = std::fmod (st.time, 3.2f) / 3.2f;
        flicker = ph < 0.07f ? 1.0f : ph < 0.09f ? 0.35f : ph < 0.52f ? 1.0f : ph < 0.54f ? 0.8f : ph < 0.56f ? 0.2f : 1.0f;
    }
    drawGlowText (g, st.line1, t.line1, r.getX() + padX, base1, t.line1Glow, t.line1Blur, flicker);

    const auto gap2 = mode == 3 ? 3.0f : 4.0f;
    const auto lh2 = mode == 3 ? 15.0f : lineBox (t.line2.font);
    drawText (g, st.line2, t.line2, r.getX() + padX, baselineFor (t.line2.font, top1 + lh1 + gap2, lh2));

    if (st.bypass)
    {
        const auto w = textWidth ("BYP", t.byp);
        switch (mode)
        {
            case 0:
            {
                const R box (r.getRight() - 8 - (w + 8 + 2), r.getY() + 9, w + 8 + 2, lineBox (t.byp.font) + 2 + 2);
                g.setColour (t.byp.colour);
                g.drawRoundedRectangle (box.reduced (0.5f), 2, 1);
                drawText (g, "BYP", t.byp, box.getX() + 5, box.getY() + 2 + t.byp.font.getAscent());
                break;
            }
            case 4: drawText (g, "BYP", t.byp, r.getRight() - 8 - w, r.getBottom() - 6 - t.byp.font.getDescent()); break;
            case 3: drawText (g, "BYP", t.byp, r.getRight() - 8 - w, r.getY() + 6 + t.byp.font.getAscent()); break;
            default: drawText (g, "BYP", t.byp, r.getRight() - (mode == 1 || mode == 5 ? 10 : 8) - w, r.getY() + 9 + t.byp.font.getAscent()); break;
        }
    }

    // Glas bzw. Bildzeilen ueber dem Text
    switch (mode)
    {
        case 0:
            g.setColour (rgba (0, 0, 0, 0.18f));
            for (float y = r.getBottom() - 1; y > r.getY(); y -= 3)
                g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
            break;
        case 1: g.setGradientFill (linear (170, r, { { 0, rgba (255, 255, 255, 0.12f) }, { 0.4f, clear() } })); g.fillRect (r); break;
        case 5: g.setGradientFill (linear (170, r, { { 0, rgba (255, 255, 255, 0.13f) }, { 0.4f, clear() } })); g.fillRect (r); break;
        case 2: g.setGradientFill (linear (172, r, { { 0, rgba (255, 255, 255, 0.12f) }, { 0.38f, clear() } })); g.fillRect (r); break;
        case 4: fillEllipse (g, p, { r.getX() + r.getWidth() * 0.9f, r.getY() }, { 70, 30 }, { { 0, rgba (0, 0, 0, 0.75f) }, { 1, clear() } }); break;
        default: break;
    }
}

void switchControl (juce::Graphics& g, int mode, const Layout& l, const Theme& t, bool right)
{
    const auto left = juce::String (switchLabels[mode][0]).toUpperCase();
    const auto rightL = juce::String (switchLabels[mode][1]).toUpperCase();
    const auto wl = textWidth (left, t.label) , wr = textWidth (rightL, t.label);
    const auto sw = l.switchSize;
    const auto total = wl + 10 + sw.x + 10 + wr;
    auto x = l.switchRow.getCentreX() - total * 0.5f;
    const auto cy = l.switchRow.getCentreY();

    TextStyle onSt = t.labelOn, offSt = t.label;
    if (mode == 2) { onSt = t.label; offSt = t.label; offSt.colour = hex ("#6e6252"); }
    textLeft (g, left, right ? offSt : onSt, x, cy - l.labelH * 0.5f, l.labelH);
    x += wl + 10;
    const R s (x, cy - sw.y * 0.5f, sw.x, sw.y);
    textLeft (g, rightL, right ? onSt : offSt, x + sw.x + 10, cy - l.labelH * 0.5f, l.labelH);

    switch (mode)
    {
        case 0: case 4:
        {
            const auto p = roundRect (s, 11);
            g.setColour (rgba (255, 255, 255, mode == 0 ? 0.08f : 0.05f));
            g.fillPath (p, juce::AffineTransform::translation (0, 1));
            g.setGradientFill (linear (180, s, mode == 0 ? std::initializer_list<Stop> { { 0, hex ("#050607") }, { 1, hex ("#1c2023") } }
                                                        : std::initializer_list<Stop> { { 0, hex ("#050404") }, { 1, hex ("#1a1614") } }));
            g.fillPath (p);
            insetShadow (g, p, roundRect (s.translated (0, 2), 11), rgba (0, 0, 0, 0.9f), 4);
            const R th (s.getX() + (right ? 22 : 2), s.getY() + 2, 28, 18);
            const auto tp = roundRect (th, 9);
            dropShadow (g, tp, rgba (0, 0, 0, mode == 0 ? 0.7f : 0.8f), 2, { 0, 1 });
            g.setGradientFill (linear (180, th, mode == 0 ? std::initializer_list<Stop> { { 0, hex ("#f3f5f6") }, { 1, hex ("#b4babf") } }
                                                         : std::initializer_list<Stop> { { 0, hex ("#6a605a") }, { 1, hex ("#2e2724") } }));
            g.fillPath (tp);
            insetEdge (g, tp, mode == 0 ? hex ("#ffffff") : rgba (255, 255, 255, 0.2f), 1);
            break;
        }
        case 1:
        {
            const auto p = roundRect (s, 4);
            outerRing (g, s, 4, hex ("#000000"), 1);
            // Wippe: gedrueckte Seite dunkel, andere heller
            const auto dark = hex ("#141618"), light = hex ("#2b2f33");
            g.setColour (right ? light : dark); g.fillRect (s.withWidth (s.getWidth() * 0.5f));
            g.setColour (right ? dark : light); g.fillRect (s.withTrimmedLeft (s.getWidth() * 0.5f));
            insetEdge (g, p, rgba (255, 255, 255, 0.12f), 1);
            insetShadow (g, p, roundRect (s.translated (right ? 10.0f : -10.0f, 0), 4), rgba (0, 0, 0, 0.35f), 8);
            break;
        }
        case 2:
        {
            outerRing (g, s, 2, hex ("#0a0604"), 1);
            g.setColour (hex ("#1a120a")); g.fillRoundedRectangle (s, 2);
            const auto in = s.reduced (2);
            const auto ip = roundRect (in, 1);
            juce::Graphics::ScopedSaveState ss (g);
            if (right)
                g.addTransform (juce::AffineTransform::scale (-1, 1, in.getCentreX(), in.getCentreY()));
            g.setGradientFill (linear (90, in, { { 0, hex ("#2e241a") }, { 0.48f, hex ("#4a3c2e") }, { 0.52f, hex ("#6a5a48") }, { 1, hex ("#3a2e22") } }));
            g.fillPath (ip);
            insetShadow (g, ip, roundRect (in.translated (-8, 0), 1), rgba (0, 0, 0, 0.35f), 6);
            const R lamp (s.getX() + 6, s.getY() + 8, 6, 6);
            glowPath (g, circle (lamp.getCentre(), 3), rgba (255, 160, 60, 0.9f), 5);
            g.setColour (hex ("#ffb04a")); g.fillEllipse (lamp);
            break;
        }
        case 3:
        {
            const auto p = roundRect (s, 3);
            outerRing (g, s, 3, hex ("#000000"), 1);
            g.setGradientFill (linear (180, s, { { 0, hex ("#2a2d30") }, { 1, hex ("#141618") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.1f), 1);
            // Hebel
            const R lev (s.getCentreX() + (right ? -1.0f : -17.0f), s.getCentreY() - 3.5f, 18, 7);
            dropShadow (g, roundRect (lev, 3), rgba (0, 0, 0, 0.8f), 2, { 0, 1 });
            g.setGradientFill (linear (180, lev, { { 0, hex ("#f3f5f6") }, { 1, hex ("#9aa1a7") } }));
            g.fillRoundedRectangle (lev, 3);
            // rote Schutzkappe, nach hinten geklappt (perspective 60, rotateX 48)
            const R cap (s.getX() + 4, s.getY() - 5, s.getWidth() - 8, 12);
            const auto a = juce::degreesToRadians (48.0f);
            const auto hgt = 12.0f * std::cos (a);
            const auto z = 12.0f * std::sin (a);
            const auto k = 60.0f / (60.0f + z);
            const auto topW = cap.getWidth() * k;
            juce::Path cp;
            const auto bottom = cap.getBottom();
            const auto cx = cap.getCentreX();
            const auto topY = bottom - hgt * k;
            cp.startNewSubPath (cap.getX(), bottom);
            cp.lineTo (cap.getRight(), bottom);
            cp.lineTo (cx + topW * 0.5f, topY + 1);
            cp.quadraticTo (cx + topW * 0.5f, topY, cx + topW * 0.5f - 3 * k, topY);
            cp.lineTo (cx - topW * 0.5f + 3 * k, topY);
            cp.quadraticTo (cx - topW * 0.5f, topY, cx - topW * 0.5f, topY + 1);
            cp.closeSubPath();
            g.setColour (hex ("#5a0a06"));
            g.strokePath (cp, juce::PathStrokeType (2.0f));
            g.setGradientFill (juce::ColourGradient (rgba (230, 40, 30, 0.85f), cx, topY, rgba (150, 15, 10, 0.85f), cx, bottom, false));
            g.fillPath (cp);
            break;
        }
        case 5:
        {
            // Schiebeschalter: Chromfassung, elfenbeinfarbener Schieber, Koralle zeigt die Stellung
            const auto p = roundRect (s, 11);
            outerRing (g, s, 11, hex ("#8d8468"), 1);
            g.setGradientFill (linear (180, s, { { 0, hex ("#123b34") }, { 1, hex ("#2b7063") } })); g.fillPath (p);
            insetShadow (g, p, roundRect (s.translated (0, 2), 11), rgba (0, 0, 0, 0.65f), 4);
            const R th (s.getX() + (right ? 22.0f : 2.0f), s.getY() + 2, 28, 18);
            const auto tp = roundRect (th, 9);
            dropShadow (g, tp, rgba (0, 0, 0, 0.6f), 2, { 0, 1 });
            g.setGradientFill (linear (180, th, { { 0, hex ("#fffdf5") }, { 1, hex ("#d9cba8") } })); g.fillPath (tp);
            insetEdge (g, tp, hex ("#ffffff"), 1);
            g.setColour (hex ("#d9401f"));
            g.fillEllipse (th.withSizeKeepingCentre (5, 5));
            break;
        }
        default: break;
    }
}

void knobPointer (juce::Graphics& g, int mode, int index, R k, float proportion, const Theme& t)
{
    const auto c = k.getCentre();
    const auto angle = juce::degreesToRadians (-135.0f + 270.0f * proportion);
    juce::AffineTransform tr = juce::AffineTransform::rotation (angle, c.x, c.y);
    if (mode == 4 && index == 1)
        tr = tr.followedBy (juce::AffineTransform::translation (-c.x, -c.y).scaled (1.0f, 0.9f)
                                .followedBy (juce::AffineTransform::shear (std::tan (juce::degreesToRadians (-6.0f)), 0))
                                .translated (c.x, c.y));

    R bar;
    float rad = 0, glow = 0;
    switch (mode)
    {
        case 0: bar = { c.x - 1, k.getY() + 7, 2, 12 }; rad = 1; glow = 3; break;
        case 1: bar = { c.x - 1.5f, k.getY() + 2, 3, 9 }; rad = 1; glow = 4; break;
        case 2: bar = { c.x - 1, k.getY() + 8, 2, 10 }; break;
        case 3: bar = { c.x - 1.5f, k.getY() + 10, 3, 12 }; break;
        case 5: bar = { c.x - 1.5f, k.getY() + 8, 3, 11 }; rad = 1.5f; break;
        default: bar = { c.x - 1, k.getY() + 6, 2, 12 }; glow = 4; break;
    }
    juce::Path p;
    p.addRoundedRectangle (bar, rad);
    p.applyTransform (tr);
    if (glow > 0)
        glowPath (g, p, t.pointerGlow, glow);
    g.setColour (t.pointer);
    g.fillPath (p);
}

void bigDial (juce::Graphics& g, int mode, const Layout& l, const Theme& t, float proportion)
{
    const auto c = l.big.getCentre();
    const auto a = juce::degreesToRadians (-135.0f + 270.0f * proportion);

    if (mode == 2)
    {
        // Zeitschaltuhr: der ganze Griff dreht, Pfeil oben
        const auto tr = juce::AffineTransform::rotation (a, c.x, c.y);
        const R dial = l.big.reduced (26);
        const R grip (c.x - 5, dial.getY() + 13, 10, dial.getHeight() - 26);
        juce::Path gp; gp.addRoundedRectangle (grip, 5);
        gp.applyTransform (tr);
        dropShadow (g, gp, rgba (0, 0, 0, 0.6f), 3, { 1, 2 });
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (tr);
            g.setGradientFill (linear (90, grip, { { 0, hex ("#2a2018") }, { 0.45f, hex ("#5a4a3c") }, { 1, hex ("#2a2018") } }));
            g.fillRoundedRectangle (grip, 5);
            juce::Path arrow;
            arrow.addTriangle (c.x - 5, dial.getY() - 1 + 8, c.x + 5, dial.getY() - 1 + 8, c.x, dial.getY() - 1);
            g.setColour (hex ("#c4361a"));
            g.fillPath (arrow);
        }
        return;
    }

    // Wertbogen
    if (proportion > 0.0005f)
    {
        const float r0 = mode == 3 ? 54.0f : 55.0f, r1 = 57.0f;
        const auto rm = (r0 + r1) * 0.5f;
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, rm, rm, 0, juce::degreesToRadians (-135.0f), a, true);
        juce::Path stroke;
        juce::PathStrokeType (r1 - r0, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath (stroke, arc);
        if (mode == 3)
        {
            // Verlauf entlang des Bogens: #ffb030 -> #ff5a12
            const int n = juce::jmax (2, (int) (proportion * 60));
            for (int i = 0; i < n; ++i)
            {
                const auto a0 = juce::degreesToRadians (-135.0f) + (a - juce::degreesToRadians (-135.0f)) * (float) i / (float) n;
                const auto a1 = juce::degreesToRadians (-135.0f) + (a - juce::degreesToRadians (-135.0f)) * (float) (i + 1) / (float) n + 0.01f;
                juce::Path seg; seg.addCentredArc (c.x, c.y, rm, rm, 0, a0, juce::jmin (a1, a), true);
                g.setColour (hex ("#ffb030").interpolatedWith (hex ("#ff5a12"), ((float) i + 0.5f) / (float) n));
                g.strokePath (seg, juce::PathStrokeType (r1 - r0, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
            }
        }
        else
        {
            glowPath (g, stroke, t.arcGlow, 3);
            g.setColour (t.arc);
            g.fillPath (stroke);
        }
    }

    // Zeiger
    const auto tr = juce::AffineTransform::rotation (a, c.x, c.y);
    R bar; float rad = 2, glow = 5;
    switch (mode)
    {
        case 0: bar = { c.x - 2, l.big.getY() + 20 + 10, 4, 22 }; glow = 5; break;
        case 1: bar = { c.x - 2, l.big.getY() + 18 + 18, 4, 17 }; glow = 6; break;
        case 3: bar = { c.x - 2.5f, l.big.getY() + 18 + 13, 5, 24 }; rad = 1; glow = 5; break;
        case 5: bar = { c.x - 2, l.big.getY() + 20 + 8, 4, 18 }; glow = 0; break;
        default: bar = { c.x - 2, l.big.getY() + 20 + 10, 4, 22 }; glow = 6; break;
    }
    juce::Path p; p.addRoundedRectangle (bar, rad); p.applyTransform (tr);
    const auto col = mode == 0 ? hex ("#0c7e9c") : mode == 3 ? hex ("#ff8a1e") : mode == 1 ? hex ("#ff3326") : mode == 5 ? t.pointer : hex ("#ff3b2a");
    const auto gl = mode == 0 ? rgba (60, 210, 255, 0.9f) : mode == 3 ? rgba (255, 140, 30, 0.9f) : rgba (255, 50, 30, 1.0f);
    if (glow > 0)
        glowPath (g, p, gl, glow);
    g.setColour (col);
    g.fillPath (p);
}

void presetBox (juce::Graphics& g, int mode, const Layout& l, const Theme& t, const juce::String& text)
{
    const auto r = l.preset;
    float rad = 5;
    switch (mode) { case 1: rad = 15; break; case 2: rad = 2; break; case 3: rad = 3; break; case 4: rad = 4; break; case 5: rad = 15; break; default: break; }
    const auto p = roundRect (r, rad);
    const Colour bg = mode == 0 ? hex ("#05161b") : mode == 1 ? hex ("#170404") : mode == 2 ? hex ("#120a04") : mode == 3 ? hex ("#140a02") : mode == 5 ? hex ("#04170f") : hex ("#120403");
    const Colour ring = mode == 0 ? hex ("#2a3036") : mode == 1 ? hex ("#4a4f54") : mode == 2 ? hex ("#3a2e22") : mode == 3 ? hex ("#000000") : mode == 5 ? hex ("#8d8468") : hex ("#2a2420");
    outerRing (g, r, rad, ring, 1);
    g.setColour (bg); g.fillPath (p);
    insetShadow (g, p, roundRect (r.translated (0, 2), rad), rgba (0, 0, 0, 0.9f), 4);

    const float pad = mode == 1 || mode == 5 ? 10.0f : mode == 3 || mode == 4 ? 9.0f : 8.0f;
    const float arrowSize = mode == 2 ? 9.0f : 10.0f;
    const auto avail = r.getWidth() - pad * 2 - arrowSize - 4;

    // Text einpassen: notfalls kleiner
    auto st = t.preset;
    auto w = textWidth (text, st);
    if (w > avail)
    {
        const auto k = juce::jmax (0.7f, avail / w);
        st.font = st.font.withPointHeight (st.font.getHeightInPoints() * k);
        st.tracking *= k; st.fauxBold *= k;
    }
    const auto base = baselineFor (st.font, r.getY(), r.getHeight());
    if (t.presetBlur > 0)
        drawGlowText (g, text, st, r.getX() + pad, base, t.presetGlow, t.presetBlur);
    else
        drawText (g, text, st, r.getX() + pad, base);
    drawDropdownArrow (g, { r.getRight() - pad - arrowSize, r.getCentreY() - arrowSize * 0.5f, arrowSize, arrowSize }, t.preset.colour, mode != 3);
}

void bypassButton (juce::Graphics& g, int mode, const Layout& l, const Theme& t, bool on)
{
    const auto r = l.bypass;
    float rad = 5;
    switch (mode) { case 1: rad = 15; break; case 2: rad = 3; break; case 3: rad = 3; break; case 4: rad = 4; break; case 5: rad = 15; break; default: break; }
    const auto p = roundRect (r, rad);
    switch (mode)
    {
        case 0:
            dropShadow (g, p, rgba (0, 0, 0, 0.8f), 2, { 0, 1 });
            g.setGradientFill (linear (180, r, { { 0, hex ("#3a4046") }, { 1, hex ("#22262a") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.18f), 1);
            break;
        case 1:
            dropShadow (g, p, rgba (0, 0, 0, 0.6f), 3, { 0, 2 });
            outerRing (g, r, rad, hex ("#3b4045"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#f2f4f6") }, { 0.55f, hex ("#aab1b8") }, { 1, hex ("#cdd2d7") } })); g.fillPath (p);
            insetEdge (g, p, hex ("#ffffff"), 1);
            break;
        case 2:
            dropShadow (g, p, rgba (0, 0, 0, 0.4f), 4, { 0, 4 });
            g.setColour (hex ("#6a6e71")); g.fillPath (p, juce::AffineTransform::translation (0, 3));
            outerRing (g, r, rad, hex ("#5a5a5a"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#f2f3f3") }, { 0.55f, hex ("#b9bec1") }, { 1, hex ("#d8dbdc") } })); g.fillPath (p);
            insetEdge (g, p, hex ("#ffffff"), 1);
            break;
        case 3:
            g.setColour (hex ("#0a0b0c")); g.fillPath (p, juce::AffineTransform::translation (0, 2));
            outerRing (g, r, rad, hex ("#000000"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#3b3f43") }, { 1, hex ("#25282b") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.15f), 1);
            break;
        case 5:
            dropShadow (g, p, rgba (60, 45, 20, 0.55f), 3, { 0, 2 });
            outerRing (g, r, rad, hex ("#8d8468"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#fffdf5") }, { 1, hex ("#dccfae") } })); g.fillPath (p);
            insetEdge (g, p, hex ("#ffffff"), 1);
            break;
        default:
            outerRing (g, r, rad, hex ("#000000"), 1);
            g.setGradientFill (linear (180, r, { { 0, hex ("#2a2522") }, { 1, hex ("#151210") } })); g.fillPath (p);
            insetEdge (g, p, rgba (255, 255, 255, 0.08f), 1);
            break;
    }

    const float gap = mode == 2 ? 6.0f : 5.0f;
    const auto tw = textWidth ("BYPASS", t.bypassText) - t.bypassText.tracking;
    const auto total = 7 + gap + tw;
    const auto x = r.getCentreX() - total * 0.5f;
    const R led (x, r.getCentreY() - 3.5f, 7, 7);
    const auto ledPath = mode == 3 ? roundRect (led, 1) : circle (led.getCentre(), 3.5f);
    if (on)
    {
        dropShadow (g, mode == 3 ? roundRect (led.expanded (2), 3) : circle (led.getCentre(), 5.5f), t.ledGlow, 6);
        g.setColour (t.ledOn); g.fillPath (ledPath);
    }
    else
    {
        g.setColour (t.ledOff); g.fillPath (ledPath);
        if (mode <= 2 || mode == 5)
            insetShadow (g, ledPath, circle (led.getCentre().translated (0, 1), 3.5f), rgba (0, 0, 0, 0.6f), 1);
    }
    drawText (g, "BYPASS", t.bypassText, x + 7 + gap, baselineFor (t.bypassText.font, r.getY(), r.getHeight()));
}
}

void drawPanel (juce::Graphics& g, int mode, const PanelState& st)
{
    mode = juce::jlimit (0, numDevices - 1, mode);
    const auto& l = layout (mode);
    const auto t = theme (mode);

    display (g, mode, l, t, st);
    button (g, mode, l.prev, false, st.prevDown);
    button (g, mode, l.next, true, st.nextDown);
    switchControl (g, mode, l, t, st.switchRight);

    for (int i = 0; i < 3; ++i)
    {
        knobPointer (g, mode, i, l.knobs[i], st.knob[i], t);
        textCentred (g, st.knobText[i], t.value, l.cells[i].getCentreX(), l.valueY, l.valueH);
    }

    bigDial (g, mode, l, t, st.preGain);
    textCentred (g, "PRE-GAIN " + juce::String::fromUTF8 ("\xc2\xb7 ") + st.preGainText + " DB",
                 mode == 2 ? t.label : t.labelOn, l.big.getCentreX(), l.bigLabelY, l.labelH);

    presetBox (g, mode, l, t, st.presetText);
    bypassButton (g, mode, l, t, st.bypass);
}

// ═══ Texte ═════════════════════════════════════════════════════════════════
juce::String minus()
{
    // Alle Displayschriften haben das typografische Minus? Nicht sicher -
    // geprueft wird an Share Tech Mono, der Schrift mit den meisten Minuswerten.
    static const juce::String m = []
    {
        const auto f = fonts::shareTech (10);
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, juce::String::fromUTF8 ("\xe2\x88\x92"), 0, 0);
        return ga.getNumGlyphs() == 1 && ga.getGlyph (0).getBounds().getWidth() > 0
                   ? juce::String::fromUTF8 ("\xe2\x88\x92") : juce::String ("-");
    }();
    return m;
}

juce::String statusLine (int mode, bool right, double preGainDb, double k1, double k2, double k3)
{
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    const auto sw = juce::String (switchLabels[juce::jlimit (0, numDevices - 1, mode)][right ? 1 : 0]).toUpperCase();
    const auto drive = "+" + juce::String (preGainDb, 1);
    auto signedDb = [] (double v)
    {
        const auto r = juce::roundToInt (v * 10.0) / 10.0;
        return (r < 0 ? minus() : juce::String()) + juce::String (std::abs (r), 1);
    };
    juce::ignoreUnused (k2);
    switch (mode)
    {
        case 0: return sw + dot + drive + " dB" + dot + "TH " + signedDb (k1);
        case 1: return sw + dot + drive + " dB" + dot + "THR " + juce::String (juce::roundToInt (k1)) + "%";
        case 2: return sw + dot + drive + " dB" + dot + "HEAT " + juce::String (juce::roundToInt (k1));
        case 3: return sw + " " + drive + "dB SUB " + juce::String (juce::roundToInt (k3)) + "%";
        case 5: return sw + dot + drive + " dB" + dot + "FO " + juce::String (juce::roundToInt (k1)) + "%";
        default: return sw + dot + drive + " dB" + dot + "CR " + juce::String (juce::roundToInt (k3)) + "%";
    }
}

juce::String presetLabel (int index)
{
    // Kurzname im Display, in der aktuellen Sprache (Wörterbuch Strings.cpp)
    static const char* keys[] = { "display.01", "display.02", "display.03", "display.04", "display.05",
                                  "display.06", "display.07", "display.08", "display.09", "display.10",
                                  "display.11", "display.12", "display.13", "display.14", "display.15",
                                  "display.16", "display.17", "display.18",
                                  "display.19", "display.20", "display.21" };
    if (! juce::isPositiveAndBelow (index, (int) std::size (keys)))
        return "--";
    return juce::String (index + 1).paddedLeft ('0', 2) + " " + pb::tr (keys[index]);
}
}
