#include "Params.h"

namespace mgf
{
    juce::StringArray shapeNames()
    {
        return { PL ("Obcięcie dołu"), PL ("Półka dolna"), PL ("Półka górna"), PL ("Obcięcie góry"),
                 PL ("Dzwon"), PL ("Pasmowy"), PL ("Wycięcie"), PL ("Nachylenie") };
    }
    juce::StringArray slopeNames()   { return { "6 dB/okt", "12 dB/okt", "18 dB/okt", "24 dB/okt", "36 dB/okt", "48 dB/okt" }; }
    float slopeDbPerOct (int i)      { static const float s[] = { 6, 12, 18, 24, 36, 48 }; return s[juce::jlimit (0, 5, i)]; }
    juce::StringArray setNames()     { return { "LR", "C", "LFE", "surround", PL ("sufit") }; }
    juce::StringArray qualityNames() { return { PL ("normalna"), PL ("wysoka"), PL ("ultra") }; }

    juce::Colour bandColour (int band)
    {
        static const juce::uint32 c[kNumBands] = { 0xffff6f91, 0xff4fb3e8, 0xff3fbf8f, 0xffb27cf0, 0xffffa94d, 0xff5ad1d1, 0xfff27ad2, 0xffd4c23a };
        return juce::Colour (c[(size_t) juce::jlimit (0, kNumBands - 1, band)]);
    }

    juce::Colour shapeColour (int shape)
    {
        static const juce::uint32 c[kNumShapes] = { 0xffff6f91, 0xffffa94d, 0xff5ad1d1, 0xff3fbf8f, 0xff4fb3e8, 0xffb27cf0, 0xfff27ad2, 0xffd4c23a };
        return juce::Colour (c[(size_t) juce::jlimit (0, kNumShapes - 1, shape)]);
    }

    const std::vector<ParamDef>& paramDefs()
    {
        static const std::vector<ParamDef> d = []
        {
            std::vector<ParamDef> v;
            auto add = [&v] (const juce::String& id, const juce::String& name, float mn, float mx, float def, float centre, float step, Unit u, juce::StringArray ch = {})
            {
                v.push_back ({ id, name, mn, mx, def, centre, step, u, ch });
            };
            add ("mode",        PL ("Tryb"),                         0, 1, 0, 0, 1, Unit::Choice, { PL ("łagodny"), PL ("twardy") });
            add ("depth",       PL ("Głębokość"),                    0, 20, 5, 0, 0.1f, Unit::Plain);
            add ("detail",      PL ("Szczegóły"),                    0, 10, 5, 0, 0.1f, Unit::Plain);
            add ("attack",      PL ("Atak"),                         0, 10, 5, 0, 0.1f, Unit::Plain);
            add ("release",     PL ("Zwolnienie"),                   0, 10, 3, 0, 0.1f, Unit::Plain);
            add ("st_mode",     PL ("Tryb stereo"),                  0, 1, 0, 0, 1, Unit::Choice, { "L/R", "M/S" });
            add ("link",        PL ("Link stereo"),                  0, 100, 100, 0, 1, Unit::Percent);
            add ("focus",       PL ("Fokus stereo"),                 -100, 100, 0, 0, 1, Unit::Focus);
            add ("tilt_det_lo", PL ("Pochylenie szczegółów - dół"), -100, 100, 0, 0, 1, Unit::Tilt);
            add ("tilt_det_hi", PL ("Pochylenie szczegółów - góra"), -100, 100, 0, 0, 1, Unit::Tilt);
            add ("tilt_att_lo", PL ("Pochylenie ataku - dół"),       -100, 100, 0, 0, 1, Unit::Tilt);
            add ("tilt_att_hi", PL ("Pochylenie ataku - góra"),      -100, 100, 0, 0, 1, Unit::Tilt);
            add ("tilt_rel_lo", PL ("Pochylenie zwolnienia - dół"),  -100, 100, 0, 0, 1, Unit::Tilt);
            add ("tilt_rel_hi", PL ("Pochylenie zwolnienia - góra"), -100, 100, 0, 0, 1, Unit::Tilt);
            add ("max_cut",     PL ("Maks. cięcie"),                 0, 40, 0, 0, 0.5f, Unit::MaxCut);
            add ("wet_trim",    PL ("Wet trim"),                     -12, 12, 0, 0, 0.1f, Unit::Db);
            add ("bypass",      PL ("Bypass"),                       0, 1, 0, 0, 1, Unit::Bool);
            add ("delta",       PL ("Delta"),                        0, 1, 0, 0, 1, Unit::Bool);
            add ("mix",         PL ("Mix"),                          0, 100, 100, 0, 1, Unit::Percent);
            add ("out",         PL ("Wyjście"),                      -24, 24, 0, 0, 0.1f, Unit::Db);
            add ("quality",     PL ("Jakość"),                       0, 2, 0, 0, 1, Unit::Choice, qualityNames());
            add ("linear",      PL ("Faza liniowa"),                 0, 1, 0, 0, 1, Unit::Bool);
            add ("low_lat",     PL ("Niska latencja"),               0, 1, 0, 0, 1, Unit::Bool);
            add ("sc_on",       PL ("Sidechain"),                    0, 1, 0, 0, 1, Unit::Bool);
            add ("sc_listen",   PL ("Odsłuch sidechain"),            0, 1, 0, 0, 1, Unit::Bool);

            // domyślnie: obcięcie dołu 100 Hz, dzwon 4 kHz, obcięcie góry 16 kHz
            static const float defFreq[kNumBands]  = { 100, 4000, 16000, 250, 600, 1500, 3000, 8000 };
            static const int   defShape[kNumBands] = { shLowCut, shBell, shHighCut, shBell, shBell, shBell, shBell, shBell };
            static const float defDepth[kNumBands] = { 0, 3, 0, 0, 0, 0, 0, 0 };
            for (int b = 0; b < kNumBands; ++b)
            {
                const juce::String p = "b" + juce::String (b + 1) + "_";
                const juce::String n = PL ("Pasmo ") + juce::String (b + 1) + ": ";
                add (p + "used",  n + PL ("istnieje"),  0, 1, b < 3 ? 1.0f : 0.0f, 0, 1, Unit::Bool);
                add (p + "on",    n + PL ("włączone"),  0, 1, 1, 0, 1, Unit::Bool);
                add (p + "shape", n + PL ("kształt"),   0, kNumShapes - 1, (float) defShape[b], 0, 1, Unit::Choice, shapeNames());
                add (p + "freq",  n + PL ("częstotliwość"), 20, 20000, defFreq[b], 1000, 0, Unit::Hz);
                add (p + "depth", n + PL ("głębokość"), -12, 12, defDepth[b], 0, 0.1f, Unit::Db);
                add (p + "q",     n + "Q",              0.1f, 10.0f, 0.7f, 1.0f, 0, Unit::Q);
                add (p + "slope", n + PL ("nachylenie"), 0, 5, 1, 0, 1, Unit::Choice, slopeNames());
                add (p + "focus", n + PL ("fokus"),     -100, 100, 0, 0, 1, Unit::Focus);
                add (p + "chan",  n + PL ("kanały"),    0, 5, 0, 0, 1, Unit::Choice, { PL ("wszystkie"), "LR", "C", "LFE", "surround", PL ("sufit") });
            }

            static const char* setId[kNumSets] = { "lr", "c", "lfe", "sur", "ceil" };
            static const bool  defAll[kNumSets] = { true, true, false, true, false };
            for (int s = 0; s < kNumSets; ++s)
            {
                const juce::String p = juce::String ("mc_") + setId[s] + "_";
                const juce::String n = PL ("Wielokanał ") + setNames()[s] + ": ";
                add (p + "on",     n + PL ("włączony"),     0, 1, 1, 0, 1, Unit::Bool);
                add (p + "listen", n + PL ("odsłuch"),      0, 1, 0, 0, 1, Unit::Bool);
                add (p + "delta",  n + PL ("delta"),        0, 1, 0, 0, 1, Unit::Bool);
                add (p + "depth",  n + PL ("głębokość"),    0, 2, 1, 0, 0.05f, Unit::Mult);
                add (p + "all",    n + PL ("link wszystkich"), 0, 1, defAll[s] ? 1.0f : 0.0f, 0, 1, Unit::Bool);
            }
            add ("grp_lr",   PL ("Link grupy LR+C"),     0, 100, 0, 0, 1, Unit::Percent);
            add ("grp_sur",  PL ("Link grupy surround"), 0, 100, 0, 0, 1, Unit::Percent);
            add ("grp_ceil", PL ("Link grupy sufit"),    0, 100, 75, 0, 1, Unit::Percent);
            add ("link_all", PL ("Link wszystkich"),     0, 100, 100, 0, 1, Unit::Percent);
            jassert ((int) v.size() == kNumParams);
            return v;
        }();
        return d;
    }

    int paramIndex (const juce::String& id)
    {
        static const std::map<juce::String, int> lookup = []
        {
            std::map<juce::String, int> m;
            for (int i = 0; i < kNumParams; ++i) m[paramDefs()[(size_t) i].id] = i;
            return m;
        }();
        auto it = lookup.find (id);
        return it != lookup.end() ? it->second : -1;
    }

    juce::NormalisableRange<float> rangeFor (const ParamDef& d)
    {
        if (d.unit == Unit::Choice || d.unit == Unit::Bool)
            return { d.min, d.max, 1.0f };
        juce::NormalisableRange<float> r (d.min, d.max, d.step);
        if (d.centre > 0.0f) r.setSkewForCentre (d.centre);
        return r;
    }

    juce::String shortValueText (int index, float v)
    {
        const auto& d = paramDefs()[(size_t) index];
        switch (d.unit)
        {
            case Unit::Plain:   return juce::String (v, 1);
            case Unit::Percent: return juce::String (juce::roundToInt (v)) + " %";
            case Unit::Db:      return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB";
            case Unit::Hz:      return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
            case Unit::Bool:    return v > 0.5f ? PL ("wł.") : PL ("wył.");
            case Unit::Choice:  return d.choices[juce::jlimit (0, d.choices.size() - 1, juce::roundToInt (v))];
            case Unit::Focus:
            {
                const int f = juce::roundToInt (v);
                return f == 0 ? PL ("równo") : (f < 0 ? "L/M " + juce::String (-f) : "P/S " + juce::String (f));
            }
            case Unit::Tilt:
            {
                const int t = juce::roundToInt (v);
                return t == 0 ? PL ("—") : (t > 0 ? "+" : "") + juce::String (t) + " %";
            }
            case Unit::Mult:    return juce::String (v, 1) + "x";
            case Unit::MaxCut:  return v < 0.25f ? PL ("wył.") : "-" + juce::String (v, 1) + " dB";
            case Unit::Q:       return juce::String (v, v < 1.0f ? 2 : 1);
        }
        return juce::String (v);
    }

    juce::String valueText (int index, float v) { return shortValueText (index, v); }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& d = paramDefs()[(size_t) i];
            const juce::ParameterID pid { d.id, 1 };
            if (d.unit == Unit::Bool)
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
            else if (d.unit == Unit::Choice)
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, d.choices, (int) d.def));
            else
            {
                auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return valueText (i, v); });
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, rangeFor (d), d.def, attrs));
            }
        }
        return layout;
    }

    Values defaultValues()
    {
        Values v {};
        for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = paramDefs()[(size_t) i].def;
        return v;
    }

    std::map<juce::String, float> valuesToMap (const Values& v)
    {
        std::map<juce::String, float> m;
        for (int i = 0; i < kNumParams; ++i) m[paramDefs()[(size_t) i].id] = v[(size_t) i];
        return m;
    }

    void mapToValues (const std::map<juce::String, float>& m, Values& v)
    {
        for (const auto& [k, val] : m)
            if (const int i = paramIndex (k); i >= 0) v[(size_t) i] = juce::jlimit (paramDefs()[(size_t) i].min, paramDefs()[(size_t) i].max, val);
    }
}
