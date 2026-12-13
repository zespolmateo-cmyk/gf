#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace mgf
{
    // log2 z dokładnością ~1e-7 (m sprowadzone do [0.707, 1.414], szereg atanh)
    inline float fastLog2 (float x) noexcept
    {
        if (! (x > 1.0e-30f)) x = 1.0e-30f;
        std::uint32_t bits;
        std::memcpy (&bits, &x, 4);
        float e = (float) ((int) ((bits >> 23) & 255) - 127);
        bits = (bits & 0x007fffffu) | 0x3f800000u;
        float m;
        std::memcpy (&m, &bits, 4);   // m w [1, 2)
        if (m > 1.41421356f) { m *= 0.5f; e += 1.0f; }
        const float s = (m - 1.0f) / (m + 1.0f), s2 = s * s;
        const float p = s * (2.0f + s2 * (0.66666667f + s2 * (0.4f + s2 * 0.28571429f)));
        return e + p * 1.44269504f;
    }

    inline float fastExp2 (float x) noexcept
    {
        if (x < -126.0f) return 0.0f;
        if (x > 126.0f) x = 126.0f;
        const float fl = std::floor (x);
        const float f = x - fl;
        // 2^f dla f w [0,1)
        const float p = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * (0.0013333f + f * 0.0001540f)))));
        std::uint32_t bits = (std::uint32_t) ((int) fl + 127) << 23;
        float s;
        std::memcpy (&s, &bits, 4);
        return p * s;
    }

    inline float powToDb (float p) noexcept  { return 3.0102999f * fastLog2 (p); }        // 10 log10
    inline float dbToPow (float db) noexcept { return fastExp2 (db * 0.33219281f); }      // 10^(db/10)
    inline float dbToAmp (float db) noexcept { return fastExp2 (db * 0.16609640f); }      // 10^(db/20)
    inline float fastLn (float x) noexcept   { return 0.69314718f * fastLog2 (x); }
    inline float fastExp (float x) noexcept  { return fastExp2 (x * 1.44269504f); }

    inline void fastSinCos (float x, float& s, float& c) noexcept
    {
        const float q = std::nearbyint (x * 0.63661977f);   // x / (pi/2)
        const float r = x - q * 1.57079637f + q * 4.37113883e-8f;
        const float r2 = r * r;
        const float sr = r * (1.0f + r2 * (-0.16666667f + r2 * (0.0083333310f + r2 * (-0.00019840874f + r2 * 2.7525562e-6f))));
        const float cr = 1.0f + r2 * (-0.5f + r2 * (0.041666638f + r2 * (-0.0013888378f + r2 * 2.4760495e-5f)));
        switch (((int) q) & 3)
        {
            case 0:  s = sr;  c = cr;  break;
            case 1:  s = cr;  c = -sr; break;
            case 2:  s = -sr; c = -cr; break;
            default: s = -cr; c = sr;  break;
        }
    }
}
