#include "PresetBrowser.h"
#include "PluginProcessor.h"
#include "DSP/Curve.h"

namespace mgf
{
    using namespace juce;

    namespace
    {
        void pill (Graphics& g, Rectangle<float> r, const String& t, bool on, bool hover, bool enabled = true)
        {
            const float cr = r.getHeight() * 0.5f;
            g.setColour (on ? Pal::knob() : (hover ? Pal::boxHi() : Pal::box().withAlpha (Pal::highContrast ? 1.0f : 0.75f)));
            g.fillRoundedRectangle (r, cr);
            g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.12f : 0.8f));
            g.drawRoundedRectangle (r.reduced (0.5f), cr, 1.0f);
            g.setColour ((on ? Colours::white : Pal::ink()).withAlpha (enabled ? 1.0f : 0.35f));
            g.setFont (uiFont (r.getHeight() * 0.48f));
            g.drawText (t, r, Justification::centred, false);
        }
    }

    // ============================================================================================
    void PresetList::paint (Graphics& g)
    {
        auto& lib = browser.ctx.proc.library;
        const auto cur = browser.ctx.proc.getPresetName();
        for (int row = 0; row < browser.visible.size(); ++row)
        {
            const int idx = browser.visible[row];
            const auto& p = lib[idx];
            auto r = Rectangle<float> (0.0f, (float) (row * rowH), (float) getWidth(), (float) rowH).reduced (2.0f, 2.0f);
            const bool isCur = p.name == cur, isHover = row == hover;
            if (isCur) { g.setColour (Pal::knob()); g.fillRoundedRectangle (r, r.getHeight() * 0.5f); }
            else if (isHover) { g.setColour (Pal::boxHi().withAlpha (0.7f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f); }
            const auto ink = isCur ? Colours::white : Pal::ink();
            auto inner = r.reduced (14.0f, 0.0f);
            const auto tag = PresetLibrary::categoryTag (p.category);
            g.setFont (uiFont (14.0f));
            const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), tag) + 14.0f;
            auto tagR = inner.removeFromRight (tw).withSizeKeepingCentre (tw, 24.0f);
            g.setColour (isCur ? Colours::white : Pal::accent());
            g.drawRoundedRectangle (tagR, 5.0f, 1.2f);
            g.drawText (tag, tagR, Justification::centred, false);
            inner.removeFromRight (6.0f);
            const bool fav = lib.isFavourite (p.name);
            auto heartR = inner.removeFromRight (26.0f).withSizeKeepingCentre (20.0f, 20.0f);
            if (fav || isHover) drawIcon (g, fav ? Icon::heart : Icon::heartEmpty, heartR, ink.withAlpha (fav ? 1.0f : 0.6f), 1.6f);
            auto dotsR = inner.removeFromRight (28.0f).withSizeKeepingCentre (24.0f, 24.0f);
            if (isHover)
            {
                g.setColour (ink.withAlpha (0.15f));
                g.fillEllipse (dotsR);
                drawIcon (g, Icon::dots, dotsR.reduced (4.0f), ink);
            }
            if (! p.factory)
            {
                auto ur = inner.removeFromRight (26.0f).withSizeKeepingCentre (20.0f, 20.0f);
                g.setColour (ink.withAlpha (0.8f));
                g.drawRoundedRectangle (ur, 3.0f, 1.2f);
                drawIcon (g, Icon::user, ur.reduced (3.0f), ink);
            }
            g.setColour (ink);
            g.setFont (uiFont (19.0f));
            String name = p.name;
            if (lib.getDefaultName() == p.name) name << "  ";
            g.drawFittedText (name, inner.toNearestInt(), Justification::centredLeft, 1, 0.85f);
            if (lib.getDefaultName() == p.name)
            {
                const float nw = jmin (inner.getWidth() - 20.0f, GlyphArrangement::getStringWidth (uiFont (19.0f), p.name));
                drawIcon (g, Icon::pin, Rectangle<float> (inner.getX() + nw + 6.0f, inner.getCentreY() - 9.0f, 18.0f, 18.0f), ink, 1.8f);
            }
        }
    }

    void PresetList::mouseMove (const MouseEvent& e)
    {
        const int h = e.y / rowH;
        if (h != hover) { hover = h < browser.visible.size() ? h : -1; repaint(); }
    }

    void PresetList::mouseDown (const MouseEvent& e)
    {
        const int row = e.y / rowH;
        if (row >= browser.visible.size()) return;
        // strefy: [nazwa] [użytkownik] [...] [serce] [tag]
        const float x = (float) e.x, right = (float) getWidth() - 16.0f;
        const auto& p = browser.ctx.proc.library[browser.visible[row]];
        const float tw = GlyphArrangement::getStringWidth (uiFont (14.0f), PresetLibrary::categoryTag (p.category)) + 14.0f;
        const float heartR = right - tw - 6.0f, heartL = heartR - 26.0f, dotsL = heartL - 28.0f;
        if (x >= heartL && x < heartR) { browser.toggleFavourite (row); return; }
        if (x >= dotsL && x < heartL) { browser.showOptions (row, e.getScreenPosition()); return; }
        if (e.mods.isPopupMenu()) { browser.showOptions (row, e.getScreenPosition()); return; }
        browser.loadRow (row, false);
    }

    void PresetList::mouseDoubleClick (const MouseEvent& e)
    {
        const int row = e.y / rowH;
        if (row < browser.visible.size()) browser.loadRow (row, true);
    }

    // ============================================================================================
    PresetInfoDialog::PresetInfoDialog()
    {
        for (auto* c : { (Component*) &name, (Component*) &desc, (Component*) &category, (Component*) &fav, (Component*) &def, (Component*) &okB, (Component*) &cancelB })
            addAndMakeVisible (c);
        name.setFont (uiFont (17.0f));
        desc.setMultiLine (true, true);
        desc.setReturnKeyStartsNewLine (true);
        desc.setFont (uiFont (15.0f));
        category.addItemList (PresetLibrary::categories(), 1);
        fav.setButtonText (PL ("Ulubiony"));
        def.setButtonText (PL ("Ustaw jako domyślny (pinezka)"));
        okB.setButtonText ("OK");
        cancelB.setButtonText ("Anuluj");
        okB.onClick = [this] { ok(); };
        cancelB.onClick = [this] { setVisible (false); };
        for (auto* t : { &fav, &def }) t->setColour (ToggleButton::textColourId, Pal::ink());
        setWantsKeyboardFocus (true);
    }

    void PresetInfoDialog::open (const String& t, const String& n, const String& cat, const String& d, bool f, bool df, bool nameEditable,
                                 std::function<void (String, String, String, bool, bool)> cb)
    {
        title = t;
        callback = std::move (cb);
        name.setText (n, false);
        name.setReadOnly (! nameEditable);
        category.setText (cat, dontSendNotification);
        category.setEnabled (nameEditable);
        desc.setText (d, false);
        desc.setReadOnly (! nameEditable);
        fav.setToggleState (f, dontSendNotification);
        def.setToggleState (df, dontSendNotification);
        setVisible (true);
        toFront (true);
        if (nameEditable) { name.grabKeyboardFocus(); name.selectAll(); }
    }

    void PresetInfoDialog::ok()
    {
        if (name.getText().trim().isEmpty()) return;
        setVisible (false);
        if (callback) callback (name.getText().trim(), category.getText().isEmpty() ? PL ("Różne") : category.getText(), desc.getText(), fav.getToggleState(), def.getToggleState());
    }

    bool PresetInfoDialog::keyPressed (const KeyPress& k)
    {
        if (k.isKeyCode (KeyPress::escapeKey)) { setVisible (false); return true; }
        if (k.isKeyCode (KeyPress::returnKey) && ! desc.hasKeyboardFocus (false)) { ok(); return true; }
        return false;
    }

    void PresetInfoDialog::resized()
    {
        auto r = getLocalBounds().withSizeKeepingCentre (520, 400).reduced (24, 20);
        r.removeFromTop (44);
        r.removeFromTop (20); name.setBounds (r.removeFromTop (34));
        r.removeFromTop (30); category.setBounds (r.removeFromTop (32).removeFromLeft (240));
        r.removeFromTop (30); desc.setBounds (r.removeFromTop (80));
        r.removeFromTop (8);
        auto t = r.removeFromTop (28);
        fav.setBounds (t.removeFromLeft (140));
        def.setBounds (t);
        auto b = r.removeFromBottom (36);
        cancelB.setBounds (b.removeFromRight (110)); b.removeFromRight (10);
        okB.setBounds (b.removeFromRight (110));
    }

    void PresetInfoDialog::paint (Graphics& g)
    {
        g.fillAll (Colours::black.withAlpha (0.25f));
        auto card = getLocalBounds().toFloat().withSizeKeepingCentre (520.0f, 400.0f);
        drawModule (g, card, 18.0f, 1.2f);
        auto r = card.reduced (24.0f, 20.0f);
        g.setColour (Pal::accent());
        g.setFont (uiFont (24.0f, true));
        g.drawText (title, r.removeFromTop (40.0f), Justification::centredLeft, false);
        g.setColour (Pal::ink());
        g.setFont (uiFont (15.0f));
        g.drawText (PL ("Nazwa"), r.removeFromTop (20.0f), Justification::bottomLeft, false);
        r.removeFromTop (34.0f);
        g.drawText (PL ("Kategoria"), r.removeFromTop (30.0f), Justification::bottomLeft, false);
        r.removeFromTop (32.0f);
        g.drawText (PL ("Opis / wskazówki"), r.removeFromTop (30.0f), Justification::bottomLeft, false);
    }

    // ============================================================================================
    PresetBrowser::PresetBrowser (UIContext& c) : ctx (c)
    {
        search.setTextToShowWhenEmpty (PL ("szukaj..."), Pal::inkDim());
        search.setFont (uiFont (18.0f));
        search.setIndents (40, 8);
        search.onTextChange = [this] { refilter(); };
        search.onEscapeKey = [this] { close(); };
        addAndMakeVisible (search);
        view.setViewedComponent (&list, false);
        view.setScrollBarsShown (true, false);
        view.setScrollBarThickness (8);
        addAndMakeVisible (view);
        addChildComponent (dialog);
        setWantsKeyboardFocus (true);
    }

    void PresetBrowser::open()
    {
        ctx.proc.library.rescanUser();
        selected = ctx.proc.library.indexOf (ctx.proc.getPresetName());
        refilter();
        setVisible (true);
        toFront (true);
        grabKeyboardFocus();
        // przewiń do bieżącego presetu
        const int row = visible.indexOf (selected);
        if (row >= 0) view.setViewPosition (0, jmax (0, row * PresetList::rowH - view.getHeight() / 2));
    }

    void PresetBrowser::close()
    {
        setVisible (false);
        dialog.setVisible (false);
        if (onClosed) onClosed();
    }

    void PresetBrowser::refilter()
    {
        auto& lib = ctx.proc.library;
        const auto cats = PresetLibrary::categories();
        const auto q = search.getText().trim().toLowerCase();
        visible.clearQuick();
        for (int i = 0; i < lib.size(); ++i)
        {
            const auto& p = lib[i];
            if (category > 0 && p.category != cats[category - 1]) continue;
            if (filter == 1 && ! p.factory) continue;
            if (filter == 2 && p.factory) continue;
            if (filter == 3 && ! lib.isFavourite (p.name)) continue;
            if (q.isNotEmpty() && ! p.name.toLowerCase().contains (q) && ! p.category.toLowerCase().contains (q) && ! p.description.toLowerCase().contains (q)) continue;
            visible.add (i);
        }
        list.setSize (jmax (10, view.getWidth() - 10), jmax (view.getHeight(), visible.size() * PresetList::rowH));
        list.repaint();
        repaint();
    }

    void PresetBrowser::loadRow (int row, bool closeAfter)
    {
        if (! isPositiveAndBelow (row, visible.size())) return;
        selected = visible[row];
        ctx.proc.loadPreset (selected);
        list.repaint();
        repaint();
        if (closeAfter) close();
    }

    void PresetBrowser::toggleFavourite (int row)
    {
        auto& lib = ctx.proc.library;
        const auto& n = lib[visible[row]].name;
        lib.setFavourite (n, ! lib.isFavourite (n));
        if (filter == 3) refilter();
        list.repaint();
    }

    void PresetBrowser::showOptions (int row, Point<int> screenPos)
    {
        auto& lib = ctx.proc.library;
        const int idx = visible[row];
        const auto p = lib[idx];
        PopupMenu m;
        m.addSectionHeader (p.name);
        m.addItem (1, lib.getDefaultName() == p.name ? PL ("Usuń przypięcie (domyślny)") : PL ("Ustaw jako domyślny"));
        m.addItem (2, lib.isFavourite (p.name) ? PL ("Usuń z ulubionych") : PL ("Dodaj do ulubionych"));
        m.addItem (3, PL ("Usuń preset"), ! p.factory);
        SafePointer<PresetBrowser> self (this);
        m.showMenuAsync (PopupMenu::Options().withTargetScreenArea ({ screenPos.x, screenPos.y, 1, 1 }), [self, idx, p] (int r)
        {
            if (self == nullptr || r <= 0) return;
            auto& l = self->ctx.proc.library;
            if (r == 1) l.setDefaultName (l.getDefaultName() == p.name ? String() : p.name);
            if (r == 2) l.setFavourite (p.name, ! l.isFavourite (p.name));
            if (r == 3)
            {
                AlertWindow::showOkCancelBox (MessageBoxIconType::QuestionIcon, PL ("Usuń preset"), PL ("Usunąć preset \"") + p.name + "\"?", "Usuń", "Anuluj", nullptr,
                    ModalCallbackFunction::create ([self, idx] (int ok)
                    {
                        if (self == nullptr || ok == 0) return;
                        self->ctx.proc.library.deleteUser (idx);
                        self->refilter();
                    }));
            }
            self->refilter();
        });
    }

    void PresetBrowser::showFolderMenu()
    {
        PopupMenu m;
        m.addItem (1, PL ("Otwórz plik presetu..."));
        m.addItem (2, PL ("Pokaż presety użytkownika w Eksploratorze"));
        m.addItem (3, PL ("Odśwież listę"));
        SafePointer<PresetBrowser> self (this);
        m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (folderBtn.toNearestInt())), [self] (int r)
        {
            if (self == nullptr || r <= 0) return;
            auto& lib = self->ctx.proc.library;
            if (r == 1)
            {
                self->chooser = std::make_unique<FileChooser> (PL ("Otwórz preset Mateo GFiltr Pro"), lib.userFolder(), "*.mgfpreset");
                self->chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [self] (const FileChooser& fc)
                {
                    if (self == nullptr) return;
                    const auto f = fc.getResult();
                    if (f.existsAsFile()) self->ctx.proc.loadPresetFile (f);
                    self->refilter();
                });
            }
            if (r == 2) { lib.userFolder().createDirectory(); lib.userFolder().revealToUser(); }
            if (r == 3) { lib.rescanUser(); self->refilter(); }
        });
    }

    void PresetBrowser::openSaveAs()
    {
        auto& p = ctx.proc;
        const auto cat = p.getPresetCategory();
        const auto cats = PresetLibrary::categories();
        p.library.rescanUser();
        dialog.setBounds (getLocalBounds());
        dialog.open (PL ("Zapisz jako"), p.getPresetName().startsWith ("AI:") ? p.getPresetName().fromFirstOccurrenceOf ("AI: ", false, false) : p.getPresetName(),
                     cats.contains (cat) ? cat : PL ("Różne"), {}, false, false, true,
                     [this] (String n, String c, String d, bool f, bool df)
                     {
                         ctx.proc.saveUserPreset (n, c, d);
                         ctx.proc.library.setFavourite (n, f);
                         if (df) ctx.proc.library.setDefaultName (n);
                         selected = ctx.proc.library.indexOf (n);
                         refilter();
                     });
    }

    void PresetBrowser::save()
    {
        auto& p = ctx.proc;
        const int idx = p.library.indexOf (p.getPresetName());
        if (idx >= 0 && ! p.library[idx].factory)
        {
            p.saveUserPreset (p.library[idx].name, p.library[idx].category, p.library[idx].description);
            refilter();
            return;
        }
        openSaveAs();
    }

    void PresetBrowser::editInfo()
    {
        auto& lib = ctx.proc.library;
        const int idx = selected >= 0 ? selected : lib.indexOf (ctx.proc.getPresetName());
        if (idx < 0) return;
        const auto p = lib[idx];
        dialog.setBounds (getLocalBounds());
        dialog.open (PL ("Edytuj informacje"), p.name, p.category, p.description, lib.isFavourite (p.name), lib.getDefaultName() == p.name, ! p.factory,
                     [this, idx, p] (String, String c, String, bool f, bool df)
                     {
                         auto& l = ctx.proc.library;
                         l.setFavourite (p.name, f);
                         if (df) l.setDefaultName (p.name); else if (l.getDefaultName() == p.name) l.setDefaultName ({});
                         if (! p.factory && c != p.category) l.updateInfo (idx, c);
                         refilter();
                     });
    }

    Rectangle<float> PresetBrowser::catRow (int i) const
    {
        return Rectangle<float> (leftCol.getX(), leftCol.getY() + 46.0f + (float) i * 40.0f, leftCol.getWidth(), 38.0f);
    }

    Rectangle<float> PresetBrowser::filterPill (int i) const
    {
        const float w[] = { 100.0f, 100.0f, 118.0f, 40.0f };
        float x = listArea.getRight();
        for (int k = 3; k >= i; --k) x -= w[k] + 5.0f;
        return { x, listArea.getY() + 8.0f, w[i], 30.0f };
    }

    Rectangle<float> PresetBrowser::topButton (int i) const
    {
        // 0 = edytuj info, 1 = zapisz, 2 = zapisz jako
        const float w[] = { 150.0f, 110.0f, 140.0f };
        float x = listArea.getRight();
        for (int k = 2; k >= i; --k) x -= w[k] + 8.0f;
        return { x + 8.0f, 18.0f, w[i], 38.0f };
    }

    void PresetBrowser::resized()
    {
        auto r = getLocalBounds().toFloat().reduced (18.0f);
        closeBtn = Rectangle<float> (r.getX(), r.getY(), 38.0f, 38.0f);
        folderBtn = Rectangle<float> (r.getX() + 48.0f, r.getY(), 66.0f, 38.0f);
        preview = r.removeFromRight (jmin (330.0f, r.getWidth() * 0.3f)).withTrimmedTop (0.0f);
        r.removeFromRight (16.0f);
        auto top = r.removeFromTop (48.0f);
        listArea = r.withTrimmedTop (60.0f);
        leftCol = listArea.removeFromLeft (210.0f);
        listArea.removeFromLeft (16.0f);
        search.setBounds (Rectangle<float> (r.getX(), top.getBottom() + 6.0f, r.getWidth(), 42.0f).toNearestInt());
        view.setBounds (listArea.withTrimmedTop (48.0f).toNearestInt());
        previewGraph = preview.withHeight (preview.getWidth() * 0.62f);
        editBtn = Rectangle<float> (preview.getX(), previewGraph.getBottom() + 118.0f, 96.0f, 36.0f);
        delBtn = editBtn.translated (106.0f, 0.0f);
        dialog.setBounds (getLocalBounds());
        refilter();
    }

    void PresetBrowser::paint (Graphics& g)
    {
        auto& lib = ctx.proc.library;
        drawModule (g, getLocalBounds().toFloat().reduced (4.0f), 20.0f, 1.2f, Pal::accent().withAlpha (0.05f));
        const auto mp = getMouseXYRelative().toFloat();
        // przyciski górne
        auto drawRound = [&] (Rectangle<float> b, Icon ic)
        {
            g.setColour (b.contains (mp) ? Pal::boxHi() : Pal::box().withAlpha (0.8f));
            g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
            g.setColour (Colours::white.withAlpha (0.8f));
            g.drawRoundedRectangle (b.reduced (0.5f), b.getHeight() * 0.5f, 1.0f);
            if (ic == Icon::folder)
            {
                drawIcon (g, Icon::folder, b.withWidth (b.getHeight()).reduced (9.0f), Pal::ink());
                drawIcon (g, Icon::down, b.withTrimmedLeft (b.getHeight() - 6.0f).reduced (4.0f, 10.0f), Pal::ink().withAlpha (0.5f));
            }
            else drawIcon (g, ic, b.reduced (8.0f), Pal::ink(), 2.4f);
        };
        drawRound (closeBtn, Icon::close);
        drawRound (folderBtn, Icon::folder);
        const int curIdx = lib.indexOf (ctx.proc.getPresetName());
        const bool curUser = curIdx >= 0 && ! lib[curIdx].factory;
        const bool modified = ctx.proc.isPresetModified();
        pill (g, topButton (0), PL ("edytuj info"), false, topButton (0).contains (mp), curIdx >= 0);
        pill (g, topButton (1), PL ("zapisz"), false, topButton (1).contains (mp), curUser && modified);
        pill (g, topButton (2), PL ("zapisz jako"), false, topButton (2).contains (mp), true);

        // kategorie
        g.setColour (Pal::accent());
        g.setFont (uiFont (27.0f));
        g.drawText ("kategorie", leftCol.withHeight (40.0f).withTrimmedLeft (10.0f), Justification::centredLeft, false);
        const auto cats = PresetLibrary::categories();
        for (int i = 0; i <= cats.size(); ++i)
        {
            auto rr = catRow (i);
            const bool on = i == category;
            if (on) { g.setColour (Pal::knob()); g.fillRoundedRectangle (rr, rr.getHeight() * 0.5f); }
            else if (rr.contains (mp)) { g.setColour (Pal::boxHi().withAlpha (0.6f)); g.fillRoundedRectangle (rr, rr.getHeight() * 0.5f); }
            g.setColour (on ? Colours::white : Pal::ink());
            g.setFont (uiFont (19.0f));
            g.drawText (i == 0 ? PL ("Wszystkie") : cats[i - 1], rr.withTrimmedLeft (20.0f), Justification::centredLeft, false);
        }

        // lista: tytuł i filtry
        g.setColour (Pal::accent());
        g.setFont (uiFont (27.0f));
        g.drawFittedText ("presety", listArea.withHeight (44.0f).withTrimmedLeft (8.0f).withRight (filterPill (0).getX() - 4.0f).toNearestInt(), Justification::centredLeft, 1, 0.7f);
        const char* fl[] = { "wszystkie", "fabryczne", "użytkownika", "" };
        for (int i = 0; i < 4; ++i)
        {
            auto pr = filterPill (i);
            pill (g, pr, PL (fl[i]), filter == i, pr.contains (mp));
            if (i == 3) drawIcon (g, Icon::heart, pr.reduced (9.0f), filter == 3 ? Colours::white : Pal::ink());
        }

        // podgląd presetu
        const int idx = selected >= 0 ? selected : curIdx;
        auto pg = previewGraph;
        drawInset (g, pg, 12.0f);
        {
            Graphics::ScopedSaveState ss (g);
            Path clip; clip.addRoundedRectangle (pg, 12.0f);
            g.reduceClipRegion (clip);
            ColourGradient bg (Pal::graphTop(), 0.0f, pg.getY(), Pal::graphMid(), 0.0f, pg.getBottom(), false);
            g.setGradientFill (bg);
            g.fillRect (pg);
            const float y0 = pg.getY() + pg.getHeight() * 0.55f;
            ColourGradient rb (Pal::rainbow (0.0f), pg.getX(), 0.0f, Pal::rainbow (1.0f), pg.getRight(), 0.0f, false);
            rb.addColour (0.5, Pal::rainbow (0.5f));
            g.setGradientFill (rb);
            g.setOpacity (0.7f);
            g.fillRect (Rectangle<float> (pg.getX(), y0, pg.getWidth(), pg.getBottom() - y0));
            g.setOpacity (1.0f);
            g.setColour (Colours::white.withAlpha (0.3f));
            for (int i = 1; i < 6; ++i) g.drawVerticalLine (roundToInt (pg.getX() + pg.getWidth() * (float) i / 6.0f), pg.getY(), pg.getBottom());
            if (idx >= 0)
            {
                const auto& v = lib[idx].values;
                BandSpec bands[kNumBands];
                float w[kNumBands];
                for (int b = 0; b < kNumBands; ++b) { bands[b] = bandFromValues (v, b); bands[b].chan = 0; w[b] = bandChannelWeight (bands[b], 0, 0); }
                Path cp;
                const float px = (y0 - pg.getY() - 14.0f) / 24.0f;
                for (int i = 0; i <= 120; ++i)
                {
                    const float x = pg.getX() + pg.getWidth() * (float) i / 120.0f;
                    const float f = 20.0f * std::pow (1000.0f, (float) i / 120.0f);
                    const float y = jlimit (pg.getY() + 2.0f, pg.getBottom() + 10.0f, y0 - curveDb (bands, w, kNumBands, f) * px);
                    if (i == 0) cp.startNewSubPath (x, y); else cp.lineTo (x, y);
                }
                g.setColour (Colours::white);
                g.strokePath (cp, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded));
                for (int b = 0; b < kNumBands; ++b)
                {
                    if (! bands[b].active) continue;
                    const float x = pg.getX() + pg.getWidth() * std::log (bands[b].freq / 20.0f) / std::log (1000.0f);
                    const bool depthShape = bands[b].shape != shLowCut && bands[b].shape != shHighCut && bands[b].shape != shReject;
                    const float y = y0 - (depthShape ? bands[b].depth * px : 0.0f);
                    const bool pillShape = bands[b].shape == shLowCut || bands[b].shape == shHighCut;
                    auto nb = pillShape ? Rectangle<float> (10.0f, 24.0f).withCentre ({ x, y }) : Rectangle<float> (14.0f, 14.0f).withCentre ({ x, y });
                    g.setColour (Colours::white); g.fillRoundedRectangle (nb, nb.getWidth() * 0.5f);
                    g.setColour (bandColour (b)); g.fillRoundedRectangle (nb.reduced (3.0f), nb.getWidth() * 0.5f - 3.0f);
                }
            }
        }
        if (idx >= 0)
        {
            const auto& p = lib[idx];
            auto info = preview.withTrimmedTop (pg.getHeight() + 14.0f);
            const auto tag = PresetLibrary::categoryTag (p.category);
            g.setFont (uiFont (15.0f));
            const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), tag) + 16.0f;
            auto tagR = Rectangle<float> (info.getX(), info.getY(), tw, 26.0f);
            g.setColour (Pal::accent());
            g.drawRoundedRectangle (tagR, 5.0f, 1.2f);
            g.drawText (tag, tagR, Justification::centred, false);
            if (! p.factory) drawIcon (g, Icon::user, Rectangle<float> (tagR.getRight() + 8.0f, tagR.getY() + 3.0f, 20.0f, 20.0f), Pal::ink());
            info.removeFromTop (36.0f);
            g.setColour (Pal::ink());
            g.setFont (uiFont (21.0f));
            g.drawFittedText (p.name, info.removeFromTop (50.0f).toNearestInt(), Justification::topLeft, 2, 0.9f);
            if (! p.factory)
            {
                pill (g, editBtn, "edytuj", false, editBtn.contains (mp));
                pill (g, delBtn, PL ("usuń"), false, delBtn.contains (mp));
            }
            if (p.description.isNotEmpty())
            {
                auto d = preview.withTrimmedTop (editBtn.getBottom() - preview.getY() + 16.0f);
                g.setColour (Pal::box().withAlpha (0.6f));
                g.fillRoundedRectangle (d, 12.0f);
                g.setColour (Pal::ink());
                g.setFont (uiFont (16.5f));
                g.drawFittedText (p.description, d.reduced (16.0f, 12.0f).toNearestInt(), Justification::topLeft, 12, 0.9f);
            }
        }
    }

    void PresetBrowser::paintOverChildren (Graphics& g)
    {
        drawIcon (g, Icon::search, Rectangle<float> (26.0f, 26.0f).withCentre ({ (float) search.getX() + 22.0f, (float) search.getBounds().getCentreY() }), Pal::ink(), 2.2f);
        if (search.getText().isNotEmpty())
            drawIcon (g, Icon::close, Rectangle<float> (24.0f, 24.0f).withCentre ({ (float) search.getRight() - 22.0f, (float) search.getBounds().getCentreY() }), Pal::ink(), 2.0f);
    }

    void PresetBrowser::mouseDown (const MouseEvent& e)
    {
        const auto p = e.position;
        if (closeBtn.contains (p)) { close(); return; }
        if (folderBtn.contains (p)) { showFolderMenu(); return; }
        if (topButton (0).contains (p)) { editInfo(); return; }
        if (topButton (1).contains (p)) { save(); return; }
        if (topButton (2).contains (p)) { openSaveAs(); return; }
        for (int i = 0; i < 4; ++i) if (filterPill (i).contains (p)) { filter = i; refilter(); return; }
        for (int i = 0; i <= PresetLibrary::categories().size(); ++i) if (catRow (i).contains (p)) { category = i; refilter(); view.setViewPosition (0, 0); return; }
        auto& lib = ctx.proc.library;
        const int idx = selected >= 0 ? selected : lib.indexOf (ctx.proc.getPresetName());
        if (idx >= 0 && ! lib[idx].factory)
        {
            if (editBtn.contains (p)) { selected = idx; editInfo(); return; }
            if (delBtn.contains (p))
            {
                const int row = visible.indexOf (idx);
                if (row >= 0) showOptions (row, e.getScreenPosition());
                return;
            }
        }
    }

    bool PresetBrowser::keyPressed (const KeyPress& k)
    {
        if (dialog.isVisible()) return false;
        if (k.isKeyCode (KeyPress::escapeKey) || k.isKeyCode (KeyPress::returnKey)) { close(); return true; }
        if (k.isKeyCode (KeyPress::downKey) || k.isKeyCode (KeyPress::upKey))
        {
            if (visible.isEmpty()) return true;
            int row = visible.indexOf (ctx.proc.library.indexOf (ctx.proc.getPresetName()));
            row = jlimit (0, visible.size() - 1, row + (k.isKeyCode (KeyPress::downKey) ? 1 : -1));
            loadRow (row, false);
            const int y = row * PresetList::rowH;
            if (y < view.getViewPositionY()) view.setViewPosition (0, y);
            else if (y + PresetList::rowH > view.getViewPositionY() + view.getHeight()) view.setViewPosition (0, y + PresetList::rowH - view.getHeight());
            return true;
        }
        return false;
    }
}
