#pragma once

#include "Controls.h"
#include "AI/GFAI.h"

namespace mgf
{
    class AIPanel : public juce::Component, public Animated
    {
    public:
        explicit AIPanel (UIContext& ctx);
        ~AIPanel() override;
        void open();
        void start();
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override { repaint(); }
        bool keyPressed (const juce::KeyPress&) override;
        std::function<void()> onClosed;
    private:
        enum State { idle, listening, thinking, done };
        juce::Rectangle<float> chip (int i) const;
        juce::Rectangle<float> goalChip (int i) const;
        UIContext& ctx;
        State state = idle;
        int source = 0, goal = 0;
        float spin = 0.0f;
        juce::String message;
        GFAI::Suggestion result;
        bool haveResult = false;
        juce::Rectangle<float> titleR, srcR, goalR, bigBtn, resultR, chartR, undoBtn, closeBtn;
    };

    class HelpOverlay : public juce::Component
    {
    public:
        HelpOverlay();
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
    };
}
