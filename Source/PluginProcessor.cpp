#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mgf;

MateoGFiltrProAudioProcessor::MateoGFiltrProAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, &undoManager, "MateoGFiltrPro", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        params.push_back (apvts.getParameter (paramDefs()[(size_t) i].id));
        raw.push_back (apvts.getRawParameterValue (paramDefs()[(size_t) i].id));
    }
    for (auto& c : ccMap) c.store (-1);
    addListener (this);

    // preset domyślny użytkownika (przypięty) albo fabryczny
    const int def = library.indexOf (library.getDefaultName());
    if (def >= 0)
    {
        const auto v = library.valuesFor (def, currentValues(), false, false);
        for (int i = 0; i < kNumParams; ++i) params[(size_t) i]->setValueNotifyingHost (params[(size_t) i]->convertTo0to1 (v[(size_t) i]));
        setPresetName (library[def].name, library[def].category);
    }
    else
    {
        const int fd = juce::jmax (0, library.indexOf (PL ("Domyślny fabryczny")));
        setPresetName (library[fd].name, library[fd].category);
    }
    undoManager.clearUndoHistory();
    presetSnapshot = currentValues();
    startTimerHz (20);
}

MateoGFiltrProAudioProcessor::~MateoGFiltrProAudioProcessor()
{
    stopTimer();
    removeListener (this);
    aiPool.removeAllJobs (true, 20000);
}

bool MateoGFiltrProAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (! supportedSets().contains (out)) return false;
    if (l.getMainInputChannelSet() != out) return false;
    if (l.inputBuses.size() > 1)
    {
        const auto sc = l.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo()) return false;
    }
    return true;
}

ChannelMap MateoGFiltrProAudioProcessor::getMap() const
{
    return ChannelMap::fromChannelSet (getChannelLayoutOfBus (false, 0));
}

EngineSettings MateoGFiltrProAudioProcessor::makeSettings (const Values& v) const
{
    auto s = EngineSettings::fromValues (v);
    s.listenBand = listenBand.load (std::memory_order_relaxed);
    s.listenUseDelta = settings->get (GlobalSettings::listenUseDelta);
    s.chanBypass = chanBypass.load (std::memory_order_relaxed);
    s.renderUltra = settings->get (GlobalSettings::renderUltra);
    if (settings->get (GlobalSettings::lowLatAll)) s.lowLat = true;
    return s;
}

void MateoGFiltrProAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    prepared = false;
    engine.prepare (sampleRate, samplesPerBlock, getMap());
    analyzer.prepare (sampleRate);
    anL.assign ((size_t) std::max (512, samplesPerBlock), 0.0f);
    anR.assign ((size_t) std::max (512, samplesPerBlock), 0.0f);
    setLatencySamples (engine.latencyFor (makeSettings (currentValues()), false));
    prepared = true;
}

void MateoGFiltrProAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (! prepared.load (std::memory_order_relaxed)) { buffer.clear(); return; }

    // MIDI learn / kontrolery sprzętowe
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (! m.isController()) continue;
        const int cc = m.getControllerNumber(), t = learnTarget.load();
        int idx = -1; float val = 0.0f;
        if (midiLearnMode.load() && t >= 0) { idx = -2 - cc; val = (float) t; }
        else if (ccMap[cc].load() >= 0)     { idx = ccMap[cc].load(); val = (float) m.getControllerValue() / 127.0f; }
        if (idx != -1)
        {
            int s1, n1, s2, n2;
            ccFifo.prepareToWrite (1, s1, n1, s2, n2);
            if (n1 > 0) ccEvents[(size_t) s1] = { idx, val }; else if (n2 > 0) ccEvents[(size_t) s2] = { idx, val };
            ccFifo.finishedWrite (n1 + n2);
        }
    }

    for (int i = 0; i < kNumParams; ++i) blockValues[(size_t) i] = raw[(size_t) i]->load (std::memory_order_relaxed);

    auto inBus = getBusBuffer (buffer, true, 0);
    auto outBus = getBusBuffer (buffer, false, 0);
    const int numIn = inBus.getNumChannels(), numOut = outBus.getNumChannels();

    // AI: nasłuch wejścia (downmix do stereo)
    if (analyzer.isRunning() && numIn > 0 && n <= (int) anL.size())
    {
        for (int i = 0; i < n; ++i)
        {
            float l = 0.0f, r = 0.0f;
            for (int c = 0; c < numIn; ++c)
            {
                const float x = inBus.getSample (c, i);
                if (numIn == 1) { l += x; r += x; }
                else if (c % 2 == 0) l += x; else r += x;
            }
            anL[(size_t) i] = l; anR[(size_t) i] = r;
        }
        analyzer.process (anL.data(), anR.data(), n);
    }

    const float* sc[2] = { nullptr, nullptr };
    int numSc = 0;
    if (getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        auto scBuf = getBusBuffer (buffer, true, 1);
        numSc = std::min (2, scBuf.getNumChannels());
        for (int c = 0; c < numSc; ++c) sc[c] = scBuf.getReadPointer (c);
    }
    sidechainActive.store (numSc > 0, std::memory_order_relaxed);

    float* io[kMaxChannels] {};
    const int nc = std::min (std::min (numIn, numOut), kMaxChannels);
    for (int c = 0; c < nc; ++c) io[c] = outBus.getWritePointer (c);
    engine.process (io, nc, n, numSc > 0 ? sc : nullptr, numSc, makeSettings (blockValues), isNonRealtime());
}

// ---- parametry i presety ----------------------------------------------------------------------
void MateoGFiltrProAudioProcessor::setValue (int i, float real)
{
    auto* p = params[(size_t) i];
    const float nrm = p->convertTo0to1 (real);
    if (std::abs (p->getValue() - nrm) < 1.0e-7f) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (nrm);
    p->endChangeGesture();
}

Values MateoGFiltrProAudioProcessor::currentValues() const
{
    Values v {};
    for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = raw[(size_t) i]->load();
    return v;
}

void MateoGFiltrProAudioProcessor::applyValues (const Values& v, const juce::String& undoName)
{
    undoManager.beginNewTransaction (undoName);
    for (int i = 0; i < kNumParams; ++i) setValue (i, v[(size_t) i]);
}

void MateoGFiltrProAudioProcessor::setPresetName (const juce::String& n, const juce::String& cat)
{
    apvts.state.setProperty ("presetName", n, nullptr);
    apvts.state.setProperty ("presetCat", cat, nullptr);
}

void MateoGFiltrProAudioProcessor::markPresetClean() { presetSnapshot = currentValues(); }

bool MateoGFiltrProAudioProcessor::isPresetModified() const
{
    const auto cur = currentValues();
    for (int i = 0; i < kNumParams; ++i)
    {
        if (i == pBypass || i == pDelta || i == pScListen) continue;
        if (i >= kSetBase && i < pGrpLR)
        {
            const int k = (i - kSetBase) % kSetParams;
            if (k == mListen || k == mDelta) continue;
        }
        if ((i == pQuality || i == pLinear) && getLock (0)) continue;
        if (i == pLowLat && getLock (1)) continue;
        if (std::abs (cur[(size_t) i] - presetSnapshot[(size_t) i]) > 1.0e-4f) return true;
    }
    return false;
}

void MateoGFiltrProAudioProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, library.size())) return;
    applyValues (library.valuesFor (index, currentValues(), getLock (0), getLock (1)), "Preset");
    setPresetName (library[index].name, library[index].category);
    markPresetClean();
}

void MateoGFiltrProAudioProcessor::stepPreset (int delta, const juce::Array<int>& order)
{
    if (order.isEmpty()) return;
    const int cur = library.indexOf (getPresetName());
    int pos = order.indexOf (cur);
    pos = pos < 0 ? (delta > 0 ? 0 : order.size() - 1) : (pos + delta + order.size()) % order.size();
    loadPreset (order[pos]);
}

bool MateoGFiltrProAudioProcessor::loadPresetFile (const juce::File& f)
{
    Preset p;
    if (! PresetLibrary::readPresetFile (f, p)) return false;
    auto v = p.values;
    const auto cur = currentValues();
    for (int i : { (int) pBypass, (int) pDelta, (int) pScListen }) v[(size_t) i] = cur[(size_t) i];
    if (getLock (0)) { v[(size_t) pQuality] = cur[(size_t) pQuality]; v[(size_t) pLinear] = cur[(size_t) pLinear]; }
    if (getLock (1)) v[(size_t) pLowLat] = cur[(size_t) pLowLat];
    applyValues (v, "Preset");
    setPresetName (p.name, p.category);
    markPresetClean();
    return true;
}

void MateoGFiltrProAudioProcessor::saveUserPreset (const juce::String& name, const juce::String& category, const juce::String& description)
{
    library.saveUser (name, category, description, currentValues());
    setPresetName (name, category);
    markPresetClean();
}

bool MateoGFiltrProAudioProcessor::getLock (int which) const
{
    return (bool) apvts.state.getChildWithName ("UI").getProperty (which == 0 ? "lockQ" : "lockLL", false);
}

void MateoGFiltrProAudioProcessor::setLock (int which, bool on) { ui().setProperty (which == 0 ? "lockQ" : "lockLL", on, nullptr); }

// ---- timer: MIDI learn, latencja ----------------------------------------------------------------
void MateoGFiltrProAudioProcessor::timerCallback()
{
    int s1, n1, s2, n2;
    ccFifo.prepareToRead (ccFifo.getNumReady(), s1, n1, s2, n2);
    auto handle = [this] (const std::pair<int, float>& e)
    {
        if (e.first <= -2)
        {
            const int cc = -2 - e.first, t = (int) e.second;
            for (auto& c : ccMap) if (c.load() == t) c.store (-1);
            ccMap[cc].store (t);
            learnTarget.store (-1);
            writeLearn();
        }
        else if (juce::isPositiveAndBelow (e.first, kNumParams)) params[(size_t) e.first]->setValueNotifyingHost (e.second);
    };
    for (int i = 0; i < n1; ++i) handle (ccEvents[(size_t) (s1 + i)]);
    for (int i = 0; i < n2; ++i) handle (ccEvents[(size_t) (s2 + i)]);
    ccFifo.finishedRead (n1 + n2);

    if (prepared.load())
    {
        const int lat = engine.getLatencySamples();
        if (lat != getLatencySamples()) setLatencySamples (lat);
    }
}

int MateoGFiltrProAudioProcessor::getCCFor (int p) const
{
    for (int cc = 0; cc < 128; ++cc) if (ccMap[cc].load() == p) return cc;
    return -1;
}

void MateoGFiltrProAudioProcessor::clearLearn (int p)
{
    for (auto& c : ccMap) if (c.load() == p) c.store (-1);
    writeLearn();
}

void MateoGFiltrProAudioProcessor::writeLearn()
{
    auto ml = apvts.state.getChildWithName ("MIDILEARN");
    if (! ml.isValid()) { ml = juce::ValueTree ("MIDILEARN"); apvts.state.appendChild (ml, nullptr); }
    ml.removeAllProperties (nullptr);
    for (int cc = 0; cc < 128; ++cc)
        if (const int p = ccMap[cc].load(); p >= 0) ml.setProperty ("cc" + juce::String (cc), paramDefs()[(size_t) p].id, nullptr);
}

void MateoGFiltrProAudioProcessor::readLearn()
{
    for (auto& c : ccMap) c.store (-1);
    auto ml = apvts.state.getChildWithName ("MIDILEARN");
    for (int i = 0; i < ml.getNumProperties(); ++i)
    {
        const int cc = ml.getPropertyName (i).toString().substring (2).getIntValue();
        const int p = paramIndex (ml.getProperty (ml.getPropertyName (i)).toString());
        if (juce::isPositiveAndBelow (cc, 128) && p >= 0) ccMap[cc].store (p);
    }
}

// ---- AI -----------------------------------------------------------------------------------------
void MateoGFiltrProAudioProcessor::launchAI (AnalysisResult r, int source, int goal)
{
    if (aiThinking.exchange (true)) return;
    aiReady = false;
    aiProgress = 0.05f;
    const auto cur = currentValues();
    aiPool.addJob ([this, r = std::move (r), source, goal, cur]
    {
        auto s = GFAI::suggest (r, source, goal, cur, &aiProgress);
        { const juce::ScopedLock sl (aiLock); aiResult = std::move (s); }
        aiReady = true;
        aiThinking = false;
    });
}

bool MateoGFiltrProAudioProcessor::takeAISuggestion (GFAI::Suggestion& out)
{
    if (! aiReady.exchange (false)) return false;
    const juce::ScopedLock sl (aiLock);
    out = aiResult;
    return true;
}

void MateoGFiltrProAudioProcessor::applyAI (const GFAI::Suggestion& s)
{
    aiBackup = currentValues();
    aiBackupName = getPresetName();
    aiBackupCat = getPresetCategory();
    aiBackupValid = true;
    applyValues (s.values, "AI");
    setPresetName (s.name, "AI");
    markPresetClean();
}

void MateoGFiltrProAudioProcessor::undoAI()
{
    if (! aiBackupValid) return;
    applyValues (aiBackup, "Undo AI");
    setPresetName (aiBackupName, aiBackupCat);
    aiBackupValid = false;
}

// ---- A/B ------------------------------------------------------------------------------------------
void MateoGFiltrProAudioProcessor::selectAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot) return;
    abValues[abSlot] = currentValues(); abNames[abSlot] = getPresetName(); abCats[abSlot] = getPresetCategory(); abValid[abSlot] = true;
    abSlot = slot;
    if (abValid[slot]) { applyValues (abValues[slot], "A/B"); setPresetName (abNames[slot], abCats[slot]); }
}

void MateoGFiltrProAudioProcessor::copyAB()
{
    abValues[1 - abSlot] = currentValues(); abNames[1 - abSlot] = getPresetName(); abCats[1 - abSlot] = getPresetCategory(); abValid[1 - abSlot] = true;
}

// ---- UI -------------------------------------------------------------------------------------------
juce::ValueTree MateoGFiltrProAudioProcessor::ui()
{
    auto u = apvts.state.getChildWithName ("UI");
    if (! u.isValid()) { u = juce::ValueTree ("UI"); apvts.state.appendChild (u, nullptr); }
    return u;
}

juce::var MateoGFiltrProAudioProcessor::getUi (const juce::Identifier& key, const juce::var& def) const
{
    return apvts.state.getChildWithName ("UI").getProperty (key, def);
}

void MateoGFiltrProAudioProcessor::setUi (const juce::Identifier& key, const juce::var& v) { ui().setProperty (key, v, nullptr); }

bool MateoGFiltrProAudioProcessor::defaultGpu()
{
   #if JUCE_WINDOWS
    return true;
   #else
    return false;
   #endif
}

// ---- stan -------------------------------------------------------------------------------------------
void MateoGFiltrProAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    writeLearn();
    setUi ("chanBypass", (int) chanBypass.load());
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void MateoGFiltrProAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            readLearn();
            chanBypass.store ((juce::uint32) (int) getUi ("chanBypass", 0));
            undoManager.clearUndoHistory();
            presetSnapshot = currentValues();
        }
}

juce::AudioProcessorEditor* MateoGFiltrProAudioProcessor::createEditor() { return new MateoGFiltrProAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MateoGFiltrProAudioProcessor(); }
