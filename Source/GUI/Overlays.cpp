#include "Overlays.h"
#include "PluginProcessor.h"

namespace mgf
{
    using namespace juce;

    namespace
    {
        void chipPaint (Graphics& g, Rectangle<float> r, const String& t, bool on, bool hover, Colour c)
        {
            const float cr = r.getHeight() * 0.5f;
            g.setColour (Colours::black.withAlpha (0.07f));
            g.fillRoundedRectangle (r.translated (0.0f, 1.5f), cr);
            if (on)
            {
                ColourGradient cg (c.brighter (0.15f), r.getX(), r.getY(), c.darker (0.15f), r.getRight(), r.getBottom(), false);
                g.setGradientFill (cg);
            }
            else g.setColour (hover ? Pal::boxHi() : Pal::box().withAlpha (Pal::highContrast ? 1.0f : 0.8f));
            g.fillRoundedRectangle (r, cr);
            g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.15f : 0.85f));
            g.drawRoundedRectangle (r.reduced (0.5f), cr, 1.0f);
            g.setColour (on ? Colours::white : Pal::ink());
            g.setFont (uiFont (jmin (17.0f, r.getHeight() * 0.46f), on));
            g.drawFittedText (t, r.reduced (8.0f, 0.0f).toNearestInt(), Justification::centred, 1, 0.8f);
        }
    }

    // ============================================================================================
    AIPanel::AIPanel (UIContext& c) : ctx (c)
    {
        ctx.addAnimated (this);
        setWantsKeyboardFocus (true);
        source = (int) ctx.proc.getUi ("aiSource", 0);
        goal = (int) ctx.proc.getUi ("aiGoal", 0);
    }

    AIPanel::~AIPanel() { ctx.removeAnimated (this); }

    void AIPanel::open()
    {
        if (state == done) state = idle;
        setVisible (true);
        toFront (true);
        grabKeyboardFocus();
    }

    void AIPanel::start()
    {
        if (state == listening || state == thinking) return;
        ctx.proc.analyzer.start();
        state = listening;
        message = PL ("Słucham... odtwórz nagranie (ok. 6 s sygnału).");
        haveResult = false;
        repaint();
    }

    void AIPanel::resized()
    {
        auto r = getLocalBounds().toFloat().reduced (30.0f, 24.0f);
        titleR = r.removeFromTop (78.0f);
        r.removeFromTop (8.0f);
        auto left = r.removeFromLeft (r.getWidth() * 0.56f);
        r.removeFromLeft (24.0f);
        srcR = left.removeFromTop (34.0f + 3.0f * 50.0f);
        left.removeFromTop (14.0f);
        goalR = left.removeFromTop (34.0f + 2.0f * 50.0f + 28.0f);
        left.removeFromTop (10.0f);
        bigBtn = left.withSizeKeepingCentre (jmin (left.getWidth(), 360.0f), jmin (left.getHeight(), 120.0f));
        resultR = r;
        chartR = resultR.removeFromTop (resultR.getHeight() * 0.42f).reduced (0.0f, 6.0f);
        closeBtn = Rectangle<float> (130.0f, 40.0f).withPosition (getWidth() - 30.0f - 130.0f, getHeight() - 24.0f - 40.0f);
        undoBtn = closeBtn.translated (-142.0f, 0.0f);
    }

    Rectangle<float> AIPanel::chip (int i) const
    {
        const float w = srcR.getWidth() / 5.0f;
        return Rectangle<float> (srcR.getX() + w * (float) (i % 5), srcR.getY() + 34.0f + 50.0f * (float) (i / 5), w, 50.0f).reduced (4.0f, 5.0f);
    }

    Rectangle<float> AIPanel::goalChip (int i) const
    {
        const float w = goalR.getWidth() / 3.0f;
        return Rectangle<float> (goalR.getX() + w * (float) (i % 3), goalR.getY() + 34.0f + 50.0f * (float) (i / 3), w, 50.0f).reduced (4.0f, 5.0f);
    }

    void AIPanel::tick (float dt)
    {
        if (! isVisible()) return;
        spin += dt;
        auto& p = ctx.proc;
        if (state == listening && p.analyzer.hasResult())
        {
            auto r = p.analyzer.takeResult();
            if (r.seconds < 1.0f || r.left.size() < 4096)
            {
                state = idle;
                message = PL ("Za mało sygnału - odtwórz nagranie i spróbuj ponownie.");
            }
            else
            {
                p.launchAI (std::move (r), source, goal);
                state = thinking;
                message = PL ("Analizuję rezonanse i symuluję ustawienia...");
            }
        }
        if (state == thinking)
        {
            GFAI::Suggestion s;
            if (p.takeAISuggestion (s))
            {
                p.applyAI (s);
                result = std::move (s);
                haveResult = true;
                state = done;
                message = PL ("Gotowe - ustawienia zastosowane.");
            }
        }
        repaint();
    }

    void AIPanel::paint (Graphics& g)
    {
        auto& p = ctx.proc;
        drawModule (g, getLocalBounds().toFloat().reduced (4.0f), 20.0f, 1.2f, Pal::accent().withAlpha (0.07f));
        const auto mp = getMouseXYRelative().toFloat();

        // tytuł
        {
            auto t = titleR;
            auto ic = t.removeFromLeft (64.0f).withSizeKeepingCentre (56.0f, 56.0f);
            ColourGradient cg (Pal::rainbow (0.0f), ic.getX(), ic.getY(), Pal::rainbow (0.9f), ic.getRight(), ic.getBottom(), false);
            g.setGradientFill (cg);
            g.fillEllipse (ic);
            Graphics::ScopedSaveState ss (g);
            drawIcon (g, Icon::ai, ic.reduced (12.0f), Colours::white);
            t.removeFromLeft (12.0f);
            g.setColour (Pal::ink());
            g.setFont (uiFont (30.0f, true));
            g.drawText (PL ("AI · asystent wygładzania"), t.removeFromTop (40.0f), Justification::centredLeft, false);
            g.setColour (Pal::inkDim());
            g.setFont (uiFont (16.5f));
            g.drawText (PL ("Wybierz źródło i cel, kliknij SŁUCHAJ I DOBIERZ i odtwórz nagranie. AI znajdzie rezonanse i ustawi wtyczkę."),
                        t, Justification::centredLeft, false);
        }

        // źródło
        g.setColour (Pal::accent());
        g.setFont (uiFont (20.0f, true));
        g.drawText (PL ("Co przetwarzasz?"), srcR.withHeight (30.0f), Justification::centredLeft, false);
        const auto srcNames = GFAI::sourceNames();
        for (int i = 0; i < srcNames.size(); ++i)
            chipPaint (g, chip (i), srcNames[i], i == source, chip (i).contains (mp), Pal::rainbow ((float) i / 14.0f).darker (0.15f));

        // cel
        g.setColour (Pal::accent());
        g.setFont (uiFont (20.0f, true));
        g.drawText (PL ("Cel"), goalR.withHeight (30.0f), Justification::centredLeft, false);
        const auto goals = GFAI::goalNames();
        for (int i = 0; i < goals.size(); ++i)
            chipPaint (g, goalChip (i), goals[i], i == goal, goalChip (i).contains (mp), Pal::accent());
        g.setColour (Pal::inkDim());
        g.setFont (uiFont (15.5f));
        g.drawText (GFAI::goalHint (goal), goalR.withTrimmedTop (goalR.getHeight() - 26.0f), Justification::centredLeft, false);

        // duży przycisk
        {
            auto b = bigBtn;
            const bool busy = state == listening || state == thinking;
            const float prog = state == listening ? p.analyzer.getProgress() : (state == thinking ? p.getAIProgress() : (state == done ? 1.0f : 0.0f));
            g.setColour (Colours::black.withAlpha (0.12f));
            g.fillRoundedRectangle (b.translated (0.0f, 3.0f), b.getHeight() * 0.5f);
            ColourGradient cg (Pal::rainbow (0.05f), b.getX(), b.getY(), Pal::rainbow (0.85f), b.getRight(), b.getBottom(), false);
            cg.addColour (0.5, Pal::rainbow (0.4f));
            g.setGradientFill (cg);
            g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
            if (b.contains (mp) && ! busy) { g.setColour (Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (b, b.getHeight() * 0.5f); }
            // pasek postępu
            if (busy || state == done)
            {
                auto pr = b.reduced (14.0f).removeFromBottom (8.0f);
                g.setColour (Colours::white.withAlpha (0.35f));
                g.fillRoundedRectangle (pr, 4.0f);
                g.setColour (Colours::white);
                g.fillRoundedRectangle (pr.withWidth (pr.getWidth() * jlimit (0.0f, 1.0f, prog)), 4.0f);
            }
            // ikona: pulsujące fale podczas nasłuchu
            auto ic = b.withWidth (b.getHeight()).reduced (b.getHeight() * 0.25f);
            if (state == listening)
                for (int k = 0; k < 3; ++k)
                {
                    const float ph = std::fmod (spin * 0.8f + (float) k / 3.0f, 1.0f);
                    g.setColour (Colours::white.withAlpha (0.6f * (1.0f - ph)));
                    g.drawEllipse (ic.expanded (ph * 18.0f), 2.0f);
                }
            if (state == thinking)
            {
                Path arc;
                arc.addCentredArc (ic.getCentreX(), ic.getCentreY(), ic.getWidth() * 0.5f, ic.getWidth() * 0.5f, spin * 5.0f, 0.0f, 4.2f, true);
                g.setColour (Colours::white);
                g.strokePath (arc, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            else drawIcon (g, state == listening ? Icon::headphones : Icon::ai, ic.reduced (6.0f), Colours::white, 2.4f);
            g.setColour (Colours::white);
            g.setFont (uiFont (24.0f, true));
            const String label = state == listening ? PL ("SŁUCHAM...") : (state == thinking ? PL ("MYŚLĘ...") : PL ("SŁUCHAJ I DOBIERZ"));
            g.drawText (label, b.withTrimmedLeft (b.getHeight() * 0.85f).withTrimmedRight (16.0f).withTrimmedBottom (14.0f), Justification::centred, false);
        }

        // wykres przed/po
        drawInset (g, chartR, 12.0f);
        {
            Graphics::ScopedSaveState ss (g);
            Path clip; clip.addRoundedRectangle (chartR, 12.0f);
            g.reduceClipRegion (clip);
            ColourGradient bg (Pal::graphTop(), 0.0f, chartR.getY(), Pal::graphMid(), 0.0f, chartR.getBottom(), false);
            g.setGradientFill (bg);
            g.fillRect (chartR);
            g.setColour (Pal::ink().withAlpha (0.7f));
            g.setFont (uiFont (14.0f, true));
            g.drawText (PL ("średnia redukcja: przed (szara) i po AI (kolorowa)"), chartR.reduced (12.0f, 6.0f).withHeight (18.0f), Justification::centredLeft, false);
            if (haveResult && ! result.after.empty())
            {
                float mx = 3.0f;
                for (float v : result.before) mx = jmax (mx, v);
                for (float v : result.after) mx = jmax (mx, v);
                auto plot = chartR.reduced (10.0f).withTrimmedTop (22.0f);
                auto path = [&] (const std::vector<float>& c)
                {
                    Path pth;
                    pth.startNewSubPath (plot.getX(), plot.getY());
                    for (size_t i = 0; i < c.size(); ++i)
                        pth.lineTo (plot.getX() + plot.getWidth() * (float) i / (float) (c.size() - 1), plot.getY() + plot.getHeight() * jlimit (0.0f, 1.0f, c[i] / mx));
                    pth.lineTo (plot.getRight(), plot.getY());
                    pth.closeSubPath();
                    return pth;
                };
                g.setColour (Pal::inkDim().withAlpha (0.35f));
                g.fillPath (path (result.before));
                ColourGradient rb (Pal::rainbow (0.0f), plot.getX(), 0.0f, Pal::rainbow (1.0f), plot.getRight(), 0.0f, false);
                rb.addColour (0.5, Pal::rainbow (0.5f));
                g.setGradientFill (rb);
                g.setOpacity (0.85f);
                g.fillPath (path (result.after));
                g.setOpacity (1.0f);
                for (float f : result.problems)
                {
                    const float x = plot.getX() + plot.getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
                    g.setColour (Pal::ink());
                    g.drawVerticalLine (roundToInt (x), plot.getY(), plot.getBottom());
                    g.setFont (uiFont (13.0f, true));
                    g.drawText (f >= 1000.0f ? String (f / 1000.0f, 1).replace (".", ",") + "k" : String (roundToInt (f)),
                                Rectangle<float> (x - 30.0f, plot.getBottom() - 18.0f, 60.0f, 16.0f), Justification::centred, false);
                }
            }
        }

        // tekst wyniku
        auto tr = resultR.withTrimmedBottom (60.0f);
        g.setColour (Pal::box().withAlpha (0.6f));
        g.fillRoundedRectangle (tr, 12.0f);
        g.setColour (Pal::ink());
        g.setFont (uiFont (17.0f, true));
        g.drawText (message.isEmpty() ? PL ("Wynik pojawi się tutaj.") : message, tr.reduced (16.0f, 10.0f).withHeight (24.0f), Justification::centredLeft, false);
        if (haveResult)
        {
            g.setFont (uiFont (16.0f));
            g.drawFittedText (result.explanation, tr.reduced (16.0f, 10.0f).withTrimmedTop (30.0f).toNearestInt(), Justification::topLeft, 14, 0.9f);
        }

        // przyciski
        auto btn = [&] (Rectangle<float> b, const String& t, bool enabled)
        {
            chipPaint (g, b, t, false, b.contains (mp) && enabled, Pal::accent());
            if (! enabled) { g.setColour (Pal::module().withAlpha (0.5f)); g.fillRoundedRectangle (b, b.getHeight() * 0.5f); }
        };
        btn (undoBtn, "Cofnij AI", p.canUndoAI());
        btn (closeBtn, "Zamknij", true);
    }

    void AIPanel::mouseDown (const MouseEvent& e)
    {
        const auto pt = e.position;
        for (int i = 0; i < GFAI::sourceNames().size(); ++i)
            if (chip (i).contains (pt)) { source = i; ctx.proc.setUi ("aiSource", i); repaint(); return; }
        for (int i = 0; i < GFAI::goalNames().size(); ++i)
            if (goalChip (i).contains (pt)) { goal = i; ctx.proc.setUi ("aiGoal", i); repaint(); return; }
        if (bigBtn.contains (pt)) { start(); return; }
        if (undoBtn.contains (pt) && ctx.proc.canUndoAI()) { ctx.proc.undoAI(); message = PL ("Przywrócono ustawienia sprzed AI."); haveResult = false; state = idle; return; }
        if (closeBtn.contains (pt))
        {
            if (state == listening) { ctx.proc.analyzer.cancel(); state = idle; }
            setVisible (false);
            if (onClosed) onClosed();
        }
    }

    bool AIPanel::keyPressed (const KeyPress& k)
    {
        if (k.isKeyCode (KeyPress::escapeKey))
        {
            if (state == listening) { ctx.proc.analyzer.cancel(); state = idle; }
            setVisible (false);
            if (onClosed) onClosed();
            return true;
        }
        return false;
    }

    // ============================================================================================
    HelpOverlay::HelpOverlay() {}

    void HelpOverlay::paint (Graphics& g)
    {
        drawModule (g, getLocalBounds().toFloat().reduced (4.0f), 20.0f, 1.2f);
        auto r = getLocalBounds().toFloat().reduced (36.0f, 26.0f);
        g.setColour (Pal::accent());
        g.setFont (uiFont (28.0f, true));
        g.drawText (PL ("Mateo GFiltr Pro - szybki start"), r.removeFromTop (44.0f), Justification::centredLeft, false);
        const String text = PL (
            "1. Zacznij od presetu \"Domyślny fabryczny\" i podkręcaj GŁĘBOKOŚĆ, aż usłyszysz zbyt mocne tłumienie - potem lekko cofnij.\n"
            "2. SZCZEGÓŁY: mniej = szerokie wyrównanie energii, więcej = wąskie, chirurgiczne cięcia rezonansów.\n"
            "3. Włącz DELTA, aby słyszeć tylko to, co jest usuwane.\n"
            "4. Węzłami na wykresie kieruj przetwarzanie: podbij obszar, aż usłyszysz rezonanse, które chcesz usunąć.\n"
            "5. Wyłącz DELTA, dopasuj głębokość i porównaj z BYPASS.\n\n"
            "Wykres:  dwuklik - nowe pasmo (przy lewym/prawym końcu: obcięcie dołu/góry, Ctrl+dwuklik: pasmowe),  prawy klik - menu kształtu,\n"
            "przeciąganie węzła - częstotliwość i głębokość,  Ctrl + przeciąganie / kółko - Q,  Ctrl + kółko - fokus stereo,\n"
            "Alt + przeciąganie - odsłuch pasma,  Shift - precyzyjnie,  dwuklik na węźle - włącz/omiń,  ramka - zaznacz kilka,  Delete - usuń.\n\n"
            "Pokrętła i pola: przeciągaj w górę/dół, dwuklik na polu - wpisz wartość (np. 6k3 lub 6,3k), prawy klik - MIDI Learn.\n"
            "Skróty: Ctrl+Z cofnij, Ctrl+Shift+Z ponów, B - bypass i D - delta (po włączeniu w ustawieniach).\n\n"
            "Tryb ŁAGODNY reaguje na względne rezonanse (stabilny przy dynamicznym wokalu), TWARDY - na poziom bezwzględny (mocniej, do sound designu).\n"
            "NISKA LATENCJA (0 próbek) pozwala używać wtyczki podczas nagrywania.  SIDECHAIN: redukcja liczona z sygnału klucza.\n\n"
            "Kliknij, aby zamknąć.");
        g.setColour (Pal::ink());
        g.setFont (uiFont (17.5f));
        g.drawFittedText (text, r.toNearestInt(), Justification::topLeft, 40, 0.95f);
    }
}
