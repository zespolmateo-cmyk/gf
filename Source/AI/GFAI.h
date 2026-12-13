#pragma once

#include "Common/Params.h"
#include "AIAnalyzer.h"
#include <atomic>

namespace mgf
{
    // Asystent AI: słucha nagrania, symuluje silnik na nagranym fragmencie, znajduje rezonanse
    // i dobiera ustawienia (tryb, głębokość, szczegóły, czasy, pochylenia, pasma krzywej).
    class GFAI
    {
    public:
        static juce::StringArray sourceNames();
        static juce::StringArray goalNames();
        static juce::String goalHint (int goal);

        struct Suggestion
        {
            Values values {};
            juce::String name, explanation;
            std::vector<float> before, after;     // średnia redukcja (dB) w punktach wykresu
            juce::Array<float> problems;          // znalezione częstotliwości rezonansów
            float typicalCut = 0.0f;
        };

        static Suggestion suggest (const AnalysisResult& r, int source, int goal, const Values& current,
                                   std::atomic<float>* progress);
    };
}
