#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Params.h"

namespace mgf
{
    constexpr int kMaxChannels = 16;

    struct ChannelInfo
    {
        int set = setLR;        // ChanSet
        int side = 0;           // -1 lewa strona, +1 prawa, 0 środek
        int partner = -1;       // druga połowa pary stereo
        int group = 0;          // grupa do linku grupowego: 0 = LR+C, 1 = surround, 2 = sufit, -1 = brak (LFE)
        juce::String label;
    };

    struct ChannelMap
    {
        int num = 2;
        ChannelInfo ch[kMaxChannels];
        juce::String name = "Stereo";

        static ChannelMap fromChannelSet (const juce::AudioChannelSet& set);
        static ChannelMap stereo() { return fromChannelSet (juce::AudioChannelSet::stereo()); }
        bool hasSet (int s) const;
        bool isMulti() const { return num > 2; }
        // pary L/R (dla M/S): indeksy pierwszego elementu pary (lewego)
        juce::Array<int> pairLefts() const;
    };

    juce::Array<juce::AudioChannelSet> supportedSets();
}
