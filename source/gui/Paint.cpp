#include "Paint.h"

namespace paint
{
Colour hex (const char* text)
{
    auto s = juce::String (text).trimCharactersAtStart ("#");
    if (s.length() == 3)
        s = juce::String::charToString (s[0]) + s[0] + s[1] + s[1] + s[2] + s[2];
    return Colour ((juce::uint32) (0xff000000u | (juce::uint32) s.getHexValue32()));
}

std::vector<Stop> fixStops (std::initializer_list<Stop> list)
{
    std::vector<Stop> stops (list);

    for (size_t i = 0; i < stops.size(); ++i)
    {
        if (stops[i].colour.getAlpha() != 0)
            continue;

        // naechsten gedeckten Nachbarn suchen, Farbton uebernehmen
        for (size_t d = 1; d < stops.size(); ++d)
        {
            if (i + d < stops.size() && stops[i + d].colour.getAlpha() != 0)
            { stops[i].colour = stops[i + d].colour.withAlpha (0.0f); break; }
            if (i >= d && stops[i - d].colour.getAlpha() != 0)
            { stops[i].colour = stops[i - d].colour.withAlpha (0.0f); break; }
        }
    }

    // CSS: ein Stopp kleiner als sein Vorgaenger wird auf diesen angehoben
    for (size_t i = 1; i < stops.size(); ++i)
        stops[i].pos = juce::jmax (stops[i].pos, stops[i - 1].pos);

    return stops;
}

Colour sample (const std::vector<Stop>& stops, float t)
{
    if (stops.empty())
        return {};
    if (t <= stops.front().pos)
        return stops.front().colour;
    if (t >= stops.back().pos)
        return stops.back().colour;

    for (size_t i = 1; i < stops.size(); ++i)
    {
        if (t <= stops[i].pos)
        {
            const auto& a = stops[i - 1];
            const auto& b = stops[i];
            const auto span = b.pos - a.pos;
            const auto k = span <= 0.0f ? 1.0f : (t - a.pos) / span;
            // vormultipliziert mischen wie CSS
            const auto aa = a.colour.getFloatAlpha(), ba = b.colour.getFloatAlpha();
            const auto alpha = aa + (ba - aa) * k;
            if (alpha <= 0.0f)
                return a.colour.withAlpha (0.0f);
            auto mix = [&] (float ac, float bc) { return (ac * aa + (bc * ba - ac * aa) * k) / alpha; };
            return Colour::fromFloatRGBA (mix (a.colour.getFloatRed(),   b.colour.getFloatRed()),
                                          mix (a.colour.getFloatGreen(), b.colour.getFloatGreen()),
                                          mix (a.colour.getFloatBlue(),  b.colour.getFloatBlue()),
                                          alpha);
        }
    }
    return stops.back().colour;
}

namespace
{
juce::ColourGradient buildLinear (float angle, Rectangle<float> box, const std::vector<Stop>& stops, float scaleToUnit)
{
    const auto a = juce::degreesToRadians (angle);
    const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
    const auto len = std::abs (box.getWidth() * std::sin (a)) + std::abs (box.getHeight() * std::cos (a));
    const auto c = box.getCentre();
    const auto p0 = c - dir * (len * 0.5f);
    const auto p1 = c + dir * (len * 0.5f);

    juce::ColourGradient grad;
    grad.point1 = p0;
    grad.point2 = p1;
    grad.isRadial = false;

    const auto unit = scaleToUnit > 0.0f ? scaleToUnit : len;

    // Verlauf in feinen Schritten nachbilden, damit die Mischung vormultipliziert bleibt
    std::vector<Stop> st;
    for (auto s : stops) st.push_back ({ s.pos / unit, s.colour });

    const int n = 48;
    for (int i = 0; i <= n; ++i)
    {
        const auto t = (float) i / (float) n;
        grad.addColour (t, sample (st, t));
    }
    for (auto& s : st)
        if (s.pos > 0.0f && s.pos < 1.0f)
            grad.addColour (s.pos, sample (st, s.pos));
    return grad;
}
}

juce::ColourGradient linear (float angle, Rectangle<float> box, std::initializer_list<Stop> stops)
{
    return buildLinear (angle, box, fixStops (stops), 1.0f);
}

juce::ColourGradient linearPx (float angle, Rectangle<float> box, std::initializer_list<Stop> stops)
{
    return buildLinear (angle, box, fixStops (stops), -1.0f);
}

juce::Point<float> ellipseFarthestCorner (Rectangle<float> box, juce::Point<float> c)
{
    const auto left = c.x - box.getX(), right = box.getRight() - c.x;
    const auto top = c.y - box.getY(), bottom = box.getBottom() - c.y;
    const auto cx = juce::jmin (left, right);
    const auto cy = juce::jmin (top, bottom);
    const auto fx = juce::jmax (left, right), fy = juce::jmax (top, bottom);
    // Mitte auf dem Rand: closest-side waere null. Dann das Seitenverhaeltnis des Kastens nehmen.
    const auto ratio = (cx < 0.5f || cy < 0.5f) ? box.getHeight() / juce::jmax (1.0f, box.getWidth()) : cy / cx;
    const auto rx = std::sqrt (fx * fx + (fy / ratio) * (fy / ratio));
    return { rx, rx * ratio };
}

float circleFarthestCorner (Rectangle<float> box, juce::Point<float> c)
{
    const auto fx = juce::jmax (c.x - box.getX(), box.getRight() - c.x);
    const auto fy = juce::jmax (c.y - box.getY(), box.getBottom() - c.y);
    return std::sqrt (fx * fx + fy * fy);
}

void fillEllipse (juce::Graphics& g, const juce::Path& area, juce::Point<float> c,
                  juce::Point<float> radii, std::initializer_list<Stop> list, float opacity)
{
    if (radii.x <= 0.0f || radii.y <= 0.0f)
        return;

    const auto stops = fixStops (list);
    juce::Graphics::ScopedSaveState s (g);
    g.reduceClipRegion (area);
    g.setOpacity (opacity);

    juce::ColourGradient grad;
    grad.isRadial = true;
    grad.point1 = c;
    grad.point2 = c + juce::Point<float> (radii.x, 0.0f);
    const int n = 48;
    for (int i = 0; i <= n; ++i)
    {
        const auto t = (float) i / (float) n;
        grad.addColour (t, sample (stops, t));
    }
    for (auto& st : stops)
        if (st.pos > 0.0f && st.pos < 1.0f)
            grad.addColour (st.pos, sample (stops, st.pos));

    g.addTransform (juce::AffineTransform::scale (1.0f, radii.y / radii.x, c.x, c.y));
    g.setGradientFill (grad);
    g.fillRect (area.getBounds().getUnion ({ c.x - radii.x, c.y - radii.x, radii.x * 2, radii.x * 2 })
                    .expanded (area.getBounds().getHeight() * (radii.x / radii.y) + 10.0f));
}

void fillCirclePx (juce::Graphics& g, const juce::Path& area, juce::Point<float> c,
                   std::initializer_list<Stop> stopsPx, float opacity)
{
    float maxPos = 1.0f;
    for (auto& s : stopsPx) maxPos = juce::jmax (maxPos, s.pos);

    std::vector<Stop> st;
    for (auto s : fixStops (stopsPx)) st.push_back ({ s.pos / maxPos, s.colour });

    juce::Graphics::ScopedSaveState s (g);
    g.reduceClipRegion (area);
    g.setOpacity (opacity);

    juce::ColourGradient grad;
    grad.isRadial = true;
    grad.point1 = c;
    grad.point2 = c + juce::Point<float> (maxPos, 0.0f);
    const int n = 64;
    for (int i = 0; i <= n; ++i)
        grad.addColour ((float) i / (float) n, sample (st, (float) i / (float) n));
    for (auto& sp : st)
        if (sp.pos > 0.0f && sp.pos < 1.0f)
            grad.addColour (sp.pos, sample (st, sp.pos));
    g.setGradientFill (grad);
    g.fillPath (area);
}

juce::Path roundRect (Rectangle<float> r, float radius)
{
    juce::Path p;
    p.addRoundedRectangle (r, juce::jmin (radius, r.getWidth() * 0.5f, r.getHeight() * 0.5f));
    return p;
}

juce::Path circle (juce::Point<float> c, float radius)
{
    juce::Path p;
    p.addEllipse (c.x - radius, c.y - radius, radius * 2, radius * 2);
    return p;
}

// ── Pixelarbeit ─────────────────────────────────────────────────────────────

void shade (juce::Image& image, float scale, Rectangle<float> area,
            const std::function<Px (float, float)>& fn, bool supersample)
{
    const auto pixels = (area * scale).getSmallestIntegerContainer()
                            .getIntersection (image.getBounds());
    if (pixels.isEmpty())
        return;

    juce::Image::BitmapData data (image, pixels.getX(), pixels.getY(), pixels.getWidth(), pixels.getHeight(),
                                  juce::Image::BitmapData::readWrite);

    const float offs2[4][2] = { { 0.25f, 0.25f }, { 0.75f, 0.25f }, { 0.25f, 0.75f }, { 0.75f, 0.75f } };
    const float offs1[1][2] = { { 0.5f, 0.5f } };
    const int n = supersample ? 4 : 1;

    for (int y = 0; y < pixels.getHeight(); ++y)
    {
        for (int x = 0; x < pixels.getWidth(); ++x)
        {
            float r = 0, gg = 0, b = 0, a = 0;
            for (int i = 0; i < n; ++i)
            {
                const auto* o = supersample ? offs2[i] : offs1[i];
                const auto c = fn (((float) (pixels.getX() + x) + o[0]) / scale,
                                   ((float) (pixels.getY() + y) + o[1]) / scale);
                r += c.r * c.a; gg += c.g * c.a; b += c.b * c.a; a += c.a;
            }
            r /= (float) n; gg /= (float) n; b /= (float) n; a /= (float) n;
            if (a <= 0.0f)
                continue;

            auto* p = reinterpret_cast<juce::PixelARGB*> (data.getPixelPointer (x, y));
            const auto inv = 1.0f - a;
            const auto nr = r * 255.0f + (float) p->getRed()   * inv;
            const auto ng = gg * 255.0f + (float) p->getGreen() * inv;
            const auto nb = b * 255.0f + (float) p->getBlue()  * inv;
            const auto na = a * 255.0f + (float) p->getAlpha() * inv;
            p->setARGB ((juce::uint8) juce::jlimit (0.0f, 255.0f, na + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, nr + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, ng + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, nb + 0.5f));
        }
    }
}

float conicAngle (float dx, float dy)
{
    auto a = juce::radiansToDegrees (std::atan2 (dx, -dy));
    if (a < 0.0f) a += 360.0f;
    return a;
}

Colour conic (const std::vector<Stop>& stops, float angle, bool repeating)
{
    if (repeating && ! stops.empty())
    {
        const auto period = stops.back().pos - stops.front().pos;
        if (period > 0.0f)
        {
            angle = std::fmod (angle - stops.front().pos, period);
            if (angle < 0.0f) angle += period;
            angle += stops.front().pos;
        }
    }
    else if (! stops.empty() && stops.back().pos < 360.0f)
    {
        // nicht wiederholend: CSS setzt fehlende Endposition auf 360
    }
    return sample (stops, angle);
}

Texture Texture::fromImage (const juce::Image& img)
{
    Texture t;
    if (! img.isValid())
        return t;
    t.w = img.getWidth();
    t.h = img.getHeight();
    t.rgba.resize ((size_t) (t.w * t.h * 4));
    const auto argb = img.convertedToFormat (juce::Image::ARGB);
    juce::Image::BitmapData d (argb, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < t.h; ++y)
        for (int x = 0; x < t.w; ++x)
        {
            const auto c = d.getPixelColour (x, y);
            auto* o = &t.rgba[(size_t) ((y * t.w + x) * 4)];
            o[0] = c.getFloatRed(); o[1] = c.getFloatGreen(); o[2] = c.getFloatBlue(); o[3] = c.getFloatAlpha();
        }
    return t;
}

void Texture::sample (float u, float v, float* out) const
{
    u = std::fmod (u, (float) w); if (u < 0) u += (float) w;
    v = std::fmod (v, (float) h); if (v < 0) v += (float) h;
    u -= 0.5f; v -= 0.5f;
    const auto x0f = std::floor (u), y0f = std::floor (v);
    const auto fx = u - x0f, fy = v - y0f;
    auto wrap = [] (int i, int n) { i %= n; return i < 0 ? i + n : i; };
    const int x0 = wrap ((int) x0f, w), x1 = wrap ((int) x0f + 1, w);
    const int y0 = wrap ((int) y0f, h), y1 = wrap ((int) y0f + 1, h);
    const auto* a = &rgba[(size_t) ((y0 * w + x0) * 4)];
    const auto* b = &rgba[(size_t) ((y0 * w + x1) * 4)];
    const auto* c = &rgba[(size_t) ((y1 * w + x0) * 4)];
    const auto* d = &rgba[(size_t) ((y1 * w + x1) * 4)];
    for (int i = 0; i < 4; ++i)
        out[i] = (a[i] * (1 - fx) + b[i] * fx) * (1 - fy) + (c[i] * (1 - fx) + d[i] * fx) * fy;
}

namespace
{
inline float blendChannel (Blend mode, float cb, float cs)
{
    switch (mode)
    {
        case Blend::normal:   return cs;
        case Blend::multiply: return cb * cs;
        case Blend::screen:   return cb + cs - cb * cs;
        case Blend::overlay:  return cb <= 0.5f ? 2.0f * cb * cs : 1.0f - 2.0f * (1.0f - cb) * (1.0f - cs);
        case Blend::softLight:
        {
            if (cs <= 0.5f)
                return cb - (1.0f - 2.0f * cs) * cb * (1.0f - cb);
            const auto dd = cb <= 0.25f ? ((16.0f * cb - 12.0f) * cb + 4.0f) * cb : std::sqrt (cb);
            return cb + (2.0f * cs - 1.0f) * (dd - cb);
        }
    }
    return cs;
}

template <typename Fn>
void forEachCovered (juce::Image& image, float scale, Rectangle<float> area, Fn&& fn)
{
    const auto pixels = (area * scale).getSmallestIntegerContainer().getIntersection (image.getBounds());
    if (pixels.isEmpty())
        return;

    juce::Image::BitmapData data (image, pixels.getX(), pixels.getY(), pixels.getWidth(), pixels.getHeight(),
                                  juce::Image::BitmapData::readWrite);

    for (int y = 0; y < pixels.getHeight(); ++y)
        for (int x = 0; x < pixels.getWidth(); ++x)
        {
            auto* p = reinterpret_cast<juce::PixelARGB*> (data.getPixelPointer (x, y));
            const auto alpha = p->getAlpha();
            if (alpha == 0)
                continue;
            const auto af = (float) alpha / 255.0f;
            float c[3] = { (float) p->getRed() / 255.0f / af, (float) p->getGreen() / 255.0f / af,
                           (float) p->getBlue() / 255.0f / af };
            fn (((float) (pixels.getX() + x) + 0.5f) / scale, ((float) (pixels.getY() + y) + 0.5f) / scale, c);
            p->setARGB (alpha,
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, c[0] * af * 255.0f + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, c[1] * af * 255.0f + 0.5f),
                        (juce::uint8) juce::jlimit (0.0f, 255.0f, c[2] * af * 255.0f + 0.5f));
        }
}
}

void applyTexture (juce::Image& image, float scale, Rectangle<float> area, const Texture& tex,
                   Blend mode, float opacity, juce::Point<float> origin, juce::Point<float> tile,
                   juce::Point<float> offset, const std::function<float (float, float)>& mask)
{
    if (tex.w == 0 || opacity <= 0.0f)
        return;

    const auto sx = (float) tex.w / tile.x, sy = (float) tex.h / tile.y;

    forEachCovered (image, scale, area, [&] (float x, float y, float* c)
    {
        float t[4];
        tex.sample ((x - origin.x - offset.x) * sx, (y - origin.y - offset.y) * sy, t);
        auto k = opacity * t[3];
        if (mask) k *= mask (x, y);
        if (k <= 0.0f)
            return;
        for (int i = 0; i < 3; ++i)
            c[i] = c[i] * (1.0f - k) + blendChannel (mode, c[i], t[i]) * k;
    });
}

void blendColour (juce::Image& image, float scale, Rectangle<float> area, Blend mode,
                  const std::function<Px (float, float)>& fn)
{
    forEachCovered (image, scale, area, [&] (float x, float y, float* c)
    {
        const auto s = fn (x, y);
        if (s.a <= 0.0f)
            return;
        const float src[3] = { s.r, s.g, s.b };
        for (int i = 0; i < 3; ++i)
            c[i] = c[i] * (1.0f - s.a) + blendChannel (mode, c[i], src[i]) * s.a;
    });
}

// ── Schatten ────────────────────────────────────────────────────────────────

void dropShadow (juce::Graphics& g, const juce::Path& shape, Colour colour, float blur, juce::Point<float> offset)
{
    // CSS-Unschaerfe = 2 sigma; JUCEs Radius liegt nahe daran.
    juce::DropShadow ds (colour, juce::jmax (1, juce::roundToInt (blur)), offset.roundToInt());
    if (blur <= 0.5f)
    {
        g.setColour (colour);
        g.fillPath (shape, juce::AffineTransform::translation (offset));
        return;
    }
    ds.drawForPath (g, shape);
}

void insetShadow (juce::Graphics& g, const juce::Path& shape, const juce::Path& caster,
                  Colour colour, float blur, juce::Point<float> offset)
{
    juce::Graphics::ScopedSaveState s (g);
    g.reduceClipRegion (shape);

    juce::Path hole;
    hole.addRectangle (shape.getBounds().expanded (blur * 2 + 40.0f));
    hole.addPath (caster, juce::AffineTransform::translation (offset));
    hole.setUsingNonZeroWinding (false);

    if (blur <= 0.5f)
    {
        g.setColour (colour);
        g.fillPath (hole);
        return;
    }
    juce::DropShadow (colour, juce::jmax (1, juce::roundToInt (blur)), {}).drawForPath (g, hole);
}

void insetRing (juce::Graphics& g, const juce::Path& shape, Colour colour, float width)
{
    juce::Graphics::ScopedSaveState s (g);
    g.reduceClipRegion (shape);
    g.setColour (colour);
    g.strokePath (shape, juce::PathStrokeType (width * 2.0f));
}

void outerRing (juce::Graphics& g, Rectangle<float> r, float radius, Colour colour, float width)
{
    juce::Path ring;
    ring.addRoundedRectangle (r.expanded (width), radius + width);
    ring.addRoundedRectangle (r, radius);
    ring.setUsingNonZeroWinding (false);
    g.setColour (colour);
    g.fillPath (ring);
}

void insetEdge (juce::Graphics& g, const juce::Path& shape, Colour colour, float dy)
{
    juce::Path caster (shape);
    insetShadow (g, shape, caster, colour, 0.0f, { 0.0f, dy });
}

// ── Schrift ─────────────────────────────────────────────────────────────────

namespace
{
juce::Font tracked (const TextStyle& st)
{
    auto f = st.font;
    if (st.tracking != 0.0f && f.getHeight() > 0.0f)
        f.setExtraKerningFactor (st.tracking / f.getHeight());
    return f;
}
}

float textWidth (const juce::String& text, const TextStyle& st)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (tracked (st), text, 0.0f, 0.0f);
    if (ga.getNumGlyphs() == 0)
        return 0.0f;
    const auto& last = ga.getGlyph (ga.getNumGlyphs() - 1);
    return last.getRight() + st.fauxBold;
}

juce::Path textPath (const juce::String& text, const TextStyle& st, float x, float baseline)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (tracked (st), text, x, baseline);
    juce::Path p;
    ga.createPath (p);
    return p;
}

float drawText (juce::Graphics& g, const juce::String& text, const TextStyle& st, float x, float baseline,
                float opacity)
{
    const auto path = textPath (text, st, x, baseline);
    g.setColour (st.colour.withMultipliedAlpha (opacity));
    g.fillPath (path);
    if (st.fauxBold > 0.0f)
        g.strokePath (path, juce::PathStrokeType (st.fauxBold, juce::PathStrokeType::mitered));
    return textWidth (text, st);
}

void glowPath (juce::Graphics& g, const juce::Path& p, Colour colour, float blur)
{
    juce::DropShadow (colour, juce::jmax (1, juce::roundToInt (blur)), {}).drawForPath (g, p);
}

void drawGlowText (juce::Graphics& g, const juce::String& text, const TextStyle& st, float x, float baseline,
                   Colour glow, float blur, float opacity)
{
    auto path = textPath (text, st, x, baseline);
    if (st.fauxBold > 0.0f)
    {
        juce::Path stroked;
        juce::PathStrokeType (st.fauxBold).createStrokedPath (stroked, path);
        path.addPath (stroked);
        path.setUsingNonZeroWinding (true);
    }
    glowPath (g, path, glow.withMultipliedAlpha (opacity), blur);
    drawText (g, text, st, x, baseline, opacity);
}

float baselineFor (const juce::Font& f, float top, float lineHeight)
{
    const auto asc = f.getAscent(), desc = f.getDescent();
    return top + (lineHeight - (asc + desc)) * 0.5f + asc;
}

void drawChevron (juce::Graphics& g, Rectangle<float> b, bool right, Colour colour, float stroke, bool square)
{
    const auto s = b.getWidth() / 12.0f;
    juce::Path p;
    if (right)
    {
        p.startNewSubPath (b.getX() + 4.5f * s, b.getY() + 2.5f * s);
        p.lineTo (b.getX() + 8.0f * s, b.getY() + 6.0f * s);
        p.lineTo (b.getX() + 4.5f * s, b.getY() + 9.5f * s);
    }
    else
    {
        p.startNewSubPath (b.getX() + 7.5f * s, b.getY() + 2.5f * s);
        p.lineTo (b.getX() + 4.0f * s, b.getY() + 6.0f * s);
        p.lineTo (b.getX() + 7.5f * s, b.getY() + 9.5f * s);
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (stroke * s,
                                           square ? juce::PathStrokeType::mitered : juce::PathStrokeType::curved,
                                           square ? juce::PathStrokeType::square : juce::PathStrokeType::rounded));
}

void drawTriangle (juce::Graphics& g, Rectangle<float> b, bool right, Colour colour)
{
    const auto s = b.getWidth() / 12.0f;
    juce::Path p;
    if (right)
        p.addTriangle (b.getX() + 4 * s, b.getY() + 2 * s, b.getX() + 9 * s, b.getY() + 6 * s, b.getX() + 4 * s, b.getY() + 10 * s);
    else
        p.addTriangle (b.getX() + 8 * s, b.getY() + 2 * s, b.getX() + 3 * s, b.getY() + 6 * s, b.getX() + 8 * s, b.getY() + 10 * s);
    g.setColour (colour);
    g.fillPath (p);
}

void drawDropdownArrow (juce::Graphics& g, Rectangle<float> b, Colour colour, bool roundCaps)
{
    const auto s = b.getWidth() / 10.0f;
    juce::Path p;
    p.startNewSubPath (b.getX() + 2 * s, b.getY() + 3.5f * s);
    p.lineTo (b.getX() + 5 * s, b.getY() + 6.5f * s);
    p.lineTo (b.getX() + 8 * s, b.getY() + 3.5f * s);
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (1.6f * s, juce::PathStrokeType::mitered,
                                           roundCaps ? juce::PathStrokeType::rounded : juce::PathStrokeType::butt));
}
}
