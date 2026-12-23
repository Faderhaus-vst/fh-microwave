#include "Garraum.h"
#include "Fonts.h"

using namespace paint;

namespace garraum
{
namespace
{
constexpr float tilt = 71.0f;          // rotateX
constexpr float depth = 720.0f;        // perspective
constexpr float plateRadius = 160.0f;
constexpr float cardW = 132.0f, cardH = 166.0f;

// Tellerebene: Karte und Asche liegen in diesem Ausschnitt (Tellerkoordinaten)
const juce::Rectangle<float> layerArea { -80.0f, -92.0f, 160.0f, 184.0f };

inline float cl (float x) { return juce::jlimit (0.0f, 1.0f, x); }

float easeInOut (float t)
{
    // cubic-bezier(.42,0,.58,1) – mit einem Newton-Schritt genau genug
    auto bez = [] (float u, float p1, float p2) { const auto v = 1 - u; return 3 * v * v * u * p1 + 3 * v * u * u * p2 + u * u * u; };
    float u = t;
    for (int i = 0; i < 5; ++i)
    {
        const auto x = bez (u, 0.42f, 0.58f) - t;
        const auto dx = 3 * (1 - u) * (1 - u) * 0.42f + 6 * (1 - u) * u * (0.58f - 0.42f) + 3 * u * u * (1 - 0.58f);
        if (std::abs (dx) < 1e-5f) break;
        u = juce::jlimit (0.0f, 1.0f, u - x / dx);
    }
    return bez (u, 0.0f, 1.0f);
}
}

float keyframes (float time, float period, bool alternate, float delay,
                 std::initializer_list<std::pair<float, float>> frames)
{
    auto t = (time - delay) / period;
    if (t < 0) t = std::fmod (t, alternate ? 2.0f : 1.0f) + (alternate ? 2.0f : 1.0f);
    auto cycle = (int) std::floor (t);
    auto p = t - (float) cycle;
    if (alternate && (cycle % 2) == 1)
        p = 1.0f - p;

    const std::vector<std::pair<float, float>> fr (frames);
    for (size_t i = 1; i < fr.size(); ++i)
    {
        if (p <= fr[i].first)
        {
            const auto span = fr[i].first - fr[i - 1].first;
            const auto k = span <= 0 ? 1.0f : (p - fr[i - 1].first) / span;
            return fr[i - 1].second + (fr[i].second - fr[i - 1].second) * easeInOut (k);
        }
    }
    return fr.back().second;
}

Burn Burn::from (float preGainDb)
{
    Burn b;
    b.f = cl (preGainDb / 30.0f);
    b.heat = cl ((b.f - 0.33f) / 0.27f);
    b.burn = cl ((b.f - 0.60f) / 0.25f);
    b.gone = b.f >= 0.85f;
    b.mid = std::sin (juce::MathConstants<float>::pi * b.burn);
    b.ash = cl ((b.f - 0.80f) / 0.05f);
    return b;
}

// ═══ Projektion ════════════════════════════════════════════════════════════
juce::Point<float> Renderer::project (float x, float y, float hh) const
{
    const auto a = juce::degreesToRadians (tilt);
    const auto c = std::cos (a), s = std::sin (a);
    const auto ox = (float) w * 0.5f, oy = (float) h * 0.2f;
    const auto cx = (float) w * 0.5f, cy = (float) h * 0.76f;

    const auto yy = y * c - hh * s;
    const auto zz = y * s + hh * c;
    const auto k = depth / (depth - zz);
    return { ox + (cx - ox + x) * k, oy + (cy - oy + yy) * k };
}

void Renderer::warp (const juce::Image& src, juce::Rectangle<float> srcPlate, float srcScale,
                     float rotationDeg, float hh, juce::Image& dst, bool clearFirst)
{
    const auto a = juce::degreesToRadians (tilt);
    const auto c = std::cos (a), s = std::sin (a);
    const auto ox = (float) w * 0.5f, oy = (float) h * 0.2f;
    const auto cy = (float) h * 0.76f;
    const auto rot = juce::degreesToRadians (rotationDeg);
    const auto rc = std::cos (rot), rs = std::sin (rot);

    // Umriss der Quelle nach dem Drehen projizieren -> Bildschirmausschnitt
    // (leere Rechtecke darf man nicht vereinigen - JUCE ignoriert sie)
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (auto corner : { srcPlate.getTopLeft(), srcPlate.getTopRight(), srcPlate.getBottomLeft(), srcPlate.getBottomRight() })
    {
        const auto px = corner.x * rc - corner.y * rs;
        const auto py = corner.x * rs + corner.y * rc;
        const auto p = project (px, py, hh);
        x0 = juce::jmin (x0, p.x); y0 = juce::jmin (y0, p.y);
        x1 = juce::jmax (x1, p.x); y1 = juce::jmax (y1, p.y);
    }
    const juce::Rectangle<float> screen (x0, y0, x1 - x0, y1 - y0);

    const auto pixels = (screen.expanded (2.0f) * scale).getSmallestIntegerContainer().getIntersection (dst.getBounds());
    if (clearFirst)
        dst.clear (dst.getBounds());
    if (pixels.isEmpty())
        return;

    juce::Image::BitmapData out (dst, pixels.getX(), pixels.getY(), pixels.getWidth(), pixels.getHeight(),
                                 juce::Image::BitmapData::readWrite);
    juce::Image::BitmapData in (src, juce::Image::BitmapData::readOnly);
    const int sw = src.getWidth(), sh = src.getHeight();

    for (int yy = 0; yy < pixels.getHeight(); ++yy)
    {
        const auto Y = ((float) (pixels.getY() + yy) + 0.5f) / scale;
        const auto dy = Y - oy;
        const auto denom = depth * c + dy * s;
        if (denom <= 1.0f)
            continue;
        const auto py = (dy * (depth - hh * c) - depth * (cy - oy) + depth * hh * s) / denom;
        const auto k = depth / (depth - py * s - hh * c);

        for (int xx = 0; xx < pixels.getWidth(); ++xx)
        {
            const auto X = ((float) (pixels.getX() + xx) + 0.5f) / scale;
            const auto px = (X - ox) / k;
            // zurueckdrehen in Kartenkoordinaten
            const auto u = px * rc + py * rs;
            const auto v = -px * rs + py * rc;
            const auto sx = (u - srcPlate.getX()) * srcScale - 0.5f;
            const auto sy = (v - srcPlate.getY()) * srcScale - 0.5f;
            if (sx < -1.0f || sy < -1.0f || sx > (float) sw || sy > (float) sh)
                continue;

            const auto x0 = (int) std::floor (sx), y0 = (int) std::floor (sy);
            const auto fx = sx - (float) x0, fy = sy - (float) y0;
            float acc[4] = { 0, 0, 0, 0 };
            const int xs[2] = { x0, x0 + 1 }, ys[2] = { y0, y0 + 1 };
            const float wx[2] = { 1 - fx, fx }, wy[2] = { 1 - fy, fy };
            for (int j = 0; j < 2; ++j)
                for (int i = 0; i < 2; ++i)
                {
                    if (xs[i] < 0 || ys[j] < 0 || xs[i] >= sw || ys[j] >= sh)
                        continue;
                    const auto* p = reinterpret_cast<const juce::PixelARGB*> (in.getPixelPointer (xs[i], ys[j]));
                    const auto wgt = wx[i] * wy[j];
                    acc[0] += wgt * p->getAlpha(); acc[1] += wgt * p->getRed();
                    acc[2] += wgt * p->getGreen(); acc[3] += wgt * p->getBlue();
                }
            if (acc[0] <= 0.01f)
                continue;

            auto* d = reinterpret_cast<juce::PixelARGB*> (out.getPixelPointer (xx, yy));
            const auto inv = 1.0f - acc[0] / 255.0f;
            d->setARGB ((juce::uint8) juce::jmin (255.0f, acc[0] + d->getAlpha() * inv + 0.5f),
                        (juce::uint8) juce::jmin (255.0f, acc[1] + d->getRed()   * inv + 0.5f),
                        (juce::uint8) juce::jmin (255.0f, acc[2] + d->getGreen() * inv + 0.5f),
                        (juce::uint8) juce::jmin (255.0f, acc[3] + d->getBlue()  * inv + 0.5f));
        }
    }
}

// ═══ Aufbau ════════════════════════════════════════════════════════════════
void Renderer::setup (int width, int height, Interior in, Symbol sym, float sc)
{
    if (width == w && height == h && in == interior && sym == symbol && sc == scale && background.isValid())
        return;

    w = width; h = height; interior = in; symbol = sym; scale = sc;
    grain = textures::grain();
    soot = textures::soot();

    const auto pw = juce::roundToInt ((float) w * scale), ph = juce::roundToInt ((float) h * scale);
    background = juce::Image (juce::Image::ARGB, pw, ph, true, juce::SoftwareImageType());
    sootTop    = juce::Image (juce::Image::ARGB, pw, ph, true, juce::SoftwareImageType());
    warped     = juce::Image (juce::Image::ARGB, pw, ph, true, juce::SoftwareImageType());
    cardBase   = juce::Image (juce::Image::ARGB, juce::roundToInt (cardW * scale), juce::roundToInt (cardH * scale), true, juce::SoftwareImageType());
    card       = juce::Image (juce::Image::ARGB, cardBase.getWidth(), cardBase.getHeight(), true, juce::SoftwareImageType());
    plateLayer = juce::Image (juce::Image::ARGB, juce::roundToInt (layerArea.getWidth() * scale),
                              juce::roundToInt (layerArea.getHeight() * scale), true, juce::SoftwareImageType());

    buildBackground();
    buildCardBase();
}

void Renderer::buildBackground()
{
    const auto W = (float) w, H = (float) h;
    const juce::Rectangle<float> box (0, 0, W, H);

    {
        juce::Graphics g (background);
        g.addTransform (juce::AffineTransform::scale (scale));

        struct Walls { juce::ColourGradient side, ceil, floor; std::initializer_list<Stop> back; juce::Point<float> backAt; };

        const juce::Rectangle<float> ceilBox (0, 0, W, H * 0.13f);
        const juce::Rectangle<float> backBox (W * 0.16f, H * 0.13f, W * 0.68f, H * 0.55f);
        const juce::Rectangle<float> floorBox (0, H * 0.68f, W, H * 0.32f);

        juce::ColourGradient side, ceil, floor;
        std::vector<Stop> back;
        float backAtY = 0.15f;

        switch (interior)
        {
            case Interior::steel:
                side  = linear (90, box, { { 0, hex ("#2a2f33") }, { 0.18f, hex ("#566068") }, { 0.82f, hex ("#566068") }, { 1, hex ("#2a2f33") } });
                ceil  = linear (180, ceilBox, { { 0, hex ("#5c6268") }, { 1, hex ("#788089") } });
                floor = linear (180, floorBox, { { 0, hex ("#606870") }, { 1, hex ("#3a4046") } });
                back  = { { 0, hex ("#aab3bb") }, { 0.75f, hex ("#6b747c") } };
                backAtY = 0.15f;
                break;
            case Interior::enamel:
                side  = linear (90, box, { { 0, hex ("#8a7656") }, { 0.16f, hex ("#c8b48c") }, { 0.5f, hex ("#d2be96") }, { 0.84f, hex ("#c8b48c") }, { 1, hex ("#8a7656") } });
                ceil  = linear (180, ceilBox, { { 0, hex ("#6a5a44") }, { 1, hex ("#b09a72") } });
                floor = linear (180, floorBox, { { 0, hex ("#b8a27a") }, { 1, hex ("#76603f") } });
                back  = { { 0, hex ("#efe0bc") }, { 0.85f, hex ("#b8a07a") } };
                backAtY = 0.30f;
                break;
            case Interior::black:
                side  = linear (90, box, { { 0, hex ("#0a0807") }, { 0.18f, hex ("#221c18") }, { 0.82f, hex ("#221c18") }, { 1, hex ("#0a0807") } });
                ceil  = linear (180, ceilBox, { { 0, hex ("#0c0a09") }, { 1, hex ("#1a1512") } });
                floor = linear (180, floorBox, { { 0, hex ("#1e1915") }, { 1, hex ("#0a0807") } });
                back  = { { 0, hex ("#3a2c22") }, { 0.70f, hex ("#14100d") } };
                backAtY = 0.60f;
                break;
        }

        g.setGradientFill (side);
        g.fillRect (box);

        juce::Path ceilP;
        ceilP.startNewSubPath (0, 0); ceilP.lineTo (W, 0); ceilP.lineTo (W * 0.84f, H * 0.13f); ceilP.lineTo (W * 0.16f, H * 0.13f); ceilP.closeSubPath();
        g.setGradientFill (ceil);
        g.fillPath (ceilP);

        juce::Path backP;
        backP.addRectangle (backBox);
        const juce::Point<float> backC (backBox.getCentreX(), backBox.getY() + backBox.getHeight() * backAtY);
        const auto radii = ellipseFarthestCorner (backBox, backC);
        if (back.size() == 2)
            fillEllipse (g, backP, backC, radii, { back[0], back[1] });
        insetShadow (g, backP, backP, rgba (0, 0, 0, 0.3f), 24.0f);

        juce::Path floorP;
        floorP.startNewSubPath (W * 0.16f, H * 0.68f); floorP.lineTo (W * 0.84f, H * 0.68f); floorP.lineTo (W, H); floorP.lineTo (0, H); floorP.closeSubPath();
        g.setGradientFill (floor);
        g.fillPath (floorP);

        // Abdeckplatte rechts oben, skewY(-14deg)
        {
            const juce::Rectangle<float> plate (W * 0.86f, H * 0.20f, W * 0.07f, H * 0.16f);
            const auto skew = juce::AffineTransform (1, 0, 0, std::tan (juce::degreesToRadians (-14.0f)), 1, 0)
                                  .translated (0, 0);
            const auto t = juce::AffineTransform::translation (-plate.getCentreX(), -plate.getCentreY())
                               .followedBy (skew)
                               .translated (plate.getCentreX(), plate.getCentreY());
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (t);
            auto p = roundRect (plate, 2.0f);
            g.setGradientFill (linear (135, plate, { { 0, rgba (255, 240, 210, 0.35f) }, { 1, rgba (160, 130, 90, 0.25f) } }));
            g.fillPath (p);
            outerRing (g, plate, 2.0f, rgba (0, 0, 0, 0.25f), 1.0f);
        }
    }

    applyTexture (background, scale, { 0, 0, (float) w, (float) h }, grain, Blend::overlay, 0.18f,
                  {}, { 256, 256 });

    // Teller: Schatten (translateZ -8) und Glas in Tellerkoordinaten zeichnen, dann projizieren
    {
        const juce::Rectangle<float> area (-180, -180, 360, 360);
        juce::Image flat (juce::Image::ARGB, juce::roundToInt (area.getWidth() * scale),
                          juce::roundToInt (area.getHeight() * scale), true, juce::SoftwareImageType());
        {
            juce::Graphics g (flat);
            g.addTransform (juce::AffineTransform::translation (-area.getX(), -area.getY()).scaled (scale));
            const auto r = plateRadius + 6.0f;
            fillCirclePx (g, circle ({}, r), {}, { { 0, rgba (0, 0, 0, 0.35f) }, { r * 1.41421f * 0.7f, clear() } });
        }
        warp (flat, area, scale, 0.0f, -8.0f, background, false);

        flat.clear (flat.getBounds());
        {
            juce::Graphics g (flat);
            g.addTransform (juce::AffineTransform::translation (-area.getX(), -area.getY()).scaled (scale));
            const auto disc = circle ({}, plateRadius);
            const auto far = plateRadius * 1.41421f;
            fillCirclePx (g, disc, {}, { { 0, rgba (220, 240, 232, 0.10f) }, { far * 0.86f, rgba (220, 240, 232, 0.05f) },
                                         { far * 0.93f, rgba (190, 230, 215, 0.55f) }, { far * 0.97f, rgba (90, 130, 115, 0.6f) },
                                         { far, rgba (40, 60, 50, 0.5f) } });
            const juce::Rectangle<float> sq (-plateRadius, -plateRadius, plateRadius * 2, plateRadius * 2);
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (disc);
                g.setGradientFill (linear (120, sq, { { 0.30f, clear() }, { 0.42f, rgba (255, 255, 255, 0.18f) }, { 0.54f, clear() } }));
                g.fillRect (sq);
            }
            outerRing (g, sq, plateRadius, rgba (255, 255, 255, 0.25f), 1.0f);
        }
        warp (flat, area, scale, 0.0f, 0.0f, background, false);
    }

    // Russ an der Decke: obere 55 %, nach unten ausgeblendet
    {
        juce::Image::BitmapData d (sootTop, juce::Image::BitmapData::readWrite);
        const auto top = H * 0.55f;
        for (int y = 0; y < sootTop.getHeight(); ++y)
        {
            const auto Y = ((float) y + 0.5f) / scale;
            if (Y >= top) break;
            const auto fade = 1.0f - Y / top;
            for (int x = 0; x < sootTop.getWidth(); ++x)
            {
                const auto X = ((float) x + 0.5f) / scale;
                float t[4];
                soot.sample (X * (float) soot.w / 360.0f, Y * (float) soot.h / 360.0f, t);
                const auto a = t[3] * fade;
                reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y))
                    ->setARGB ((juce::uint8) (a * 255.0f), (juce::uint8) (t[0] * a * 255.0f),
                               (juce::uint8) (t[1] * a * 255.0f), (juce::uint8) (t[2] * a * 255.0f));
            }
        }
    }
}

void Renderer::buildCardBase()
{
    cardBase.clear (cardBase.getBounds());
    juce::Graphics g (cardBase);
    g.addTransform (juce::AffineTransform::scale (scale));

    const juce::Rectangle<float> r (0, 0, cardW, cardH);
    const auto shape = roundRect (r, 3.0f);
    g.setGradientFill (linear (160, r, { { 0, hex ("#fdfbf5") }, { 1, hex ("#e6e0d2") } }));
    g.fillPath (shape);
    g.reduceClipRegion (shape);

    // Eselsohr
    {
        juce::Path ear;
        ear.addTriangle (cardW - 26, 0, cardW - 26, 26, cardW, 26);
        g.setColour (hex ("#cfc7b6"));
        g.fillPath (ear);
    }

    // Notensymbol (24er viewBox auf 42 px)
    {
        const auto s = 42.0f / 24.0f;
        const auto t = juce::AffineTransform::scale (s).translated (14, 16);
        juce::Path stem;
        stem.startNewSubPath (9, 18); stem.lineTo (9, 5); stem.lineTo (21, 3); stem.lineTo (21, 16);
        g.setColour (hex ("#2b2b2b"));
        g.strokePath (stem, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt), t);
        juce::Path dots;
        dots.addEllipse (3, 15, 6, 6);
        dots.addEllipse (15, 13, 6, 6);
        g.fillPath (dots, t);
    }

    // Wellenform
    {
        const int heights[] = { 12, 22, 8, 18, 4, 26, 14, 6, 20, 10, 2, 24, 12, 18, 6, 16, 4, 22, 10, 14, 6, 18, 8, 4 };
        juce::Path wave;
        wave.startNewSubPath (14 + 0, 72 + 15); wave.lineTo (14 + 3, 72 + 15);
        for (int i = 0; i < 24; ++i)
        {
            const auto x = 14.0f + 5.0f + 4.0f * (float) i;
            const auto hh = (float) heights[i];
            wave.startNewSubPath (x, 72 + 15 - hh * 0.5f);
            wave.lineTo (x, 72 + 15 + hh * 0.5f);
        }
        wave.startNewSubPath (14 + 101, 72 + 15); wave.lineTo (14 + 104, 72 + 15);
        g.setColour (hex ("#3a3a3a"));
        g.strokePath (wave, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Pegelbalken (Rinne; der Balken selbst wackelt und kommt je Bild dazu)
    g.setColour (hex ("#d6cfc0"));
    g.fillRoundedRectangle (14, cardH - 36 - 7, cardW - 28, 7, 3.5f);

    // Dateiname
    {
        TextStyle st { fonts::shareTech (11.0f), 0.0f, hex ("#5c5a54") };
        const auto lineH = st.font.getAscent() + st.font.getDescent();
        drawText (g, "mix.wav", st, 14, baselineFor (st.font, cardH - 13 - lineH, lineH));
    }

    // Modus-Symbol unten rechts
    g.setColour (hex ("#2b2b2b"));
    switch (symbol)
    {
        case Symbol::square:   g.fillRect (cardW - 14 - 14 + 1, cardH - 12 - 14 + 1, 12.0f, 12.0f); break;
        case Symbol::triangle:
        {
            juce::Path p; const auto x = cardW - 14 - 15, y = cardH - 12 - 14;
            p.addTriangle (x + 7.5f, y + 1, x + 14, y + 13, x + 1, y + 13);
            g.fillPath (p);
            break;
        }
        case Symbol::circle:   g.fillEllipse (cardW - 14 - 14 + 1, cardH - 12 - 14 + 1, 12, 12); break;
        case Symbol::hexagon:
        {
            juce::Path p; const auto x = cardW - 14 - 15, y = cardH - 12 - 15;
            p.startNewSubPath (x + 7.5f, y + 1); p.lineTo (x + 13.5f, y + 4.25f); p.lineTo (x + 13.5f, y + 10.75f);
            p.lineTo (x + 7.5f, y + 14); p.lineTo (x + 1.5f, y + 10.75f); p.lineTo (x + 1.5f, y + 4.25f); p.closeSubPath();
            g.fillPath (p);
            break;
        }
        case Symbol::bar:      g.fillRect (cardW - 12 - 20, cardH - 15 - 8 + 1, 20.0f, 6.0f); break;
        case Symbol::wave:
        {
            // gefaltete Welle: Zickzack ueber die Kartenecke
            juce::Path p; const auto x = cardW - 12 - 20, y = cardH - 12 - 7;
            p.startNewSubPath (x, y + 4); p.lineTo (x + 4, y - 5); p.lineTo (x + 8, y + 4);
            p.lineTo (x + 12, y - 5); p.lineTo (x + 16, y + 4); p.lineTo (x + 20, y - 5);
            g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
            break;
        }
    }
}

// ═══ Karte je Bild ═════════════════════════════════════════════════════════
namespace
{
struct Layer
{
    juce::Point<float> c;     // Mitte (Kartenpixel) oder Ellipse
    std::vector<Stop> stops;  // in Pixeln (Kreis) bzw. Prozent (Ellipse)
    bool ellipse = false;
};

struct Spot { float x, y, s; };
const Spot spots[] = { { 36, 30, 0.0f }, { 68, 60, 0.16f }, { 28, 76, 0.32f }, { 66, 22, 0.46f }, { 48, 52, 0.6f } };

enum Side { top, right, bottom, left };
struct Bite { float x, y, s, k; Side side; };
const Bite bites[] = { { 42, -8, 0.0f, 64, top }, { 140, 74, 0.12f, 56, right }, { 88, 174, 0.24f, 60, bottom },
                       { -8, 112, 0.36f, 52, left }, { 136, -6, 0.5f, 40, top }, { -6, 20, 0.62f, 38, left } };

struct Edge { float x, y, r; bool big; };

Px over (Px top, Px under)
{
    const auto a = top.a + under.a * (1 - top.a);
    if (a <= 0) return {};
    auto mix = [&] (float t, float u) { return (t * top.a + u * under.a * (1 - top.a)) / a; };
    return { mix (top.r, under.r), mix (top.g, under.g), mix (top.b, under.b), a };
}

Px stackAt (const std::vector<Layer>& layers, float x, float y, juce::Point<float> ellC, juce::Point<float> ellR)
{
    Px acc;
    // CSS: erster Eintrag liegt oben -> von hinten nach vorn mischen
    for (auto it = layers.rbegin(); it != layers.rend(); ++it)
    {
        float d;
        if (it->ellipse)
        {
            const auto dx = (x - ellC.x) / ellR.x, dy = (y - ellC.y) / ellR.y;
            d = std::sqrt (dx * dx + dy * dy) * 100.0f;
        }
        else
            d = it->c.getDistanceFrom ({ x, y });
        acc = over (px (sample (it->stops, d)), acc);
    }
    return acc;
}
}

void Renderer::renderCard (const State& st, const Burn& b)
{
    card.clear (card.getBounds());
    const auto live = st.active ? 1.0f : 0.0f;

    // Umriss: ausgefranstes Polygon (cardClip), j waechst mit dem Brand
    const auto j = b.burn * 6.0f;
    const float poly[][2] = { { 0, j * 0.4f }, { 18, j }, { 36, 0 }, { 55, j * 0.8f }, { 72, j * 0.3f }, { 80, 0 },
                              { 100, 16 + j }, { 100 - j, 38 }, { 100, 60 }, { 100 - j * 0.7f, 82 }, { 100, 100 },
                              { 78, 100 - j }, { 56, 100 }, { 34, 100 - j * 0.8f }, { 14, 100 }, { 0, 100 - j * 0.5f },
                              { j, 70 }, { 0, 48 }, { j * 0.8f, 24 } };
    juce::Path clipPoly;
    for (size_t i = 0; i < std::size (poly); ++i)
    {
        const auto x = poly[i][0] * cardW / 100.0f, y = poly[i][1] * cardH / 100.0f;
        if (i == 0) clipPoly.startNewSubPath (x, y); else clipPoly.lineTo (x, y);
    }
    clipPoly.closeSubPath();

    {
        juce::Graphics g (card);
        g.addTransform (juce::AffineTransform::scale (scale));
        g.reduceClipRegion (clipPoly);
        g.drawImage (cardBase, { 0, 0, cardW, cardH });

        // Pegelbalken: 25 + 65 f Prozent, wackelt (gr-lvl), steht bei Bypass auf 0
        const auto level = st.active ? (25.0f + 65.0f * b.f) / 100.0f : 0.0f;
        if (level > 0)
        {
            const auto wobble = keyframes (st.time, 0.9f, true, 0.0f, { { 0, 0.82f }, { 0.35f, 1.0f }, { 0.6f, 0.7f }, { 1, 0.92f } });
            const juce::Rectangle<float> track (14, cardH - 43, cardW - 28, 7);
            const juce::Rectangle<float> bar (track.getX(), track.getY(), track.getWidth() * level, 7);
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (roundRect (track, 3.5f));
            g.addTransform (juce::AffineTransform::scale (wobble, 1.0f, bar.getX(), bar.getY()));
            g.setGradientFill (linear (90, bar, { { 0, hex ("#3aa65a") }, { 0.7f, hex ("#d8c23a") }, { 1, hex ("#e0502a") } }));
            g.fillRoundedRectangle (bar, 3.5f);
        }
    }

    if (b.heat <= 0.0f && b.burn <= 0.0f)
        return;

    // Lagen wie im Entwurf: Maske, Verkohlung, Glutsaum
    std::vector<Layer> charL, bandL;
    struct Hole { juce::Point<float> c; float r; };
    std::vector<Hole> holes;
    std::vector<Edge> edges;

    for (const auto& sp : spots)
    {
        const auto t = b.burn - sp.s;
        const auto scorch = cl ((t + 0.16f) / 0.16f) * (b.heat > 0 ? 1.0f : 0.0f);
        const juce::Point<float> c (sp.x * cardW / 100.0f, sp.y * cardH / 100.0f);
        if (t > 0)
        {
            const auto hr = 1 + t * 22;
            edges.push_back ({ sp.x * 1.32f, sp.y * 1.66f, hr, false });
            holes.push_back ({ c, hr });
            charL.push_back ({ c, fixStops ({ { hr, hex ("#0c0402") }, { hr + 2.5f, hex ("#1a0803") }, { hr + 5, rgba (70, 30, 8, 0.8f) },
                                              { hr + 9, rgba (120, 62, 18, 0.4f) }, { hr + 14, clear() } }) });
            bandL.push_back ({ c, fixStops ({ { hr, clear() }, { hr + 0.8f, rgba (255, 225, 150, 1) }, { hr + 2.2f, rgba (255, 140, 40, 0.85f) },
                                              { hr + 3.6f, rgba (220, 60, 10, 0.4f) }, { hr + 5.5f, clear() } }) });
        }
        else if (scorch > 0)
        {
            charL.push_back ({ c, fixStops ({ { 0, rgba (60, 25, 6, 0.85f * scorch) }, { 3 + 5 * scorch, rgba (120, 62, 18, 0.45f * scorch) },
                                              { 6 + 10 * scorch, clear() } }) });
            if (scorch > 0.6f)
                bandL.push_back ({ c, fixStops ({ { 0, rgba (255, 170, 80, (scorch - 0.6f) * 2) }, { 2 + 3 * scorch, clear() } }) });
        }
    }

    for (const auto& bt : bites)
    {
        const auto t = cl ((b.burn - bt.s) / (1 - bt.s));
        if (t <= 0)
            continue;
        const auto r = 4 + bt.k * t;
        const juce::Point<float> c (bt.x, bt.y);
        holes.push_back ({ c, r });
        charL.push_back ({ c, fixStops ({ { r, hex ("#0c0402") }, { r + 3, hex ("#1a0803") }, { r + 7, rgba (70, 30, 8, 0.8f) },
                                          { r + 13, rgba (120, 62, 18, 0.4f) }, { r + 20, clear() } }) });
        bandL.push_back ({ c, fixStops ({ { r, clear() }, { r + 0.8f, rgba (255, 225, 150, 1) }, { r + 2.2f, rgba (255, 140, 40, 0.85f) },
                                          { r + 3.6f, rgba (220, 60, 10, 0.4f) }, { r + 5.5f, clear() } }) });
        edges.push_back ({ bt.x, bt.y, r, true });
    }

    // Zum Schluss brennt der Rest von aussen zusammen
    const auto R = b.burn > 0.8f ? 110.0f - (b.burn - 0.8f) * 400.0f : 200.0f;
    const juce::Point<float> ellC (cardW * 0.5f, cardH * 0.52f);
    const auto ellR = ellipseFarthestCorner ({ 0, 0, cardW, cardH }, ellC);
    if (R < 100)
    {
        Layer ch; ch.ellipse = true;
        ch.stops = fixStops ({ { R - 30, rgba (120, 60, 15, 0) }, { R - 20, rgba (120, 62, 18, 0.45f) }, { R - 14, rgba (70, 30, 8, 0.85f) },
                               { R - 11, hex ("#2a1006") }, { R - 4, hex ("#120603") }, { R, hex ("#0c0402") } });
        charL.push_back (ch);
        Layer bd; bd.ellipse = true;
        bd.stops = fixStops ({ { R - 4, clear() }, { R - 2.6f, rgba (255, 120, 30, 0.7f) }, { R - 1.6f, rgba (255, 225, 150, 1) },
                               { R - 0.6f, rgba (255, 110, 25, 0.8f) }, { R + 1, clear() } });
        bandL.push_back (bd);
    }

    const auto brownA = cl (b.heat * 0.9f);
    const auto blotchA = cl (b.heat * 0.35f + b.burn * 0.3f);
    const auto pulse = keyframes (st.time, 2.6f, true, 0.0f, { { 0, 0.55f }, { 0.4f, 1.0f }, { 0.7f, 0.7f }, { 1, 0.9f } });
    const auto bandA = (b.heat > 0.6f && ! b.gone ? (0.55f + 0.45f * live) : 0.0f) * pulse;
    const auto brown = fixStops ({ { 40, rgba (210, 160, 90, 0) }, { 82, rgba (190, 120, 50, 0.55f) }, { 100, rgba (130, 65, 20, 0.85f) } });

    juce::Image::BitmapData d (card, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < card.getHeight(); ++y)
    {
        for (int x = 0; x < card.getWidth(); ++x)
        {
            auto* p = reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y));
            const auto alpha = p->getAlpha();
            if (alpha == 0)
                continue;

            const auto X = ((float) x + 0.5f) / scale, Y = ((float) y + 0.5f) / scale;
            const auto af = (float) alpha / 255.0f;
            float c[3] = { p->getRed() / 255.0f / af, p->getGreen() / 255.0f / af, p->getBlue() / 255.0f / af };

            // Maske: Loecher, Buchten, Restbrand
            float mask = 1.0f;
            for (const auto& hole : holes)
                mask *= cl (hole.c.getDistanceFrom ({ X, Y }) - hole.r);
            const auto dxe = (X - ellC.x) / ellR.x, dye = (Y - ellC.y) / ellR.y;
            const auto dPct = std::sqrt (dxe * dxe + dye * dye) * 100.0f;
            if (R < 100)
                mask *= cl ((R + 2 - dPct) / 3.0f);
            if (mask <= 0.0f)
            {
                p->setARGB (0, 0, 0, 0);
                continue;
            }

            // Braeunen vom Rand (multiply)
            if (brownA > 0)
            {
                const auto bc = sample (brown, dPct);
                const auto k = bc.getFloatAlpha() * brownA;
                const float s[3] = { bc.getFloatRed(), bc.getFloatGreen(), bc.getFloatBlue() };
                for (int i = 0; i < 3; ++i) c[i] = c[i] * (1 - k) + c[i] * s[i] * k;
            }
            // Russflecken (multiply)
            if (blotchA > 0)
            {
                float t[4];
                soot.sample (X * (float) soot.w / 180.0f, Y * (float) soot.h / 180.0f, t);
                const auto k = t[3] * blotchA;
                for (int i = 0; i < 3; ++i) c[i] = c[i] * (1 - k) + c[i] * t[i] * k;
            }
            // Verkohlung (normal)
            if (! charL.empty())
            {
                const auto ch = stackAt (charL, X, Y, ellC, ellR);
                const float s[3] = { ch.r, ch.g, ch.b };
                for (int i = 0; i < 3; ++i) c[i] = c[i] * (1 - ch.a) + s[i] * ch.a;
            }
            // Glutsaum (screen, pulsiert)
            if (bandA > 0 && ! bandL.empty())
            {
                const auto bd = stackAt (bandL, X, Y, ellC, ellR);
                const auto k = bd.a * bandA;
                const float s[3] = { bd.r, bd.g, bd.b };
                for (int i = 0; i < 3; ++i) c[i] = c[i] * (1 - k) + (c[i] + s[i] - c[i] * s[i]) * k;
            }

            const auto na = af * mask;
            p->setARGB ((juce::uint8) (na * 255.0f + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, c[0] * na * 255.0f + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, c[1] * na * 255.0f + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, c[2] * na * 255.0f + 0.5f));
        }
    }
}

void Renderer::renderPlateLayer (const State& st, const Burn& b)
{
    plateLayer.clear (plateLayer.getBounds());
    juce::Graphics g (plateLayer);
    g.addTransform (juce::AffineTransform::translation (-layerArea.getX(), -layerArea.getY()).scaled (scale));

    // Asche: 6 Flocken und 3 Glutpunkte im 150 x 170-Kasten um die Tellermitte
    if (b.ash > 0)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::translation (-75, -85));
        g.beginTransparencyLayer (b.ash);

        struct Flake { float l, t, w, h; std::vector<std::pair<float, float>> poly; };
        const Flake flakes[] = {
            { 30, 34, 58, 44, { { 8, 20 }, { 40, 0 }, { 78, 10 }, { 100, 46 }, { 84, 88 }, { 46, 100 }, { 12, 78 }, { 0, 44 } } },
            { 78, 62, 46, 52, { { 20, 0 }, { 70, 8 }, { 100, 40 }, { 88, 92 }, { 40, 100 }, { 4, 70 }, { 10, 30 } } },
            { 40, 92, 40, 34, { { 0, 30 }, { 36, 0 }, { 90, 14 }, { 100, 60 }, { 62, 100 }, { 14, 86 } } },
            { 96, 30, 24, 20, { { 0, 40 }, { 50, 0 }, { 100, 30 }, { 80, 100 }, { 20, 90 } } },
            { 62, 126, 22, 16, { { 10, 0 }, { 90, 20 }, { 100, 80 }, { 30, 100 }, { 0, 60 } } },
            { 18, 70, 18, 22, { { 30, 0 }, { 100, 30 }, { 70, 100 }, { 0, 70 } } } };

        for (const auto& fl : flakes)
        {
            juce::Path p;
            for (size_t i = 0; i < fl.poly.size(); ++i)
            {
                const auto x = fl.l + fl.poly[i].first * fl.w / 100.0f, y = fl.t + fl.poly[i].second * fl.h / 100.0f;
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            p.closeSubPath();
            const juce::Rectangle<float> box (fl.l, fl.t, fl.w, fl.h);
            const juce::Point<float> c (box.getX() + box.getWidth() * 0.4f, box.getY() + box.getHeight() * 0.4f);
            fillEllipse (g, p, c, ellipseFarthestCorner (box, c), { { 0, hex ("#3a3532") }, { 0.7f, hex ("#1a1715") } });
            g.setColour (rgba (150, 140, 130, 0.35f));
            g.strokePath (p, juce::PathStrokeType (0.8f));
        }

        const struct { float x, y, size, delay; } embers[] = { { 58, 52, 3, 0 }, { 98, 84, 3, -0.8f }, { 56, 104, 2, -1.4f } };
        for (const auto& e : embers)
        {
            const auto a = keyframes (st.time, 2.2f, true, e.delay, { { 0, 0.25f }, { 1, 0.9f } });
            const juce::Point<float> c (e.x + e.size * 0.5f, e.y + e.size * 0.5f);
            fillCirclePx (g, circle (c, e.size * 0.5f + 5), c,
                          { { 0, rgba (255, 90, 20, 0.8f * a) }, { e.size * 0.5f + 1, rgba (255, 90, 20, 0.8f * a) }, { e.size * 0.5f + 5, clear() } });
            g.setColour (hex ("#ff6a1a").withAlpha (a));
            g.fillEllipse (c.x - e.size * 0.5f, c.y - e.size * 0.5f, e.size, e.size);
        }
        g.endTransparencyLayer();
    }

    if (! b.gone)
        g.drawImage (card, { -cardW * 0.5f, -cardH * 0.5f, cardW, cardH });
}

// ═══ Bild ══════════════════════════════════════════════════════════════════
void Renderer::render (juce::Graphics& g, const State& st)
{
    const auto b = Burn::from (st.preGainDb);
    const auto live = st.active ? 1.0f : 0.0f;
    const auto W = (float) w, H = (float) h;
    const juce::Rectangle<float> box (0, 0, W, H);

    g.drawImage (background, box);

    const auto sootA = cl (b.burn * 0.35f + b.ash * 0.15f);
    if (sootA > 0)
    {
        g.setOpacity (sootA);
        g.drawImage (sootTop, box);
        g.setOpacity (1.0f);
    }

    // Karte + Asche flach auf dem Teller, mitdrehend
    renderCard (st, b);
    renderPlateLayer (st, b);
    warp (plateLayer, layerArea, scale, st.spinDeg, 0.0f, warped, true);
    g.drawImage (warped, box);

    const auto rot = juce::degreesToRadians (st.spinDeg);
    const auto rc = std::cos (rot), rs = std::sin (rot);
    auto toPlate = [&] (float cx, float cy) // Kartenpixel -> Tellerkoordinaten
    {
        const auto x = cx - cardW * 0.5f, y = cy - cardH * 0.5f;
        return juce::Point<float> (x * rc - y * rs, x * rs + y * rc);
    };
    auto proj3 = [&] (float cx, float cy, float hh)
    {
        const auto p = toPlate (cx, cy);
        return project (p.x, p.y, hh);
    };

    if (! b.gone && b.burn > 0)
    {
        // Hochgebogene Lappen an den Buchten
        const auto pulse = keyframes (st.time, 2.6f, true, 0.0f, { { 0, 0.55f }, { 0.4f, 1.0f }, { 0.7f, 0.7f }, { 1, 0.9f } });
        for (const auto& bt : bites)
        {
            const auto t = cl ((b.burn - bt.s) / (1 - bt.s));
            if (t <= 0) continue;
            const auto r = 4 + bt.k * t;
            if (r < 10) continue;

            const auto ang = juce::degreesToRadians (30.0f + 55.0f * t);
            const auto longL = juce::jmin (r * 1.15f, 70.0f), shortL = juce::jmax (6.0f, r * 0.45f);
            const auto lift = shortL * std::sin (ang), reach = shortL * std::cos (ang);

            juce::Point<float> h0, h1, dir;   // Scharnier und Richtung nach aussen (Kartenebene)
            switch (bt.side)
            {
                case top:    h0 = { bt.x - longL / 2, bt.y + r }; h1 = { bt.x + longL / 2, bt.y + r }; dir = { 0, -1 }; break;
                case bottom: h0 = { bt.x - longL / 2, bt.y - r }; h1 = { bt.x + longL / 2, bt.y - r }; dir = { 0, 1 }; break;
                case right:  h0 = { bt.x - r, bt.y - longL / 2 }; h1 = { bt.x - r, bt.y + longL / 2 }; dir = { 1, 0 }; break;
                case left:   h0 = { bt.x + r, bt.y - longL / 2 }; h1 = { bt.x + r, bt.y + longL / 2 }; dir = { -1, 0 }; break;
            }
            const auto f0 = h0 + dir * reach, f1 = h1 + dir * reach;

            const auto a0 = proj3 (h0.x, h0.y, 0), a1 = proj3 (h1.x, h1.y, 0);
            const auto b1 = proj3 (f1.x, f1.y, lift), b0 = proj3 (f0.x, f0.y, lift);
            // leicht gerundete Spitze: Mitte der freien Kante etwas weiter
            const auto fm = (f0 + f1) * 0.5f + dir * (reach * 0.12f);
            const auto bm = proj3 (fm.x, fm.y, lift * 1.06f);

            juce::Path p;
            p.startNewSubPath (a0);
            p.lineTo (a1);
            p.quadraticTo (b1 + (a1 - b1) * 0.05f, b1);
            p.quadraticTo (bm, b0);
            p.quadraticTo (b0 + (a0 - b0) * 0.05f, a0);
            p.closeSubPath();

            const auto hm = (a0 + a1) * 0.5f;
            glowPath (g, p, rgba (255, 120, 30, 0.55f * pulse), 5.0f);
            juce::ColourGradient grad (hex ("#4a2410"), hm, hex ("#0c0402"), bm, false);
            grad.addColour (0.45, hex ("#1e0c04"));
            g.setGradientFill (grad);
            g.fillPath (p);
            g.setColour (rgba (255, 170, 80, 0.55f * pulse));
            g.strokePath (p, juce::PathStrokeType (0.9f));
        }

        // Flammen auf den Glutkanten
        const auto fa = live * cl (b.mid * 1.3f) * (b.gone ? 0.0f : 1.0f);
        if (fa > 0)
        {
            std::vector<Edge> edges;
            for (const auto& sp : spots)
            {
                const auto t = b.burn - sp.s;
                if (t > 0) edges.push_back ({ sp.x * 1.32f, sp.y * 1.66f, 1 + t * 22, false });
            }
            for (const auto& bt : bites)
            {
                const auto t = cl ((b.burn - bt.s) / (1 - bt.s));
                if (t > 0) edges.push_back ({ bt.x, bt.y, 4 + bt.k * t, true });
            }

            int k = 0, count = 0;
            for (const auto& e : edges)
            {
                if (e.r < 4) continue;
                const auto a0 = std::atan2 (83 - e.y, 66 - e.x);
                std::vector<float> offs;
                if (e.big) offs = e.r > 18 ? std::vector<float> { -0.45f, 0, 0.45f } : std::vector<float> { 0 };
                else offs = { e.x < 66 ? juce::MathConstants<float>::pi : 0.0f };

                for (auto o : offs)
                {
                    const auto a = e.big ? a0 + o : ((k % 2) ? a0 + juce::MathConstants<float>::pi * 0.6f
                                                             : a0 - juce::MathConstants<float>::pi * 0.6f);
                    const auto fx = e.x + std::cos (a) * (e.r + 1.5f), fy = e.y + std::sin (a) * (e.r + 1.5f);
                    if (fx < 2 || fx > 130 || fy < 2 || fy > 164 || count >= 12)
                        continue;
                    const auto hgt = (e.big ? 9 + 20 * b.mid : 6 + 10 * b.mid) * (o == 0 ? 1.0f : 0.7f)
                                     * (0.85f + 0.3f * (float) ((k * 37) % 10) / 10.0f);
                    const auto wdt = e.big ? 8 + 3 * b.mid : 5 + 2 * b.mid;
                    const auto d1 = -std::fmod ((float) k * 0.27f, 0.7f), d2 = -std::fmod ((float) k * 0.41f + 0.2f, 0.7f);

                    // zwei gekreuzte Flaechen, aufrecht auf dem Teller
                    for (int plane = 0; plane < 2; ++plane)
                    {
                        const auto delay = plane == 0 ? d1 : d2;
                        const auto sx = keyframes (st.time, 0.7f, true, delay, { { 0, 1.0f }, { 0.3f, 0.85f }, { 0.6f, 1.05f }, { 1, 0.9f } });
                        const auto sy = keyframes (st.time, 0.7f, true, delay, { { 0, 1.0f }, { 0.3f, 1.15f }, { 0.6f, 0.8f }, { 1, 1.05f } });
                        const auto sk = keyframes (st.time, 0.7f, true, delay, { { 0, 0.0f }, { 0.3f, 5.0f }, { 0.6f, -4.0f }, { 1, 2.0f } });
                        const auto op = keyframes (st.time, 0.7f, true, delay, { { 0, 0.85f }, { 0.3f, 1.0f }, { 0.6f, 0.7f }, { 1, 0.95f } });

                        const juce::Point<float> axis = plane == 0 ? juce::Point<float> (1, 0) : juce::Point<float> (0, 1);
                        const auto half = wdt * 0.5f * sx;
                        const auto hh = hgt * sy;
                        const auto lean = std::tan (juce::degreesToRadians (sk)) * hh;

                        const auto pl = proj3 (fx - axis.x * half, fy - axis.y * half, 0);
                        const auto pr = proj3 (fx + axis.x * half, fy + axis.y * half, 0);
                        const auto foot = proj3 (fx, fy, 0);
                        const auto tipBase = proj3 (fx, fy, hh);
                        const auto tip = tipBase + juce::Point<float> (lean * (pr.x - pl.x) / juce::jmax (0.001f, 2 * half) , 0);
                        // Breite auf dem Bildschirm, mindestens etwas, damit eine Flaeche von der Seite nicht verschwindet
                        auto side = (pr - pl) * 0.5f;
                        if (side.getDistanceFromOrigin() < wdt * 0.12f)
                            side = juce::Point<float> (wdt * 0.12f, 0);

                        juce::Path fl;
                        fl.startNewSubPath (foot - side * 0.9f);
                        fl.cubicTo (foot - side * 1.05f + (tip - foot) * 0.45f, tip - side * 0.35f + (foot - tip) * 0.2f, tip);
                        fl.cubicTo (tip + side * 0.35f + (foot - tip) * 0.2f, foot + side * 1.05f + (tip - foot) * 0.45f, foot + side * 0.9f);
                        fl.quadraticTo (foot + (foot - tip) * 0.08f, foot - side * 0.9f);
                        fl.closeSubPath();

                        juce::ColourGradient grad (rgba (130, 160, 255, 0.45f), foot, rgba (200, 40, 0, 0), tip, false);
                        grad.addColour (0.12, hex ("#fff3c4"));
                        grad.addColour (0.32, hex ("#ffc24a"));
                        grad.addColour (0.58, rgba (255, 110, 20, 0.7f));
                        grad.addColour (0.95, rgba (255, 90, 10, 0.05f));
                        g.setGradientFill (grad);
                        g.setOpacity (fa * op);
                        g.fillPath (fl);
                        g.setOpacity (1.0f);
                    }
                    ++k; ++count;
                }
            }
        }
    }

    // Rauch
    const auto smokeA = (b.heat * 0.18f + b.mid * 0.4f + b.ash * 0.12f) * (st.active ? 1.0f : 0.3f);
    if (smokeA > 0.005f)
    {
        const struct { float l, t, w, h, delay; } puffs[] = { { 0.40f, 0.30f, 0.14f, 0.34f, 0 }, { 0.47f, 0.14f, 0.16f, 0.36f, -3 },
                                                             { 0.43f, 0.04f, 0.22f, 0.30f, -5 } };
        for (const auto& pf : puffs)
        {
            const auto m = keyframes (st.time, 7.0f, true, pf.delay, { { 0, 0.0f }, { 1, 1.0f } });
            const juce::Rectangle<float> r (pf.l * W + 10 * m, pf.t * H - 22 * m, pf.w * W, pf.h * H);
            const auto sc = 1.0f + 0.25f * m;
            const auto c = r.getCentre();
            const juce::Point<float> radii (r.getWidth() * 0.5f * 1.414f * sc, r.getHeight() * 0.5f * 1.414f * sc);
            juce::Path area;
            area.addRectangle (r.withSizeKeepingCentre (r.getWidth() * sc + 30, r.getHeight() * sc + 30));
            fillEllipse (g, area, c, radii, { { 0, rgba (120, 112, 105, 0.45f) }, { 0.5f, rgba (120, 112, 105, 0.25f) },
                                              { 0.8f, rgba (120, 112, 105, 0.05f) }, { 0.95f, clear() } }, smokeA);
        }
    }

    // Glutschein, Innenlicht, Abdunkeln bei Bypass
    const auto tintA = (b.heat * 0.1f + b.mid * 0.28f + b.ash * 0.06f) * live;
    juce::Path all;
    all.addRectangle (box);
    if (tintA > 0.005f)
    {
        const juce::Point<float> c (W * 0.5f, H * 0.74f);
        fillEllipse (g, all, c, ellipseFarthestCorner (box, c), { { 0, rgba (255, 140, 50, 0.5f) }, { 0.45f, clear() } }, tintA);
    }
    if (st.active)
    {
        const juce::Point<float> c (W * 0.5f, 0);
        fillEllipse (g, all, c, ellipseFarthestCorner (box, c), { { 0, rgba (255, 244, 220, 0.42f) }, { 0.62f, clear() } });
    }
    else
    {
        g.setColour (rgba (0, 0, 0, 0.55f));
        g.fillRect (box);
    }
}
}
