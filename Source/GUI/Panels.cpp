#include "Panels.h"
#include "PluginProcessor.h"

namespace mgf
{
    using namespace juce;

    namespace
    {
        void label (Graphics& g, Rectangle<float> r, const String& t, float h = 16.5f)
        {
            g.setColour (Pal::ink());
            g.setFont (uiFont (h));
            g.drawText (t, r, Justification::centred, false);
        }
    }

    // ============================================================================================
    MainSection::MainSection (UIContext& c)
        : ctx (c), mode (c, pMode, PL ("łagodny"), PL ("twardy")),
          depth (c, pDepth, PL ("głębokość")), detail (c, pDetail, PL ("szczegóły")),
          attack (c, pAttack, PL ("atak")), release (c, pRelease, PL ("zwolnienie"))
    {
        for (auto* k : { (Component*) &mode, (Component*) &depth, (Component*) &detail, (Component*) &attack, (Component*) &release })
            addAndMakeVisible (k);
        mode.setTooltip (PL ("Łagodny: adaptacyjny próg, reaguje na względne rezonanse (stabilnie przy dynamicznym materiale). Twardy: zależny od poziomu, agresywniejszy - dobry do sound designu."));
        depth.setTooltip (PL ("Głębokość: ile przetwarzania. Podkręcaj, aż usłyszysz zbyt mocne tłumienie, potem lekko cofnij. Rzeczywistą redukcję w dB pokazuje wykres."));
        detail.setTooltip (PL ("Szczegóły: jak wąskie są cięcia. Wysoko = głębsze, węższe (ostre rezonanse, overheady). Nisko = ogólne narastanie energii (szyny, master)."));
        attack.setTooltip (PL ("Atak: szybkość reakcji. Większa wartość przepuszcza więcej transjentów i daje dźwięk bardziej do przodu."));
        release.setTooltip (PL ("Zwolnienie: jak szybko znikają wcięcia. Szybciej brzmi 'powietrznie', wolniej - stabilniej i z mniejszą liczbą artefaktów."));
        ctx.addAnimated (this);
    }

    MainSection::~MainSection() { ctx.removeAnimated (this); }

    void MainSection::tick (float dt)
    {
        shineTimer += dt;
        if (shineTimer > 7.0f) { shineTimer = 0.0f; shine = 0.0f; }
        if (shine >= 0.0f)
        {
            shine += dt * 0.8f;
            if (shine > 1.0f) shine = -1.0f;
            repaint (logo.expanded (4.0f).toNearestInt());
        }
    }

    void MainSection::resized()
    {
        auto r = getLocalBounds().reduced (14, 12);
        auto top = r.removeFromTop (110);
        logo = top.removeFromLeft (70).toFloat().withSizeKeepingCentre (62.0f, 62.0f).translated (0.0f, -6.0f);
        r.removeFromTop (4);
        mode.setBounds (r.removeFromTop (40).withSizeKeepingCentre (190, 38));
        r.removeFromTop (12);
        depth.setBounds (r.removeFromTop (262).withSizeKeepingCentre (236, 262));
        r.removeFromTop (8);
        detail.setBounds (r.removeFromTop (178).withSizeKeepingCentre (170, 178));
        r.removeFromTop (6);
        auto ar = r.removeFromTop (156);
        attack.setBounds (ar.removeFromLeft (ar.getWidth() / 2));
        release.setBounds (ar);
    }

    void MainSection::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (3.0f);
        drawModule (g, r, 18.0f, 1.0f);
        drawMLogo (g, logo, shine);
        auto t = Rectangle<float> (logo.getRight() + 10.0f, logo.getY() - 8.0f, r.getRight() - logo.getRight() - 18.0f, 80.0f);
        g.setColour (Pal::inkDim());
        g.setFont (uiFont (15.0f, true));
        g.drawText ("Mateo", t.removeFromTop (20.0f), Justification::centredLeft, false);
        // tytuł z kolorowym gradientem
        GlyphArrangement ga;
        ga.addFittedText (uiFont (33.0f, true), "GFiltr", t.getX(), t.getY(), t.getWidth(), 36.0f, Justification::centredLeft, 1);
        Path title;
        ga.createPath (title);
        ColourGradient cg (Pal::rainbow (0.0f), t.getX(), 0.0f, Pal::rainbow (0.95f), t.getX() + 110.0f, 0.0f, false);
        cg.addColour (0.5, Pal::rainbow (0.35f));
        g.setColour (Colours::black.withAlpha (0.15f));
        g.fillPath (title, AffineTransform::translation (0.0f, 1.5f));
        g.setGradientFill (cg);
        g.fillPath (title);
        t.removeFromTop (36.0f);
        g.setColour (Pal::ink());
        g.setFont (uiFont (19.0f, true));
        g.drawText ("Pro", t.removeFromTop (22.0f).withTrimmedLeft (2.0f), Justification::centredLeft, false);
        g.setColour (Pal::inkDim());
        g.setFont (uiFont (13.0f));
        g.drawText ("1.0.0", Rectangle<float> (r.getRight() - 60.0f, logo.getBottom() - 4.0f, 46.0f, 16.0f), Justification::centredRight, false);
    }

    // ============================================================================================
    SidePanel::SidePanel (UIContext& c)
        : ctx (c),
          collapse (Icon::collapse, [this] { ctx.proc.setUi ("side", ! isCollapsed()); resized(); repaint(); if (onCollapseChanged) onCollapseChanged(); }),
          stMode (c, pStereoMode, "L/R", "M/S"), link (c, pLink), focus (c, pFocus),
          tDet (c, pTiltDetLo, pTiltDetHi), tAtt (c, pTiltAttLo, pTiltAttHi), tRel (c, pTiltRelLo, pTiltRelHi),
          maxCut (c, pMaxCut), wetTrim (c, pWetTrim)
    {
        collapse.setFlat (true);
        collapse.setTooltip (PL ("Zwiń / rozwiń panel boczny"));
        for (auto* k : { (Component*) &collapse, (Component*) &stMode, (Component*) &link, (Component*) &focus, (Component*) &tDet,
                         (Component*) &tAtt, (Component*) &tRel, (Component*) &maxCut, (Component*) &wetTrim })
            addAndMakeVisible (k);
        stMode.setTooltip (PL ("L/R z niskim linkiem: materiał z twardą panoramą. M/S z linkiem 100%: dobry start dla złożonego stereo."));
        link.setTooltip (PL ("Link 100%: wspólna analiza i to samo przetwarzanie w obu kanałach. 0%: podwójne mono."));
        focus.setTooltip (PL ("Fokus: kieruje przetwarzanie na L/M (w lewo) lub P/S (w prawo)."));
        tDet.setTooltip (PL ("Pochylenie szczegółów: dół (< ok. 500 Hz) i góra (> ok. 2 kHz). Przeciągnij w górę/dół, dwuklik zeruje."));
        tAtt.setTooltip (PL ("Pochylenie ataku: np. wolniejszy atak w dole przepuszcza więcej uderzenia."));
        tRel.setTooltip (PL ("Pochylenie zwolnienia: np. szybsze zwolnienie w dole wysuwa bas do przodu."));
        maxCut.setTooltip (PL ("Maksymalne cięcie: redukcja nigdy nie przekroczy tej wartości (szary obszar na wykresie)."));
        wetTrim.setTooltip (PL ("Wet trim: poziom sygnału przetworzonego przed miksem."));
        focus.setMsMode (ctx.proc.getValue (pStereoMode) > 0.5f);
    }

    bool SidePanel::isCollapsed() const { return (bool) ctx.proc.getUi ("side", false); }

    bool SidePanel::sectionActive (int s) const
    {
        auto& p = ctx.proc;
        if (s == 0) return p.getValue (pStereoMode) > 0.5f || p.getValue (pLink) < 99.5f || std::abs (p.getValue (pFocus)) > 0.5f;
        if (s == 1) { for (int i = pTiltDetLo; i <= pTiltRelHi; ++i) if (std::abs (p.getValue (i)) > 0.5f) return true; return false; }
        return p.getValue (pMaxCut) > 0.25f || std::abs (p.getValue (pWetTrim)) > 0.05f;
    }

    void SidePanel::resized()
    {
        const bool col = isCollapsed();
        collapse.setIcon (col ? Icon::expand : Icon::collapse);
        auto r = getLocalBounds().reduced (10, 10);
        collapse.setBounds (r.removeFromTop (28).removeFromRight (col ? r.getWidth() : 30).withSizeKeepingCentre (28, 28));
        for (auto* k : { (Component*) &stMode, (Component*) &link, (Component*) &focus, (Component*) &tDet, (Component*) &tAtt, (Component*) &tRel, (Component*) &maxCut, (Component*) &wetTrim })
            k->setVisible (! col);
        if (col) return;
        const int w = r.getWidth();
        auto row = [&r] (int h) { return r.removeFromTop (h); };
        secStereo = row (28).toFloat();
        stMode.setBounds (row (40).withSizeKeepingCentre (w, 36));
        lblLink = row (24).toFloat();
        link.setBounds (row (34).withSizeKeepingCentre (w, 32));
        lblFocus = row (24).toFloat();
        focus.setBounds (row (60).withSizeKeepingCentre (w, 58));
        r.removeFromTop (10);
        secTilt = row (28).toFloat();
        lblDet = row (24).toFloat();
        tDet.setBounds (row (40).withSizeKeepingCentre (w, 38));
        lblAtt = row (24).toFloat();
        tAtt.setBounds (row (40).withSizeKeepingCentre (w, 38));
        lblRel = row (24).toFloat();
        tRel.setBounds (row (40).withSizeKeepingCentre (w, 38));
        r.removeFromTop (10);
        secScale = row (28).toFloat();
        lblMax = row (24).toFloat();
        maxCut.setBounds (row (34).withSizeKeepingCentre (w, 32));
        lblWet = row (24).toFloat();
        wetTrim.setBounds (row (34).withSizeKeepingCentre (w, 32));
    }

    void SidePanel::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (3.0f);
        drawModule (g, r, 16.0f, 0.9f, Pal::accent2().withAlpha (0.08f));
        focus.setMsMode (ctx.proc.getValue (pStereoMode) > 0.5f);
        if (isCollapsed())
        {
            const char* names[] = { "stereo", "pochylenie", "skala" };
            float y = 60.0f;
            for (int s = 0; s < 3; ++s)
            {
                const bool on = sectionActive (s);
                const auto c = Rectangle<float> (12.0f, 12.0f).withCentre ({ r.getCentreX(), y });
                g.setColour (on ? Pal::accent() : Pal::inkDim().withAlpha (0.3f));
                g.fillEllipse (c);
                if (on) { g.setColour (Pal::accent().withAlpha (0.3f)); g.fillEllipse (c.expanded (4.0f)); }
                Graphics::ScopedSaveState ss (g);
                g.addTransform (AffineTransform::rotation (-MathConstants<float>::halfPi, r.getCentreX(), y + 70.0f));
                g.setColour (Pal::ink());
                g.setFont (uiFont (15.0f, true));
                g.drawText (PL (names[s]), Rectangle<float> (r.getCentreX() - 60.0f, y + 62.0f, 120.0f, 18.0f), Justification::centred, false);
                y += 190.0f;
            }
            return;
        }
        drawSectionTitle (g, secStereo, "stereo", Pal::accent());
        label (g, lblLink, "link");
        label (g, lblFocus, "fokus");
        drawSectionTitle (g, secTilt, "pochylenie", Pal::accent());
        label (g, lblDet, PL ("szczegóły"));
        label (g, lblAtt, "atak");
        label (g, lblRel, "zwolnienie");
        drawSectionTitle (g, secScale, "skala", Pal::accent());
        label (g, lblMax, PL ("maks. cięcie"));
        label (g, lblWet, "wet trim");
    }

    // ============================================================================================
    PresetBar::PresetBar (UIContext& c) : ctx (c) {}

    void PresetBar::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const auto mp = getMouseXYRelative().toFloat();
        drawValueBox (g, r, {}, r.contains (mp) && isMouseOver(), false);
        auto left = r.removeFromLeft (34.0f), right = r.removeFromLeft (34.0f);
        drawIcon (g, Icon::left, left.reduced (9.0f), Pal::ink().withAlpha (left.contains (mp) ? 1.0f : 0.6f), 2.2f);
        drawIcon (g, Icon::right, right.reduced (9.0f), Pal::ink().withAlpha (right.contains (mp) ? 1.0f : 0.6f), 2.2f);
        const auto cat = ctx.proc.getPresetCategory();
        const auto tag = cat == "AI" ? String ("AI") : PresetLibrary::categoryTag (cat);
        g.setFont (uiFont (14.0f));
        const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), tag) + 16.0f;
        auto tagR = r.removeFromRight (tw + 10.0f).withSizeKeepingCentre (tw, 24.0f);
        g.setColour (Pal::accent());
        g.drawRoundedRectangle (tagR, 5.0f, 1.3f);
        g.drawText (tag, tagR, Justification::centred, false);
        auto name = ctx.proc.getPresetName();
        if (ctx.proc.isPresetModified()) name << " *";
        g.setColour (Pal::ink());
        g.setFont (uiFont (19.0f));
        const float nw = jmin (r.getWidth() - 30.0f, GlyphArrangement::getStringWidth (g.getCurrentFont(), name) + 4.0f);
        g.drawFittedText (name, r.withWidth (nw).withTrimmedLeft (6.0f).toNearestInt(), Justification::centredLeft, 1, 0.8f);
        if (ctx.proc.library.getDefaultName() == ctx.proc.getPresetName())
            drawIcon (g, Icon::pin, Rectangle<float> (r.getX() + nw + 8.0f, r.getCentreY() - 9.0f, 18.0f, 18.0f), Pal::ink(), 1.8f);
    }

    void PresetBar::mouseDown (const MouseEvent& e)
    {
        if (e.position.x < 34.0f) { if (onStep) onStep (-1); return; }
        if (e.position.x < 68.0f) { if (onStep) onStep (1); return; }
        if (onOpen) onOpen();
    }

    // ============================================================================================
    Toolbar::Toolbar (UIContext& c)
        : preset (c), sc (c, pScOn, Icon::user), scListen (c, pScListen, Icon::headphones),
          undo (Icon::undo, nullptr), redo (Icon::redo, nullptr), copyAB (Icon::right, nullptr), ai (Icon::ai, nullptr),
          help (Icon::help, nullptr), gear (Icon::gear, nullptr), resize (Icon::resize, nullptr), ctx (c)
    {
        sc.setText ("SC");
        sc.setTextOnly (true);
        sc.setActiveColour (Pal::accent2());
        scListen.setActiveColour (Pal::accent2());
        copyAB.setText (PL ("a → b"));
        copyAB.setTextOnly (true);
        ai.setText ("AI");
        ai.setToggled (true);
        ai.setActiveColour (Pal::accent());
        for (auto* b : { (Component*) &preset, (Component*) &sc, (Component*) &scListen, (Component*) &undo, (Component*) &redo,
                         (Component*) &copyAB, (Component*) &ai, (Component*) &help, (Component*) &gear, (Component*) &resize })
            addAndMakeVisible (b);
        sc.setTooltip (PL ("Sidechain: redukcja i krzywa liczone z sygnału klucza (np. wokal robi miejsce w akompaniamencie)"));
        scListen.setTooltip (PL ("Odsłuch sygnału sidechain"));
        undo.setTooltip (PL ("Cofnij (Ctrl+Z)"));
        redo.setTooltip (PL ("Ponów (Ctrl+Shift+Z)"));
        copyAB.setTooltip (PL ("Kopiuj bieżące ustawienia do drugiego slotu A/B"));
        ai.setTooltip (PL ("Asystent AI: słucha nagrania i dobiera ustawienia dla wokalu lub instrumentu"));
        help.setTooltip (PL ("Pomoc"));
        gear.setTooltip (PL ("Ustawienia"));
        resize.setTooltip (PL ("Rozmiar okna"));
        ctx.addAnimated (this);
    }

    Toolbar::~Toolbar() { ctx.removeAnimated (this); }

    void Toolbar::tick (float dt)
    {
        const float pk = ctx.proc.engine.display.scPeak.load();
        const float target = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (pk, -60.0f) + 60.0f) / 60.0f);
        scLevel = target > scLevel ? target : scLevel - dt * 1.2f;
        repaint (meterArea.expanded (2.0f).toNearestInt());
        preset.repaint();
        scListen.setDimmed (! ctx.proc.isSidechainConnected());
    }

    void Toolbar::resized()
    {
        auto r = getLocalBounds().reduced (6, 6);
        const int h = r.getHeight();
        meterArea = r.removeFromLeft (8).toFloat().reduced (0.0f, 4.0f);
        r.removeFromLeft (6);
        sc.setBounds (r.removeFromLeft (h + 6));
        r.removeFromLeft (4);
        scListen.setBounds (r.removeFromLeft (h));
        r.removeFromLeft (12);
        resize.setBounds (r.removeFromRight (h)); r.removeFromRight (4);
        gear.setBounds (r.removeFromRight (h)); r.removeFromRight (4);
        help.setBounds (r.removeFromRight (h)); r.removeFromRight (12);
        ai.setBounds (r.removeFromRight (82)); r.removeFromRight (12);
        copyAB.setBounds (r.removeFromRight (92)); r.removeFromRight (6);
        abArea = r.removeFromRight (92).toFloat(); r.removeFromRight (12);
        redo.setBounds (r.removeFromRight (h)); r.removeFromRight (4);
        undo.setBounds (r.removeFromRight (h)); r.removeFromRight (12);
        preset.setBounds (r);
    }

    void Toolbar::paint (Graphics& g)
    {
        // miernik sidechain
        g.setColour (Pal::box().withAlpha (0.7f));
        g.fillRoundedRectangle (meterArea, 3.0f);
        auto lv = meterArea.withTrimmedTop (meterArea.getHeight() * (1.0f - scLevel));
        g.setColour (Pal::accent2());
        g.fillRoundedRectangle (lv, 3.0f);
        // przełącznik a | b
        auto r = abArea.reduced (1.0f);
        const float cr = r.getHeight() * 0.5f;
        g.setColour (Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (r.translated (0, 1.5f), cr);
        g.setColour (Pal::box().withAlpha (Pal::highContrast ? 1.0f : 0.75f));
        g.fillRoundedRectangle (r, cr);
        const int slot = ctx.proc.getABSlot();
        auto sel = (slot == 0 ? r.withWidth (r.getHeight()) : r.withTrimmedLeft (r.getWidth() - r.getHeight())).reduced (3.0f);
        g.setColour (Pal::knob());
        g.fillEllipse (sel);
        g.setFont (uiFont (r.getHeight() * 0.55f));
        g.setColour (slot == 0 ? Colours::white : Pal::ink());
        g.drawText ("a", r.withWidth (r.getHeight()), Justification::centred, false);
        g.setColour (slot == 1 ? Colours::white : Pal::ink());
        g.drawText ("b", r.withTrimmedLeft (r.getWidth() - r.getHeight()), Justification::centred, false);
    }

    void Toolbar::mouseDown (const MouseEvent& e)
    {
        if (abArea.contains (e.position)) ctx.proc.selectAB (e.position.x < abArea.getCentreX() ? 0 : 1);
        repaint();
    }

    // ============================================================================================
    Footer::Footer (UIContext& c)
        : ctx (c), bypass (c, pBypass, "bypass", Colour (0xffff7f8a)), delta (c, pDelta, "delta", Colour (0xffffc04d)),
          lowLat (c, pLowLat, PL ("niska latencja"), Colour (0xff4fd6a8)), mix (c, pMix), out (c, pOut),
          lockQ (Icon::lockOpen, nullptr), lockL (Icon::lockOpen, nullptr)
    {
        for (auto* k : { (Component*) &bypass, (Component*) &delta, (Component*) &lowLat, (Component*) &mix, (Component*) &out, (Component*) &lockQ, (Component*) &lockL })
            addAndMakeVisible (k);
        lockQ.setFlat (true); lockL.setFlat (true);
        auto refreshLocks = [this]
        {
            lockQ.setIcon (ctx.proc.getLock (0) ? Icon::lockClosed : Icon::lockOpen);
            lockL.setIcon (ctx.proc.getLock (1) ? Icon::lockClosed : Icon::lockOpen);
        };
        refreshLocks();
        lockQ.onClick = [this, refreshLocks] { ctx.proc.setLock (0, ! ctx.proc.getLock (0)); refreshLocks(); };
        lockL.onClick = [this, refreshLocks] { ctx.proc.setLock (1, ! ctx.proc.getLock (1)); refreshLocks(); };
        bypass.setTooltip (PL ("Miękki bypass do szybkiego porównania (klawisz B, jeśli włączony w ustawieniach)"));
        delta.setTooltip (PL ("Delta: słyszysz tylko to, co jest usuwane (klawisz D)"));
        lowLat.setTooltip (PL ("Niska latencja: 0 próbek opóźnienia (do nagrywania). Wymusza jakość normalną i fazę minimalną."));
        mix.setTooltip (PL ("Proporcja sygnału przetworzonego i suchego"));
        out.setTooltip (PL ("Końcowy poziom wyjścia (za miksem)"));
        lockQ.setTooltip (PL ("Zablokuj jakość - nie zmieni się przy zmianie presetu"));
        lockL.setTooltip (PL ("Zablokuj niską latencję - nie zmieni się przy zmianie presetu"));
    }

    void Footer::resized()
    {
        auto r = getLocalBounds().reduced (8, 7);
        bypass.setBounds (r.removeFromLeft (124)); r.removeFromLeft (10);
        delta.setBounds (r.removeFromLeft (112)); r.removeFromLeft (24);
        lblMix = r.removeFromLeft (40).toFloat();
        mix.setBounds (r.removeFromLeft (104)); r.removeFromLeft (16);
        lblOut = r.removeFromLeft (64).toFloat();
        out.setBounds (r.removeFromLeft (108));
        lowLat.setBounds (r.removeFromRight (178)); r.removeFromRight (2);
        lockL.setBounds (r.removeFromRight (r.getHeight())); r.removeFromRight (16);
        qualityBox = r.removeFromRight (164).toFloat();
        lblQ = r.removeFromRight (60).toFloat();
        lockQ.setBounds (r.removeFromRight (r.getHeight()));
    }

    void Footer::paint (Graphics& g)
    {
        label (g, lblMix, "mix", 17.0f);
        label (g, lblOut, PL ("wyjście"), 17.0f);
        label (g, lblQ, PL ("jakość"), 17.0f);
        const bool ll = ctx.proc.getValue (pLowLat) > 0.5f || ctx.proc.settings->get (GlobalSettings::lowLatAll);
        String q = ll ? PL ("normalna") : qualityNames()[jlimit (0, 2, roundToInt (ctx.proc.getValue (pQuality)))];
        if (! ll && ctx.proc.getValue (pLinear) > 0.5f) q << PL (" · lin.");
        auto b = qualityBox;
        drawValueBox (g, b, q + "     ", false, false, 16.0f);
        drawIcon (g, Icon::down, b.removeFromRight (26.0f), Pal::ink().withAlpha (ll ? 0.4f : 1.0f));
    }

    void Footer::mouseDown (const MouseEvent& e)
    {
        if (qualityBox.contains (e.position)) showQualityMenu();
    }

    void Footer::showQualityMenu()
    {
        const bool ll = ctx.proc.getValue (pLowLat) > 0.5f || ctx.proc.settings->get (GlobalSettings::lowLatAll);
        const int q = roundToInt (ctx.proc.getValue (pQuality));
        const bool lin = ctx.proc.getValue (pLinear) > 0.5f;
        PopupMenu m;
        m.addSectionHeader (PL ("Jakość (rozdzielczość czasowa)"));
        for (int i = 0; i < 3; ++i) m.addItem (i + 1, qualityNames()[i], ! ll, i == q);
        m.addSeparator();
        m.addSectionHeader (PL ("Faza"));
        m.addItem (10, PL ("minimalna (domyślnie)"), ! ll, ! lin);
        m.addItem (11, PL ("liniowa (większa latencja)"), ! ll, lin);
        if (ll) { m.addSeparator(); m.addItem (99, PL ("Niska latencja wymusza jakość normalną"), false, false); }
        const int lat = ctx.proc.engine.getLatencySamples();
        m.addSeparator();
        m.addItem (98, PL ("Latencja: ") + String (lat) + PL (" próbek"), false, false);
        SafePointer<Footer> self (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (qualityBox.toNearestInt())), [self] (int r)
        {
            if (self == nullptr || r <= 0) return;
            auto& p = self->ctx.proc;
            p.undoManager.beginNewTransaction (PL ("Jakość"));
            if (r >= 1 && r <= 3) p.setValue (pQuality, (float) (r - 1));
            if (r == 10) p.setValue (pLinear, 0.0f);
            if (r == 11) p.setValue (pLinear, 1.0f);
            self->repaint();
        });
    }

    // ============================================================================================
    MultiPanel::MultiPanel (UIContext& c) : ctx (c) { ctx.addAnimated (this); }
    MultiPanel::~MultiPanel() { ctx.removeAnimated (this); }

    void MultiPanel::rebuild()
    {
        rows.clear();
        removeAllChildren();
        const auto map = ctx.proc.getMap();
        builtFor = map.num;
        if (! map.isMulti()) return;
        for (int s = 0; s < kNumSets; ++s)
        {
            if (! map.hasSet (s)) continue;
            Row row;
            row.set = s;
            row.on = std::make_unique<IconButton> (ctx, mp (s, mOn), Icon::power);
            row.listen = std::make_unique<IconButton> (ctx, mp (s, mListen), Icon::headphones);
            row.delta = std::make_unique<IconButton> (ctx, mp (s, mDelta), Icon::delta);
            row.depth = std::make_unique<ValueBox> (ctx, mp (s, mDepth));
            row.on->setTooltip (PL ("Włącz / omiń przetwarzanie zestawu"));
            row.listen->setTooltip (PL ("Odsłuch zestawu solo"));
            row.delta->setTooltip (PL ("Delta tylko tego zestawu"));
            row.depth->setTooltip (PL ("Skalowanie głębokości zestawu (także waga w analizie przy linku)"));
            row.listen->setActiveColour (Pal::accent2());
            row.delta->setActiveColour (Colour (0xffffc04d));
            row.depth->setFontHeight (14.0f);
            const int grpParam = s == setLR ? pGrpLR : (s == setSur ? pGrpSur : (s == setCeil ? pGrpCeil : -1));
            if (grpParam >= 0)
            {
                row.group = std::make_unique<ValueBox> (ctx, grpParam);
                row.group->setFontHeight (14.0f);
                row.group->setTooltip (s == setLR ? PL ("Link wewnątrz grupy LR+C") : PL ("Link wewnątrz zestawu"));
                addAndMakeVisible (*row.group);
            }
            for (auto* comp : { (Component*) row.on.get(), (Component*) row.listen.get(), (Component*) row.delta.get(), (Component*) row.depth.get() })
                addAndMakeVisible (comp);
            rows.push_back (std::move (row));
        }
        linkAll = std::make_unique<ValueBox> (ctx, pLinkAll);
        linkAll->setFontHeight (14.0f);
        linkAll->setTooltip (PL ("Siła linku między zaznaczonymi zestawami (kolumna 'all')"));
        addAndMakeVisible (*linkAll);
        levels.assign ((size_t) map.num, 0.0f);
        resized();
    }

    void MultiPanel::resized()
    {
        auto r = getLocalBounds().reduced (12, 10);
        header = r.removeFromTop (30).toFloat();
        r.removeFromTop (16);
        for (auto& row : rows)
        {
            auto rr = r.removeFromTop (58);
            row.label = rr.removeFromTop (22).toFloat();
            auto line = rr.removeFromTop (32);
            row.on->setBounds (line.removeFromLeft (30).withSizeKeepingCentre (28, 28));
            row.listen->setBounds (line.removeFromLeft (30).withSizeKeepingCentre (28, 28));
            row.delta->setBounds (line.removeFromLeft (30).withSizeKeepingCentre (28, 28));
            line.removeFromLeft (6);
            row.depth->setBounds (line.removeFromLeft (64).withSizeKeepingCentre (62, 28));
            line.removeFromLeft (6);
            row.allDot = line.removeFromLeft (40).toFloat().withSizeKeepingCentre (18.0f, 18.0f).translated (0.0f, -11.0f);
            if (row.group != nullptr) row.group->setBounds (line.removeFromLeft (64).withSizeKeepingCentre (60, 26).translated (0, -11));
        }
        if (linkAll != nullptr && ! rows.empty())
            linkAll->setBounds (Rectangle<int> (60, 26).withCentre ({ (int) rows.front().allDot.getCentreX(), r.getY() + 6 }));
        r.removeFromTop (30);
        meterArea = r.toFloat();
        meterRects.clear();
        const auto map = ctx.proc.getMap();
        if (map.num > 0)
        {
            const float w = meterArea.getWidth() / (float) map.num;
            for (int c = 0; c < map.num; ++c)
                meterRects.push_back (Rectangle<float> (meterArea.getX() + w * (float) c, meterArea.getY(), w, meterArea.getHeight()).reduced (2.0f, 0.0f));
        }
    }

    void MultiPanel::tick (float dt)
    {
        const auto map = ctx.proc.getMap();
        if (map.num != builtFor) { rebuild(); if (getParentComponent() != nullptr) getParentComponent()->resized(); }
        if (! map.isMulti()) return;
        for (int c = 0; c < map.num && c < (int) levels.size(); ++c)
        {
            const float t = ctx.proc.engine.display.maxRed[c].load();
            levels[(size_t) c] = t > levels[(size_t) c] ? t : levels[(size_t) c] + (t - levels[(size_t) c]) * jmin (1.0f, dt * 6.0f);
        }
        repaint();
    }

    void MultiPanel::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (3.0f);
        drawModule (g, r, 16.0f, 0.9f, Pal::accent().withAlpha (0.06f));
        const auto map = ctx.proc.getMap();
        if (! map.isMulti()) return;
        g.setColour (Pal::accent());
        g.setFont (uiFont (21.0f, true));
        g.drawText (map.name, header.withWidth (100.0f), Justification::centredLeft, false);
        if (! rows.empty())
        {
            g.setColour (Pal::ink());
            g.setFont (uiFont (15.0f));
            g.drawText (PL ("głębokość"), Rectangle<float> ((float) rows[0].depth->getX() - 6.0f, header.getBottom() - 6.0f, 74.0f, 18.0f), Justification::centred, false);
            g.drawText ("all", Rectangle<float> (rows[0].allDot.getX() - 12.0f, header.getBottom() - 6.0f, 42.0f, 18.0f), Justification::centred, false);
            g.drawText ("group", Rectangle<float> (rows[0].allDot.getRight() + 8.0f, header.getBottom() - 6.0f, 64.0f, 18.0f), Justification::centred, false);
            drawSectionTitle (g, header.withTrimmedLeft (120.0f), "link", Pal::accent());
            // pionowa linia łącząca kolumnę 'all'
            g.setColour (Pal::ink().withAlpha (0.6f));
            g.drawLine (rows.front().allDot.getCentreX(), rows.front().allDot.getY(), rows.back().allDot.getCentreX(), rows.back().allDot.getBottom() + 14.0f, 1.4f);
        }
        const StringArray names = setNames();
        for (auto& row : rows)
        {
            g.setColour (Pal::accent());
            g.setFont (uiFont (17.0f, true));
            g.drawText (names[row.set], row.label, Justification::centredLeft, false);
            const bool all = ctx.proc.getValue (mp (row.set, mAll)) > 0.5f;
            g.setColour (Pal::box());
            g.fillEllipse (row.allDot);
            g.setColour (Pal::ink());
            g.drawEllipse (row.allDot, 1.4f);
            if (all) g.fillEllipse (row.allDot.reduced (4.0f));
            if (row.group != nullptr) row.group->setAlpha (all ? 0.35f : 1.0f);
        }
        // mierniki maks. redukcji
        const float range = (float) ctx.proc.getUi ("range", 9.0);
        const auto bypassMask = ctx.proc.chanBypass.load();
        for (int c = 0; c < (int) meterRects.size(); ++c)
        {
            auto m = meterRects[(size_t) c];
            auto lab = m.removeFromTop (18.0f);
            auto dot = m.removeFromTop (18.0f).withSizeKeepingCentre (12.0f, 12.0f);
            m.removeFromTop (4.0f);
            const bool off = (bypassMask & (1u << c)) != 0;
            g.setColour (Pal::ink().withAlpha (off ? 0.4f : 1.0f));
            g.setFont (uiFont (13.0f));
            g.drawText (map.ch[c].label, lab, Justification::centred, false);
            g.drawEllipse (dot, 1.4f);
            if (! off) g.fillEllipse (dot.reduced (3.0f));
            g.setColour (Pal::box().withAlpha (0.55f));
            g.fillRoundedRectangle (m, jmin (6.0f, m.getWidth() * 0.4f));
            const float v = jlimit (0.0f, 1.0f, levels.size() > (size_t) c ? levels[(size_t) c] / range : 0.0f);
            if (! off && v > 0.001f)
            {
                g.setColour (Colours::white.withAlpha (hoverMeter == c ? 1.0f : 0.92f));
                g.fillRoundedRectangle (m.withHeight (m.getHeight() * v), jmin (6.0f, m.getWidth() * 0.4f));
            }
        }
    }

    int MultiPanel::meterAt (Point<float> p) const
    {
        for (int c = 0; c < (int) meterRects.size(); ++c) if (meterRects[(size_t) c].contains (p)) return c;
        return -1;
    }

    void MultiPanel::mouseMove (const MouseEvent& e)
    {
        const int m = meterAt (e.position);
        if (m == hoverMeter) return;
        hoverMeter = m;
        const auto map = ctx.proc.getMap();
        if (m >= 0)
        {
            const int partner = e.mods.isCommandDown() ? -1 : map.ch[m].partner;
            ctx.dispA = partner >= 0 && partner < m ? partner : m;
            ctx.dispB = partner >= 0 ? (partner < m ? m : partner) : m;
            ctx.dispLabel = map.ch[ctx.dispA].label + (ctx.dispB != ctx.dispA ? "/" + map.ch[ctx.dispB].label : String());
        }
        else { ctx.dispA = 0; ctx.dispB = map.num > 1 ? 1 : 0; ctx.dispLabel = {}; }
    }

    void MultiPanel::mouseExit (const MouseEvent&)
    {
        hoverMeter = -1;
        const auto map = ctx.proc.getMap();
        ctx.dispA = 0; ctx.dispB = map.num > 1 ? 1 : 0; ctx.dispLabel = {};
    }

    void MultiPanel::mouseDown (const MouseEvent& e)
    {
        for (auto& row : rows)
            if (row.allDot.expanded (4.0f).contains (e.position))
            {
                ctx.proc.setValue (mp (row.set, mAll), ctx.proc.getValue (mp (row.set, mAll)) > 0.5f ? 0.0f : 1.0f);
                return;
            }
        const int m = meterAt (e.position);
        if (m < 0) return;
        const auto map = ctx.proc.getMap();
        auto mask = ctx.proc.chanBypass.load();
        const bool turnOff = (mask & (1u << m)) == 0;
        juce::Array<int> chans { m };
        if (! e.mods.isCommandDown() && map.ch[m].partner >= 0) chans.add (map.ch[m].partner);
        for (int c : chans) mask = turnOff ? (mask | (1u << c)) : (mask & ~(1u << c));
        ctx.proc.chanBypass.store (mask);
    }
}
