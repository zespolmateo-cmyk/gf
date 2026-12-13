#pragma once

#include "Controls.h"
#include "DSP/Engine.h"

namespace mgf
{
    class ReductionGraph;

    // panel ustawień zaznaczonego pasma (na dole wykresu)
    class BandPanel : public juce::Component
    {
    public:
        BandPanel (UIContext& ctx, ReductionGraph& graph);
        void setBand (int band);
        int getBand() const { return band; }
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void refresh();
    private:
        juce::Rectangle<float> shapeCell (int shape) const;
        UIContext& ctx;
        ReductionGraph& graph;
        int band = -1;
        std::unique_ptr<Knob3D> freq, depth, q;
        std::unique_ptr<ValueBox> slope, chan;
        std::unique_ptr<FocusBar> focus;
        IconButton power, listen, trash;
        juce::Rectangle<float> shapesArea, badge;
    };

    // menu węzła (prawy klik) - działa na wszystkie zaznaczone węzły
    class NodeMenu : public juce::Component
    {
    public:
        NodeMenu (UIContext& ctx, ReductionGraph& graph);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void showFor (int band, juce::Point<float> nodePos);
    private:
        juce::Rectangle<float> cell (int i) const;
        UIContext& ctx;
        ReductionGraph& graph;
        int band = -1;
    };

    class ReductionGraph : public juce::Component, public Animated
    {
    public:
        explicit ReductionGraph (UIContext& ctx);
        ~ReductionGraph() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;

        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        bool keyPressed (const juce::KeyPress&) override;

        // pasma
        float bandValue (int b, int k) const;
        void setBandValue (int b, int k, float v);
        bool bandUsed (int b) const { return bandValue (b, bUsed) > 0.5f; }
        int createBand (int shape, float freq, float depth);
        void deleteBands (const juce::Array<int>& bands);
        void setShape (const juce::Array<int>& bands, int shape);
        void toggleOn (const juce::Array<int>& bands);
        void toggleListen (int band);
        const juce::Array<int>& getSelection() const { return selection; }
        void select (int band, bool add = false);
        void clearSelection();
        juce::Point<float> nodePos (int b) const;

        float xOf (float f) const;
        float fOf (float x) const;

        std::function<void()> onSelectionChanged;

    private:
        int nodeAt (juce::Point<float> p) const;
        float rangeDb() const;
        float zeroY() const;
        float curvePxPerDb() const;
        float redPxPerDb() const;
        bool hasDepth (int shape) const { return shape != shLowCut && shape != shHighCut && shape != shReject; }
        void buildCurve (int role, std::vector<float>& out) const;
        void showCreateMenu (juce::Point<float> p);
        void showRangeMenu();
        juce::Rectangle<float> rangeBox() const;
        void updatePanel();

        UIContext& ctx;
        juce::Rectangle<float> plot;
        std::vector<float> redA, redB, specA;
        std::vector<float> curveA, curveB;
        juce::Array<int> selection;
        int hoverNode = -1, dragNode = -1, listenByDrag = -1;
        bool boxSelecting = false, mouseInside = false, ctrlDrag = false;
        juce::Point<float> mouse, dragStart;
        juce::Rectangle<float> boxRect;
        struct DragStart { int band; float freq, depth, q; };
        juce::Array<DragStart> dragStarts;
        BandPanel panel;
        NodeMenu nodeMenu;
        float pulse = 0.0f;
        int lastFrames = -1;
        std::vector<float> curveKey;
    };
}
