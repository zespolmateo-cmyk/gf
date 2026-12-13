#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"

class MateoGFiltrProAudioProcessor;

namespace mgf
{
    struct Animated
    {
        virtual ~Animated() = default;
        virtual void tick (float dt) = 0;
    };

    struct UIContext
    {
        explicit UIContext (MateoGFiltrProAudioProcessor& p) : proc (p) {}
        MateoGFiltrProAudioProcessor& proc;
        float time = 0.0f;
        int tiltHover = 0;              // 1 = dół, 2 = góra (podświetlenie na wykresie)
        int dispA = 0, dispB = 1;       // kanały pokazywane na wykresie (L/M i P/S)
        juce::String dispLabel;         // etykieta pary (wielokanałowo)
        std::vector<Animated*> animated;
        void addAnimated (Animated* a)    { animated.push_back (a); }
        void removeAnimated (Animated* a) { animated.erase (std::remove (animated.begin(), animated.end(), a), animated.end()); }
        bool keyNav() const;
        std::function<void()> onParamsTouched;
    };

    float parseValue (int param, const juce::String& text, float fallback);
    void showLearnMenu (UIContext& ctx, int param, juce::Component& target);
    void openTextEntry (juce::Component& owner, juce::Rectangle<int> area, const juce::String& text, std::function<void (const juce::String&)> done);

    // powiązanie z parametrem (synchronizacja + gesty + undo)
    class ParamBinding
    {
    public:
        ParamBinding (UIContext& ctx, int param, std::function<void (float)> onChange);
        float get() const;
        float norm() const;
        void set (float real);
        void setNorm (float n);
        void begin()               { att.beginGesture(); }
        void during (float real)   { att.setValueAsPartOfGesture (real); }
        void end()                 { att.endGesture(); }
        int index() const          { return param; }
        float defaultValue() const;
        juce::RangedAudioParameter& p() const { return rp; }
    private:
        UIContext& ctx;
        int param;
        juce::RangedAudioParameter& rp;
        juce::ParameterAttachment att;
    };

    // pokrętło 3D z etykietą i polem wartości
    class Knob3D : public juce::Component, public Animated, public juce::SettableTooltipClient
    {
    public:
        Knob3D (UIContext& ctx, int param, const juce::String& label);
        ~Knob3D() override;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }
        bool keyPressed (const juce::KeyPress&) override;
        void focusGained (FocusChangeType) override { repaint(); }
        void focusLost (FocusChangeType) override { repaint(); }
        void tick (float dt) override;
        void setFormatter (std::function<juce::String (float)> f) { formatter = std::move (f); }
        void setBipolar (bool b) { bipolar = b; }
        void setShowLabel (bool b) { showLabel = b; }
        void setCompact (bool b) { compact = b; }
        int getParam() const { return bind->index(); }
        void rebind (int newParam);
    private:
        juce::Rectangle<float> knobArea() const;
        juce::Rectangle<float> boxArea() const;
        UIContext& ctx;
        std::unique_ptr<ParamBinding> bind;
        juce::String label;
        std::function<juce::String (float)> formatter;
        bool hover = false, dragging = false, bipolar = false, showLabel = true, compact = false;
        float shown = -1.0f, dragStartNorm = 0.0f, glow = 0.0f;
        juce::Point<float> dragStart;
    };

    // pole wartości przeciągane myszą (dwuklik = wpisanie wartości)
    class ValueBox : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        ValueBox (UIContext& ctx, int param);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }
        bool keyPressed (const juce::KeyPress&) override;
        void focusGained (FocusChangeType) override { repaint(); }
        void focusLost (FocusChangeType) override { repaint(); }
        void setFormatter (std::function<juce::String (float)> f) { formatter = std::move (f); repaint(); }
        void setFontHeight (float h) { fontH = h; }
        void rebind (int newParam);
        int getParam() const { return bind->index(); }
        std::function<void()> onHover;
    private:
        UIContext& ctx;
        std::unique_ptr<ParamBinding> bind;
        std::function<juce::String (float)> formatter;
        bool hover = false;
        float dragStartNorm = 0.0f, fontH = 15.0f;
        juce::Point<float> dragStart;
    };

    // przełącznik dwupozycyjny "pigułka" (np. łagodny | twardy, L/R | M/S)
    class PillSwitch : public juce::Component, public Animated, public juce::SettableTooltipClient
    {
    public:
        PillSwitch (UIContext& ctx, int param, const juce::String& left, const juce::String& right);
        ~PillSwitch() override;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        ParamBinding bind;
        juce::String a, b;
        float pos = -1.0f;
    };

    // okrągły przełącznik z opisem (bypass, delta, niska latencja)
    class RoundToggle : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        RoundToggle (UIContext& ctx, int param, const juce::String& text, juce::Colour on);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }
    private:
        UIContext& ctx;
        ParamBinding bind;
        juce::String text;
        juce::Colour onColour;
        bool hover = false;
    };

    // okrągły przycisk z ikoną (opcjonalnie powiązany z parametrem bool)
    class IconButton : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        IconButton (Icon icon, std::function<void()> onClick);
        IconButton (UIContext& ctx, int param, Icon icon);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }
        void setIcon (Icon i) { icon = i; repaint(); }
        void setText (const juce::String& t) { text = t; repaint(); }
        void setToggled (bool b) { if (b != toggled) { toggled = b; repaint(); } }
        bool isToggled() const { return bind != nullptr ? bind->get() > 0.5f : toggled; }
        void setActiveColour (juce::Colour c) { activeColour = c; }
        void setDimmed (bool d) { dimmed = d; repaint(); }
        void setFlat (bool f) { flat = f; }
        void setTextOnly (bool t) { textOnly = t; }
        std::function<void()> onClick;
    private:
        Icon icon;
        juce::String text;
        std::unique_ptr<ParamBinding> bind;
        bool hover = false, toggled = false, down = false, dimmed = false, flat = false, textOnly = false;
        juce::Colour activeColour = juce::Colours::transparentBlack;
    };

    // para pasków pochylenia (dół / góra)
    class TiltPair : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        TiltPair (UIContext& ctx, int paramLo, int paramHi);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    private:
        int sideAt (juce::Point<float> p) const { return p.x < (float) getWidth() * 0.5f ? 0 : 1; }
        UIContext& ctx;
        ParamBinding lo, hi;
        int hoverSide = -1, dragSide = -1;
        float dragStartVal = 0.0f;
        juce::Point<float> dragStart;
    };

    // fokus stereo: dwa paski udziału przetwarzania + pole wartości
    class FocusBar : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        FocusBar (UIContext& ctx, int param);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void rebind (int param);
        void setMsMode (bool ms) { msMode = ms; repaint(); }
    private:
        UIContext& ctx;
        std::unique_ptr<ParamBinding> bind;
        float dragStartVal = 0.0f;
        juce::Point<float> dragStart;
        bool msMode = false;
    };
}
