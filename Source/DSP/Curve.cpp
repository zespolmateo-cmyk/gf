#include "Curve.h"
#include <cmath>

namespace mgf
{
    BandSpec bandFromValues (const Values& v, int b)
    {
        BandSpec s;
        s.active = v[(size_t) bp (b, bUsed)] > 0.5f && v[(size_t) bp (b, bOn)] > 0.5f;
        s.shape  = juce::jlimit (0, kNumShapes - 1, juce::roundToInt (v[(size_t) bp (b, bShape)]));
        s.freq   = v[(size_t) bp (b, bFreq)];
        s.depth  = v[(size_t) bp (b, bDepth)];
        s.q      = juce::jmax (0.1f, v[(size_t) bp (b, bQ)]);
        s.slope  = juce::roundToInt (v[(size_t) bp (b, bSlope)]);
        s.focus  = v[(size_t) bp (b, bFocus)];
        s.chan   = juce::roundToInt (v[(size_t) bp (b, bChan)]);
        return s;
    }

    namespace
    {
        inline float db10 (float p) noexcept { return 10.0f * std::log10 (juce::jmax (p, 1.0e-9f)); }

        // |H(jw)|^2 dla analogowych prototypów RBJ (w = f / f0)
        float bellPow (float w, float gainDb, float q) noexcept
        {
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float re = 1.0f - w * w;
            const float ni = w * A / q, di = w / (A * q);
            return (re * re + ni * ni) / (re * re + di * di);
        }

        float lowShelfPow (float w, float gainDb, float q) noexcept
        {
            // H(s) = A (s^2 + sqrt(A)/Q s + A) / (A s^2 + sqrt(A)/Q s + 1)
            const float A = std::pow (10.0f, gainDb / 40.0f), sa = std::sqrt (A) / q;
            const float nr = A - w * w, ni = sa * w;
            const float dr = 1.0f - A * w * w, di = sa * w;
            return A * A * (nr * nr + ni * ni) / (dr * dr + di * di);
        }

        float highShelfPow (float w, float gainDb, float q) noexcept
        {
            // H(s) = A (A s^2 + sqrt(A)/Q s + 1) / (s^2 + sqrt(A)/Q s + A)
            const float A = std::pow (10.0f, gainDb / 40.0f), sa = std::sqrt (A) / q;
            const float nr = 1.0f - A * w * w, ni = sa * w;
            const float dr = A - w * w, di = sa * w;
            return A * A * (nr * nr + ni * ni) / (dr * dr + di * di);
        }
    }

    float bandpassPow (const BandSpec& b, float f) noexcept
    {
        const float w = f / b.freq;
        const float re = 1.0f - w * w, im = w / b.q;
        const float p = (im * im) / (re * re + im * im);
        return p * std::pow (10.0f, b.depth / 10.0f);
    }

    float bandDb (const BandSpec& b, float f) noexcept
    {
        const float w = juce::jmax (1.0e-4f, f / b.freq);
        switch (b.shape)
        {
            case shLowCut:
            {
                const float order = slopeDbPerOct (b.slope) / 6.0f;
                const float w2n = std::pow (w, 2.0f * order);
                return juce::jmax (-60.0f, db10 (w2n / (1.0f + w2n)));
            }
            case shHighCut:
            {
                const float order = slopeDbPerOct (b.slope) / 6.0f;
                return juce::jmax (-60.0f, db10 (1.0f / (1.0f + std::pow (w, 2.0f * order))));
            }
            case shLowShelf:  return db10 (lowShelfPow (w, b.depth, juce::jmin (b.q, 2.0f)));
            case shHighShelf: return db10 (highShelfPow (w, b.depth, juce::jmin (b.q, 2.0f)));
            case shBell:      return db10 (bellPow (w, b.depth, b.q));
            case shBandpass:  return juce::jmax (-60.0f, db10 (bandpassPow (b, f)));
            case shReject:
            {
                const float re = 1.0f - w * w, im = w / b.q;
                return juce::jmax (-60.0f, db10 ((re * re) / (re * re + im * im)));
            }
            case shTilt:
            {
                const float x = std::log2 (w) * (0.6f + 0.6f * b.q);
                return b.depth * (2.0f / juce::MathConstants<float>::pi) * std::atan (x);
            }
            default: break;
        }
        return 0.0f;
    }

    float focusWeight (float focus, int role) noexcept
    {
        const float f = juce::jlimit (-1.0f, 1.0f, focus / 100.0f);
        if (role == 0) return f > 0.0f ? 1.0f - f : 1.0f;
        if (role == 1) return f < 0.0f ? 1.0f + f : 1.0f;
        return 1.0f;
    }

    float bandChannelWeight (const BandSpec& b, int role, int set) noexcept
    {
        if (! b.active) return 0.0f;
        if (b.chan > 0 && b.chan - 1 != set) return 0.0f;
        return focusWeight (b.focus, role);
    }

    float curveDb (const BandSpec* bands, const float* weights, int n, float f) noexcept
    {
        float c = 0.0f, bp = 0.0f, bpw = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float w = weights[i];
            if (w <= 0.0f || ! bands[i].active) continue;
            if (bands[i].shape == shBandpass)
            {
                bp += w * bandpassPow (bands[i], f);
                bpw = juce::jmax (bpw, w);
            }
            else
            {
                c += w * bandDb (bands[i], f);
            }
        }
        if (bpw > 0.0f)
        {
            // pasma pasmowe działają równolegle: poza nimi brak przetwarzania
            const float bpDb = juce::jmax (-60.0f, db10 (bp + (1.0f - bpw) * 1.0f));
            c += bpDb;
        }
        return juce::jlimit (-60.0f, 30.0f, c);
    }

    float listenWeight (const BandSpec& b, float f) noexcept
    {
        const float w = juce::jmax (1.0e-4f, f / b.freq);
        const float q = juce::jlimit (0.3f, 8.0f, b.q);
        switch (b.shape)
        {
            case shLowCut: case shLowShelf:
                return 1.0f / std::sqrt (1.0f + std::pow (w, 4.0f));
            case shHighCut: case shHighShelf:
            {
                const float w4 = std::pow (w, 4.0f);
                return std::sqrt (w4 / (1.0f + w4));
            }
            case shTilt:
                return 1.0f;
            default:
            {
                const float re = 1.0f - w * w, im = w / q;
                return std::sqrt ((im * im) / (re * re + im * im));
            }
        }
    }
}
