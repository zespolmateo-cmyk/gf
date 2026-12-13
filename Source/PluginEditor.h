#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_opengl/juce_opengl.h>
#include "PluginProcessor.h"
#include "GUI/GFLookAndFeel.h"
#include "GUI/Controls.h"
#include "GUI/Graph.h"
#include "GUI/Panels.h"
#include "GUI/PresetBrowser.h"
#include "GUI/Overlays.h"

class MateoGFiltrProAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MateoGFiltrProAudioProcessorEditor (MateoGFiltrProAudioProcessor&);
    ~MateoGFiltrProAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int baseW = 1480, baseH = 820;
    void setScale (float s);

    // testy / zrzuty ekranu
    void renderFrames (int n) { for (int i = 0; i < n; ++i) timerCallback(); }
    void openBrowserForTest() { browser.open(); }
    void openAIForTest() { aiPanel.open(); }
    void startAIForTest() { aiPanel.start(); }
    void openHelpForTest() { help.setVisible (true); }
    void selectBandForTest (int b) { graph.select (b); }
    void showNodeMenuForTest (int b);
    mgf::UIContext& getContext() { return ctx; }

private:
    struct Root : public juce::Component
    {
        explicit Root (MateoGFiltrProAudioProcessorEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override { ed.paintRoot (g); }
        MateoGFiltrProAudioProcessorEditor& ed;
    };

    void paintRoot (juce::Graphics&);
    void layout();
    void timerCallback() override;
    void showSizeMenu();
    void showSettingsMenu();
    void showHelpMenu();
    void applyTheme();
    juce::Array<int> presetOrder() const;

    MateoGFiltrProAudioProcessor& proc;
    mgf::GFLookAndFeel lnf;
    mgf::UIContext ctx;
    Root root { *this };
    juce::OpenGLContext gl;

    mgf::MainSection main;
    mgf::SidePanel side;
    mgf::Toolbar toolbar;
    mgf::ReductionGraph graph;
    mgf::Footer footer;
    mgf::MultiPanel multi;
    mgf::PresetBrowser browser;
    mgf::AIPanel aiPanel;
    mgf::HelpOverlay help;

    std::unique_ptr<juce::TooltipWindow> tooltips;
    juce::ComponentBoundsConstrainer constrainer;
    juce::Rectangle<int> preFull;
    double lastTime = 0.0;
    bool lastContrast = false;
    int lastMultiNum = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoGFiltrProAudioProcessorEditor)
};
