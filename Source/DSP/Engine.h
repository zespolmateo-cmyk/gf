#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include "Common/Params.h"
#include "Common/Channels.h"
#include "Curve.h"
#include "RealFFT.h"

namespace mgf
{
    struct EngineSettings
    {
        int mode = 0;
        float depth = 5, detail = 5, attack = 5, release = 3;
        bool ms = false;
        float link = 100, focus = 0;
        float tDetLo = 0, tDetHi = 0, tAttLo = 0, tAttHi = 0, tRelLo = 0, tRelHi = 0;
        float maxCut = 0, wetTrimDb = 0;
        bool bypass = false, delta = false;
        float mix = 100, outDb = 0;
        int quality = 0;
        bool linear = false, lowLat = false;
        bool scOn = false, scListen = false;
        BandSpec bands[kNumBands];
        bool setOn[kNumSets] { true, true, true, true, true };
        bool setListen[kNumSets] {}, setDelta[kNumSets] {};
        float setDepth[kNumSets] { 1, 1, 1, 1, 1 };
        bool setAll[kNumSets] { true, true, false, true, false };
        float grp[3] { 0, 0, 75 };
        float linkAll = 100;
        // stan interfejsu (nie parametry)
        int listenBand = -1;
        bool listenUseDelta = true;
        juce::uint32 chanBypass = 0;
        bool renderUltra = true;

        static EngineSettings fromValues (const Values& v);
    };

    // dane dla GUI (zapisywane po każdej ramce analizy)
    struct EngineDisplay
    {
        static constexpr int kPoints = 256;
        static float pointFreq (int i) noexcept { return 20.0f * std::pow (1000.0f, (float) i / (float) (kPoints - 1)); }
        std::atomic<float> red[kMaxChannels][kPoints];    // redukcja w dB (<= 0)
        std::atomic<float> spec[kMaxChannels][kPoints];   // widmo wejścia (dB)
        std::atomic<float> maxRed[kMaxChannels];
        std::atomic<float> scPeak { 0.0f }, inPeak { 0.0f };
        std::atomic<int> frames { 0 };
        EngineDisplay();
    };

    class Engine
    {
    public:
        Engine();
        ~Engine();

        void prepare (double sampleRate, int maxBlock, const ChannelMap& map);
        // io: numCh kanałów in-place; sc: 0..2 kanały sidechain
        void process (float* const* io, int numCh, int n, const float* const* sc, int numSc,
                      const EngineSettings& s, bool offline) noexcept;

        int getLatencySamples() const noexcept { return latency.load(); }
        int latencyFor (const EngineSettings& s, bool offline) const noexcept;
        int getFrameSize() const noexcept { return N; }
        double getSampleRate() const noexcept { return fs; }
        const ChannelMap& getMap() const noexcept { return map; }

        EngineDisplay display;

        // AI: uśredniona redukcja (dB, dodatnia) w punktach wyświetlania
        void setAccumulate (bool on) { accumulate = on; accRed.assign ((size_t) EngineDisplay::kPoints, 0.0f); accCount = 0; }
        std::vector<float> averageReduction() const
        {
            std::vector<float> r = accRed;
            if (accCount > 0) for (auto& x : r) x /= (float) accCount;
            return r;
        }

    private:
        enum Phase { phMin = 0, phLinear, phLowLat };
        struct Span { int i0 = 0, i1 = 0; float f0 = 0, f1 = 0, inv = 1; };

        struct Chan
        {
            std::vector<float> inRing, scRing, outAcc, outReady, dly;
            std::vector<cpx> X;
            std::vector<float> P, S, S1, S2, R, M, F, C;
            std::vector<float> hist, hOld, hNew, hCur;
            int histPos = 0, dlyPos = 0;
            bool silent = false;
            float byp = 0.0f, gain = 1.0f;
            int role = -1;
        };

        void configure (int hopDiv, int phase) noexcept;
        void updateArrays (const EngineSettings& s) noexcept;
        void updateCurves (const EngineSettings& s) noexcept;
        void frame (const EngineSettings& s, bool haveSc) noexcept;
        void detect (int c, const EngineSettings& s) noexcept;
        void smooth (const float* in, float* out, const std::vector<Span>& sp) noexcept;
        void minPhase (const float* mag, cpx* H) noexcept;
        void writeDisplay (int c) noexcept;

        double fs = 48000.0;
        int maxBlock = 512;
        ChannelMap map;
        int numCh = 2;
        int N = 2048, K = 2049, H = 512, hopDiv = 4, phase = phMin, L = 512;
        int ringPos = 0, hopPos = 0, subPos = 0, framesSinceFir = 0;
        float olaNorm = 1.0f, specNorm = 1.0f, fadeIn = 1.0f, fadeStep = 0.001f;
        std::atomic<int> latency { 2048 };
        bool configured = false;

        std::unique_ptr<RealFFT> fft;
        std::vector<Chan> ch;
        std::vector<float> win, binFreq, lowW, highW, detailBin;
        std::vector<float> nLo, nHi, wLo, wHi, cAtt, cRel, hardThr;
        std::vector<Span> nSpan, wSpan;
        std::vector<float> tmpA, tmpB, tmpC, fbuf, listenW;
        std::vector<double> cs;
        std::array<std::vector<float>, 12> poolDb;
        std::array<bool, 12> poolOk {};
        std::vector<cpx> cbuf, hbuf;
        std::vector<std::vector<float>> wet, dry, xw, scw;
        int k20 = 2;

        // pamięć parametrów (wykrywanie zmian)
        float lastDetail = -1, lastTDLo = 9, lastTDHi = 9, lastAtt = -1, lastRel = -1, lastTALo = 9, lastTAHi = 9, lastTRLo = 9, lastTRHi = 9;
        float lastDepthThr = -1; int lastMode = -1, lastH = -1;
        BandSpec lastBands[kNumBands];
        float lastFocus = 1.0e9f, lastSetDepth[kNumSets] {};
        bool lastMs = false, curvesValid = false;
        bool accumulate = false;
        std::vector<float> accRed;
        int accCount = 0;
        int lastListen = -2; float lastListenSig = 0;
    };
}
