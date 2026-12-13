#include "Engine.h"
#include <cmath>
#include <cstring>
#include "FastMath.h"

#if defined(__SSE__) || defined(_M_X64) || defined(_M_AMD64) || defined(__x86_64__)
 #include <immintrin.h>
 #define MGF_SSE 1
#endif

namespace mgf
{
    // ------------------------------------------------------------------------------------------
    EngineSettings EngineSettings::fromValues (const Values& v)
    {
        EngineSettings s;
        auto f = [&v] (int i) { return v[(size_t) i]; };
        auto b = [&v] (int i) { return v[(size_t) i] > 0.5f; };
        s.mode = juce::roundToInt (f (pMode));
        s.depth = f (pDepth); s.detail = f (pDetail); s.attack = f (pAttack); s.release = f (pRelease);
        s.ms = b (pStereoMode); s.link = f (pLink); s.focus = f (pFocus);
        s.tDetLo = f (pTiltDetLo); s.tDetHi = f (pTiltDetHi);
        s.tAttLo = f (pTiltAttLo); s.tAttHi = f (pTiltAttHi);
        s.tRelLo = f (pTiltRelLo); s.tRelHi = f (pTiltRelHi);
        s.maxCut = f (pMaxCut); s.wetTrimDb = f (pWetTrim);
        s.bypass = b (pBypass); s.delta = b (pDelta); s.mix = f (pMix); s.outDb = f (pOut);
        s.quality = juce::roundToInt (f (pQuality)); s.linear = b (pLinear); s.lowLat = b (pLowLat);
        s.scOn = b (pScOn); s.scListen = b (pScListen);
        for (int i = 0; i < kNumBands; ++i) s.bands[i] = bandFromValues (v, i);
        for (int i = 0; i < kNumSets; ++i)
        {
            s.setOn[i] = b (mp (i, mOn)); s.setListen[i] = b (mp (i, mListen)); s.setDelta[i] = b (mp (i, mDelta));
            s.setDepth[i] = f (mp (i, mDepth)); s.setAll[i] = b (mp (i, mAll));
        }
        s.grp[0] = f (pGrpLR); s.grp[1] = f (pGrpSur); s.grp[2] = f (pGrpCeil); s.linkAll = f (pLinkAll);
        return s;
    }

    EngineDisplay::EngineDisplay()
    {
        for (int c = 0; c < kMaxChannels; ++c)
        {
            for (int i = 0; i < kPoints; ++i) { red[c][i].store (0.0f); spec[c][i].store (-120.0f); }
            maxRed[c].store (0.0f);
        }
    }

    // ------------------------------------------------------------------------------------------
    namespace
    {
        inline float lowWeight (float f)  { return 1.0f / (1.0f + std::pow (f / 500.0f, 3.0f)); }
        inline float highWeight (float f) { return 1.0f / (1.0f + std::pow (2000.0f / juce::jmax (f, 1.0f), 3.0f)); }

        inline float dot (const float* a, const float* b, int n) noexcept
        {
           #if MGF_SSE
            __m128 s0 = _mm_setzero_ps(), s1 = _mm_setzero_ps();
            int i = 0;
            for (; i + 8 <= n; i += 8)
            {
                s0 = _mm_add_ps (s0, _mm_mul_ps (_mm_loadu_ps (a + i),     _mm_loadu_ps (b + i)));
                s1 = _mm_add_ps (s1, _mm_mul_ps (_mm_loadu_ps (a + i + 4), _mm_loadu_ps (b + i + 4)));
            }
            s0 = _mm_add_ps (s0, s1);
            alignas (16) float t[4];
            _mm_store_ps (t, s0);
            float r = t[0] + t[1] + t[2] + t[3];
            for (; i < n; ++i) r += a[i] * b[i];
            return r;
           #else
            float r0 = 0, r1 = 0, r2 = 0, r3 = 0;
            int i = 0;
            for (; i + 4 <= n; i += 4) { r0 += a[i] * b[i]; r1 += a[i + 1] * b[i + 1]; r2 += a[i + 2] * b[i + 2]; r3 += a[i + 3] * b[i + 3]; }
            for (; i < n; ++i) r0 += a[i] * b[i];
            return r0 + r1 + r2 + r3;
           #endif
        }

        inline bool sameBand (const BandSpec& a, const BandSpec& b)
        {
            return a.active == b.active && a.shape == b.shape && juce::exactlyEqual (a.freq, b.freq) && juce::exactlyEqual (a.depth, b.depth)
                && juce::exactlyEqual (a.q, b.q) && a.slope == b.slope && juce::exactlyEqual (a.focus, b.focus) && a.chan == b.chan;
        }
    }

    Engine::Engine() = default;
    Engine::~Engine() = default;

    int Engine::latencyFor (const EngineSettings& s, bool) const noexcept
    {
        if (s.lowLat) return 0;
        return s.linear ? N + N / 2 : N;
    }

    void Engine::prepare (double sampleRate, int maxBlockSize, const ChannelMap& m)
    {
        fs = sampleRate;
        maxBlock = juce::jmax (32, maxBlockSize);
        map = m;
        numCh = juce::jlimit (1, kMaxChannels, m.num);
        N = fs <= 50000.0 ? 2048 : (fs <= 100000.0 ? 4096 : 8192);
        K = N + 1;
        L = juce::jmin (N / 4, 1024);
        int order = 0;
        while ((1 << order) < 2 * N) ++order;
        fft = std::make_unique<RealFFT> (order);

        win.assign ((size_t) N, 0.0f);
        for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * (float) std::cos (2.0 * juce::MathConstants<double>::pi * i / N);
        specNorm = std::pow (4.0f / (float) N, 2.0f);

        binFreq.assign ((size_t) K, 0.0f); lowW.assign ((size_t) K, 0.0f); highW.assign ((size_t) K, 0.0f);
        for (int k = 0; k < K; ++k)
        {
            binFreq[(size_t) k] = (float) (k * fs / (2.0 * N));
            lowW[(size_t) k] = lowWeight (binFreq[(size_t) k]);
            highW[(size_t) k] = highWeight (binFreq[(size_t) k]);
        }
        k20 = (int) std::ceil (20.0 / (fs / (2.0 * N)));

        for (auto* v : { &detailBin, &nLo, &nHi, &wLo, &wHi, &cAtt, &cRel, &hardThr, &tmpA, &tmpB, &tmpC, &listenW })
            v->assign ((size_t) K, 0.0f);
        cs.assign ((size_t) K + 1, 0.0);
        nSpan.assign ((size_t) K, Span {}); wSpan.assign ((size_t) K, Span {});
        for (auto& pd : poolDb) pd.assign ((size_t) K, 0.0f);
        fbuf.assign ((size_t) (2 * N), 0.0f);
        cbuf.assign ((size_t) K, cpx());
        hbuf.assign ((size_t) K, cpx());

        ch.clear();
        ch.resize ((size_t) numCh);
        for (int c = 0; c < numCh; ++c)
        {
            auto& h = ch[(size_t) c];
            h.inRing.assign ((size_t) N, 0.0f); h.scRing.assign ((size_t) N, 0.0f);
            h.outAcc.assign ((size_t) (2 * N), 0.0f); h.outReady.assign ((size_t) (N / 4), 0.0f);
            h.dly.assign ((size_t) (2 * N), 0.0f);
            h.X.assign ((size_t) K, cpx());
            for (auto* v : { &h.P, &h.S, &h.S1, &h.S2, &h.R, &h.M, &h.F, &h.C }) v->assign ((size_t) K, 0.0f);
            std::fill (h.F.begin(), h.F.end(), 1.0f);
            std::fill (h.M.begin(), h.M.end(), 1.0f);
            h.hist.assign ((size_t) (2 * L), 0.0f);
            h.hOld.assign ((size_t) L, 0.0f); h.hNew.assign ((size_t) L, 0.0f); h.hCur.assign ((size_t) L, 0.0f);
            h.role = numCh == 1 ? -1 : (m.ch[c].side < 0 ? 0 : (m.ch[c].side > 0 ? 1 : -1));
        }

        auto mk = [this] { std::vector<std::vector<float>> v ((size_t) numCh); for (auto& x : v) x.assign ((size_t) maxBlock, 0.0f); return v; };
        wet = mk(); dry = mk(); xw = mk(); scw = mk();

        ringPos = hopPos = 0;
        configured = false;
        curvesValid = false;
        lastDetail = -1; lastAtt = -1; lastRel = -1; lastDepthThr = -1; lastMode = -1; lastH = -1; lastListen = -2;
        latency.store (N);
    }

    void Engine::configure (int newHopDiv, int newPhase) noexcept
    {
        hopDiv = newHopDiv;
        phase = newPhase;
        H = N / hopDiv;
        olaNorm = 2.0f * (float) H / (float) N;
        for (auto& h : ch)
        {
            std::fill (h.outAcc.begin(), h.outAcc.end(), 0.0f);
            std::fill (h.outReady.begin(), h.outReady.end(), 0.0f);
            std::fill (h.hist.begin(), h.hist.end(), 0.0f);
            for (auto* v : { &h.hOld, &h.hNew, &h.hCur }) { std::fill (v->begin(), v->end(), 0.0f); (*v)[(size_t) L - 1] = 1.0f; }
            h.histPos = 0;
        }
        hopPos = 0;
        fadeIn = 0.0f;
        fadeStep = 1.0f / (float) (0.03 * fs);
        latency.store (phase == phLowLat ? 0 : (phase == phLinear ? N + N / 2 : N));
        lastH = -1;
        configured = true;
    }

    // ------------------------------------------------------------------------------------------
    void Engine::updateArrays (const EngineSettings& s) noexcept
    {
        const float tdl = s.tDetLo / 100.0f, tdh = s.tDetHi / 100.0f;
        const bool detailChanged = ! juce::exactlyEqual (s.detail, lastDetail) || ! juce::exactlyEqual (tdl, lastTDLo) || ! juce::exactlyEqual (tdh, lastTDHi);
        if (detailChanged)
        {
            lastDetail = s.detail; lastTDLo = tdl; lastTDHi = tdh;
            for (int k = 0; k < K; ++k)
            {
                const float d = juce::jlimit (0.0f, 10.0f, s.detail + 5.0f * (tdl * lowW[(size_t) k] + tdh * highW[(size_t) k]));
                detailBin[(size_t) k] = d;
                const float wn = 0.5f * std::exp2 (-0.4f * d);           // oktawy (jeden przebieg)
                const float ww = 0.75f + 2.5f * wn;
                const float centre = (float) k + 0.5f;
                auto bounds = [&] (float w, float minBins, float& lo, float& hi)
                {
                    lo = centre * std::exp2 (-0.5f * w);
                    hi = centre * std::exp2 (0.5f * w);
                    if (hi - lo < minBins) { lo = centre - 0.5f * minBins; hi = centre + 0.5f * minBins; }
                    lo = juce::jlimit (0.0f, (float) K - 1.0f, lo);
                    hi = juce::jlimit (lo + 1.0f, (float) K, hi);
                };
                bounds (wn, 3.0f, nLo[(size_t) k], nHi[(size_t) k]);
                bounds (ww, 7.0f, wLo[(size_t) k], wHi[(size_t) k]);
                auto span = [this] (float lo, float hi)
                {
                    Span q;
                    q.i0 = juce::jlimit (0, K - 1, (int) lo); q.f0 = lo - (float) q.i0;
                    q.i1 = juce::jlimit (0, K - 1, (int) hi); q.f1 = hi - (float) q.i1;
                    q.inv = 1.0f / (hi - lo);
                    return q;
                };
                nSpan[(size_t) k] = span (nLo[(size_t) k], nHi[(size_t) k]);
                wSpan[(size_t) k] = span (wLo[(size_t) k], wHi[(size_t) k]);
            }
        }

        const float tal = s.tAttLo / 100.0f, tah = s.tAttHi / 100.0f, trl = s.tRelLo / 100.0f, trh = s.tRelHi / 100.0f;
        if (detailChanged || lastH != H || lastMode != s.mode || ! juce::exactlyEqual (s.attack, lastAtt) || ! juce::exactlyEqual (s.release, lastRel)
            || ! juce::exactlyEqual (tal, lastTALo) || ! juce::exactlyEqual (tah, lastTAHi) || ! juce::exactlyEqual (trl, lastTRLo) || ! juce::exactlyEqual (trh, lastTRHi))
        {
            lastH = H; lastMode = s.mode; lastAtt = s.attack; lastRel = s.release;
            lastTALo = tal; lastTAHi = tah; lastTRLo = trl; lastTRHi = trh;
            const float frameSec = (float) H / (float) fs;
            for (int k = 0; k < K; ++k)
            {
                const float fc = juce::jlimit (30.0f, 16000.0f, binFreq[(size_t) k]);
                const float fdep = std::sqrt (1000.0f / fc);
                const float slow = s.mode == 0 ? 1.0f + 0.05f * detailBin[(size_t) k] : 1.0f;
                const float lw = lowW[(size_t) k], hw = highW[(size_t) k];
                const float tA = 0.00025f * std::exp2 (0.9f * s.attack) * fdep * std::pow (8.0f, tal * lw + tah * hw) * slow;
                const float tR = 0.004f * std::exp2 (0.8f * s.release) * fdep * std::pow (8.0f, trl * lw + trh * hw) * slow;
                cAtt[(size_t) k] = 1.0f - std::exp (-frameSec / tA);
                cRel[(size_t) k] = 1.0f - std::exp (-frameSec / tR);
            }
        }

        if (! juce::exactlyEqual (s.depth, lastDepthThr))
        {
            lastDepthThr = s.depth;
            for (int k = 0; k < K; ++k)
            {
                const float fc = juce::jlimit (30.0f, 16000.0f, binFreq[(size_t) k]);
                hardThr[(size_t) k] = -22.0f - 2.5f * s.depth - 3.0f * std::log2 (fc / 1000.0f);
            }
        }
    }

    void Engine::updateCurves (const EngineSettings& s) noexcept
    {
        bool changed = ! curvesValid || ! juce::exactlyEqual (s.focus, lastFocus) || s.ms != lastMs;
        for (int b = 0; b < kNumBands && ! changed; ++b) changed = ! sameBand (s.bands[b], lastBands[b]);
        for (int i = 0; i < kNumSets && ! changed; ++i) changed = ! juce::exactlyEqual (s.setDepth[i], lastSetDepth[i]);
        if (! changed) return;
        curvesValid = true;
        lastFocus = s.focus; lastMs = s.ms;
        for (int b = 0; b < kNumBands; ++b) lastBands[b] = s.bands[b];
        for (int i = 0; i < kNumSets; ++i) lastSetDepth[i] = s.setDepth[i];

        // krzywa liczona na rzadkiej siatce logarytmicznej i interpolowana na biny
        constexpr int G = 400;
        float gridDb[G];
        const float fLo = 10.0f, fHi = (float) (fs * 0.5);
        const float lr = std::log2 (fHi / fLo);
        const bool multi = map.isMulti();

        for (int c = 0; c < numCh; ++c)
        {
            auto& h = ch[(size_t) c];
            const int set = map.ch[c].set;
            // ten sam klucz (rola, zestaw) co wcześniejszy kanał -> kopia
            int same = -1;
            for (int p = 0; p < c && same < 0; ++p)
                if (ch[(size_t) p].role == h.role && (! multi || map.ch[p].set == set)) same = p;
            if (same >= 0)
            {
                h.C = ch[(size_t) same].C;
                h.F = ch[(size_t) same].F;
                continue;
            }
            float w[kNumBands];
            for (int b = 0; b < kNumBands; ++b)
            {
                BandSpec bs = s.bands[b];
                if (! multi) bs.chan = 0;
                w[b] = bandChannelWeight (bs, h.role, set);
            }
            for (int g = 0; g < G; ++g)
                gridDb[g] = curveDb (s.bands, w, kNumBands, fLo * std::exp2 (lr * (float) g / (float) (G - 1)));
            const float fw = focusWeight (s.focus, h.role) * (multi ? s.setDepth[set] : 1.0f);
            for (int k = 0; k < K; ++k)
            {
                const float f = juce::jmax (fLo, binFreq[(size_t) k]);
                const float pos = std::log2 (f / fLo) / lr * (float) (G - 1);
                const int i0 = juce::jlimit (0, G - 2, (int) pos);
                const float t = juce::jlimit (0.0f, 1.0f, pos - (float) i0);
                const float cdb = gridDb[i0] + t * (gridDb[i0 + 1] - gridDb[i0]);
                h.C[(size_t) k] = cdb;
                h.F[(size_t) k] = curveFactor (cdb) * fw;
            }
        }
    }

    // ------------------------------------------------------------------------------------------
    void Engine::smooth (const float* in, float* out, const std::vector<Span>& sp) noexcept
    {
        double* c = cs.data();
        c[0] = 0.0;
        for (int k = 0; k < K; ++k) c[k + 1] = c[k] + (double) in[k];
        const Span* p = sp.data();
        for (int k = 0; k < K; ++k)
        {
            const Span& q = p[k];
            const double a = c[q.i0] + (double) q.f0 * (double) in[q.i0];
            const double b = c[q.i1] + (double) q.f1 * (double) in[q.i1];
            out[k] = (float) ((b - a) * (double) q.inv);
        }
    }

    void Engine::minPhase (const float* mag, cpx* Hm) noexcept
    {
        // cepstrum rzeczywiste -> złożenie -> exp
        for (int k = 0; k < K; ++k) cbuf[(size_t) k] = cpx (fastLn (juce::jmax (mag[k], 1.0e-4f)), 0.0f);
        fft->inverse (cbuf.data(), fbuf.data());
        const int n2 = 2 * N;
        for (int i = 1; i < N; ++i) fbuf[(size_t) i] *= 2.0f;
        for (int i = N + 1; i < n2; ++i) fbuf[(size_t) i] = 0.0f;
        fft->forward (fbuf.data(), cbuf.data());
        for (int k = 0; k < K; ++k)
        {
            const float a = fastExp (cbuf[(size_t) k].real());
            float sn, cs_;
            fastSinCos (cbuf[(size_t) k].imag(), sn, cs_);
            Hm[k] = cpx (a * cs_, a * sn);
        }
    }

    void Engine::detect (int c, const EngineSettings& s) noexcept
    {
        auto& h = ch[(size_t) c];
        float* Sd = tmpA.data();
        float* B  = tmpB.data();
        float* t  = tmpC.data();
        smooth (h.S2.data(), t, nSpan);
        smooth (t, Sd, nSpan);
        smooth (h.S2.data(), B, wSpan);

        const bool hard = s.mode == 1;
        const float amt = hard ? 0.9f * juce::jmin (1.0f, s.depth / 8.0f) : s.depth / 6.0f;
        float* rr = t;
        for (int k = 0; k < K; ++k)
        {
            float e = 0.0f;
            if (k >= k20 && h.F[(size_t) k] > 0.0f)
            {
                const float sd = Sd[k], base = B[k];
                const float boost = 0.3f * juce::jmax (0.0f, h.C[(size_t) k]);
                if (hard)
                {
                    const float rel = juce::jlimit (0.0f, 1.0f, (sd - base + 3.0f) / 9.0f);
                    e = juce::jmax (0.0f, sd - hardThr[(size_t) k] + boost) * rel;
                }
                else
                {
                    const float gate = juce::jlimit (0.0f, 1.0f, (sd + 96.0f) / 12.0f);
                    e = juce::jmax (0.0f, sd - base - 1.5f + boost) * gate;
                }
                e *= amt * h.F[(size_t) k];
            }
            rr[k] = e;
        }
        smooth (rr, B, nSpan);   // kształt dzwonu wcięć

        const float cap = s.maxCut > 0.25f ? juce::jmin (40.0f, s.maxCut) : 40.0f;
        float* R = h.R.data();
        for (int k = 0; k < K; ++k)
        {
            const float target = juce::jmin (B[k], 40.0f);
            const float cf = target > R[k] ? cAtt[(size_t) k] : cRel[(size_t) k];
            R[k] += cf * (target - R[k]);
            if (R[k] > cap) R[k] = cap;
        }
    }

    // ------------------------------------------------------------------------------------------
    void Engine::frame (const EngineSettings& s, bool haveSc) noexcept
    {
        const int mask = N - 1;
        const bool useSc = s.scOn && haveSc;
        const bool multi = map.isMulti();

        // 1. widma i moc detekcji
        for (int c = 0; c < numCh; ++c)
        {
            auto& h = ch[(size_t) c];
            float pk = 0.0f;
            for (int i = 0; i < N; ++i)
            {
                const float x = h.inRing[(size_t) ((ringPos + i) & mask)];
                pk = juce::jmax (pk, std::abs (x));
                fbuf[(size_t) i] = x * win[(size_t) i];
            }
            h.silent = pk < 1.0e-6f;
            if (h.silent && ! useSc)
            {
                // cisza: bez FFT i detekcji, redukcja wygasa
                std::fill (h.P.begin(), h.P.end(), 1.0e-12f);
                std::fill (h.S.begin(), h.S.end(), -120.0f);
                continue;
            }
            std::fill (fbuf.begin() + N, fbuf.end(), 0.0f);
            if (! h.silent) fft->forward (fbuf.data(), h.X.data());
            const cpx* src = h.X.data();
            if (useSc)
            {
                for (int i = 0; i < N; ++i) fbuf[(size_t) i] = h.scRing[(size_t) ((ringPos + i) & mask)] * win[(size_t) i];
                std::fill (fbuf.begin() + N, fbuf.end(), 0.0f);
                fft->forward (fbuf.data(), cbuf.data());
                src = cbuf.data();
            }
            for (int k = 0; k < K; ++k)
            {
                const float p = (src[k].real() * src[k].real() + src[k].imag() * src[k].imag()) * specNorm;
                h.P[(size_t) k] = p;
                h.S[(size_t) k] = powToDb (p + 1.0e-12f);
            }
        }

        // 2. link grupowy / wszystkich (tylko wielokanałowo; po stronach lewa/prawa)
        bool stage1 = false;
        if (multi)
        {
            for (auto& ok : poolOk) ok = false;
            for (int c = 0; c < numCh; ++c)
            {
                const auto& ci = map.ch[c];
                int pool = -1; float a = 0.0f;
                if (s.setAll[ci.set] && s.linkAll > 0.0f) { pool = 3; a = s.linkAll / 100.0f; }
                else if (ci.group >= 0 && s.grp[ci.group] > 0.0f) { pool = ci.group; a = s.grp[ci.group] / 100.0f; }
                auto& h = ch[(size_t) c];
                if (pool < 0) { h.S1 = h.S; continue; }
                stage1 = true;
                const int key = pool * 3 + (ci.side + 1);
                auto& ref = poolDb[(size_t) key];
                if (! poolOk[(size_t) key])
                {
                    poolOk[(size_t) key] = true;
                    std::fill (ref.begin(), ref.end(), 0.0f);
                    float wsum = 0.0f;
                    for (int o = 0; o < numCh; ++o)
                    {
                        const auto& co = map.ch[o];
                        const bool member = pool == 3 ? s.setAll[co.set] : (co.group == pool && ! s.setAll[co.set]);
                        if (! member) continue;
                        if (ci.side != 0 && co.side != 0 && co.side != ci.side) continue;
                        const float w = juce::jmax (0.05f, s.setDepth[co.set]);
                        wsum += w;
                        const float* po = ch[(size_t) o].P.data();
                        for (int k = 0; k < K; ++k) ref[(size_t) k] += w * po[k];
                    }
                    const float inv = 1.0f / juce::jmax (wsum, 1.0e-6f);
                    for (int k = 0; k < K; ++k) ref[(size_t) k] = powToDb (ref[(size_t) k] * inv + 1.0e-12f);
                }
                for (int k = 0; k < K; ++k)
                    h.S1[(size_t) k] = h.S[(size_t) k] + a * (ref[(size_t) k] - h.S[(size_t) k]);
            }
            if (stage1)
                for (auto& h : ch)
                    for (int k = 0; k < K; ++k) h.P[(size_t) k] = dbToPow (h.S1[(size_t) k]);
        }
        else
        {
            for (auto& h : ch) h.S1 = h.S;
        }

        // 3. link pary stereo
        const float lk = s.link / 100.0f;
        for (int c = 0; c < numCh; ++c)
        {
            auto& h = ch[(size_t) c];
            const int p = numCh == 1 ? -1 : map.ch[c].partner;
            if (p < 0 || p >= numCh || lk <= 0.0f) { h.S2 = h.S1; continue; }
            const float* p0 = h.P.data();
            const float* p1 = ch[(size_t) p].P.data();
            for (int k = 0; k < K; ++k)
            {
                const float sm = powToDb (0.5f * (p0[k] + p1[k]) + 1.0e-12f);
                h.S2[(size_t) k] = h.S1[(size_t) k] + lk * (sm - h.S1[(size_t) k]);
            }
        }

        // 4. detekcja + wygładzanie czasowe
        for (int c = 0; c < numCh; ++c)
        {
            auto& h = ch[(size_t) c];
            if (h.silent && ! useSc)
            {
                for (int k = 0; k < K; ++k) h.R[(size_t) k] -= cRel[(size_t) k] * h.R[(size_t) k];
                continue;
            }
            detect (c, s);
        }

        // 5. mnożnik, filtr, wyjście
        const float mixF = s.mix / 100.0f;
        const float trim = std::pow (10.0f, s.wetTrimDb / 20.0f);
        const bool listening = juce::isPositiveAndBelow (s.listenBand, kNumBands) && s.bands[s.listenBand].active;
        if (listening)
        {
            const float sig = (float) s.listenBand * 1000.0f + s.bands[s.listenBand].freq + s.bands[s.listenBand].q * 7.0f + (float) s.bands[s.listenBand].shape * 0.1f;
            if (lastListen != s.listenBand || ! juce::exactlyEqual (sig, lastListenSig))
            {
                lastListen = s.listenBand; lastListenSig = sig;
                for (int k = 0; k < K; ++k) listenW[(size_t) k] = listenWeight (s.bands[s.listenBand], juce::jmax (1.0f, binFreq[(size_t) k]));
            }
        }

        for (int c = 0; c < numCh; ++c)
        {
            auto& h = ch[(size_t) c];
            const int set = map.ch[c].set;
            const bool procOn = (! multi || s.setOn[set]) && (s.chanBypass & (1u << c)) == 0;
            float* M = h.M.data();
            for (int k = 0; k < K; ++k)
            {
                const float g = procOn ? dbToAmp (-h.R[(size_t) k]) : 1.0f;
                M[k] = (1.0f - mixF) + mixF * trim * g;
            }
            writeDisplay (c);

            const float* mag = M;
            if (listening)
            {
                float* lm = tmpA.data();
                for (int k = 0; k < K; ++k)
                    lm[k] = s.listenUseDelta ? juce::jmax (0.0f, 1.0f - M[k]) * listenW[(size_t) k] : listenW[(size_t) k];
                mag = lm;
            }

            float dev = 0.0f;
            for (int k = 0; k < K; ++k) dev = juce::jmax (dev, std::abs (mag[k] - 1.0f));
            const bool identity = dev < 1.0e-4f;

            if (h.silent && phase != phLowLat)
            {
                // wejście ciche: przesunięcie bufora nakładania bez dodawania
                float* acc = h.outAcc.data();
                const int n2 = 2 * N;
                std::copy (acc, acc + H, h.outReady.begin());
                std::memmove (acc, acc + H, sizeof (float) * (size_t) (n2 - H));
                std::fill (acc + (n2 - H), acc + n2, 0.0f);
                continue;
            }

            if (phase == phLowLat)
            {
                std::copy (h.hCur.begin(), h.hCur.end(), h.hOld.begin());
                if (identity)
                {
                    std::fill (h.hNew.begin(), h.hNew.end(), 0.0f);
                    h.hNew[(size_t) L - 1] = 1.0f;
                }
                else
                {
                    minPhase (mag, hbuf.data());
                    fft->inverse (hbuf.data(), fbuf.data());
                    const int taper = L / 4;
                    for (int j = 0; j < L; ++j)
                    {
                        float v = fbuf[(size_t) j];
                        if (j >= L - taper) v *= 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) (j - (L - taper)) / (float) taper);
                        h.hNew[(size_t) (L - 1 - j)] = v;
                    }
                }
                continue;
            }

            cpx* Y = cbuf.data();
            if (phase == phLinear)
            {
                for (int k = 0; k < K; ++k)
                {
                    const cpx x = h.X[(size_t) k] * mag[k];
                    switch (k & 3)   // opóźnienie N/2 = (-j)^k
                    {
                        case 0:  Y[k] = x; break;
                        case 1:  Y[k] = cpx (x.imag(), -x.real()); break;
                        case 2:  Y[k] = -x; break;
                        default: Y[k] = cpx (-x.imag(), x.real()); break;
                    }
                }
            }
            else if (identity)
            {
                std::copy (h.X.begin(), h.X.end(), Y);
            }
            else
            {
                minPhase (mag, hbuf.data());
                for (int k = 0; k < K; ++k)
                {
                    const float xr = h.X[(size_t) k].real(), xi = h.X[(size_t) k].imag();
                    const float hr = hbuf[(size_t) k].real(), hi = hbuf[(size_t) k].imag();
                    Y[k] = cpx (xr * hr - xi * hi, xr * hi + xi * hr);
                }
            }
            fft->inverse (Y, fbuf.data());
            float* acc = h.outAcc.data();
            const int n2 = 2 * N;
            for (int i = 0; i < n2; ++i) acc[i] += fbuf[(size_t) i] * olaNorm;
            std::copy (acc, acc + H, h.outReady.begin());
            std::memmove (acc, acc + H, sizeof (float) * (size_t) (n2 - H));
            std::fill (acc + (n2 - H), acc + n2, 0.0f);
        }
        display.frames.fetch_add (1, std::memory_order_relaxed);
    }

    void Engine::writeDisplay (int c) noexcept
    {
        auto& h = ch[(size_t) c];
        const float binHz = (float) (fs / (2.0 * N));
        float mn = 10.0f;
        for (int k = k20; k < K; ++k) mn = juce::jmin (mn, h.M[(size_t) k]);
        display.maxRed[c].store (juce::jmax (0.0f, -20.0f * std::log10 (juce::jmax (mn, 1.0e-5f))), std::memory_order_relaxed);
        if (accumulate) ++accCount;
        constexpr int P = EngineDisplay::kPoints;
        const float ratio = std::pow (1000.0f, 0.5f / (float) (P - 1));
        for (int i = 0; i < P; ++i)
        {
            const float f = EngineDisplay::pointFreq (i);
            int k0 = (int) std::floor (f / ratio / binHz), k1 = (int) std::ceil (f * ratio / binHz);
            k0 = juce::jlimit (0, K - 1, k0); k1 = juce::jlimit (k0, K - 1, k1);
            float g = 10.0f, sp = -140.0f;
            for (int k = k0; k <= k1; ++k) { g = juce::jmin (g, h.M[(size_t) k]); sp = juce::jmax (sp, h.S[(size_t) k]); }
            const float rd = 20.0f * std::log10 (juce::jmax (g, 1.0e-5f));
            display.red[c][i].store (rd, std::memory_order_relaxed);
            if (accumulate) accRed[(size_t) i] -= rd;
            display.spec[c][i].store (sp, std::memory_order_relaxed);
        }
    }

    // ------------------------------------------------------------------------------------------
    void Engine::process (float* const* io, int numIoCh, int n, const float* const* sc, int numSc,
                          const EngineSettings& s, bool offline) noexcept
    {
        if (fft == nullptr || n <= 0) return;
        const int nc = juce::jmin (numIoCh, numCh);

        int wantDiv = 4, wantPhase = phMin;
        if (s.lowLat) { wantDiv = 8; wantPhase = phLowLat; }
        else
        {
            const int q = (offline && s.renderUltra) ? 2 : juce::jlimit (0, 2, s.quality);
            wantDiv = q == 0 ? 4 : (q == 1 ? 8 : 16);
            wantPhase = s.linear ? phLinear : phMin;
        }
        if (! configured || wantDiv != hopDiv || wantPhase != phase) configure (wantDiv, wantPhase);
        updateArrays (s);
        updateCurves (s);

        const bool haveSc = numSc > 0 && sc != nullptr && sc[0] != nullptr;
        const bool multi = map.isMulti();
        const float sq = 0.70710678f;
        const auto pairs = s.ms ? map.pairLefts() : juce::Array<int>();
        const int mask = N - 1, dmask = 2 * N - 1;
        const int lat = latency.load (std::memory_order_relaxed);
        const float gTarget = std::pow (10.0f, s.outDb / 20.0f);
        const float bypTarget = s.bypass ? 1.0f : 0.0f;
        const float bypStep = 1.0f / (float) (0.02 * fs);
        const bool listenBand = juce::isPositiveAndBelow (s.listenBand, kNumBands) && s.bands[s.listenBand].active;
        bool anySetSolo = false;
        if (multi) for (int i = 0; i < kNumSets; ++i) anySetSolo = anySetSolo || s.setListen[i] || s.setDelta[i];

        float inPk = display.inPeak.load (std::memory_order_relaxed) * 0.9f;
        float scPk = display.scPeak.load (std::memory_order_relaxed) * 0.9f;

        for (int off = 0; off < n; off += maxBlock)
        {
            const int m = juce::jmin (maxBlock, n - off);

            // wejście -> domena robocza (L/R lub M/S par)
            for (int c = 0; c < nc; ++c)
            {
                std::copy (io[c] + off, io[c] + off + m, xw[(size_t) c].begin());
                for (int i = 0; i < m; ++i) inPk = juce::jmax (inPk, std::abs (io[c][off + i]));
            }
            for (int c = nc; c < numCh; ++c) std::fill (xw[(size_t) c].begin(), xw[(size_t) c].begin() + m, 0.0f);
            for (int a : pairs)
            {
                const int b = map.ch[a].partner;
                if (b >= nc) continue;
                float* xa = xw[(size_t) a].data(); float* xb = xw[(size_t) b].data();
                for (int i = 0; i < m; ++i) { const float l = xa[i], r = xb[i]; xa[i] = (l + r) * sq; xb[i] = (l - r) * sq; }
            }
            if (haveSc)
            {
                const float* s0 = sc[0] + off;
                const float* s1 = (numSc > 1 && sc[1] != nullptr) ? sc[1] + off : s0;
                for (int i = 0; i < m; ++i) scPk = juce::jmax (scPk, std::abs (s0[i]), std::abs (s1[i]));
                for (int c = 0; c < numCh; ++c)
                {
                    float* d = scw[(size_t) c].data();
                    const int side = numCh == 1 ? 0 : map.ch[c].side;
                    for (int i = 0; i < m; ++i) d[i] = side < 0 ? s0[i] : (side > 0 ? s1[i] : 0.5f * (s0[i] + s1[i]));
                }
                for (int a : pairs)
                {
                    const int b = map.ch[a].partner;
                    float* xa = scw[(size_t) a].data(); float* xb = scw[(size_t) b].data();
                    for (int i = 0; i < m; ++i) { const float l = xa[i], r = xb[i]; xa[i] = (l + r) * sq; xb[i] = (l - r) * sq; }
                }
            }

            // pętla z podziałem na hop
            int i = 0;
            while (i < m)
            {
                const int len = juce::jmin (m - i, H - hopPos);
                for (int c = 0; c < numCh; ++c)
                {
                    auto& h = ch[(size_t) c];
                    const float* x = xw[(size_t) c].data() + i;
                    float* we = wet[(size_t) c].data() + i;
                    float* dr = dry[(size_t) c].data() + i;
                    for (int j = 0; j < len; ++j) h.inRing[(size_t) ((ringPos + j) & mask)] = x[j];
                    if (haveSc)
                    {
                        const float* sx = scw[(size_t) c].data() + i;
                        for (int j = 0; j < len; ++j) h.scRing[(size_t) ((ringPos + j) & mask)] = sx[j];
                    }
                    for (int j = 0; j < len; ++j)
                    {
                        h.dly[(size_t) h.dlyPos] = x[j];
                        dr[j] = h.dly[(size_t) ((h.dlyPos - lat) & dmask)];
                        h.dlyPos = (h.dlyPos + 1) & dmask;
                    }
                    if (phase != phLowLat)
                    {
                        std::copy (h.outReady.begin() + hopPos, h.outReady.begin() + hopPos + len, we);
                    }
                    else
                    {
                        for (int j = 0; j < len; ++j)
                        {
                            const int t = hopPos + j;
                            if ((t & 15) == 0)
                            {
                                const float a = juce::jmin (1.0f, (float) (t + 16) / (float) H);
                                for (int q = 0; q < L; ++q) h.hCur[(size_t) q] = h.hOld[(size_t) q] + a * (h.hNew[(size_t) q] - h.hOld[(size_t) q]);
                            }
                            h.hist[(size_t) h.histPos] = x[j];
                            h.hist[(size_t) (h.histPos + L)] = x[j];
                            we[j] = dot (h.hCur.data(), h.hist.data() + h.histPos + 1, L);
                            h.histPos = h.histPos + 1 == L ? 0 : h.histPos + 1;
                        }
                    }
                }
                ringPos = (ringPos + len) & mask;
                hopPos += len;
                i += len;
                if (hopPos >= H) { frame (s, haveSc); hopPos = 0; }
            }

            // monitorowanie, bypass, wzmocnienie
            for (int c = 0; c < numCh; ++c)
            {
                auto& h = ch[(size_t) c];
                const int set = map.ch[c].set;
                float* we = wet[(size_t) c].data();
                const float* dr = dry[(size_t) c].data();
                const float* sx = scw[(size_t) c].data();
                const bool chDelta = s.delta || (multi && s.setDelta[set]);
                const bool audible = ! anySetSolo || s.setListen[set] || s.setDelta[set];
                float fi = fadeIn;
                for (int j = 0; j < m; ++j)
                {
                    float o;
                    if (s.scListen)        o = haveSc ? sx[j] : 0.0f;
                    else if (listenBand)   o = we[j];
                    else                   o = audible ? (chDelta ? dr[j] - we[j] : we[j]) : 0.0f;
                    h.gain += 0.002f * (gTarget - h.gain);
                    h.byp = bypTarget > h.byp ? juce::jmin (bypTarget, h.byp + bypStep) : juce::jmax (bypTarget, h.byp - bypStep);
                    fi = juce::jmin (1.0f, fi + fadeStep);
                    we[j] = (h.byp * dr[j] + (1.0f - h.byp) * o * h.gain) * fi;
                }
            }
            fadeIn = juce::jmin (1.0f, fadeIn + fadeStep * (float) m);

            // domena robocza -> wyjście
            for (int a : pairs)
            {
                const int b = map.ch[a].partner;
                float* xa = wet[(size_t) a].data(); float* xb = wet[(size_t) b].data();
                for (int j = 0; j < m; ++j) { const float mm = xa[j], ss = xb[j]; xa[j] = (mm + ss) * sq; xb[j] = (mm - ss) * sq; }
            }
            for (int c = 0; c < nc; ++c) std::copy (wet[(size_t) c].begin(), wet[(size_t) c].begin() + m, io[c] + off);
        }
        display.inPeak.store (inPk, std::memory_order_relaxed);
        display.scPeak.store (scPk, std::memory_order_relaxed);
    }
}
