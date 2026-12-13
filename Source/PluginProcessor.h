#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/Params.h"
#include "Common/Channels.h"
#include "Common/GlobalSettings.h"
#include "DSP/Engine.h"
#include "AI/AIAnalyzer.h"
#include "AI/GFAI.h"
#include "Presets/PresetLibrary.h"

class MateoGFiltrProAudioProcessor : public juce::AudioProcessor,
                                     private juce::AudioProcessorListener,
                                     private juce::Timer
{
public:
    MateoGFiltrProAudioProcessor();
    ~MateoGFiltrProAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    juce::AudioProcessorParameter* getBypassParameter() const override { return params[mgf::pBypass]; }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- dla GUI ----
    juce::UndoManager undoManager { 30000, 80 };
    juce::AudioProcessorValueTreeState apvts;
    mgf::PresetLibrary library;
    mgf::Engine engine;
    mgf::AIAnalyzer analyzer;
    juce::SharedResourcePointer<mgf::GlobalSettings> settings;

    juce::RangedAudioParameter* param (int i) const { return params[(size_t) i]; }
    float getValue (int i) const { return raw[(size_t) i]->load(); }
    void  setValue (int i, float real);
    mgf::Values currentValues() const;
    void  applyValues (const mgf::Values& v, const juce::String& undoName);

    // presety
    void loadPreset (int index);
    void stepPreset (int delta, const juce::Array<int>& order);
    bool loadPresetFile (const juce::File& f);
    void saveUserPreset (const juce::String& name, const juce::String& category, const juce::String& description);
    juce::String getPresetName() const { return apvts.state.getProperty ("presetName", "Default").toString(); }
    juce::String getPresetCategory() const { return apvts.state.getProperty ("presetCat", "").toString(); }
    void setPresetName (const juce::String& n, const juce::String& cat);
    bool isPresetModified() const;
    void markPresetClean();

    mgf::ChannelMap getMap() const;
    bool isSidechainConnected() const { return sidechainActive.load(); }

    // stan interfejsu wpływający na DSP
    std::atomic<int> listenBand { -1 };
    std::atomic<juce::uint32> chanBypass { 0 };
    bool getLock (int which) const;           // 0 = jakość, 1 = niska latencja
    void setLock (int which, bool on);

    // AI
    void launchAI (mgf::AnalysisResult r, int source, int goal);
    bool isAIThinking() const { return aiThinking.load(); }
    float getAIProgress() const { return aiProgress.load(); }
    bool takeAISuggestion (mgf::GFAI::Suggestion& out);
    void applyAI (const mgf::GFAI::Suggestion& s);
    void undoAI();
    bool canUndoAI() const { return aiBackupValid; }

    // A/B
    void selectAB (int slot);
    void copyAB();
    int getABSlot() const { return abSlot; }

    // MIDI learn
    std::atomic<bool> midiLearnMode { false };
    void setLearnTarget (int p) { learnTarget.store (p); }
    int  getLearnTarget() const { return learnTarget.load(); }
    int  getCCFor (int p) const;
    void clearLearn (int p);

    // UI
    juce::var getUi (const juce::Identifier& key, const juce::var& def) const;
    void setUi (const juce::Identifier& key, const juce::var& v);
    static bool defaultGpu();

private:
    void timerCallback() override;
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const juce::AudioProcessorListener::ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) override { undoManager.beginNewTransaction(); }
    void writeLearn();
    void readLearn();
    juce::ValueTree ui();
    mgf::EngineSettings makeSettings (const mgf::Values& v) const;

    std::vector<juce::RangedAudioParameter*> params;
    std::vector<std::atomic<float>*> raw;
    mgf::Values blockValues {};
    mgf::Values presetSnapshot {};
    std::atomic<bool> prepared { false }, sidechainActive { false };
    std::vector<float> anL, anR;

    std::atomic<int> ccMap[128];
    std::atomic<int> learnTarget { -1 };
    juce::AbstractFifo ccFifo { 256 };
    std::array<std::pair<int, float>, 256> ccEvents {};

    juce::ThreadPool aiPool { juce::ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("Mateo GFiltr AI") };
    juce::CriticalSection aiLock;
    mgf::GFAI::Suggestion aiResult;
    std::atomic<bool> aiThinking { false }, aiReady { false };
    std::atomic<float> aiProgress { 0.0f };
    mgf::Values aiBackup {};
    juce::String aiBackupName, aiBackupCat;
    bool aiBackupValid = false;

    mgf::Values abValues[2] {};
    juce::String abNames[2], abCats[2];
    bool abValid[2] { false, false };
    int abSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoGFiltrProAudioProcessor)
};
