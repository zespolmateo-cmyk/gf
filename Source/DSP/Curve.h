#pragma once

#include "Common/Params.h"

namespace mgf
{
    // Pasmo krzywej głębokości (jak "odwrotny EQ" / EQ w torze detekcji)
    struct BandSpec
    {
        bool active = false;
        int shape = shBell;
        float freq = 1000.0f, depth = 0.0f, q = 0.7f;
        int slope = 1;
        float focus = 0.0f;   // -100..100
        int chan = 0;         // 0 = wszystkie, 1..5 = zestaw kanałów
    };

    BandSpec bandFromValues (const Values& v, int band);

    // odpowiedź pojedynczego pasma w dB (dla pasmowego: |H|^2 w dB + głębokość)
    float bandDb (const BandSpec& b, float f) noexcept;
    // moc pasma pasmowego (liniowo, z głębokością)
    float bandpassPow (const BandSpec& b, float f) noexcept;

    // waga pasma dla kanału: rola 0 = L/M, 1 = P/S, -1 = środek/mono; set = zestaw kanałów
    float bandChannelWeight (const BandSpec& b, int role, int set) noexcept;
    // waga fokusu (globalnego lub pasma) dla roli kanału
    float focusWeight (float focus, int role) noexcept;

    // krzywa głębokości w dB w punkcie f; weights[i] = waga pasma i dla danego kanału
    float curveDb (const BandSpec* bands, const float* weights, int n, float f) noexcept;

    // waga odsłuchu pasma (0..1) - obszar częstotliwości pasma
    float listenWeight (const BandSpec& b, float f) noexcept;

    // mnożnik przetwarzania z krzywej (0..16)
    inline float curveFactor (float curveDbValue) noexcept
    {
        if (curveDbValue < -59.0f) return 0.0f;
        return juce::jmin (16.0f, std::exp2 (curveDbValue / 8.0f));
    }
}
