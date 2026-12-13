#include "Graph.h"
#include "PluginProcessor.h"

namespace mgf
{
    using namespace juce;

    namespace
    {
        constexpr float kFMin = 20.0f, kFMax = 20000.0f;
        const float kLogRange = std::log (kFMax / kFMin);

        String hzText (float f)
        {
            if (f >= 1000.0f) return String (f / 1000.0f, f >= 10000.0f ? 1 : 2).replace (".", ",") + " kHz";
            return String (roundToInt (f)) + " Hz";
        }
    }

    // ============================================================================================
    BandPanel::BandPanel (UIContext& c, ReductionGraph& g)
        : ctx (c), graph (g),
          power (Icon::power, [this] { if (band >= 0) graph.toggleOn ({ band }); }),
          listen (Icon::headphones, [this] { if (band >= 0) graph.toggleListen (band); }),
          trash (Icon::trash, [this] { if (band >= 0) graph.deleteBands ({ band }); })
    {
        for (auto* b : { &power, &listen, &trash }) addAndMakeVisible (b);
        power.setTooltip (PL ("Włącz / omiń pasmo (także dwuklik na węźle)"));
        listen.setTooltip (PL ("Odsłuch pasma: domyślnie sygnał delta pasma (Alt + przeciąganie węzła)"));
        trash.setTooltip (PL ("Usuń pasmo"));
    }

    void BandPanel::setBand (int b)
    {
        if (b == band) { refresh(); return; }
        band = b;
        freq.reset(); depth.reset(); q.reset(); slope.reset(); chan.reset(); focus.reset();
        if (band < 0) { setVisible (false); return; }
        freq = std::make_unique<Knob3D> (ctx, bp (band, bFreq), PL ("częst."));
        depth = std::make_unique<Knob3D> (ctx, bp (band, bDepth), PL ("głębokość"));
        q = std::make_unique<Knob3D> (ctx, bp (band, bQ), "q");
        slope = std::make_unique<ValueBox> (ctx, bp (band, bSlope));
        chan = std::make_unique<ValueBox> (ctx, bp (band, bChan));
        focus = std::make_unique<FocusBar> (ctx, bp (band, bFocus));
        for (auto* k : { freq.get(), depth.get(), q.get() }) { k->setCompact (true); addAndMakeVisible (k); }
        depth->setBipolar (true);
        addAndMakeVisible (*slope);
        addChildComponent (*chan);
        addAndMakeVisible (*focus);
        freq->setTooltip (PL ("Częstotliwość środkowa pasma. Wpisz np. 6300, 6k3 lub 6,3k"));
        depth->setTooltip (PL ("Podbicie krzywej = więcej tłumienia w tym obszarze, obcięcie = mniej"));
        q->setTooltip (PL ("Szerokość pasma (kółko myszy na węźle)"));
        slope->setTooltip (PL ("Nachylenie filtra obcinającego"));
        focus->setTooltip (PL ("Fokus stereo pasma: przesuwa nacisk krzywej na L/M lub P/S"));
        chan->setTooltip (PL ("Zestaw kanałów, na który działa pasmo"));
        resized();
        refresh();
        setVisible (true);
    }

    void BandPanel::refresh()
    {
        if (band < 0) return;
        const int shape = roundToInt (graph.bandValue (band, bShape));
        const bool cut = shape == shLowCut || shape == shHighCut;
        const bool noDepth = cut || shape == shReject;
        if (depth != nullptr) { depth->setVisible (! noDepth); }
        if (q != nullptr) q->setVisible (! cut);
        if (slope != nullptr) slope->setVisible (cut);
        if (chan != nullptr) chan->setVisible (ctx.proc.getMap().isMulti());
        if (focus != nullptr) focus->setMsMode (ctx.proc.getValue (pStereoMode) > 0.5f);
        power.setToggled (graph.bandValue (band, bOn) > 0.5f);
        listen.setToggled (ctx.proc.listenBand.load() == band);
        listen.setActiveColour (bandColour (band));
        repaint();
    }

    void BandPanel::resized()
    {
        auto r = getLocalBounds().reduced (12, 8);
        auto col = r.removeFromLeft (40);
        badge = col.removeFromTop (30).toFloat().withSizeKeepingCentre (28, 28);
        power.setBounds (col.removeFromTop (34).withSizeKeepingCentre (30, 30));
        listen.setBounds (col.removeFromTop (34).withSizeKeepingCentre (30, 30));
        trash.setBounds (r.removeFromRight (40).withSizeKeepingCentre (34, 34));
        r.removeFromLeft (6);
        shapesArea = r.removeFromLeft (156).toFloat().withSizeKeepingCentre (152.0f, 76.0f);
        r.removeFromLeft (8);
        const int kw = 88;
        if (freq != nullptr) freq->setBounds (r.removeFromLeft (kw));
        auto dArea = r.removeFromLeft (kw);
        if (depth != nullptr) depth->setBounds (dArea);
        auto qArea = r.removeFromLeft (kw);
        if (q != nullptr) q->setBounds (qArea);
        if (slope != nullptr) slope->setBounds (qArea.withSizeKeepingCentre (kw - 6, 28).translated (0, 14));
        r.removeFromLeft (6);
        if (focus != nullptr) focus->setBounds (r.removeFromLeft (110).withSizeKeepingCentre (106, 58).translated (0, 12));
        if (chan != nullptr) chan->setBounds (r.removeFromLeft (100).withSizeKeepingCentre (94, 28).translated (0, 14));
    }

    Rectangle<float> BandPanel::shapeCell (int s) const
    {
        const float cw = shapesArea.getWidth() / 4.0f, ch = shapesArea.getHeight() / 2.0f;
        // górny rząd: obcięcie dołu, półka dolna, półka górna, obcięcie góry; dolny: dzwon, pasmowy, wycięcie, nachylenie
        const int row = s < 4 ? 0 : 1, colI = s % 4;
        return Rectangle<float> (shapesArea.getX() + cw * (float) colI, shapesArea.getY() + ch * (float) row, cw, ch).reduced (2.0f);
    }

    void BandPanel::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        drawModule (g, r, 14.0f, 0.8f);
        const auto bc = band >= 0 ? bandColour (band) : Pal::accent();
        g.setColour (bc);
        g.fillRoundedRectangle (r.withWidth (6.0f).reduced (0.0f, 10.0f), 3.0f);
        g.fillRoundedRectangle (r.withTrimmedLeft (r.getWidth() - 6.0f).reduced (0.0f, 10.0f), 3.0f);
        if (band < 0) return;
        // numer pasma
        g.setColour (bc);
        g.fillEllipse (badge);
        g.setColour (Colours::white);
        g.setFont (uiFont (16.0f, true));
        g.drawText (String (band + 1), badge, Justification::centred, false);
        // kształty
        const int cur = roundToInt (graph.bandValue (band, bShape));
        g.setColour (Pal::ink());
        g.setFont (uiFont (14.0f));
        g.drawText (PL ("kształt"), shapesArea.withHeight (16.0f).translated (0.0f, -18.0f), Justification::centred, false);
        for (int s = 0; s < kNumShapes; ++s)
        {
            auto c = shapeCell (s);
            if (s == cur)
            {
                g.setColour (Pal::knob());
                g.fillRoundedRectangle (c, 7.0f);
            }
            drawShapeIcon (g, s, c.reduced (6.0f), s == cur ? Colours::white : Pal::ink(), 2.0f);
        }
        if (focus != nullptr)
        {
            g.setColour (Pal::ink());
            g.setFont (uiFont (14.5f));
            g.drawText (PL ("fokus"), focus->getBounds().toFloat().withHeight (16.0f).translated (0.0f, -20.0f), Justification::centred, false);
        }
        if (slope != nullptr && slope->isVisible())
        {
            g.setColour (Pal::ink());
            g.setFont (uiFont (14.5f));
            g.drawText (PL ("nachylenie"), slope->getBounds().toFloat().withHeight (16.0f).translated (0.0f, -22.0f), Justification::centred, false);
        }
        if (chan != nullptr && chan->isVisible())
        {
            g.setColour (Pal::ink());
            g.setFont (uiFont (14.5f));
            g.drawText (PL ("kanały"), chan->getBounds().toFloat().withHeight (16.0f).translated (0.0f, -22.0f), Justification::centred, false);
        }
    }

    void BandPanel::mouseDown (const MouseEvent& e)
    {
        for (int s = 0; s < kNumShapes; ++s)
            if (shapeCell (s).contains (e.position)) { graph.setShape ({ band }, s); return; }
    }

    // ============================================================================================
    NodeMenu::NodeMenu (UIContext& c, ReductionGraph& g) : ctx (c), graph (g) { setSize (276, 76); }

    Rectangle<float> NodeMenu::cell (int i) const
    {
        // 0 = odsłuch, 1 = zasilanie, 2..9 = kształty, 10 = kosz
        if (i == 10) return { (float) getWidth() - 40.0f, (float) getHeight() * 0.5f - 18.0f, 36.0f, 36.0f };
        const float cw = 40.0f, ch = 34.0f, x0 = 10.0f, y0 = 4.0f;
        if (i < 2) return Rectangle<float> (x0, y0 + ch * (float) i, cw, ch).reduced (3.0f);
        const int s = i - 2;
        return Rectangle<float> (x0 + cw * (1.0f + (float) (s % 4)), y0 + ch * (float) (s / 4), cw, ch).reduced (3.0f);
    }

    void NodeMenu::showFor (int b, Point<float> p)
    {
        band = b;
        auto* parent = getParentComponent();
        if (parent == nullptr) return;
        auto r = Rectangle<int> (getWidth(), getHeight()).withCentre (p.toInt()).withBottomY ((int) p.y - 18);
        if (r.getY() < 4) r.setY ((int) p.y + 22);
        setBounds (r.constrainedWithin (parent->getLocalBounds().reduced (4)));
        setVisible (true);
        toFront (false);
    }

    void NodeMenu::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        drawModule (g, r.withTrimmedRight (34.0f), 12.0f, 0.9f);
        const auto bc = band >= 0 ? bandColour (band) : Pal::accent();
        g.setColour (bc);
        g.fillRoundedRectangle (r.withWidth (6.0f).reduced (0.0f, 8.0f), 3.0f);
        g.fillRoundedRectangle (Rectangle<float> (r.getRight() - 40.0f, r.getY() + 8.0f, 6.0f, r.getHeight() - 16.0f), 3.0f);
        if (band < 0) return;
        const int cur = roundToInt (graph.bandValue (band, bShape));
        const bool on = graph.bandValue (band, bOn) > 0.5f;
        const bool lis = ctx.proc.listenBand.load() == band;
        const auto mp = getMouseXYRelative().toFloat();
        for (int i = 0; i < 11; ++i)
        {
            auto c = cell (i);
            const bool sel = (i == 0 && lis) || (i == 1 && on) || (i >= 2 && i < 10 && i - 2 == cur);
            if (sel || i == 10)
            {
                g.setColour (i == 0 ? bc : Pal::knob());
                g.fillRoundedRectangle (c, i == 10 ? c.getHeight() * 0.5f : 7.0f);
            }
            else if (c.contains (mp))
            {
                g.setColour (Pal::boxHi());
                g.fillRoundedRectangle (c, 7.0f);
            }
            const auto col = sel || i == 10 ? Colours::white : Pal::ink();
            if (i == 0) drawIcon (g, Icon::headphones, c.reduced (6.0f), col);
            else if (i == 1) drawIcon (g, Icon::power, c.reduced (6.0f), col);
            else if (i == 10) drawIcon (g, Icon::trash, c.reduced (7.0f), col);
            else drawShapeIcon (g, i - 2, c.reduced (6.0f), col, 2.0f);
        }
    }

    void NodeMenu::mouseDown (const MouseEvent& e)
    {
        for (int i = 0; i < 11; ++i)
        {
            if (! cell (i).contains (e.position)) continue;
            auto sel = graph.getSelection();
            if (! sel.contains (band)) sel = { band };
            if (i == 0) graph.toggleListen (band);
            else if (i == 1) graph.toggleOn (sel);
            else if (i == 10) { graph.deleteBands (sel); setVisible (false); return; }
            else graph.setShape (sel, i - 2);
            repaint();
            return;
        }
    }

    // ============================================================================================
    ReductionGraph::ReductionGraph (UIContext& c) : ctx (c), panel (c, *this), nodeMenu (c, *this)
    {
        const int P = EngineDisplay::kPoints;
        redA.assign ((size_t) P, 0.0f); redB.assign ((size_t) P, 0.0f); specA.assign ((size_t) P, -120.0f);
        addChildComponent (panel);
        addChildComponent (nodeMenu);
        setWantsKeyboardFocus (true);
        ctx.addAnimated (this);
    }

    ReductionGraph::~ReductionGraph() { ctx.removeAnimated (this); }

    void ReductionGraph::resized()
    {
        plot = getLocalBounds().toFloat().reduced (2.0f);
        const int pw = jmin (getWidth() - 40, ctx.proc.getMap().isMulti() ? 820 : 760);
        panel.setBounds (Rectangle<int> (pw, 112).withCentre ({ getWidth() / 2, 0 }).withBottomY (getHeight() - 14));
    }

    float ReductionGraph::xOf (float f) const { return plot.getX() + plot.getWidth() * std::log (jmax (kFMin, f) / kFMin) / kLogRange; }
    float ReductionGraph::fOf (float x) const { return kFMin * std::exp (jlimit (0.0f, 1.0f, (x - plot.getX()) / plot.getWidth()) * kLogRange); }
    float ReductionGraph::rangeDb() const { return (float) ctx.proc.getUi ("range", 9.0); }
    float ReductionGraph::zeroY() const { return plot.getY() + plot.getHeight() * 0.45f; }
    float ReductionGraph::curvePxPerDb() const { return (zeroY() - plot.getY() - 30.0f) / 24.0f; }
    float ReductionGraph::redPxPerDb() const { return (plot.getBottom() - zeroY() - 10.0f) / rangeDb(); }

    float ReductionGraph::bandValue (int b, int k) const { return ctx.proc.getValue (bp (b, k)); }
    void  ReductionGraph::setBandValue (int b, int k, float v) { ctx.proc.setValue (bp (b, k), v); }

    Point<float> ReductionGraph::nodePos (int b) const
    {
        const int shape = roundToInt (bandValue (b, bShape));
        const float x = xOf (bandValue (b, bFreq));
        float y = zeroY();
        if (hasDepth (shape)) y -= bandValue (b, bDepth) * curvePxPerDb();
        return { x, y };
    }

    int ReductionGraph::nodeAt (Point<float> p) const
    {
        int best = -1; float bd = 15.0f;
        for (int b = 0; b < kNumBands; ++b)
        {
            if (! bandUsed (b)) continue;
            const auto n = nodePos (b);
            const int shape = roundToInt (bandValue (b, bShape));
            const bool pill = shape == shLowCut || shape == shHighCut;
            const float d = pill ? std::hypot (p.x - n.x, jmax (0.0f, std::abs (p.y - n.y) - 14.0f)) : p.getDistanceFrom (n);
            if (d < bd) { bd = d; best = b; }
        }
        return best;
    }

    void ReductionGraph::buildCurve (int chanIdx, std::vector<float>& out) const
    {
        const auto map = ctx.proc.getMap();
        const bool multi = map.isMulti();
        const int c = jlimit (0, map.num - 1, chanIdx);
        const int role = map.num == 1 ? -1 : (map.ch[c].side < 0 ? 0 : (map.ch[c].side > 0 ? 1 : -1));
        const auto v = ctx.proc.currentValues();
        BandSpec bands[kNumBands];
        float w[kNumBands];
        for (int b = 0; b < kNumBands; ++b)
        {
            bands[b] = bandFromValues (v, b);
            if (! multi) bands[b].chan = 0;
            w[b] = bandChannelWeight (bands[b], role, map.ch[c].set);
        }
        const int n = jmax (2, (int) plot.getWidth() / 2);
        out.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
            out[(size_t) i] = curveDb (bands, w, kNumBands, fOf (plot.getX() + plot.getWidth() * (float) i / (float) (n - 1)));
    }

    void ReductionGraph::tick (float dt)
    {
        auto& d = ctx.proc.engine.display;
        const auto map = ctx.proc.getMap();
        const int a = jlimit (0, map.num - 1, ctx.dispA), b = jlimit (0, map.num - 1, ctx.dispB);
        const int P = EngineDisplay::kPoints;
        const float rel = jmin (1.0f, dt * 9.0f), sp = jmin (1.0f, dt * 6.0f);
        for (int i = 0; i < P; ++i)
        {
            const float ta = d.red[a][i].load (std::memory_order_relaxed), tb = d.red[b][i].load (std::memory_order_relaxed);
            redA[(size_t) i] = ta < redA[(size_t) i] ? redA[(size_t) i] + (ta - redA[(size_t) i]) * jmin (1.0f, dt * 30.0f) : redA[(size_t) i] + (ta - redA[(size_t) i]) * rel;
            redB[(size_t) i] = tb < redB[(size_t) i] ? redB[(size_t) i] + (tb - redB[(size_t) i]) * jmin (1.0f, dt * 30.0f) : redB[(size_t) i] + (tb - redB[(size_t) i]) * rel;
            specA[(size_t) i] += (d.spec[a][i].load (std::memory_order_relaxed) - specA[(size_t) i]) * sp;
        }
        pulse += dt;
        // krzywa przeliczana tylko po zmianie pasm / fokusu / kanałów / rozmiaru
        std::vector<float> key { (float) a, (float) b, (float) map.num, plot.getWidth(), ctx.proc.getValue (pFocus), ctx.proc.getValue (pStereoMode) };
        for (int i = kBandBase; i < kSetBase; ++i) key.push_back (ctx.proc.getValue (i));
        if (key != curveKey)
        {
            curveKey = key;
            buildCurve (a, curveA);
            if (map.num > 1) buildCurve (b, curveB); else curveB.clear();
        }
        if (panel.isVisible()) panel.refresh();
        repaint();
    }

    void ReductionGraph::paint (Graphics& g)
    {
        const auto r = plot;
        const float y0 = zeroY();
        const float rp = redPxPerDb(), cp = curvePxPerDb();
        const auto map = ctx.proc.getMap();
        const bool stereoView = map.num > 1;

        // tło: górna część (krzywa) i dolna (sygnał)
        Path clip; clip.addRoundedRectangle (r, 14.0f);
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (clip);
        ColourGradient top (Pal::graphTop().brighter (0.05f), 0.0f, r.getY(), Pal::graphMid(), 0.0f, y0, false);
        g.setGradientFill (top);
        g.fillRect (r);

        // podświetlenie obszaru pochylenia
        if (ctx.tiltHover != 0)
        {
            const float xa = xOf (ctx.tiltHover == 1 ? 300.0f : 1000.0f), xb = xOf (ctx.tiltHover == 1 ? 1000.0f : 2000.0f);
            const auto gc = Pal::accent().withAlpha (0.28f + 0.08f * std::sin (pulse * 5.0f));
            if (ctx.tiltHover == 1)
            {
                g.setColour (gc); g.fillRect (Rectangle<float> (r.getX(), r.getY(), xa - r.getX(), r.getHeight()));
                ColourGradient fade (gc, xa, 0.0f, gc.withAlpha (0.0f), xb, 0.0f, false);
                g.setGradientFill (fade); g.fillRect (Rectangle<float> (xa, r.getY(), xb - xa, r.getHeight()));
            }
            else
            {
                g.setColour (gc); g.fillRect (Rectangle<float> (xb, r.getY(), r.getRight() - xb, r.getHeight()));
                ColourGradient fade (gc.withAlpha (0.0f), xa, 0.0f, gc, xb, 0.0f, false);
                g.setGradientFill (fade); g.fillRect (Rectangle<float> (xa, r.getY(), xb - xa, r.getHeight()));
            }
        }

        // siatka
        const float freqs[] = { 50, 100, 250, 500, 1000, 2000, 4000, 8000, 16000 };
        const char* labels[] = { "50", "100", "250", "500", "1k", "2k", "4k", "8k", "16k" };
        g.setFont (uiFont (15.5f));
        for (int i = 0; i < 9; ++i)
        {
            const float x = xOf (freqs[i]);
            g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.08f : 0.32f));
            g.drawVerticalLine (roundToInt (x), r.getY() + 26.0f, r.getBottom());
            g.setColour (Pal::ink().withAlpha (0.8f));
            g.drawText (labels[i], Rectangle<float> (x - 30.0f, r.getY() + 6.0f, 60.0f, 18.0f), Justification::centred, false);
        }

        // widmo wejścia (subtelnie w górnej części)
        {
            Path sp;
            const int P = EngineDisplay::kPoints;
            const float top0 = r.getY() + 28.0f, bot0 = y0;
            for (int i = 0; i < P; ++i)
            {
                const float x = r.getX() + r.getWidth() * (float) i / (float) (P - 1);
                const float v = jlimit (0.0f, 1.0f, (specA[(size_t) i] + 110.0f) / 100.0f);
                const float y = bot0 - v * (bot0 - top0);
                if (i == 0) sp.startNewSubPath (x, y); else sp.lineTo (x, y);
            }
            Path fill (sp);
            fill.lineTo (r.getRight(), y0); fill.lineTo (r.getX(), y0); fill.closeSubPath();
            g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.05f : 0.18f));
            g.fillPath (fill);
            g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.12f : 0.35f));
            g.strokePath (sp, PathStrokeType (1.0f));
        }

        // sygnał z wcięciami redukcji - kolorowe wypełnienie
        auto redPath = [&] (const std::vector<float>& red)
        {
            Path p;
            const int P = (int) red.size();
            for (int i = 0; i < P; ++i)
            {
                const float x = r.getX() + r.getWidth() * (float) i / (float) (P - 1);
                const float y = jmin (r.getBottom(), y0 - red[(size_t) i] * rp);
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            return p;
        };
        {
            Path edge = redPath (redA);
            Path fill (edge);
            fill.lineTo (r.getRight(), r.getBottom()); fill.lineTo (r.getX(), r.getBottom()); fill.closeSubPath();
            ColourGradient rb (Pal::rainbow (0.0f), r.getX(), 0.0f, Pal::rainbow (1.0f), r.getRight(), 0.0f, false);
            for (int i = 1; i < 7; ++i) rb.addColour ((double) i / 7.0, Pal::rainbow ((float) i / 7.0f));
            g.setGradientFill (rb);
            g.setOpacity (Pal::highContrast ? 0.55f : 0.78f);
            g.fillPath (fill);
            g.setOpacity (1.0f);
            ColourGradient shade (Colours::white.withAlpha (0.0f), 0.0f, y0, Colours::black.withAlpha (Pal::highContrast ? 0.35f : 0.16f), 0.0f, r.getBottom(), false);
            g.setGradientFill (shade);
            g.fillPath (fill);
            g.setColour (Colours::white.withAlpha (0.75f));
            g.strokePath (edge, PathStrokeType (1.4f));
            if (stereoView)
            {
                bool differs = false;
                for (size_t i = 0; i < redA.size() && ! differs; ++i) differs = std::abs (redA[i] - redB[i]) > 0.3f;
                if (differs)
                {
                    Path eb = redPath (redB);
                    g.setColour (Pal::knob().withAlpha (0.55f));
                    g.strokePath (eb, PathStrokeType (1.6f));
                }
            }
        }

        // linie skali redukcji
        {
            const float range = rangeDb();
            const float step = range <= 3.0f ? 1.0f : (range <= 9.0f ? 3.0f : (range <= 18.0f ? 6.0f : (range <= 24.0f ? 6.0f : 10.0f)));
            g.setFont (uiFont (15.0f));
            for (float db = step; db <= range + 0.01f; db += step)
            {
                const float y = y0 + db * rp;
                g.setColour (Colours::white.withAlpha (0.22f));
                g.drawHorizontalLine (roundToInt (y), r.getX(), r.getRight());
                const auto lr = Rectangle<float> (r.getRight() - 46.0f, y - 18.0f, 40.0f, 16.0f);
                if (lr.intersects (rangeBox().expanded (2.0f))) continue;
                g.setColour (Pal::ink().withAlpha (0.75f));
                g.drawText ("-" + String (roundToInt (db)), lr, Justification::centredRight, false);
            }
            g.setColour (Colours::white.withAlpha (0.5f));
            g.drawHorizontalLine (roundToInt (y0), r.getX(), r.getRight());
        }

        // maks. cięcie - szary obszar granicy
        const float maxCut = ctx.proc.getValue (pMaxCut);
        if (maxCut > 0.25f)
        {
            const float y = y0 + maxCut * rp;
            if (y < r.getBottom())
            {
                g.setColour (Colour (0xff6b6f86).withAlpha (0.35f));
                g.fillRect (Rectangle<float> (r.getX(), y, r.getWidth(), r.getBottom() - y));
                g.setColour (Pal::ink().withAlpha (0.7f));
                Path line, dash;
                line.startNewSubPath (r.getX(), y); line.lineTo (r.getRight(), y);
                const float dl[] = { 6.0f, 5.0f };
                PathStrokeType (1.4f).createDashedStroke (dash, line, dl, 2);
                g.fillPath (dash);
                g.setFont (uiFont (13.0f, true));
                g.drawText (PL ("maks. cięcie"), Rectangle<float> (r.getX() + 10.0f, y + 3.0f, 120.0f, 16.0f), Justification::centredLeft, false);
            }
        }

        // krzywa głębokości
        auto curvePath = [&] (const std::vector<float>& c)
        {
            Path p;
            const int n = (int) c.size();
            for (int i = 0; i < n; ++i)
            {
                const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1);
                const float y = jlimit (r.getY() + 2.0f, r.getBottom() + 40.0f, y0 - c[(size_t) i] * cp);
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            return p;
        };
        if (! curveB.empty())
        {
            bool differs = false;
            for (size_t i = 0; i < curveA.size() && i < curveB.size() && ! differs; ++i) differs = std::abs (curveA[i] - curveB[i]) > 0.05f;
            if (differs)
            {
                g.setColour (Pal::knob().withAlpha (0.55f));
                g.strokePath (curvePath (curveB), PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded));
            }
        }
        if (! curveA.empty())
        {
            auto cpA = curvePath (curveA);
            g.setColour (Colours::black.withAlpha (0.12f));
            g.strokePath (cpA, PathStrokeType (4.5f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (0.0f, 1.5f));
            g.setColour (Colours::white.withAlpha (0.95f));
            g.strokePath (cpA, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        // węzły
        const int listenB = ctx.proc.listenBand.load();
        for (int b = 0; b < kNumBands; ++b)
        {
            if (! bandUsed (b)) continue;
            const auto n = nodePos (b);
            const int shape = roundToInt (bandValue (b, bShape));
            const bool on = bandValue (b, bOn) > 0.5f;
            const bool sel = selection.contains (b), hov = hoverNode == b;
            const auto col = bandColour (b);
            const bool pill = shape == shLowCut || shape == shHighCut;
            auto body = pill ? Rectangle<float> (18.0f, 44.0f).withCentre (n) : Rectangle<float> (hov || sel ? 26.0f : 22.0f, hov || sel ? 26.0f : 22.0f).withCentre (n);
            if (sel)
            {
                const float pr = 6.0f + 3.0f * std::sin (pulse * 4.0f);
                g.setColour (col.withAlpha (0.25f));
                g.fillRoundedRectangle (body.expanded (pr), (body.getWidth() + pr * 2.0f) * 0.5f);
            }
            if (b == listenB)
            {
                const float pr = 10.0f + 6.0f * (0.5f + 0.5f * std::sin (pulse * 6.0f));
                g.setColour (col.withAlpha (0.3f));
                g.drawEllipse (Rectangle<float> (pr * 2.0f + 22.0f, pr * 2.0f + 22.0f).withCentre (n), 2.0f);
                drawIcon (g, Icon::headphones, Rectangle<float> (18.0f, 18.0f).withCentre (n.translated (0.0f, -30.0f)), col);
            }
            g.setColour (Colours::black.withAlpha (0.18f));
            g.fillRoundedRectangle (body.translated (0.0f, 2.0f), body.getWidth() * 0.5f);
            g.setColour (Colours::white);
            g.fillRoundedRectangle (body, body.getWidth() * 0.5f);
            auto inner = body.reduced (4.0f);
            if (on)
            {
                ColourGradient ng (col.brighter (0.3f), inner.getX(), inner.getY(), col.darker (0.15f), inner.getX(), inner.getBottom(), false);
                g.setGradientFill (ng);
                g.fillRoundedRectangle (inner, inner.getWidth() * 0.5f);
            }
            else
            {
                g.setColour (col);
                g.drawRoundedRectangle (inner.reduced (1.0f), inner.getWidth() * 0.5f, 2.0f);
            }
            if (hov || sel)
            {
                g.setColour (Pal::ink());
                g.setFont (uiFont (13.0f, true));
                g.drawText (String (b + 1), Rectangle<float> (20.0f, 16.0f).withCentre (n.translated (0.0f, pill ? -32.0f : -22.0f)), Justification::centred, false);
            }
        }

        // odczyt częstotliwości przy kursorze
        const bool showFreq = mouseInside && (ctx.proc.settings->get (GlobalSettings::freqCursor) || dragNode >= 0 || hoverNode >= 0);
        if (showFreq && ! panel.getBounds().toFloat().contains (mouse))
        {
            String txt;
            if (dragNode >= 0 || hoverNode >= 0)
            {
                const int b = dragNode >= 0 ? dragNode : hoverNode;
                txt = hzText (bandValue (b, bFreq));
                const int shape = roundToInt (bandValue (b, bShape));
                if (hasDepth (shape)) txt << "  " << (bandValue (b, bDepth) > 0 ? "+" : "") << String (bandValue (b, bDepth), 1).replace (".", ",");
                if (shape != shLowCut && shape != shHighCut) txt << "  q " << String (bandValue (b, bQ), 2).replace (".", ",");
            }
            else txt = hzText (fOf (mouse.x));
            g.setFont (uiFont (14.0f, true));
            const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), txt) + 16.0f;
            auto box = Rectangle<float> (tw, 22.0f).withPosition (mouse.translated (14.0f, -30.0f));
            if (box.getRight() > r.getRight()) box.setX (mouse.x - tw - 10.0f);
            drawValueBox (g, box, txt, false, false, 14.0f);
        }

        // zaznaczanie ramką
        if (boxSelecting)
        {
            g.setColour (Pal::accent().withAlpha (0.15f));
            g.fillRect (boxRect);
            g.setColour (Pal::accent());
            g.drawRect (boxRect, 1.0f);
        }

        // znaczniki stanu
        {
            StringArray tags;
            if (ctx.proc.getValue (pBypass) > 0.5f) tags.add ("BYPASS");
            if (ctx.proc.getValue (pScListen) > 0.5f) tags.add (PL ("ODSŁUCH SIDECHAIN"));
            else if (listenB >= 0 && bandUsed (listenB)) tags.add (PL ("ODSŁUCH PASMA ") + String (listenB + 1));
            else if (ctx.proc.getValue (pDelta) > 0.5f) tags.add ("DELTA");
            if (ctx.proc.getValue (pLowLat) > 0.5f || ctx.proc.settings->get (GlobalSettings::lowLatAll)) tags.add (PL ("NISKA LATENCJA"));
            if (ctx.dispLabel.isNotEmpty()) tags.add (ctx.dispLabel);
            float x = r.getX() + 14.0f;
            for (const auto& t : tags)
            {
                g.setFont (uiFont (13.0f, true));
                const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), t) + 18.0f;
                auto tb = Rectangle<float> (x, r.getY() + 30.0f, tw, 22.0f);
                g.setColour (Pal::knob().withAlpha (0.85f));
                g.fillRoundedRectangle (tb, 11.0f);
                g.setColour (Colours::white);
                g.drawText (t, tb, Justification::centred, false);
                x += tw + 6.0f;
            }
        }

        // wybór zakresu
        {
            auto rb = rangeBox();
            drawValueBox (g, rb, "-" + String (roundToInt (rangeDb())) + "    ", rb.contains (mouse), false, 15.0f);
            drawIcon (g, Icon::down, rb.removeFromRight (22.0f), Pal::ink());
        }
        g.setColour (Colours::black.withAlpha (0.2f));
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.2f);
    }

    Rectangle<float> ReductionGraph::rangeBox() const
    {
        return Rectangle<float> (68.0f, 28.0f).withPosition (plot.getRight() - 78.0f, plot.getBottom() - 38.0f);
    }

    // ---- interakcja ------------------------------------------------------------------------------
    void ReductionGraph::mouseMove (const MouseEvent& e)
    {
        mouse = e.position;
        mouseInside = true;
        hoverNode = nodeAt (e.position);
        setMouseCursor (hoverNode >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor);
    }

    void ReductionGraph::mouseExit (const MouseEvent&) { mouseInside = false; hoverNode = -1; }

    void ReductionGraph::mouseDown (const MouseEvent& e)
    {
        grabKeyboardFocus();
        mouse = e.position;
        nodeMenu.setVisible (false);
        if (rangeBox().contains (e.position)) { showRangeMenu(); return; }
        const int n = nodeAt (e.position);
        if (e.mods.isPopupMenu())
        {
            if (n >= 0)
            {
                if (! selection.contains (n)) select (n);
                nodeMenu.showFor (n, nodePos (n));
            }
            else showCreateMenu (e.position);
            return;
        }
        if (n >= 0)
        {
            if (e.mods.isShiftDown()) { if (selection.contains (n)) selection.removeFirstMatchingValue (n); else selection.add (n); updatePanel(); }
            else if (! selection.contains (n)) select (n);
            dragNode = n;
            dragStart = e.position;
            ctrlDrag = e.mods.isCommandDown();
            dragStarts.clear();
            ctx.proc.undoManager.beginNewTransaction (PL ("Pasmo"));
            for (int b : selection)
            {
                dragStarts.add ({ b, bandValue (b, bFreq), bandValue (b, bDepth), bandValue (b, bQ) });
                for (int k : { (int) bFreq, (int) bDepth, (int) bQ }) ctx.proc.param (bp (b, k))->beginChangeGesture();
            }
            if (e.mods.isAltDown() || ctx.proc.settings->get (GlobalSettings::listenOnDrag))
            {
                listenByDrag = n;
                ctx.proc.listenBand.store (n);
            }
            return;
        }
        if (! e.mods.isShiftDown()) clearSelection();
        boxSelecting = true;
        dragStart = e.position;
        boxRect = {};
    }

    void ReductionGraph::mouseDrag (const MouseEvent& e)
    {
        mouse = e.position;
        if (dragNode >= 0)
        {
            const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
            const float dx = (e.position.x - dragStart.x) * fine, dy = (e.position.y - dragStart.y) * fine;
            for (const auto& s : dragStarts)
            {
                const int shape = roundToInt (bandValue (s.band, bShape));
                auto setP = [this] (int b, int k, float v)
                {
                    auto* p = ctx.proc.param (bp (b, k));
                    p->setValueNotifyingHost (p->convertTo0to1 (v));
                };
                if (ctrlDrag || e.mods.isCommandDown())
                {
                    if (shape != shLowCut && shape != shHighCut)
                        setP (s.band, bQ, jlimit (0.1f, 10.0f, s.q * std::pow (2.0f, -dy / 60.0f)));
                    continue;
                }
                const float f = s.freq * std::exp (dx / plot.getWidth() * kLogRange);
                setP (s.band, bFreq, jlimit (kFMin, kFMax, f));
                if (hasDepth (shape)) setP (s.band, bDepth, jlimit (-12.0f, 12.0f, s.depth - dy / curvePxPerDb()));
            }
            return;
        }
        if (boxSelecting)
        {
            boxRect = Rectangle<float> (dragStart, e.position);
            juce::Array<int> sel;
            for (int b = 0; b < kNumBands; ++b) if (bandUsed (b) && boxRect.contains (nodePos (b))) sel.add (b);
            if (sel != selection) { selection = sel; updatePanel(); }
        }
    }

    void ReductionGraph::mouseUp (const MouseEvent&)
    {
        if (dragNode >= 0)
        {
            for (const auto& s : dragStarts)
                for (int k : { (int) bFreq, (int) bDepth, (int) bQ }) ctx.proc.param (bp (s.band, k))->endChangeGesture();
            dragStarts.clear();
            dragNode = -1;
            if (listenByDrag >= 0) { ctx.proc.listenBand.store (-1); listenByDrag = -1; }
            if (ctx.onParamsTouched) ctx.onParamsTouched();
        }
        boxSelecting = false;
    }

    void ReductionGraph::mouseDoubleClick (const MouseEvent& e)
    {
        if (rangeBox().contains (e.position)) return;
        const int n = nodeAt (e.position);
        if (n >= 0)
        {
            auto sel = selection.contains (n) ? selection : juce::Array<int> { n };
            toggleOn (sel);
            return;
        }
        const float f = fOf (e.position.x);
        int shape = shBell;
        if (e.mods.isCommandDown()) shape = shBandpass;
        else if (f < 35.0f) shape = shLowCut;
        else if (f > 15000.0f) shape = shHighCut;
        const float depth = jlimit (-12.0f, 12.0f, (zeroY() - e.position.y) / curvePxPerDb());
        createBand (shape, shape == shLowCut ? 80.0f : (shape == shHighCut ? 16000.0f : f), hasDepth (shape) ? std::round (depth * 2.0f) / 2.0f : 0.0f);
    }

    void ReductionGraph::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
    {
        const int n = nodeAt (e.position);
        if (n < 0) return;
        const float dir = (w.deltaY > 0 ? 1.0f : -1.0f) * (w.isReversed ? -1.0f : 1.0f);
        if (e.mods.isCommandDown())
            setBandValue (n, bFocus, jlimit (-100.0f, 100.0f, bandValue (n, bFocus) + 10.0f * dir));
        else
        {
            const int shape = roundToInt (bandValue (n, bShape));
            if (shape == shLowCut || shape == shHighCut)
                setBandValue (n, bSlope, jlimit (0.0f, 5.0f, bandValue (n, bSlope) + dir));
            else
                setBandValue (n, bQ, jlimit (0.1f, 10.0f, bandValue (n, bQ) * std::pow (2.0f, dir * (e.mods.isShiftDown() ? 0.04f : 0.15f))));
        }
    }

    bool ReductionGraph::keyPressed (const KeyPress& k)
    {
        if ((k.isKeyCode (KeyPress::deleteKey) || k.isKeyCode (KeyPress::backspaceKey)) && ! selection.isEmpty())
        {
            deleteBands (selection);
            return true;
        }
        return false;
    }

    // ---- operacje na pasmach ---------------------------------------------------------------------
    int ReductionGraph::createBand (int shape, float freq, float depth)
    {
        int b = -1;
        for (int i = 0; i < kNumBands && b < 0; ++i) if (! bandUsed (i)) b = i;
        if (b < 0) return -1;
        ctx.proc.undoManager.beginNewTransaction (PL ("Nowe pasmo"));
        setBandValue (b, bShape, (float) shape);
        setBandValue (b, bFreq, freq);
        setBandValue (b, bDepth, depth);
        setBandValue (b, bQ, shape == shBandpass ? 0.8f : 1.0f);
        setBandValue (b, bSlope, 1);
        setBandValue (b, bFocus, 0);
        setBandValue (b, bChan, 0);
        setBandValue (b, bOn, 1);
        setBandValue (b, bUsed, 1);
        select (b);
        if (ctx.onParamsTouched) ctx.onParamsTouched();
        return b;
    }

    void ReductionGraph::deleteBands (const juce::Array<int>& bands)
    {
        ctx.proc.undoManager.beginNewTransaction (PL ("Usuń pasmo"));
        for (int b : bands)
        {
            setBandValue (b, bUsed, 0);
            if (ctx.proc.listenBand.load() == b) ctx.proc.listenBand.store (-1);
        }
        clearSelection();
        nodeMenu.setVisible (false);
        if (ctx.onParamsTouched) ctx.onParamsTouched();
    }

    void ReductionGraph::setShape (const juce::Array<int>& bands, int shape)
    {
        ctx.proc.undoManager.beginNewTransaction (PL ("Kształt pasma"));
        for (int b : bands) setBandValue (b, bShape, (float) shape);
        updatePanel();
        if (ctx.onParamsTouched) ctx.onParamsTouched();
    }

    void ReductionGraph::toggleOn (const juce::Array<int>& bands)
    {
        if (bands.isEmpty()) return;
        ctx.proc.undoManager.beginNewTransaction (PL ("Pasmo wł./wył."));
        const bool target = bandValue (bands[0], bOn) < 0.5f;
        for (int b : bands) setBandValue (b, bOn, target ? 1.0f : 0.0f);
        updatePanel();
        if (ctx.onParamsTouched) ctx.onParamsTouched();
    }

    void ReductionGraph::toggleListen (int band)
    {
        ctx.proc.listenBand.store (ctx.proc.listenBand.load() == band ? -1 : band);
        updatePanel();
    }

    void ReductionGraph::select (int band, bool add)
    {
        if (! add) selection.clearQuick();
        selection.addIfNotAlreadyThere (band);
        updatePanel();
    }

    void ReductionGraph::clearSelection()
    {
        selection.clearQuick();
        updatePanel();
    }

    void ReductionGraph::updatePanel()
    {
        panel.setBand (selection.isEmpty() ? -1 : selection[0]);
        if (onSelectionChanged) onSelectionChanged();
    }

    void ReductionGraph::showCreateMenu (Point<float> p)
    {
        PopupMenu m;
        m.addSectionHeader (PL ("Nowe pasmo: ") + hzText (fOf (p.x)));
        const auto names = shapeNames();
        for (int s = 0; s < kNumShapes; ++s) m.addItem (s + 1, names[s]);
        SafePointer<ReductionGraph> self (this);
        m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (Rectangle<int> ((int) p.x, (int) p.y, 1, 1))), [self, p] (int r)
        {
            if (self == nullptr || r <= 0) return;
            const int shape = r - 1;
            const float depth = jlimit (-12.0f, 12.0f, (self->zeroY() - p.y) / self->curvePxPerDb());
            self->createBand (shape, self->fOf (p.x), self->hasDepth (shape) ? std::round (depth * 2.0f) / 2.0f : 0.0f);
        });
    }

    void ReductionGraph::showRangeMenu()
    {
        PopupMenu m;
        m.addSectionHeader (PL ("Zakres wykresu redukcji"));
        const int vals[] = { 3, 6, 9, 12, 18, 24, 40 };
        const int cur = roundToInt (rangeDb());
        for (int v : vals) m.addItem (v, "-" + String (v) + " dB", true, v == cur);
        SafePointer<ReductionGraph> self (this);
        m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (rangeBox().toNearestInt())), [self] (int r)
        {
            if (self != nullptr && r > 0) self->ctx.proc.setUi ("range", r);
        });
    }
}
