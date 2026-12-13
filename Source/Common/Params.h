#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

namespace mgf
{
    inline juce::String PL (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    enum class Unit { Plain, Percent, Db, Hz, Bool, Choice, Focus, Tilt, Mult, MaxCut, Q };

    constexpr int kNumBands = 8;
    constexpr int kNumSets  = 5;   // LR, C, LFE, Surround, Sufit

    enum BandShape { shLowCut = 0, shLowShelf, shHighShelf, shHighCut, shBell, shBandpass, shReject, shTilt, kNumShapes };
    enum BandParam { bUsed = 0, bOn, bShape, bFreq, bDepth, bQ, bSlope, bFocus, bChan, kBandParams };
    enum SetParam  { mOn = 0, mListen, mDelta, mDepth, mAll, kSetParams };
    enum ChanSet   { setLR = 0, setC, setLFE, setSur, setCeil };

    enum P
    {
        pMode = 0, pDepth, pDetail, pAttack, pRelease,
        pStereoMode, pLink, pFocus,
        pTiltDetLo, pTiltDetHi, pTiltAttLo, pTiltAttHi, pTiltRelLo, pTiltRelHi,
        pMaxCut, pWetTrim,
        pBypass, pDelta, pMix, pOut, pQuality, pLinear, pLowLat,
        pScOn, pScListen,
        kBandBase,
        kSetBase = kBandBase + kNumBands * kBandParams,
        pGrpLR = kSetBase + kNumSets * kSetParams, pGrpSur, pGrpCeil, pLinkAll,
        kNumParams
    };

    constexpr int bp (int band, int k) { return kBandBase + band * kBandParams + k; }
    constexpr int mp (int set, int k)  { return kSetBase + set * kSetParams + k; }

    struct ParamDef
    {
        juce::String id, name;
        float min, max, def, centre, step;
        Unit unit;
        juce::StringArray choices;
    };

    const std::vector<ParamDef>& paramDefs();
    int paramIndex (const juce::String& id);
    juce::NormalisableRange<float> rangeFor (const ParamDef& d);
    juce::String valueText (int index, float real);
    juce::String shortValueText (int index, float real);
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::StringArray shapeNames();
    juce::StringArray slopeNames();
    float slopeDbPerOct (int idx);
    juce::StringArray setNames();
    juce::StringArray qualityNames();

    using Values = std::array<float, kNumParams>;
    Values defaultValues();
    std::map<juce::String, float> valuesToMap (const Values& v);
    void mapToValues (const std::map<juce::String, float>& m, Values& v);

    // kolor węzła pasma (pastelowa paleta)
    juce::Colour bandColour (int band);
    juce::Colour shapeColour (int shape);
}
