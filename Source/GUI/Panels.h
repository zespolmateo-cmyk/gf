#pragma once

#include "Controls.h"

namespace mgf
{
    // lewa kolumna: logo, tryb, głębokość, szczegóły, atak, zwolnienie
    class MainSection : public juce::Component, public Animated
    {
    public:
        explicit MainSection (UIContext& ctx);
        ~MainSection() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        PillSwitch mode;
        Knob3D depth, detail, attack, release;
        juce::Rectangle<float> logo;
        float shine = -1.0f, shineTimer = 0.0f;
    };

    // panel boczny: stereo, pochylenie, skala (zwijany)
    class SidePanel : public juce::Component
    {
    public:
        explicit SidePanel (UIContext& ctx);
        void paint (juce::Graphics&) override;
        void resized() override;
        bool isCollapsed() const;
        std::function<void()> onCollapseChanged;
    private:
        bool sectionActive (int s) const;
        UIContext& ctx;
        IconButton collapse;
        PillSwitch stMode;
        ValueBox link;
        FocusBar focus;
        TiltPair tDet, tAtt, tRel;
        ValueBox maxCut, wetTrim;
        juce::Rectangle<float> secStereo, secTilt, secScale;
        juce::Rectangle<float> lblLink, lblFocus, lblDet, lblAtt, lblRel, lblMax, lblWet;
    };

    // pasek presetu: < > nazwa * pinezka, kategoria
    class PresetBar : public juce::Component
    {
    public:
        explicit PresetBar (UIContext& ctx);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        std::function<void()> onOpen;
        std::function<void (int)> onStep;
    private:
        UIContext& ctx;
    };

    // pasek narzędzi
    class Toolbar : public juce::Component, public Animated
    {
    public:
        explicit Toolbar (UIContext& ctx);
        ~Toolbar() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        void mouseDown (const juce::MouseEvent&) override;
        PresetBar preset;
        IconButton sc, scListen, undo, redo, copyAB, ai, help, gear, resize;
    private:
        juce::Rectangle<float> abArea, meterArea;
        UIContext& ctx;
        float scLevel = 0.0f;
    };

    // stopka: bypass, delta, mix, wyjście, jakość, niska latencja
    class Footer : public juce::Component
    {
    public:
        explicit Footer (UIContext& ctx);
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
    private:
        void showQualityMenu();
        UIContext& ctx;
        RoundToggle bypass, delta, lowLat;
        ValueBox mix, out;
        IconButton lockQ, lockL;
        juce::Rectangle<float> lblMix, lblOut, lblQ, qualityBox;
    };

    // panel wielokanałowy: tabela zestawów + mierniki
    class MultiPanel : public juce::Component, public Animated
    {
    public:
        explicit MultiPanel (UIContext& ctx);
        ~MultiPanel() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void rebuild();
    private:
        struct Row
        {
            int set = 0;
            std::unique_ptr<IconButton> on, listen, delta;
            std::unique_ptr<ValueBox> depth, group;
            juce::Rectangle<float> label, allDot;
        };
        int meterAt (juce::Point<float> p) const;
        UIContext& ctx;
        std::vector<Row> rows;
        std::unique_ptr<ValueBox> linkAll;
        juce::Rectangle<float> meterArea, header;
        std::vector<float> levels;
        std::vector<juce::Rectangle<float>> meterRects;
        int hoverMeter = -1;
        int builtFor = -1;
    };
}
