#include "Channels.h"

namespace mgf
{
    using CT = juce::AudioChannelSet::ChannelType;

    namespace
    {
        ChannelInfo infoFor (CT t)
        {
            ChannelInfo c;
            auto set = [&c] (int s, int side, int group, const char* label) { c.set = s; c.side = side; c.group = group; c.label = label; };
            switch ((int) t)
            {
                case (int) CT::left:              set (setLR, -1, 0, "L"); break;
                case (int) CT::right:             set (setLR, 1, 0, "R"); break;
                case (int) CT::leftCentre:        set (setLR, -1, 0, "Lc"); break;
                case (int) CT::rightCentre:       set (setLR, 1, 0, "Rc"); break;
                case (int) CT::centre:            set (setC, 0, 0, "C"); break;
                case (int) CT::LFE:               set (setLFE, 0, -1, "lfe"); break;
                case (int) CT::LFE2:              set (setLFE, 0, -1, "lfe2"); break;
                case (int) CT::wideLeft:          set (setSur, -1, 1, "Lw"); break;
                case (int) CT::wideRight:         set (setSur, 1, 1, "Rw"); break;
                case (int) CT::leftSurround:      set (setSur, -1, 1, "Ls"); break;
                case (int) CT::rightSurround:     set (setSur, 1, 1, "Rs"); break;
                case (int) CT::leftSurroundSide:  set (setSur, -1, 1, "Lss"); break;
                case (int) CT::rightSurroundSide: set (setSur, 1, 1, "Rss"); break;
                case (int) CT::leftSurroundRear:  set (setSur, -1, 1, "Lsr"); break;
                case (int) CT::rightSurroundRear: set (setSur, 1, 1, "Rsr"); break;
                case (int) CT::centreSurround:    set (setSur, 0, 1, "Cs"); break;
                case (int) CT::topFrontLeft:      set (setCeil, -1, 2, "Ltf"); break;
                case (int) CT::topFrontRight:     set (setCeil, 1, 2, "Rtf"); break;
                case (int) CT::topFrontCentre:    set (setCeil, 0, 2, "Ctf"); break;
                case (int) CT::topMiddle:         set (setCeil, 0, 2, "Tc"); break;
                case (int) CT::topSideLeft:       set (setCeil, -1, 2, "Ltm"); break;
                case (int) CT::topSideRight:      set (setCeil, 1, 2, "Rtm"); break;
                case (int) CT::topRearLeft:       set (setCeil, -1, 2, "Ltr"); break;
                case (int) CT::topRearRight:      set (setCeil, 1, 2, "Rtr"); break;
                case (int) CT::topRearCentre:     set (setCeil, 0, 2, "Ctr"); break;
                default:                          set (setLR, 0, 0, "?"); break;
            }
            return c;
        }

        // typ lustrzanego kanału (partner pary)
        CT mirrorOf (CT t)
        {
            switch ((int) t)
            {
                case (int) CT::left:              return CT::right;
                case (int) CT::leftCentre:        return CT::rightCentre;
                case (int) CT::wideLeft:          return CT::wideRight;
                case (int) CT::leftSurround:      return CT::rightSurround;
                case (int) CT::leftSurroundSide:  return CT::rightSurroundSide;
                case (int) CT::leftSurroundRear:  return CT::rightSurroundRear;
                case (int) CT::topFrontLeft:      return CT::topFrontRight;
                case (int) CT::topSideLeft:       return CT::topSideRight;
                case (int) CT::topRearLeft:       return CT::topRearRight;
                default:                          return CT::unknown;
            }
        }
    }

    ChannelMap ChannelMap::fromChannelSet (const juce::AudioChannelSet& s)
    {
        ChannelMap m;
        m.num = juce::jlimit (1, kMaxChannels, s.size());
        if (s.size() == 1)
        {
            m.ch[0] = infoFor (CT::left);
            m.ch[0].side = 0;
            m.ch[0].label = "M";
            m.name = "Mono";
            return m;
        }
        for (int i = 0; i < m.num; ++i) m.ch[i] = infoFor (s.getTypeOfChannel (i));
        for (int i = 0; i < m.num; ++i)
        {
            const auto mir = mirrorOf (s.getTypeOfChannel (i));
            if (mir == CT::unknown) continue;
            for (int j = 0; j < m.num; ++j)
                if (s.getTypeOfChannel (j) == mir) { m.ch[i].partner = j; m.ch[j].partner = i; }
        }
        if (m.num == 2) { m.name = "Stereo"; return m; }

        int lfe = 0, height = 0, mains = 0;
        for (int i = 0; i < m.num; ++i)
        {
            if (m.ch[i].set == setLFE) ++lfe;
            else if (m.ch[i].set == setCeil) ++height;
            else ++mains;
        }
        m.name = juce::String (mains) + "." + juce::String (lfe) + (height > 0 ? "." + juce::String (height) : juce::String());
        return m;
    }

    bool ChannelMap::hasSet (int sIdx) const
    {
        for (int i = 0; i < num; ++i) if (ch[i].set == sIdx) return true;
        return false;
    }

    juce::Array<int> ChannelMap::pairLefts() const
    {
        juce::Array<int> r;
        for (int i = 0; i < num; ++i)
            if (ch[i].partner > i) r.add (i);
        return r;
    }

    juce::Array<juce::AudioChannelSet> supportedSets()
    {
        using S = juce::AudioChannelSet;
        return { S::mono(), S::stereo(), S::createLCR(), S::quadraphonic(), S::create5point0(), S::create5point1(),
                 S::create7point0(), S::create7point1(), S::create5point1point2(), S::create5point1point4(),
                 S::create7point0point2(), S::create7point1point2(), S::create7point0point4(), S::create7point1point4(),
                 S::create7point1point6(), S::create9point1point4(), S::create9point1point6() };
    }
}
