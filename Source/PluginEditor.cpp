#include "PluginEditor.h"

using namespace juce;
using namespace mgf;

namespace
{
    const float kScales[] = { 0.8f, 1.0f, 1.25f, 1.5f, 2.0f };
}

MateoGFiltrProAudioProcessorEditor::MateoGFiltrProAudioProcessorEditor (MateoGFiltrProAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), ctx (p),
      main (ctx), side (ctx), toolbar (ctx), graph (ctx), footer (ctx), multi (ctx), browser (ctx), aiPanel (ctx)
{
    Pal::highContrast = proc.settings->get (GlobalSettings::highContrast);
    lastContrast = Pal::highContrast;
    lnf.refreshColours();
    setLookAndFeel (&lnf);
    addAndMakeVisible (root);
    for (auto* c : { (Component*) &main, (Component*) &side, (Component*) &toolbar, (Component*) &graph, (Component*) &footer, (Component*) &multi })
        root.addAndMakeVisible (c);
    root.addChildComponent (browser);
    root.addChildComponent (aiPanel);
    root.addChildComponent (help);

    const auto map = proc.getMap();
    ctx.dispA = 0; ctx.dispB = map.num > 1 ? 1 : 0;
    multi.rebuild();

    // pasek narzędzi
    toolbar.preset.onOpen = [this] { if (browser.isVisible()) browser.close(); else { aiPanel.setVisible (false); browser.open(); } };
    toolbar.preset.onStep = [this] (int d) { proc.stepPreset (d, presetOrder()); };
    toolbar.undo.onClick = [this] { proc.undoManager.undo(); };
    toolbar.redo.onClick = [this] { proc.undoManager.redo(); };
    toolbar.copyAB.onClick = [this] { proc.copyAB(); };
    toolbar.ai.onClick = [this] { browser.setVisible (false); if (aiPanel.isVisible()) aiPanel.setVisible (false); else aiPanel.open(); };
    toolbar.help.onClick = [this] { showHelpMenu(); };
    toolbar.gear.onClick = [this] { showSettingsMenu(); };
    toolbar.resize.onClick = [this] { showSizeMenu(); };
    side.onCollapseChanged = [this] { layout(); };

    constrainer.setFixedAspectRatio ((double) baseW / baseH);
    constrainer.setSizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3, baseH * 3);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setScale (kScales[jlimit (0, 4, (int) proc.getUi ("size", 1))]);
    if ((bool) proc.getUi ("gpu", MateoGFiltrProAudioProcessor::defaultGpu())) gl.attachTo (*this);
    setWantsKeyboardFocus (true);
    lastTime = Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

MateoGFiltrProAudioProcessorEditor::~MateoGFiltrProAudioProcessorEditor()
{
    stopTimer();
    gl.detach();
    tooltips.reset();
    setLookAndFeel (nullptr);
}

void MateoGFiltrProAudioProcessorEditor::setScale (float s)
{
    s = jlimit (0.6f, 3.0f, s);
    setSize (roundToInt (baseW * s), roundToInt (baseH * s));
}

void MateoGFiltrProAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    root.setBounds (0, 0, baseW, baseH);
    root.setTransform (AffineTransform::scale (s));
    layout();
}

void MateoGFiltrProAudioProcessorEditor::layout()
{
    const bool isMulti = proc.getMap().isMulti();
    main.setBounds (28, 28, 278, 764);
    toolbar.setBounds (316, 26, baseW - 316 - 28, 56);
    footer.setBounds (316, baseH - 28 - 52, baseW - 316 - 28, 52);
    const int top = 88, h = footer.getY() - 6 - top;
    side.setBounds (316, top, side.isCollapsed() ? 48 : 176, h);
    const int mcW = 318;
    multi.setVisible (isMulti);
    if (isMulti) multi.setBounds (baseW - 28 - mcW, top, mcW, h);
    const int gx = side.getRight() + 10;
    const int gr = isMulti ? multi.getX() - 10 : baseW - 28;
    graph.setBounds (gx, top, gr - gx, h);
    const Rectangle<int> overlay (316, top, baseW - 316 - 28, footer.getBottom() - top);
    browser.setBounds (overlay);
    aiPanel.setBounds (overlay);
    help.setBounds (overlay);
}

void MateoGFiltrProAudioProcessorEditor::paint (Graphics& g) { g.fillAll (Colours::black); }

void MateoGFiltrProAudioProcessorEditor::paintRoot (Graphics& g)
{
    const auto full = Rectangle<float> (0.0f, 0.0f, (float) baseW, (float) baseH);
    drawBackground (g, full.reduced (18.0f), ctx.time);
    drawWoodFrame (g, full, 18.0f);
}

void MateoGFiltrProAudioProcessorEditor::showNodeMenuForTest (int b)
{
    graph.select (b);
    auto e = MouseEvent (Desktop::getInstance().getMainMouseSource(), graph.nodePos (b), ModifierKeys (ModifierKeys::rightButtonModifier),
                         MouseInputSource::defaultPressure, 0.0f, 0.0f, 0.0f, 0.0f, &graph, &graph, Time::getCurrentTime(), graph.nodePos (b), Time::getCurrentTime(), 1, false);
    graph.mouseDown (e);
}

Array<int> MateoGFiltrProAudioProcessorEditor::presetOrder() const
{
    Array<int> o;
    for (int i = 0; i < proc.library.size(); ++i) o.add (i);
    return o;
}

void MateoGFiltrProAudioProcessorEditor::applyTheme()
{
    Pal::highContrast = proc.settings->get (GlobalSettings::highContrast);
    lastContrast = Pal::highContrast;
    lnf.refreshColours();
    sendLookAndFeelChange();
    root.repaint();
}

void MateoGFiltrProAudioProcessorEditor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = jlimit (0.001f, 0.1f, (float) ((now - lastTime) * 0.001));
    lastTime = now;
    ctx.time += dt;

    if (proc.settings->get (GlobalSettings::highContrast) != lastContrast) applyTheme();
    const bool wantTips = proc.settings->get (GlobalSettings::tooltips);
    if (wantTips && tooltips == nullptr) { tooltips = std::make_unique<TooltipWindow> (this, 700); tooltips->setLookAndFeel (&lnf); }
    if (! wantTips && tooltips != nullptr) tooltips.reset();

    const auto map = proc.getMap();
    if (map.num != lastMultiNum)
    {
        lastMultiNum = map.num;
        ctx.dispA = 0; ctx.dispB = map.num > 1 ? 1 : 0;
        layout();
    }

    for (auto* a : std::vector<Animated*> (ctx.animated)) a->tick (dt);
    if (ctx.tiltHover != 0 && ! side.isMouseOverOrDragging (true)) ctx.tiltHover = 0;

    // tło z dryfującymi plamami: odświeżane rzadziej
    static int bgCounter = 0;
    if (++bgCounter % 6 == 0) root.repaint (main.getBounds().getUnion (side.getBounds()).expanded (8));
    footer.repaint();
    side.repaint();
}

bool MateoGFiltrProAudioProcessorEditor::keyPressed (const KeyPress& k)
{
    const auto mods = k.getModifiers();
    if (mods.isCommandDown() && k.getKeyCode() == 'Z')
    {
        if (mods.isShiftDown()) proc.undoManager.redo(); else proc.undoManager.undo();
        return true;
    }
    if (mods.isCommandDown() && k.getKeyCode() == 'Y') { proc.undoManager.redo(); return true; }
    if (proc.settings->get (GlobalSettings::keysBD) && ! mods.isAnyModifierKeyDown())
    {
        const auto c = CharacterFunctions::toLowerCase (k.getTextCharacter());
        if (c == 'b') { proc.setValue (pBypass, proc.getValue (pBypass) > 0.5f ? 0.0f : 1.0f); return true; }
        if (c == 'd') { proc.setValue (pDelta, proc.getValue (pDelta) > 0.5f ? 0.0f : 1.0f); return true; }
    }
    return false;
}

void MateoGFiltrProAudioProcessorEditor::showSizeMenu()
{
    PopupMenu m;
    m.addSectionHeader (PL ("Rozmiar okna"));
    const StringArray names { "S (80%)", "M (100%)", "L (125%)", "XL (150%)", PL ("4K (200%)") };
    const int cur = (int) proc.getUi ("size", 1);
    for (int i = 0; i < 5; ++i) m.addItem (1 + i, names[i], true, cur == i);
    m.addItem (10, PL ("Pełny ekran / przywróć"));
    m.addSeparator();
    const bool gpuOn = (bool) proc.getUi ("gpu", MateoGFiltrProAudioProcessor::defaultGpu());
    m.addItem (20, PL ("Akceleracja GPU (OpenGL)"), true, gpuOn);
    m.addItem (21, PL ("Możesz też przeciągnąć prawy dolny róg okna"), false, false);
    SafePointer<MateoGFiltrProAudioProcessorEditor> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&toolbar.resize), [safe] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& e = *safe;
        if (r >= 1 && r <= 5) { e.proc.setUi ("size", r - 1); e.setScale (kScales[r - 1]); }
        if (r == 10)
        {
            if (! e.preFull.isEmpty()) { e.setSize (e.preFull.getWidth(), e.preFull.getHeight()); e.preFull = {}; return; }
            e.preFull = e.getBounds();
            if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (e.getScreenBounds()))
            {
                const auto a = d->userArea;
                e.setScale (jmin ((float) a.getWidth() / baseW, (float) (a.getHeight() - 40) / baseH));
                if (auto* top = e.getTopLevelComponent()) top->setTopLeftPosition (a.getX(), a.getY());
            }
        }
        if (r == 20)
        {
            const bool on = ! (bool) e.proc.getUi ("gpu", MateoGFiltrProAudioProcessor::defaultGpu());
            e.proc.setUi ("gpu", on);
            if (on) e.gl.attachTo (e); else e.gl.detach();
        }
    });
}

void MateoGFiltrProAudioProcessorEditor::showSettingsMenu()
{
    auto& s = *proc.settings;
    PopupMenu m;
    m.addSectionHeader (PL ("Ustawienia (wszystkie instancje)"));
    m.addItem (1, PL ("Pokaż podpowiedzi"), true, s.get (GlobalSettings::tooltips));
    m.addItem (2, PL ("Pokaż częstotliwość przy kursorze"), true, s.get (GlobalSettings::freqCursor));
    m.addItem (3, PL ("Motyw wysokiego kontrastu"), true, s.get (GlobalSettings::highContrast));
    m.addSeparator();
    m.addItem (4, PL ("Klawisze: B = bypass, D = delta"), true, s.get (GlobalSettings::keysBD));
    m.addItem (5, PL ("Nawigacja klawiszami (Tab, strzałki, Enter)"), true, s.get (GlobalSettings::keyNav));
    m.addSeparator();
    m.addItem (6, PL ("Zawsze renderuj w jakości ultra"), true, s.get (GlobalSettings::renderUltra));
    m.addItem (7, PL ("Niska latencja we wszystkich instancjach"), true, s.get (GlobalSettings::lowLatAll));
    m.addSeparator();
    m.addItem (8, PL ("Odsłuch pasma przy przeciąganiu węzła"), true, s.get (GlobalSettings::listenOnDrag));
    m.addItem (9, PL ("Odsłuch pasma: użyj delty"), true, s.get (GlobalSettings::listenUseDelta));
    SafePointer<MateoGFiltrProAudioProcessorEditor> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&toolbar.gear), [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& st = *safe->proc.settings;
        const GlobalSettings::Key keys[] = { GlobalSettings::tooltips, GlobalSettings::freqCursor, GlobalSettings::highContrast, GlobalSettings::keysBD,
                                             GlobalSettings::keyNav, GlobalSettings::renderUltra, GlobalSettings::lowLatAll, GlobalSettings::listenOnDrag,
                                             GlobalSettings::listenUseDelta };
        const auto k = keys[r - 1];
        st.set (k, ! st.get (k));
        if (k == GlobalSettings::highContrast) safe->applyTheme();
    });
}

void MateoGFiltrProAudioProcessorEditor::showHelpMenu()
{
    PopupMenu m;
    m.addItem (1, PL ("Szybki start i skróty"));
    m.addItem (2, PL ("Kopiuj informacje o systemie"));
    m.addItem (3, PL ("O wtyczce"));
    SafePointer<MateoGFiltrProAudioProcessorEditor> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&toolbar.help), [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& e = *safe;
        if (r == 1) { e.browser.setVisible (false); e.aiPanel.setVisible (false); e.help.setVisible (true); e.help.toFront (false); }
        if (r == 2)
        {
            String info;
            info << "Mateo GFiltr Pro 1.0.0\n" << SystemStats::getOperatingSystemName() << "\n" << SystemStats::getCpuModel()
                 << "\nHost: " << PluginHostType().getHostDescription() << "\nSample rate: " << e.proc.getSampleRate()
                 << "\nLatency: " << e.proc.getLatencySamples() << "\nKanaly: " << e.proc.getMap().name;
            SystemClipboard::copyTextToClipboard (info);
        }
        if (r == 3)
            AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Mateo GFiltr Pro",
                PL ("Mateo GFiltr Pro 1.0.0 - dynamiczny tłumik rezonansów.\nWłasny algorytm i grafika Mateo.\n"
                    "Działa w formatach od mono do 9.1.6, z sidechainem, AI i niską latencją."));
    });
}
