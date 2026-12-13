#include "Theme.h"

namespace mgf
{
    using namespace juce;

    bool Pal::highContrast = false;

    Colour Pal::bgA()      { return highContrast ? Colour (0xff15182a) : Colour (0xffd9d2fb); }
    Colour Pal::bgB()      { return highContrast ? Colour (0xff1d2340) : Colour (0xffb5dcf6); }
    Colour Pal::module()   { return highContrast ? Colour (0xff262c4c) : Colour (0xffe3e6fb); }
    Colour Pal::ink()      { return highContrast ? Colour (0xfff4f6ff) : Colour (0xff2b2f52); }
    Colour Pal::inkDim()   { return highContrast ? Colour (0xffb4bce6) : Colour (0xff5d6390); }
    Colour Pal::box()      { return highContrast ? Colour (0xff10132a) : Colour (0xffeef0ff); }
    Colour Pal::boxHi()    { return highContrast ? Colour (0xff303a6a) : Colour (0xffffffff); }
    Colour Pal::knob()     { return highContrast ? Colour (0xff0b0c14) : Colour (0xff3a3c52); }
    Colour Pal::graphTop() { return highContrast ? Colour (0xff181e3c) : Colour (0xffd2e2f8); }
    Colour Pal::graphMid() { return highContrast ? Colour (0xff232c56) : Colour (0xffbcd2f3); }
    Colour Pal::accent()   { return highContrast ? Colour (0xffb2a6ff) : Colour (0xff7a69ee); }
    Colour Pal::accent2()  { return highContrast ? Colour (0xff62d4ff) : Colour (0xff3aa5e2); }
    Colour Pal::track()    { return highContrast ? Colour (0xff3a4270) : Colour (0xfff6f7ff); }

    Colour Pal::rainbow (float t)
    {
        static const Colour c[] = { Colour (0xff9d8cff), Colour (0xff6fa8ff), Colour (0xff4fd1e0), Colour (0xff5bd6a0),
                                    Colour (0xffc4e266), Colour (0xffffd166), Colour (0xffffa36c), Colour (0xffff7fa8) };
        t = jlimit (0.0f, 1.0f, t) * 7.0f;
        const int i = jmin (6, (int) t);
        return c[i].interpolatedWith (c[i + 1], t - (float) i);
    }

    Colour Pal::scale (float t)
    {
        static const Colour c[] = { Colour (0xff4fd6a8), Colour (0xff47b8f0), Colour (0xff8a7bff), Colour (0xffe57bd6), Colour (0xffff8a9a) };
        t = jlimit (0.0f, 1.0f, t) * 4.0f;
        const int i = jmin (3, (int) t);
        return c[i].interpolatedWith (c[i + 1], t - (float) i);
    }

    Font uiFont (float h, bool bold) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }
    Point<float> angleDir (float a) { return { std::sin (a), -std::cos (a) }; }

    void fillAngularMetal (Graphics& g, Point<float> c, float r, float base, float amp, Colour tint)
    {
        constexpr int segments = 72;
        const float step = MathConstants<float>::twoPi / (float) segments;
        for (int i = 0; i < segments; ++i)
        {
            const float a = (float) i * step, mid = a + step * 0.5f;
            float b = base + amp * (0.60f * std::cos (2.0f * (mid - 0.65f)) + 0.22f * std::cos (6.0f * mid + 1.1f) + 0.18f * std::cos (4.0f * (mid + 0.3f)));
            b = jlimit (0.0f, 1.0f, b);
            Path w; w.addPieSegment (c.x - r, c.y - r, 2 * r, 2 * r, a, a + step + 0.015f, 0.0f);
            g.setColour (Colour::fromFloatRGBA (b * tint.getFloatRed(), b * tint.getFloatGreen(), jmin (1.0f, (b * 1.02f + 0.01f) * tint.getFloatBlue()), 1.0f));
            g.fillPath (w);
        }
    }

    void drawMLogo (Graphics& g, Rectangle<float> area, float shine)
    {
        auto r = area.withSizeKeepingCentre (jmin (area.getWidth(), area.getHeight()), jmin (area.getWidth(), area.getHeight()));
        const auto c = r.getCentre();
        const float R = r.getWidth() * 0.5f;
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillEllipse (r.translated (0.0f, R * 0.09f));
        fillAngularMetal (g, c, R, 0.78f, 0.2f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (r.reduced (0.5f), jmax (0.8f, R * 0.04f));
        auto inner = r.reduced (R * 0.16f);
        ColourGradient bg (Colour (0xff15161c), c.x, c.y - R * 0.6f, Colour (0xff050507), c.x, c.y + R * 0.8f, false);
        g.setGradientFill (bg);
        g.fillEllipse (inner);
        ColourGradient glow (Colour (0xfff7c71e).withAlpha (0.55f), c.x, c.y, Colour (0xfff7c71e).withAlpha (0.0f), c.x + R * 0.85f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (inner);
        g.setColour (Colour (0xffffdf5c).withAlpha (0.8f));
        g.drawEllipse (inner, jmax (0.6f, R * 0.035f));
        g.setFont (uiFont (R * 1.12f, true));
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawText ("M", inner.translated (0.0f, R * 0.05f), Justification::centred, false);
        g.setColour (Colour (0xffffdf5c));
        g.drawText ("M", inner, Justification::centred, false);
        if (shine > 0.0f && shine < 1.0f)
        {
            Graphics::ScopedSaveState ss (g);
            Path clip; clip.addEllipse (inner);
            g.reduceClipRegion (clip);
            const float x = inner.getX() - R + shine * (inner.getWidth() + 2.0f * R);
            ColourGradient sweep (Colours::white.withAlpha (0.0f), x - R * 0.4f, 0.0f, Colours::white.withAlpha (0.0f), x + R * 0.4f, 0.0f, false);
            sweep.addColour (0.5, Colours::white.withAlpha (0.5f));
            g.setGradientFill (sweep);
            g.fillRect (inner);
        }
        ColourGradient gloss (Colours::white.withAlpha (0.25f), c.x, c.y - R, Colours::white.withAlpha (0.0f), c.x, c.y, false);
        g.setGradientFill (gloss);
        g.fillEllipse (inner.withHeight (inner.getHeight() * 0.55f));
    }

    void drawScrew (Graphics& g, Point<float> c, float r, float angle)
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r + 0.6f, c.y - r + 1.0f, 2 * r, 2 * r);
        ColourGradient grad (Colour (0xffeeeeee), c.x - r * 0.5f, c.y - r * 0.7f, Colour (0xff6f6f73), c.x + r * 0.6f, c.y + r, true);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 0.7f);
        const auto d = angleDir (angle);
        const Point<float> p (-d.y, d.x);
        g.setColour (Colour (0xff3a3a3e));
        g.drawLine ({ c - d * (r * 0.65f), c + d * (r * 0.65f) }, r * 0.28f);
        g.drawLine ({ c - p * (r * 0.65f), c + p * (r * 0.65f) }, r * 0.28f);
    }

    namespace
    {
        void woodStrip (Graphics& g, Rectangle<float> r, bool horizontal, Random& rng)
        {
            ColourGradient wood (Colour (0xff6e3b1f), horizontal ? 0.0f : r.getX(), horizontal ? r.getY() : 0.0f,
                                 Colour (0xff3f200f), horizontal ? 0.0f : r.getRight(), horizontal ? r.getBottom() : 0.0f, false);
            wood.addColour (0.45, Colour (0xff8f5530));
            wood.addColour (0.7, Colour (0xff7a4524));
            g.setGradientFill (wood);
            g.fillRect (r);
            const float len = horizontal ? r.getWidth() : r.getHeight(), thick = horizontal ? r.getHeight() : r.getWidth();
            for (int i = 0; i < 60; ++i)
            {
                const float o0 = rng.nextFloat() * thick, amp = 0.5f + rng.nextFloat() * 2.4f, freq = 0.005f + rng.nextFloat() * 0.02f, ph = rng.nextFloat() * 6.28f;
                Path p; bool first = true;
                for (float t = 0.0f; t <= len; t += 5.0f)
                {
                    const float o = jlimit (0.0f, thick, o0 + amp * std::sin (t * freq + ph) + 0.6f * std::sin (t * freq * 3.7f));
                    const Point<float> pt = horizontal ? Point<float> (r.getX() + t, r.getY() + o) : Point<float> (r.getX() + o, r.getY() + t);
                    if (first) p.startNewSubPath (pt); else p.lineTo (pt);
                    first = false;
                }
                g.setColour ((rng.nextBool() ? Colour (0xff2a1206) : Colour (0xffd09460)).withAlpha (0.08f + rng.nextFloat() * 0.16f));
                g.strokePath (p, PathStrokeType (0.4f + rng.nextFloat() * 1.3f));
            }
            ColourGradient lac (Colours::white.withAlpha (0.14f), horizontal ? 0.0f : r.getX(), horizontal ? r.getY() : 0.0f,
                                Colours::white.withAlpha (0.0f), horizontal ? 0.0f : r.getX() + thick * 0.6f, horizontal ? r.getY() + thick * 0.6f : 0.0f, false);
            g.setGradientFill (lac);
            g.fillRect (r);
        }
    }

    void drawWoodFrame (Graphics& g, Rectangle<float> o, float t)
    {
        Random rng (4321);
        auto strip = [&] (Rectangle<float> r, bool horizontal, Path clip)
        {
            Graphics::ScopedSaveState s2 (g);
            g.reduceClipRegion (clip);
            woodStrip (g, r, horizontal, rng);
        };
        Path top, bottom, left, right;
        top.addQuadrilateral (o.getX(), o.getY(), o.getRight(), o.getY(), o.getRight() - t, o.getY() + t, o.getX() + t, o.getY() + t);
        bottom.addQuadrilateral (o.getX() + t, o.getBottom() - t, o.getRight() - t, o.getBottom() - t, o.getRight(), o.getBottom(), o.getX(), o.getBottom());
        left.addQuadrilateral (o.getX(), o.getY(), o.getX() + t, o.getY() + t, o.getX() + t, o.getBottom() - t, o.getX(), o.getBottom());
        right.addQuadrilateral (o.getRight() - t, o.getY() + t, o.getRight(), o.getY(), o.getRight(), o.getBottom(), o.getRight() - t, o.getBottom() - t);
        strip ({ o.getX(), o.getY(), o.getWidth(), t }, true, top);
        strip ({ o.getX(), o.getBottom() - t, o.getWidth(), t }, true, bottom);
        strip ({ o.getX(), o.getY(), t, o.getHeight() }, false, left);
        strip ({ o.getRight() - t, o.getY(), t, o.getHeight() }, false, right);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.drawLine (o.getX(), o.getY(), o.getX() + t, o.getY() + t, 1.0f);
        g.drawLine (o.getRight(), o.getY(), o.getRight() - t, o.getY() + t, 1.0f);
        g.drawLine (o.getX(), o.getBottom(), o.getX() + t, o.getBottom() - t, 1.0f);
        g.drawLine (o.getRight(), o.getBottom(), o.getRight() - t, o.getBottom() - t, 1.0f);
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawRect (o.reduced (t - 1.0f), 2.0f);
        for (int i = 0; i < 6; ++i)
        {
            g.setColour (Colours::black.withAlpha (0.13f - (float) i * 0.02f));
            g.drawRect (o.reduced (t + (float) i), 1.0f);
        }
        const float sr = t * 0.22f;
        drawScrew (g, { o.getX() + t * 0.5f, o.getY() + t * 0.5f }, sr, 0.3f);
        drawScrew (g, { o.getRight() - t * 0.5f, o.getY() + t * 0.5f }, sr, 1.1f);
        drawScrew (g, { o.getX() + t * 0.5f, o.getBottom() - t * 0.5f }, sr, 0.7f);
        drawScrew (g, { o.getRight() - t * 0.5f, o.getBottom() - t * 0.5f }, sr, 2.1f);
    }

    // ------------------------------------------------------------------------------------------
    void drawBackground (Graphics& g, Rectangle<float> r, float time)
    {
        ColourGradient bg (Pal::bgA(), r.getX(), r.getY(), Pal::bgB(), r.getRight(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRect (r);
        // miękkie kolorowe plamy dryfujące powoli
        struct Blob { float x, y, rad, sp, ph; Colour c; };
        const Blob blobs[] = {
            { 0.12f, 0.25f, 0.45f, 0.05f, 0.0f, Colour (0xffb9a8ff) },
            { 0.55f, 0.85f, 0.50f, 0.04f, 2.0f, Colour (0xff9ee6d4) },
            { 0.92f, 0.15f, 0.40f, 0.06f, 4.1f, Colour (0xffffc6dc) },
            { 0.38f, 0.10f, 0.35f, 0.07f, 1.2f, Colour (0xffa6d8ff) },
        };
        for (const auto& b : blobs)
        {
            const float cx = r.getX() + r.getWidth() * (b.x + 0.04f * std::sin (time * b.sp * 6.28f + b.ph));
            const float cy = r.getY() + r.getHeight() * (b.y + 0.05f * std::cos (time * b.sp * 5.0f + b.ph));
            const float rad = r.getWidth() * b.rad;
            const auto col = Pal::highContrast ? b.c.withMultipliedBrightness (0.35f) : b.c;
            ColourGradient blob (col.withAlpha (0.45f), cx, cy, col.withAlpha (0.0f), cx + rad, cy, true);
            g.setGradientFill (blob);
            g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
        }
    }

    void drawModule (Graphics& g, Rectangle<float> r, float corner, float lift, Colour tint)
    {
        // cień (miękki, kilka warstw)
        for (int i = 4; i >= 1; --i)
        {
            const float e = (float) i * 2.2f * lift;
            g.setColour (Colours::black.withAlpha ((Pal::highContrast ? 0.12f : 0.045f) * lift));
            g.fillRoundedRectangle (r.translated (e * 0.5f, e * 0.9f).expanded (e * 0.6f), corner + e);
        }
        // poświata od góry-lewej
        g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.04f : 0.55f * lift));
        g.fillRoundedRectangle (r.translated (-2.0f * lift, -2.0f * lift), corner);
        const auto base = tint.isTransparent() ? Pal::module() : Pal::module().interpolatedWith (tint.withAlpha (1.0f), tint.getFloatAlpha());
        ColourGradient fill (base.brighter (0.08f), r.getX(), r.getY(), base.darker (0.05f), r.getX(), r.getBottom(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (r, corner);
        ColourGradient edge (Colours::white.withAlpha (Pal::highContrast ? 0.18f : 0.85f), r.getX(), r.getY(),
                             Colours::black.withAlpha (0.12f), r.getX(), r.getBottom(), false);
        g.setGradientFill (edge);
        g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.2f);
    }

    void drawInset (Graphics& g, Rectangle<float> r, float corner)
    {
        g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.06f : 0.5f));
        g.drawRoundedRectangle (r.translated (0.0f, 1.2f), corner, 1.4f);
        g.setColour (Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.2f);
    }

    void drawSectionTitle (Graphics& g, Rectangle<float> r, const String& text, Colour c)
    {
        g.setFont (uiFont (r.getHeight() * 0.78f, true));
        const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 12.0f;
        const float cy = r.getCentreY();
        g.setColour (c.withAlpha (0.8f));
        const float l = (r.getWidth() - tw) * 0.5f;
        g.drawLine (r.getX() + 4.0f, cy, r.getX() + l, cy, 1.6f);
        g.drawLine (r.getRight() - l, cy, r.getRight() - 4.0f, cy, 1.6f);
        g.setColour (c);
        g.drawText (text, r, Justification::centred, false);
    }

    void drawGlow (Graphics& g, Rectangle<float> r, Colour c, float radius)
    {
        for (int i = 0; i < 4; ++i)
        {
            const float e = radius * (float) (i + 1) / 4.0f;
            g.setColour (c.withAlpha (c.getFloatAlpha() * 0.22f * (1.0f - (float) i / 4.0f)));
            g.fillRoundedRectangle (r.expanded (e), e + 4.0f);
        }
    }

    void drawKnob3D (Graphics& g, Point<float> c, float R, float t, bool bipolar, bool hover, float glow)
    {
        const float a0 = -2.35619f, a1 = 2.35619f;
        const float ang = a0 + (a1 - a0) * jlimit (0.0f, 1.0f, t);
        const float rr = R * 1.2f, th = jmax (3.0f, R * 0.17f);

        // tor skali (wgłębiony)
        {
            Path tr; tr.addCentredArc (c.x, c.y, rr, rr, 0.0f, a0, a1, true);
            g.setColour (Colours::black.withAlpha (0.10f));
            g.strokePath (tr, PathStrokeType (th + 2.0f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (0.0f, 1.0f));
            g.setColour (Pal::track());
            g.strokePath (tr, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded));
        }
        // kolorowa skala wartości (gradient wzdłuż łuku)
        {
            const float s = bipolar ? 0.0f : a0;
            const float from = jmin (s, ang), to = jmax (s, ang);
            const int segs = jmax (2, (int) ((to - from) / 0.05f));
            for (int i = 0; i < segs; ++i)
            {
                const float u0 = from + (to - from) * (float) i / (float) segs;
                const float u1 = from + (to - from) * (float) (i + 1) / (float) segs + 0.01f;
                Path p; p.addCentredArc (c.x, c.y, rr, rr, 0.0f, u0, jmin (u1, to), true);
                g.setColour (Pal::scale ((u0 - a0) / (a1 - a0)));
                g.strokePath (p, PathStrokeType (th, PathStrokeType::curved, i == 0 || i == segs - 1 ? PathStrokeType::rounded : PathStrokeType::butt));
            }
        }
        if (glow > 0.0f || hover)
        {
            const float gl = jmax (glow, hover ? 0.35f : 0.0f);
            ColourGradient halo (Pal::accent().withAlpha (0.35f * gl), c.x, c.y, Pal::accent().withAlpha (0.0f), c.x + R * 1.5f, c.y, true);
            g.setGradientFill (halo);
            g.fillEllipse (c.x - R * 1.5f, c.y - R * 1.5f, R * 3.0f, R * 3.0f);
        }
        // cień gałki
        for (int i = 3; i >= 1; --i)
        {
            const float e = R * 0.06f * (float) i;
            g.setColour (Colours::black.withAlpha (0.10f));
            g.fillEllipse (c.x - R - e * 0.3f, c.y - R + e * 1.2f, 2.0f * R + e * 0.6f, 2.0f * R + e * 0.6f);
        }
        // korpus 3D
        const auto k = Pal::knob();
        ColourGradient body (k.brighter (0.55f), c.x - R * 0.6f, c.y - R * 0.8f, k.darker (0.5f), c.x + R * 0.6f, c.y + R, true);
        g.setGradientFill (body);
        g.fillEllipse (c.x - R, c.y - R, 2.0f * R, 2.0f * R);
        const float Ri = R * 0.86f;
        ColourGradient face (k.brighter (0.22f), c.x, c.y - Ri, k.darker (0.15f), c.x, c.y + Ri, false);
        g.setGradientFill (face);
        g.fillEllipse (c.x - Ri, c.y - Ri, 2.0f * Ri, 2.0f * Ri);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawEllipse (c.x - Ri, c.y - Ri, 2.0f * Ri, 2.0f * Ri, jmax (0.8f, R * 0.025f));
        // połysk
        ColourGradient gloss (Colours::white.withAlpha (0.28f), c.x, c.y - Ri, Colours::white.withAlpha (0.0f), c.x, c.y + Ri * 0.1f, false);
        g.setGradientFill (gloss);
        g.fillEllipse (c.x - Ri * 0.8f, c.y - Ri * 0.95f, Ri * 1.6f, Ri * 1.05f);
        // wskaźnik
        const auto d = angleDir (ang);
        const auto p0 = c + d * (Ri * 0.45f), p1 = c + d * (Ri * 0.86f);
        g.setColour (Colours::black.withAlpha (0.3f));
        g.drawLine (Line<float> (p0, p1).withShortenedStart (0.0f).withShortenedEnd (0.0f), jmax (2.0f, R * 0.09f) + 1.5f);
        g.setColour (Pal::scale (t).brighter (0.3f));
        g.drawLine ({ p0, p1 }, jmax (2.0f, R * 0.09f));
        g.setColour (Colours::white.withAlpha (0.9f));
        g.fillEllipse (Rectangle<float> (R * 0.08f, R * 0.08f).withCentre (p1 - d * (R * 0.04f)));
    }

    void drawValueBox (Graphics& g, Rectangle<float> r, const String& text, bool hover, bool focused, float fontH)
    {
        const float cr = jmin (8.0f, r.getHeight() * 0.3f);
        g.setColour (Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.5f), cr);
        g.setColour (hover ? Pal::boxHi() : Pal::box().withAlpha (Pal::highContrast ? 1.0f : 0.78f));
        g.fillRoundedRectangle (r, cr);
        g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.12f : 0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), cr, 1.0f);
        if (focused)
        {
            g.setColour (Pal::accent());
            const float L = jmin (10.0f, r.getHeight() * 0.4f);
            auto o = r.expanded (4.0f);
            Path br;
            br.startNewSubPath (o.getX(), o.getY() + L); br.lineTo (o.getX(), o.getY()); br.lineTo (o.getX() + L, o.getY());
            br.startNewSubPath (o.getRight() - L, o.getY()); br.lineTo (o.getRight(), o.getY()); br.lineTo (o.getRight(), o.getY() + L);
            br.startNewSubPath (o.getRight(), o.getBottom() - L); br.lineTo (o.getRight(), o.getBottom()); br.lineTo (o.getRight() - L, o.getBottom());
            br.startNewSubPath (o.getX() + L, o.getBottom()); br.lineTo (o.getX(), o.getBottom()); br.lineTo (o.getX(), o.getBottom() - L);
            g.strokePath (br, PathStrokeType (1.6f));
        }
        g.setColour (Pal::ink());
        g.setFont (uiFont (fontH));
        g.drawFittedText (text, r.reduced (4.0f, 0.0f).toNearestInt(), Justification::centred, 1, 0.8f);
    }

    // ------------------------------------------------------------------------------------------
    void drawIcon (Graphics& g, Icon icon, Rectangle<float> r, Colour c, float stroke)
    {
        const float s = jmin (r.getWidth(), r.getHeight());
        auto b = r.withSizeKeepingCentre (s, s);
        auto P = [&b] (float x, float y) { return Point<float> (b.getX() + x * b.getWidth(), b.getY() + y * b.getHeight()); };
        Path p;
        PathStrokeType st (stroke, PathStrokeType::curved, PathStrokeType::rounded);
        bool fill = false;
        switch (icon)
        {
            case Icon::power:
                p.addCentredArc (P (0.5f, 0.55f).x, P (0.5f, 0.55f).y, s * 0.3f, s * 0.3f, 0.0f, 0.6f, 5.68f, true);
                p.startNewSubPath (P (0.5f, 0.15f)); p.lineTo (P (0.5f, 0.5f));
                break;
            case Icon::headphones:
                p.addCentredArc (P (0.5f, 0.55f).x, P (0.5f, 0.55f).y, s * 0.32f, s * 0.32f, 0.0f, -1.75f, 1.75f, true);
                p.addRoundedRectangle (Rectangle<float> (P (0.14f, 0.55f), P (0.32f, 0.86f)), s * 0.05f);
                p.addRoundedRectangle (Rectangle<float> (P (0.68f, 0.55f), P (0.86f, 0.86f)), s * 0.05f);
                break;
            case Icon::trash:
                p.startNewSubPath (P (0.2f, 0.28f)); p.lineTo (P (0.8f, 0.28f));
                p.startNewSubPath (P (0.4f, 0.28f)); p.lineTo (P (0.42f, 0.16f)); p.lineTo (P (0.58f, 0.16f)); p.lineTo (P (0.6f, 0.28f));
                p.startNewSubPath (P (0.27f, 0.28f)); p.lineTo (P (0.32f, 0.86f)); p.lineTo (P (0.68f, 0.86f)); p.lineTo (P (0.73f, 0.28f));
                p.startNewSubPath (P (0.43f, 0.42f)); p.lineTo (P (0.44f, 0.74f));
                p.startNewSubPath (P (0.57f, 0.42f)); p.lineTo (P (0.56f, 0.74f));
                break;
            case Icon::undo: case Icon::redo:
            {
                const bool u = icon == Icon::undo;
                p.addCentredArc (P (0.5f, 0.52f).x, P (0.5f, 0.52f).y, s * 0.28f, s * 0.28f, 0.0f, u ? -0.9f : 0.9f, u ? 4.0f : -4.0f, true);
                const auto tip = P (u ? 0.25f : 0.75f, 0.32f);
                p.startNewSubPath (tip.translated (u ? -s * 0.02f : s * 0.02f, -s * 0.14f)); p.lineTo (tip); p.lineTo (tip.translated (u ? s * 0.15f : -s * 0.15f, s * 0.02f));
                break;
            }
            case Icon::gear:
            {
                const auto c0 = P (0.5f, 0.5f);
                for (int i = 0; i < 8; ++i)
                {
                    const float a = (float) i * MathConstants<float>::twoPi / 8.0f;
                    p.addLineSegment (Line<float> (c0 + angleDir (a) * (s * 0.26f), c0 + angleDir (a) * (s * 0.42f)), s * 0.12f);
                }
                p.addEllipse (Rectangle<float> (s * 0.56f, s * 0.56f).withCentre (c0));
                g.setColour (c);
                g.fillPath (p);
                g.setColour (Pal::box());
                g.fillEllipse (Rectangle<float> (s * 0.22f, s * 0.22f).withCentre (c0));
                return;
            }
            case Icon::help:
                p.addCentredArc (P (0.5f, 0.36f).x, P (0.5f, 0.36f).y, s * 0.17f, s * 0.17f, 0.0f, -1.4f, 2.4f, true);
                p.lineTo (P (0.5f, 0.64f));
                p.addEllipse (Rectangle<float> (s * 0.04f, s * 0.04f).withCentre (P (0.5f, 0.82f)));
                break;
            case Icon::resize:
                p.startNewSubPath (P (0.22f, 0.22f)); p.lineTo (P (0.78f, 0.78f));
                p.startNewSubPath (P (0.22f, 0.5f)); p.lineTo (P (0.22f, 0.22f)); p.lineTo (P (0.5f, 0.22f));
                p.startNewSubPath (P (0.78f, 0.5f)); p.lineTo (P (0.78f, 0.78f)); p.lineTo (P (0.5f, 0.78f));
                break;
            case Icon::lockOpen: case Icon::lockClosed:
                p.addRoundedRectangle (Rectangle<float> (P (0.22f, 0.45f), P (0.78f, 0.88f)), s * 0.06f);
                if (icon == Icon::lockClosed) p.addCentredArc (P (0.5f, 0.45f).x, P (0.5f, 0.45f).y, s * 0.18f, s * 0.22f, 0.0f, -1.5708f, 1.5708f, true);
                else p.addCentredArc (P (0.66f, 0.45f).x, P (0.66f, 0.45f).y, s * 0.16f, s * 0.22f, 0.0f, -1.5708f, 1.5708f, true);
                g.setColour (c);
                g.strokePath (p, st);
                g.fillRoundedRectangle (Rectangle<float> (P (0.22f, 0.45f), P (0.78f, 0.88f)), s * 0.06f);
                return;
            case Icon::heart: case Icon::heartEmpty:
                p.startNewSubPath (P (0.5f, 0.85f));
                p.cubicTo (P (0.05f, 0.55f), P (0.15f, 0.12f), P (0.5f, 0.32f));
                p.cubicTo (P (0.85f, 0.12f), P (0.95f, 0.55f), P (0.5f, 0.85f));
                p.closeSubPath();
                fill = icon == Icon::heart;
                break;
            case Icon::pin:
                p.startNewSubPath (P (0.62f, 0.12f)); p.lineTo (P (0.88f, 0.38f));
                p.startNewSubPath (P (0.72f, 0.22f)); p.lineTo (P (0.48f, 0.4f)); p.lineTo (P (0.3f, 0.4f)); p.lineTo (P (0.6f, 0.7f)); p.lineTo (P (0.6f, 0.52f)); p.lineTo (P (0.78f, 0.28f));
                p.startNewSubPath (P (0.45f, 0.55f)); p.lineTo (P (0.15f, 0.85f));
                break;
            case Icon::folder:
                p.startNewSubPath (P (0.12f, 0.3f)); p.lineTo (P (0.4f, 0.3f)); p.lineTo (P (0.48f, 0.4f)); p.lineTo (P (0.88f, 0.4f));
                p.lineTo (P (0.88f, 0.8f)); p.lineTo (P (0.12f, 0.8f)); p.closeSubPath();
                fill = true;
                break;
            case Icon::close:
                p.startNewSubPath (P (0.28f, 0.28f)); p.lineTo (P (0.72f, 0.72f));
                p.startNewSubPath (P (0.72f, 0.28f)); p.lineTo (P (0.28f, 0.72f));
                break;
            case Icon::search:
                p.addEllipse (Rectangle<float> (P (0.18f, 0.18f), P (0.62f, 0.62f)));
                p.startNewSubPath (P (0.58f, 0.58f)); p.lineTo (P (0.84f, 0.84f));
                break;
            case Icon::left:  p.startNewSubPath (P (0.62f, 0.2f)); p.lineTo (P (0.36f, 0.5f)); p.lineTo (P (0.62f, 0.8f)); break;
            case Icon::right: p.startNewSubPath (P (0.38f, 0.2f)); p.lineTo (P (0.64f, 0.5f)); p.lineTo (P (0.38f, 0.8f)); break;
            case Icon::down:
                p.addTriangle (P (0.25f, 0.38f), P (0.75f, 0.38f), P (0.5f, 0.68f));
                fill = true;
                break;
            case Icon::delta:
                p.addTriangle (P (0.5f, 0.2f), P (0.82f, 0.8f), P (0.18f, 0.8f));
                break;
            case Icon::user:
                p.addEllipse (Rectangle<float> (P (0.36f, 0.16f), P (0.64f, 0.46f)));
                p.startNewSubPath (P (0.18f, 0.86f)); p.cubicTo (P (0.2f, 0.5f), P (0.8f, 0.5f), P (0.82f, 0.86f)); p.closeSubPath();
                fill = true;
                break;
            case Icon::dots:
                for (float x : { 0.25f, 0.5f, 0.75f }) p.addEllipse (Rectangle<float> (s * 0.12f, s * 0.12f).withCentre (P (x, 0.5f)));
                fill = true;
                break;
            case Icon::ai:
            {
                // iskra
                const auto c0 = P (0.5f, 0.5f);
                p.startNewSubPath (c0.translated (0, -s * 0.38f));
                p.quadraticTo (c0, c0.translated (s * 0.38f, 0));
                p.quadraticTo (c0, c0.translated (0, s * 0.38f));
                p.quadraticTo (c0, c0.translated (-s * 0.38f, 0));
                p.quadraticTo (c0, c0.translated (0, -s * 0.38f));
                p.closeSubPath();
                fill = true;
                break;
            }
            case Icon::collapse: p.startNewSubPath (P (0.6f, 0.25f)); p.lineTo (P (0.35f, 0.5f)); p.lineTo (P (0.6f, 0.75f)); break;
            case Icon::expand:   p.startNewSubPath (P (0.4f, 0.25f)); p.lineTo (P (0.65f, 0.5f)); p.lineTo (P (0.4f, 0.75f)); break;
            default: break;
        }
        g.setColour (c);
        if (fill) g.fillPath (p); else g.strokePath (p, st);
    }

    void drawShapeIcon (Graphics& g, int shape, Rectangle<float> r, Colour c, float stroke)
    {
        const float s = jmin (r.getWidth(), r.getHeight());
        auto b = r.withSizeKeepingCentre (s, s);
        auto P = [&b] (float x, float y) { return Point<float> (b.getX() + x * b.getWidth(), b.getY() + y * b.getHeight()); };
        Path p;
        switch (shape)
        {
            case shLowCut:    p.startNewSubPath (P (0.22f, 0.85f)); p.quadraticTo (P (0.28f, 0.25f), P (0.5f, 0.25f)); p.lineTo (P (0.85f, 0.25f)); break;
            case shLowShelf:  p.startNewSubPath (P (0.12f, 0.25f)); p.lineTo (P (0.3f, 0.25f)); p.cubicTo (P (0.5f, 0.25f), P (0.45f, 0.62f), P (0.65f, 0.62f)); p.lineTo (P (0.88f, 0.62f)); break;
            case shHighShelf: p.startNewSubPath (P (0.12f, 0.62f)); p.lineTo (P (0.35f, 0.62f)); p.cubicTo (P (0.55f, 0.62f), P (0.5f, 0.25f), P (0.7f, 0.25f)); p.lineTo (P (0.88f, 0.25f)); break;
            case shHighCut:   p.startNewSubPath (P (0.15f, 0.25f)); p.lineTo (P (0.5f, 0.25f)); p.quadraticTo (P (0.72f, 0.25f), P (0.78f, 0.85f)); break;
            case shBell:      p.startNewSubPath (P (0.1f, 0.8f)); p.cubicTo (P (0.38f, 0.8f), P (0.38f, 0.18f), P (0.5f, 0.18f)); p.cubicTo (P (0.62f, 0.18f), P (0.62f, 0.8f), P (0.9f, 0.8f)); break;
            case shBandpass:  p.startNewSubPath (P (0.18f, 0.85f)); p.quadraticTo (P (0.22f, 0.25f), P (0.4f, 0.25f)); p.lineTo (P (0.6f, 0.25f)); p.quadraticTo (P (0.78f, 0.25f), P (0.82f, 0.85f)); break;
            case shReject:    p.startNewSubPath (P (0.12f, 0.25f)); p.lineTo (P (0.38f, 0.25f)); p.quadraticTo (P (0.47f, 0.25f), P (0.48f, 0.85f));
                              p.startNewSubPath (P (0.52f, 0.85f)); p.quadraticTo (P (0.53f, 0.25f), P (0.62f, 0.25f)); p.lineTo (P (0.88f, 0.25f)); break;
            case shTilt:      p.startNewSubPath (P (0.12f, 0.78f)); p.cubicTo (P (0.5f, 0.78f), P (0.5f, 0.22f), P (0.88f, 0.22f)); break;
            default: break;
        }
        g.setColour (c);
        g.strokePath (p, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));
    }
}
