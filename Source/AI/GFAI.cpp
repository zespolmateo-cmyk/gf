#include "GFAI.h"
#include "DSP/Engine.h"
#include <algorithm>

namespace mgf
{
    namespace
    {
        struct Profile
        {
            const char* name;
            float detail, att, rel;
            float tdLo, tdHi, taLo, taHi, trLo, trHi;
            float lowCut, highCut;
            float zLo, zHi;
            float target;
            bool ms;
            float maxCut;
        };

        // źródła: wokal, rap, chórki, lektor, gitara akustyczna, gitara elektryczna, bas, kontrabas,
        // fortepian, smyczki, dęte, perkusja, talerze, miks/bus, master
        const Profile profiles[] = {
            { "Wokal",              5.5f, 4.0f, 3.0f, -30,  30,   0,   0,   0,   0,  90,     0,  200,  9000, 3.0f, false, 0 },
            { "Rap",                5.0f, 3.5f, 2.5f, -20,  20,   0,   0,   0,   0, 100,     0,  250,  8000, 3.5f, false, 0 },
            { "Chórki",             4.5f, 5.0f, 4.0f, -30,   0,   0,   0,   0,   0, 150,     0,  250, 10000, 4.0f, false, 0 },
            { "Lektor / podcast",   5.0f, 4.0f, 3.5f, -20,  20,   0,   0,   0,   0,  80,     0,  120,  8000, 3.0f, false, 0 },
            { "Gitara akustyczna",  5.0f, 5.5f, 3.0f, -20,  20,  40,   0,   0,   0,  60,     0,  120,  6000, 3.0f, false, 0 },
            { "Gitara elektryczna", 6.0f, 4.5f, 3.0f,   0,  30,   0,   0,   0,   0,  70,     0, 1500,  7000, 3.5f, false, 0 },
            { "Bas",                4.0f, 6.0f, 5.0f,   0,   0,  50,   0, -30,   0,  30,     0,   80,  1200, 3.0f, false, 0 },
            { "Kontrabas",          4.5f, 6.0f, 4.5f,   0,   0,  40,   0, -20,   0,  35,     0,   60,   500, 3.5f, false, 0 },
            { "Fortepian",          5.5f, 6.0f, 4.0f, -20,  20,  30,   0,   0,   0,  40,     0,  150,  6000, 2.5f, false, 0 },
            { "Smyczki / skrzypce", 6.0f, 4.5f, 3.5f,   0,  30,   0,   0,   0,   0, 150,     0, 1500,  8000, 3.0f, false, 0 },
            { "Dęte",               5.5f, 4.5f, 3.0f,   0,  20,   0,   0,   0,   0, 100,     0,  700,  6000, 3.0f, false, 0 },
            { "Perkusja (bus)",     4.5f, 6.5f, 3.0f, -20,  30,  60,   0, -30,   0,   0,     0,  200,  8000, 2.5f, true,  0 },
            { "Talerze / overheady",7.0f, 4.0f, 2.5f,   0,  40,   0,   0,   0,   0, 300,     0, 3000, 14000, 4.0f, false, 0 },
            { "Miks / bus",         3.5f, 6.0f, 4.0f, -30,   0,  40,   0,   0,   0,   0,     0,  150, 10000, 2.0f, true,  0 },
            { "Master",             3.0f, 6.5f, 5.0f, -30,   0,  50,   0,   0,   0,   0,     0,  100, 12000, 1.5f, true,  4 },
        };
        constexpr int kNumProfiles = (int) (sizeof (profiles) / sizeof (profiles[0]));

        juce::String num (float v, int dec = 1) { return juce::String (v, dec).replace (".", ","); }
        juce::String hz (float f) { return f >= 1000.0f ? num (f / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; }

        std::vector<float> simulate (const Values& v, const AnalysisResult& r, double seconds)
        {
            Engine e;
            e.prepare (r.sampleRate, 512, ChannelMap::stereo());
            auto s = EngineSettings::fromValues (v);
            s.lowLat = false; s.linear = false; s.quality = 0; s.renderUltra = false;
            s.bypass = false; s.delta = false; s.scOn = false; s.scListen = false; s.listenBand = -1;
            const int n = (int) std::min ((double) r.left.size(), seconds * r.sampleRate);
            std::vector<float> l (512), rr (512);
            const int warm = (int) (0.35 * r.sampleRate);
            bool acc = false;
            for (int off = 0; off < n; off += 512)
            {
                const int m = std::min (512, n - off);
                std::copy (r.left.begin() + off, r.left.begin() + off + m, l.begin());
                const auto& src = r.right.size() >= r.left.size() ? r.right : r.left;
                std::copy (src.begin() + off, src.begin() + off + m, rr.begin());
                float* io[2] = { l.data(), rr.data() };
                e.process (io, 2, m, nullptr, 0, s, false);
                if (! acc && off >= warm) { e.setAccumulate (true); acc = true; }
            }
            return e.averageReduction();
        }

        // średnia z najwyższych 25% punktów strefy = typowa głębokość wcięcia
        float typical (const std::vector<float>& c, float lo, float hi)
        {
            std::vector<float> z;
            for (int i = 0; i < (int) c.size(); ++i)
            {
                const float f = EngineDisplay::pointFreq (i);
                if (f >= lo && f <= hi) z.push_back (c[(size_t) i]);
            }
            if (z.empty()) return 0.0f;
            std::sort (z.begin(), z.end(), std::greater<float>());
            const size_t k = std::max<size_t> (3, z.size() / 4);
            float s = 0.0f;
            for (size_t i = 0; i < std::min (k, z.size()); ++i) s += z[i];
            return s / (float) std::min (k, z.size());
        }

        void setBand (Values& v, int b, int shape, float f, float depth, float q, int slope = 1)
        {
            v[(size_t) bp (b, bUsed)] = 1; v[(size_t) bp (b, bOn)] = 1;
            v[(size_t) bp (b, bShape)] = (float) shape; v[(size_t) bp (b, bFreq)] = f;
            v[(size_t) bp (b, bDepth)] = depth; v[(size_t) bp (b, bQ)] = q; v[(size_t) bp (b, bSlope)] = (float) slope;
            v[(size_t) bp (b, bFocus)] = 0; v[(size_t) bp (b, bChan)] = 0;
        }
    }

    juce::StringArray GFAI::sourceNames()
    {
        juce::StringArray s;
        for (const auto& p : profiles) s.add (PL (p.name));
        return s;
    }

    juce::StringArray GFAI::goalNames()
    {
        return { PL ("Naturalnie"), PL ("Szorstkość"), PL ("Sybilanty"), PL ("Muł i dudnienie"), PL ("Przejrzystość"), PL ("Mocno") };
    }

    juce::String GFAI::goalHint (int goal)
    {
        switch (goal)
        {
            case 1:  return PL ("ostre, kłujące rezonanse 2-6 kHz");
            case 2:  return PL ("piskliwe i przenikliwe sybilanty 5-10 kHz");
            case 3:  return PL ("muł, dudnienie i efekt zbliżeniowy");
            case 4:  return PL ("ogólne wyrównanie i klarowność");
            case 5:  return PL ("mocna, zdecydowana redukcja");
            default: return PL ("delikatne wygładzenie bez zmiany barwy");
        }
    }

    GFAI::Suggestion GFAI::suggest (const AnalysisResult& r, int source, int goal, const Values& current, std::atomic<float>* progress)
    {
        Suggestion out;
        source = juce::jlimit (0, kNumProfiles - 1, source);
        goal = juce::jlimit (0, 5, goal);
        const auto& p = profiles[source];
        auto prog = [progress] (float x) { if (progress != nullptr) progress->store (x); };
        prog (0.08f);

        // --- ustawienia bazowe ---
        Values v = defaultValues();
        for (int i : { (int) pOut, (int) pBypass, (int) pDelta, (int) pQuality, (int) pLinear, (int) pLowLat, (int) pScOn, (int) pScListen })
            v[(size_t) i] = current[(size_t) i];
        for (int i = kSetBase; i < kNumParams; ++i) v[(size_t) i] = current[(size_t) i];
        v[(size_t) pDelta] = 0;

        float zLo = p.zLo, zHi = p.zHi, target = p.target;
        float detail = p.detail, att = p.att, rel = p.rel, tdHi = p.tdHi, taLo = p.taLo;
        int mode = 0;
        switch (goal)
        {
            case 1: zLo = 1800; zHi = 6500; target = 4.0f; detail += 1.0f; break;
            case 2: zLo = 4500; zHi = 11000; target = 3.5f; detail += 1.5f; att = 2.0f; rel = 2.5f; tdHi = juce::jmax (tdHi, 40.0f); break;
            case 3: zLo = source == 6 || source == 7 ? 60.0f : 120.0f; zHi = source == 6 || source == 7 ? 400.0f : 600.0f; target = 4.0f; detail -= 1.0f; taLo = juce::jmax (taLo, 40.0f); break;
            case 4: zLo = juce::jmin (zLo, 200.0f); zHi = juce::jmax (zHi, 8000.0f); target = 3.0f; detail -= 1.5f; rel += 1.0f; break;
            case 5: target = 6.5f; if (source == 5 || source == 11 || source == 12) mode = 1; break;
            default: break;
        }
        // cele skalowane wrażliwością źródła (master/miks delikatniej niż pojedynczy ślad)
        if (goal >= 1 && goal <= 4) target *= juce::jlimit (0.5f, 1.2f, p.target / 3.0f);
        detail = juce::jlimit (0.0f, 10.0f, detail);
        v[(size_t) pMode] = (float) mode;
        v[(size_t) pDetail] = detail;
        v[(size_t) pAttack] = att;
        v[(size_t) pRelease] = rel;
        v[(size_t) pTiltDetLo] = p.tdLo; v[(size_t) pTiltDetHi] = tdHi;
        v[(size_t) pTiltAttLo] = taLo;   v[(size_t) pTiltAttHi] = p.taHi;
        v[(size_t) pTiltRelLo] = p.trLo; v[(size_t) pTiltRelHi] = p.trHi;
        v[(size_t) pStereoMode] = p.ms ? 1.0f : 0.0f;
        v[(size_t) pLink] = 100;
        v[(size_t) pMaxCut] = p.maxCut;
        v[(size_t) pMix] = 100;
        v[(size_t) pWetTrim] = 0;
        for (int b = 0; b < kNumBands; ++b) v[(size_t) bp (b, bUsed)] = 0;

        // gęste transjenty -> wolniejszy atak, by je przepuścić
        const bool percussive = r.onsetsPerSec > 4.0f || r.crestDb > 16.0f;
        if (percussive && goal != 2) v[(size_t) pAttack] = juce::jmin (10.0f, v[(size_t) pAttack] + 1.0f);

        int nb = 0;
        if (p.lowCut > 0.0f) setBand (v, nb++, shLowCut, p.lowCut, 0, 0.7f, 1);
        if (p.highCut > 0.0f) setBand (v, nb++, shHighCut, p.highCut, 0, 0.7f, 1);
        if (goal == 3 && p.lowCut > 0.0f) v[(size_t) bp (0, bFreq)] = juce::jmax (25.0f, p.lowCut * 0.6f);   // muł: działaj niżej

        // --- 1. symulacja wstępna: gdzie są rezonanse ---
        const double secs = 4.5;
        Values probe = v;
        probe[(size_t) pDepth] = 6.0f;
        out.before = simulate (probe, r, secs);
        prog (0.3f);

        // wyszukiwanie szczytów w strefie (z łagodnym spadkiem oktawę poza nią)
        const int P = EngineDisplay::kPoints;
        std::vector<float> score ((size_t) P, 0.0f);
        for (int i = 0; i < P; ++i)
        {
            const float f = EngineDisplay::pointFreq (i);
            float w = 1.0f;
            if (f < zLo) w = juce::jmax (0.0f, 1.0f - std::log2 (zLo / f));
            if (f > zHi) w = juce::jmax (0.0f, 1.0f - std::log2 (f / zHi));
            score[(size_t) i] = out.before[(size_t) i] * w;
        }
        std::vector<int> order ((size_t) P);
        for (int i = 0; i < P; ++i) order[(size_t) i] = i;
        std::sort (order.begin(), order.end(), [&score] (int a, int b) { return score[(size_t) a] > score[(size_t) b]; });
        juce::Array<int> peaks;
        for (int i : order)
        {
            if (score[(size_t) i] < 0.5f || peaks.size() >= 2) break;
            bool ok = true;
            for (int q : peaks) if (std::abs (q - i) < 18) ok = false;   // min. ~0.7 oktawy
            if (ok) peaks.add (i);
        }
        for (int i : peaks)
        {
            const float f = EngineDisplay::pointFreq (i);
            out.problems.add (f);
            setBand (v, nb++, shBell, f, juce::jlimit (2.0f, 6.0f, 1.5f + 0.8f * score[(size_t) i]), 1.4f);
        }
        if (goal == 2 && peaks.isEmpty()) setBand (v, nb++, shBell, 7000.0f, 4.0f, 0.9f);
        if (goal == 3 && peaks.isEmpty()) setBand (v, nb++, shBell, 300.0f, 3.0f, 1.0f);

        // --- 2. kalibracja głębokości do docelowej typowej redukcji ---
        const float maxDepth = goal == 5 ? 16.0f : 12.0f;
        float lo = 0.5f, hi = maxDepth, best = 5.0f;
        std::vector<float> curve;
        for (int it = 0; it < 6; ++it)
        {
            const float d = std::sqrt (lo * hi);
            Values t = v;
            t[(size_t) pDepth] = d;
            curve = simulate (t, r, secs);
            const float m = typical (curve, zLo, zHi);
            best = d;
            if (m > target) hi = d; else lo = d;
            prog (0.35f + 0.1f * (float) (it + 1));
        }
        best = std::round (std::sqrt (lo * hi) * 10.0f) / 10.0f;
        v[(size_t) pDepth] = best;
        out.after = simulate (v, r, secs);
        out.typicalCut = typical (out.after, zLo, zHi);
        prog (1.0f);

        // --- opis ---
        const auto src = sourceNames()[source];
        const auto gl = goalNames()[goal];
        out.name = "AI: " + src + " - " + gl;
        out.values = v;
        juce::String e;
        e << PL ("Źródło: ") << src << PL (" · cel: ") << gl << " (" << goalHint (goal) << ").\n";
        if (out.problems.isEmpty())
            e << PL ("Nagranie jest dość równe - nie znalazłem wyraźnych, stałych rezonansów w strefie ") << hz (zLo) << "-" << hz (zHi) << ".\n";
        else
        {
            e << PL ("Wykryte rezonanse: ");
            for (int i = 0; i < out.problems.size(); ++i)
                e << (i > 0 ? ", " : "") << hz (out.problems[i]) << " (" << num (score[(size_t) peaks[i]]) << " dB)";
            e << PL (" - dodałem tam pasma krzywej, by mocniej je wygładzać.\n");
        }
        e << PL ("Głębokość ") << num (best) << PL (": typowe wcięcia w strefie ") << hz (zLo) << "-" << hz (zHi)
          << PL (" mają ok. ") << num (out.typicalCut) << " dB.\n";
        e << PL ("Szczegóły ") << num (detail) << (detail >= 6.0f ? PL (" - węższe, chirurgiczne cięcia") : (detail <= 4.0f ? PL (" - szerokie wyrównanie energii") : PL (" - zrównoważone cięcia")))
          << PL (". Atak ") << num (v[(size_t) pAttack]) << PL (", zwolnienie ") << num (rel)
          << (percussive ? PL (" (wolniejszy atak przepuszcza transjenty)") : juce::String()) << ".\n";
        if (mode == 1) e << PL ("Tryb twardy: zależny od poziomu - pilnuj poziomu wejścia.\n");
        if (p.ms) e << PL ("Tryb M/S z pełnym linkiem - stabilny obraz stereo.\n");
        out.explanation = e;
        return out;
    }
}
