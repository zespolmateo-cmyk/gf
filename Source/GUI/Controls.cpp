#include "Controls.h"
#include "PluginProcessor.h"

namespace mgf
{
    using namespace juce;

    bool UIContext::keyNav() const { return proc.settings->get (GlobalSettings::keyNav); }

    // ---- pomocnicze -------------------------------------------------------------------------------
    float parseValue (int param, const String& text, float fallback)
    {
        const auto& d = paramDefs()[(size_t) param];
        auto t = text.trim().toLowerCase().replace (",", ".");
        if (d.unit == Unit::Focus && (t.startsWith (PL ("równ")) || t.startsWith ("even"))) return 0.0f;
        if (d.unit == Unit::MaxCut && (t.startsWith (PL ("wył")) || t.startsWith ("off"))) return 0.0f;
        if (d.unit == Unit::Bool) return (t.startsWith (PL ("wł")) || t == "on" || t == "1") ? 1.0f : 0.0f;
        if (d.unit == Unit::Choice)
        {
            for (int i = 0; i < d.choices.size(); ++i) if (d.choices[i].toLowerCase().startsWith (t)) return (float) i;
            return fallback;
        }
        bool neg = t.startsWith ("-");
        if (d.unit == Unit::Focus && (t.startsWith ("l") || t.startsWith ("m"))) neg = true;
        t = t.retainCharacters ("0123456789.k");
        if (t.isEmpty()) return fallback;
        float v;
        const int k = t.indexOfChar ('k');
        if (k >= 0)
        {
            auto before = t.substring (0, k), after = t.substring (k + 1).retainCharacters ("0123456789");
            if (after.isNotEmpty() && ! before.containsChar ('.')) before << "." << after;
            v = before.getFloatValue() * 1000.0f;
        }
        else v = t.getFloatValue();
        if (neg && d.unit != Unit::MaxCut) v = -v;
        if (d.unit == Unit::MaxCut) v = std::abs (v);
        return jlimit (d.min, d.max, v);
    }

    void showLearnMenu (UIContext& ctx, int param, Component& target)
    {
        auto& proc = ctx.proc;
        PopupMenu m;
        m.addSectionHeader (paramDefs()[(size_t) param].name);
        const int cc = proc.getCCFor (param);
        m.addItem (1, proc.midiLearnMode.load() && proc.getLearnTarget() == param ? PL ("MIDI Learn: poruszaj kontrolerem...") : PL ("MIDI Learn"));
        if (cc >= 0) m.addItem (2, PL ("Usuń przypisanie (CC ") + String (cc) + ")");
        m.addSeparator();
        m.addItem (3, PL ("Wartość domyślna"));
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&target), [&proc, param] (int r)
        {
            if (r == 1) { proc.midiLearnMode = true; proc.setLearnTarget (param); }
            if (r == 2) proc.clearLearn (param);
            if (r == 3) proc.setValue (param, paramDefs()[(size_t) param].def);
        });
    }

    namespace
    {
        class EntryEditor : public TextEditor
        {
        public:
            EntryEditor (std::function<void (const String&)> d) : done (std::move (d))
            {
                setJustification (Justification::centred);
                setFont (uiFont (15.0f));
                setSelectAllWhenFocused (true);
                onReturnKey = [this] { finish (true); };
                onEscapeKey = [this] { finish (false); };
                onFocusLost = [this] { finish (true); };
            }
        private:
            void finish (bool apply)
            {
                if (finished) return;
                finished = true;
                if (apply && done) done (getText());
                SafePointer<EntryEditor> self (this);
                MessageManager::callAsync ([self] { if (self != nullptr) delete self.getComponent(); });
            }
            std::function<void (const String&)> done;
            bool finished = false;
        };
    }

    void openTextEntry (Component& owner, Rectangle<int> area, const String& text, std::function<void (const String&)> done)
    {
        auto* e = new EntryEditor (std::move (done));
        owner.addAndMakeVisible (e);
        e->setBounds (area);
        e->setText (text, false);
        e->grabKeyboardFocus();
        e->selectAll();
    }

    // ---- ParamBinding -----------------------------------------------------------------------------
    ParamBinding::ParamBinding (UIContext& c, int index, std::function<void (float)> onChange)
        : ctx (c), param (index), rp (*c.proc.param (index)),
          att (rp, [cb = std::move (onChange)] (float v) { if (cb) cb (v); }, &c.proc.undoManager)
    {
        att.sendInitialUpdate();
    }

    float ParamBinding::get() const  { return rp.convertFrom0to1 (rp.getValue()); }
    float ParamBinding::norm() const { return rp.getValue(); }
    void  ParamBinding::set (float real)  { ctx.proc.undoManager.beginNewTransaction(); att.setValueAsCompleteGesture (real); if (ctx.onParamsTouched) ctx.onParamsTouched(); }
    void  ParamBinding::setNorm (float n) { set (rp.convertFrom0to1 (jlimit (0.0f, 1.0f, n))); }
    float ParamBinding::defaultValue() const { return paramDefs()[(size_t) param].def; }

    // ---- Knob3D -----------------------------------------------------------------------------------
    Knob3D::Knob3D (UIContext& c, int param, const String& l) : ctx (c), label (l)
    {
        rebind (param);
        ctx.addAnimated (this);
    }

    Knob3D::~Knob3D() { ctx.removeAnimated (this); }

    void Knob3D::rebind (int param)
    {
        bind = std::make_unique<ParamBinding> (ctx, param, [this] (float) { repaint(); });
        shown = -1.0f;
        repaint();
    }

    Rectangle<float> Knob3D::boxArea() const
    {
        auto r = getLocalBounds().toFloat();
        const float bh = compact ? 24.0f : 30.0f;
        const float bw = jmin (compact ? 76.0f : 96.0f, r.getWidth() * 0.8f);
        return Rectangle<float> (bw, bh).withCentre ({ r.getCentreX(), r.getBottom() - bh * 0.5f - 1.0f });
    }

    Rectangle<float> Knob3D::knobArea() const
    {
        auto r = getLocalBounds().toFloat();
        if (showLabel) r.removeFromTop (compact ? 18.0f : 24.0f);
        r.removeFromBottom ((compact ? 24.0f : 30.0f) + 6.0f);
        const float s = jmin (r.getWidth(), r.getHeight());
        return r.withSizeKeepingCentre (s, s);
    }

    void Knob3D::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        if (showLabel)
        {
            g.setColour (Pal::ink());
            g.setFont (uiFont (compact ? 14.5f : 18.0f));
            g.drawText (label, r.removeFromTop (compact ? 18.0f : 24.0f), Justification::centred, false);
        }
        const auto ka = knobArea();
        const float R = ka.getWidth() * 0.5f / 1.32f;
        const float t = shown < 0.0f ? bind->norm() : shown;
        drawKnob3D (g, ka.getCentre(), R, t, bipolar, hover || dragging, glow);
        const float v = bind->get();
        drawValueBox (g, boxArea(), formatter ? formatter (v) : shortValueText (bind->index(), v), hover, hasKeyboardFocus (false), compact ? 13.5f : 16.0f);
        if (ctx.proc.midiLearnMode.load() && ctx.proc.getLearnTarget() == bind->index())
        {
            g.setColour (Pal::accent().withAlpha (0.5f + 0.4f * std::sin (ctx.time * 8.0f)));
            g.drawEllipse (ka.reduced (2.0f), 2.0f);
        }
    }

    void Knob3D::tick (float dt)
    {
        const float target = bind->norm();
        const float before = shown;
        if (shown < 0.0f) shown = target;
        shown += (target - shown) * jmin (1.0f, dt * 18.0f);
        const float g0 = glow;
        glow = jmax (0.0f, glow - dt * 2.0f);
        if (std::abs (shown - before) > 1.0e-4f || std::abs (glow - g0) > 1.0e-3f
            || (ctx.proc.midiLearnMode.load() && ctx.proc.getLearnTarget() == bind->index()))
            repaint();
        setWantsKeyboardFocus (ctx.keyNav());
    }

    void Knob3D::mouseDown (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) { showLearnMenu (ctx, bind->index(), *this); return; }
        if (boxArea().contains (e.position) && e.getNumberOfClicks() > 1) return;
        dragging = true;
        dragStart = e.position;
        dragStartNorm = bind->norm();
        bind->begin();
        if (ctx.keyNav()) grabKeyboardFocus();
    }

    void Knob3D::mouseDrag (const MouseEvent& e)
    {
        if (! dragging) return;
        const float range = e.mods.isShiftDown() ? 1400.0f : 260.0f;
        const float d = ((dragStart.y - e.position.y) + (e.position.x - dragStart.x) * 0.5f) / range;
        const float n = jlimit (0.0f, 1.0f, dragStartNorm + d);
        bind->during (bind->p().convertFrom0to1 (n));
        glow = 1.0f;
    }

    void Knob3D::mouseUp (const MouseEvent&)
    {
        if (! dragging) return;
        dragging = false;
        bind->end();
        if (ctx.onParamsTouched) ctx.onParamsTouched();
    }

    void Knob3D::mouseDoubleClick (const MouseEvent& e)
    {
        if (boxArea().contains (e.position))
        {
            const int p = bind->index();
            openTextEntry (*this, boxArea().toNearestInt(), shortValueText (p, bind->get()), [this, p] (const String& t)
            {
                bind->set (parseValue (p, t, bind->get()));
            });
            return;
        }
        bind->set (bind->defaultValue());
    }

    void Knob3D::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
    {
        const float step = (e.mods.isShiftDown() ? 0.002f : 0.02f) * (w.deltaY > 0 ? 1.0f : -1.0f) * (w.isReversed ? -1.0f : 1.0f);
        bind->setNorm (bind->norm() + step);
        glow = 1.0f;
    }

    namespace
    {
        bool handleNavKey (ParamBinding& b, const KeyPress& k, Component& c)
        {
            const bool fine = k.getModifiers().isShiftDown();
            if (k.isKeyCode (KeyPress::upKey) || k.isKeyCode (KeyPress::rightKey)) { b.setNorm (b.norm() + (fine ? 0.002f : 0.01f)); return true; }
            if (k.isKeyCode (KeyPress::downKey) || k.isKeyCode (KeyPress::leftKey)) { b.setNorm (b.norm() - (fine ? 0.002f : 0.01f)); return true; }
            if (k.isKeyCode (KeyPress::pageUpKey))   { b.setNorm (b.norm() + 0.1f); return true; }
            if (k.isKeyCode (KeyPress::pageDownKey)) { b.setNorm (b.norm() - 0.1f); return true; }
            if (k.isKeyCode (KeyPress::homeKey))     { b.setNorm (0.0f); return true; }
            if (k.isKeyCode (KeyPress::endKey))      { b.setNorm (1.0f); return true; }
            if (k.isKeyCode (KeyPress::returnKey))
            {
                if (fine) { b.set (b.defaultValue()); return true; }
                const int p = b.index();
                ParamBinding* bp = &b;
                openTextEntry (c, c.getLocalBounds().withSizeKeepingCentre (jmin (100, c.getWidth()), 28).withBottomY (c.getHeight() - 1),
                               shortValueText (p, b.get()), [bp, p] (const String& t) { bp->set (parseValue (p, t, bp->get())); });
                return true;
            }
            return false;
        }
    }

    bool Knob3D::keyPressed (const KeyPress& k) { return handleNavKey (*bind, k, *this); }

    // ---- ValueBox ---------------------------------------------------------------------------------
    ValueBox::ValueBox (UIContext& c, int param) : ctx (c) { rebind (param); }

    void ValueBox::rebind (int param)
    {
        bind = std::make_unique<ParamBinding> (ctx, param, [this] (float) { repaint(); });
        repaint();
    }

    void ValueBox::paint (Graphics& g)
    {
        const float v = bind->get();
        setWantsKeyboardFocus (ctx.keyNav());
        drawValueBox (g, getLocalBounds().toFloat().reduced (1.0f), formatter ? formatter (v) : shortValueText (bind->index(), v), hover, hasKeyboardFocus (false), fontH);
        if (ctx.proc.midiLearnMode.load() && ctx.proc.getLearnTarget() == bind->index())
        {
            g.setColour (Pal::accent());
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 7.0f, 2.0f);
        }
    }

    void ValueBox::mouseDown (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) { showLearnMenu (ctx, bind->index(), *this); return; }
        dragStart = e.position;
        dragStartNorm = bind->norm();
        bind->begin();
        if (ctx.keyNav()) grabKeyboardFocus();
    }

    void ValueBox::mouseDrag (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) return;
        const float range = e.mods.isShiftDown() ? 1000.0f : 200.0f;
        const float n = jlimit (0.0f, 1.0f, dragStartNorm + ((dragStart.y - e.position.y) + (e.position.x - dragStart.x) * 0.5f) / range);
        bind->during (bind->p().convertFrom0to1 (n));
    }

    void ValueBox::mouseUp (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) return;
        bind->end();
        if (ctx.onParamsTouched) ctx.onParamsTouched();
    }

    void ValueBox::mouseDoubleClick (const MouseEvent&)
    {
        const int p = bind->index();
        openTextEntry (*this, getLocalBounds().reduced (1), shortValueText (p, bind->get()), [this, p] (const String& t)
        {
            bind->set (parseValue (p, t, bind->get()));
        });
    }

    void ValueBox::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
    {
        const float step = (e.mods.isShiftDown() ? 0.002f : 0.02f) * (w.deltaY > 0 ? 1.0f : -1.0f) * (w.isReversed ? -1.0f : 1.0f);
        bind->setNorm (bind->norm() + step);
    }

    bool ValueBox::keyPressed (const KeyPress& k) { return handleNavKey (*bind, k, *this); }

    // ---- PillSwitch -------------------------------------------------------------------------------
    PillSwitch::PillSwitch (UIContext& c, int param, const String& l, const String& r)
        : ctx (c), bind (c, param, [this] (float) { repaint(); }), a (l), b (r)
    {
        ctx.addAnimated (this);
    }

    PillSwitch::~PillSwitch() { ctx.removeAnimated (this); }

    void PillSwitch::tick (float dt)
    {
        const float target = bind.get() > 0.5f ? 1.0f : 0.0f;
        if (pos < 0.0f) pos = target;
        const float before = pos;
        pos += (target - pos) * jmin (1.0f, dt * 16.0f);
        if (std::abs (pos - before) > 1.0e-3f) repaint();
    }

    void PillSwitch::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float cr = r.getHeight() * 0.5f;
        g.setColour (Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (r.translated (0, 1.5f), cr);
        g.setColour (Pal::box().withAlpha (Pal::highContrast ? 1.0f : 0.75f));
        g.fillRoundedRectangle (r, cr);
        g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.12f : 0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), cr, 1.0f);
        const float p = jlimit (0.0f, 1.0f, pos < 0.0f ? 0.0f : pos);
        auto half = r.withWidth (r.getWidth() * 0.5f).reduced (3.0f);
        auto sel = half.translated (p * r.getWidth() * 0.5f, 0.0f);
        ColourGradient kg (Pal::knob().brighter (0.25f), sel.getX(), sel.getY(), Pal::knob().darker (0.2f), sel.getX(), sel.getBottom(), false);
        g.setGradientFill (kg);
        g.fillRoundedRectangle (sel, sel.getHeight() * 0.5f);
        g.setFont (uiFont (r.getHeight() * 0.5f));
        g.setColour (p < 0.5f ? Colours::white : Pal::ink());
        g.drawText (a, r.withWidth (r.getWidth() * 0.5f), Justification::centred, false);
        g.setColour (p >= 0.5f ? Colours::white : Pal::ink());
        g.drawText (b, r.withTrimmedLeft (r.getWidth() * 0.5f), Justification::centred, false);
    }

    void PillSwitch::mouseDown (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) { showLearnMenu (ctx, bind.index(), *this); return; }
        bind.set (e.position.x < (float) getWidth() * 0.5f ? 0.0f : 1.0f);
    }

    // ---- RoundToggle ------------------------------------------------------------------------------
    RoundToggle::RoundToggle (UIContext& c, int param, const String& t, Colour on)
        : ctx (c), bind (c, param, [this] (float) { repaint(); }), text (t), onColour (on) {}

    void RoundToggle::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float cr = r.getHeight() * 0.5f;
        const bool on = bind.get() > 0.5f;
        g.setColour (Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (r.translated (0, 1.5f), cr);
        g.setColour (hover ? Pal::boxHi() : Pal::box().withAlpha (Pal::highContrast ? 1.0f : 0.75f));
        g.fillRoundedRectangle (r, cr);
        g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.12f : 0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), cr, 1.0f);
        auto dot = Rectangle<float> (r.getHeight() * 0.56f, r.getHeight() * 0.56f).withCentre ({ r.getX() + cr, r.getCentreY() });
        if (on)
        {
            g.setColour (onColour.withAlpha (0.35f));
            g.fillEllipse (dot.expanded (4.0f));
            g.setColour (onColour);
            g.fillEllipse (dot);
        }
        g.setColour (Pal::ink());
        g.drawEllipse (dot, 1.8f);
        g.setFont (uiFont (r.getHeight() * 0.5f));
        g.drawText (text, r.withTrimmedLeft (r.getHeight() * 1.0f), Justification::centredLeft, false);
    }

    void RoundToggle::mouseDown (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) { showLearnMenu (ctx, bind.index(), *this); return; }
        bind.set (bind.get() > 0.5f ? 0.0f : 1.0f);
    }

    // ---- IconButton -------------------------------------------------------------------------------
    IconButton::IconButton (Icon i, std::function<void()> click) : onClick (std::move (click)), icon (i) {}

    IconButton::IconButton (UIContext& ctx, int param, Icon i) : icon (i)
    {
        bind = std::make_unique<ParamBinding> (ctx, param, [this] (float) { repaint(); });
        onClick = [this] { bind->set (bind->get() > 0.5f ? 0.0f : 1.0f); };
    }

    void IconButton::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const bool on = isToggled();
        const float cr = r.getHeight() * 0.5f;
        if (! flat)
        {
            g.setColour (Colours::black.withAlpha (0.07f));
            g.fillRoundedRectangle (r.translated (0, down ? 0.5f : 1.5f), cr);
            Colour fill = on ? (activeColour.isTransparent() ? Pal::knob() : activeColour) : (hover ? Pal::boxHi() : Pal::box().withAlpha (Pal::highContrast ? 1.0f : 0.75f));
            g.setColour (fill);
            g.fillRoundedRectangle (down ? r.translated (0, 0.8f) : r, cr);
            g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.12f : 0.8f));
            g.drawRoundedRectangle (r.reduced (0.5f), cr, 1.0f);
        }
        else if (hover)
        {
            g.setColour (Pal::boxHi().withAlpha (0.5f));
            g.fillRoundedRectangle (r, cr);
        }
        const Colour ic = (on && ! flat ? Colours::white : Pal::ink()).withAlpha (dimmed ? 0.35f : 1.0f);
        if (text.isEmpty())
        {
            drawIcon (g, icon, r.reduced (r.getHeight() * 0.22f), ic, jmax (1.6f, r.getHeight() * 0.06f));
        }
        else if (textOnly)
        {
            g.setColour (ic);
            g.setFont (uiFont (jmin (17.0f, r.getHeight() * 0.5f), true));
            g.drawText (text, r, Justification::centred, false);
        }
        else
        {
            auto ir = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.24f);
            drawIcon (g, icon, ir, ic, 1.8f);
            g.setColour (ic);
            g.setFont (uiFont (jmin (16.0f, r.getHeight() * 0.5f), true));
            g.drawText (text, r.withTrimmedRight (8.0f), Justification::centred, false);
        }
    }

    void IconButton::mouseDown (const MouseEvent&) { down = true; repaint(); }

    void IconButton::mouseUp (const MouseEvent& e)
    {
        down = false;
        repaint();
        if (getLocalBounds().contains (e.getPosition()) && onClick) onClick();
    }

    // ---- TiltPair ---------------------------------------------------------------------------------
    TiltPair::TiltPair (UIContext& c, int pl, int ph)
        : ctx (c), lo (c, pl, [this] (float) { repaint(); }), hi (c, ph, [this] (float) { repaint(); }) {}

    void TiltPair::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        for (int s = 0; s < 2; ++s)
        {
            auto b = s == 0 ? r.withWidth (r.getWidth() * 0.5f - 3.0f) : r.withTrimmedLeft (r.getWidth() * 0.5f + 3.0f);
            const float v = (s == 0 ? lo : hi).get() / 100.0f;
            drawValueBox (g, b, {}, hoverSide == s, false);
            const float cy = b.getCentreY() - v * (b.getHeight() * 0.5f - 5.0f);
            const auto col = s == 0 ? Pal::rainbow (0.1f) : Pal::rainbow (0.9f);
            if (std::abs (v) > 0.005f)
            {
                g.setColour (col.withAlpha (0.45f));
                g.fillRect (Rectangle<float> (b.getX() + 6.0f, jmin (cy, b.getCentreY()), b.getWidth() - 12.0f, std::abs (cy - b.getCentreY())));
            }
            g.setColour (Pal::ink());
            g.drawLine (b.getX() + 6.0f, cy, b.getRight() - 6.0f, cy, 2.4f);
            if (hoverSide == s || dragSide == s)
            {
                g.setColour (Pal::ink());
                g.setFont (uiFont (12.0f, true));
                const auto txt = shortValueText ((s == 0 ? lo : hi).index(), v * 100.0f);
                g.drawText (txt, b.withHeight (13.0f).translated (0.0f, v > 0.0f ? b.getHeight() - 14.0f : 1.0f), Justification::centred, false);
            }
        }
    }

    void TiltPair::mouseMove (const MouseEvent& e)
    {
        const int s = sideAt (e.position);
        if (s != hoverSide) { hoverSide = s; repaint(); }
        ctx.tiltHover = s + 1;
    }

    void TiltPair::mouseExit (const MouseEvent&) { hoverSide = -1; if (dragSide < 0) ctx.tiltHover = 0; repaint(); }

    void TiltPair::mouseDown (const MouseEvent& e)
    {
        dragSide = sideAt (e.position);
        auto& b = dragSide == 0 ? lo : hi;
        if (e.mods.isPopupMenu()) { showLearnMenu (ctx, b.index(), *this); dragSide = -1; return; }
        dragStart = e.position;
        dragStartVal = b.get();
        b.begin();
    }

    void TiltPair::mouseDrag (const MouseEvent& e)
    {
        if (dragSide < 0) return;
        auto& b = dragSide == 0 ? lo : hi;
        const float range = e.mods.isShiftDown() ? 0.25f : 1.2f;
        b.during (jlimit (-100.0f, 100.0f, dragStartVal + (dragStart.y - e.position.y) * range));
        ctx.tiltHover = dragSide + 1;
        repaint();
    }

    void TiltPair::mouseUp (const MouseEvent&)
    {
        if (dragSide < 0) return;
        (dragSide == 0 ? lo : hi).end();
        dragSide = -1;
        if (ctx.onParamsTouched) ctx.onParamsTouched();
    }

    void TiltPair::mouseDoubleClick (const MouseEvent& e) { (sideAt (e.position) == 0 ? lo : hi).set (0.0f); }

    void TiltPair::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
    {
        auto& b = sideAt (e.position) == 0 ? lo : hi;
        b.set (jlimit (-100.0f, 100.0f, b.get() + (w.deltaY > 0 ? 5.0f : -5.0f)));
    }

    // ---- FocusBar ---------------------------------------------------------------------------------
    FocusBar::FocusBar (UIContext& c, int param) : ctx (c) { rebind (param); }

    void FocusBar::rebind (int param)
    {
        bind = std::make_unique<ParamBinding> (ctx, param, [this] (float) { repaint(); });
        repaint();
    }

    void FocusBar::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float barH = jmin (16.0f, r.getHeight() * 0.36f);
        auto bars = r.removeFromTop (barH);
        r.removeFromTop (5.0f);
        const float f = bind->get();
        for (int s = 0; s < 2; ++s)
        {
            auto b = s == 0 ? bars.withWidth (bars.getWidth() * 0.5f - 2.0f) : bars.withTrimmedLeft (bars.getWidth() * 0.5f + 2.0f);
            const float w = focusWeight (f, s);
            g.setColour (Pal::box().withAlpha (0.55f));
            g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
            auto fillR = s == 0 ? b.withTrimmedLeft (b.getWidth() * (1.0f - w)) : b.withWidth (b.getWidth() * w);
            g.setColour ((s == 0 ? Pal::rainbow (0.15f) : Pal::rainbow (0.85f)).interpolatedWith (Colours::white, 0.35f));
            g.fillRoundedRectangle (fillR, b.getHeight() * 0.5f);
            g.setColour (Colours::white.withAlpha (0.8f));
            g.drawRoundedRectangle (b.reduced (0.5f), b.getHeight() * 0.5f, 1.0f);
        }
        const int fi = roundToInt (f);
        String txt = fi == 0 ? PL ("równo") : (fi < 0 ? String (msMode ? "M " : "L ") + String (-fi) : String (msMode ? "S " : "P ") + String (fi));
        drawValueBox (g, r, txt, false, false);
    }

    void FocusBar::mouseDown (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) { showLearnMenu (ctx, bind->index(), *this); return; }
        dragStart = e.position;
        dragStartVal = bind->get();
        bind->begin();
    }

    void FocusBar::mouseDrag (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) return;
        const float range = e.mods.isShiftDown() ? 0.2f : 1.0f;
        bind->during (jlimit (-100.0f, 100.0f, dragStartVal + ((e.position.x - dragStart.x) + (dragStart.y - e.position.y)) * range));
    }

    void FocusBar::mouseUp (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) return;
        bind->end();
        if (ctx.onParamsTouched) ctx.onParamsTouched();
    }

    void FocusBar::mouseDoubleClick (const MouseEvent&) { bind->set (0.0f); }

    void FocusBar::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
    {
        bind->set (jlimit (-100.0f, 100.0f, bind->get() + (w.deltaY > 0 ? 5.0f : -5.0f)));
    }
}
