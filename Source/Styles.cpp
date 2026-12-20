#include "DrumTypes.h"

namespace hd
{
namespace
{
    // name, k, s, h, o, p, velScale, ghost, snareArt, hatPiece, feather, doubleKick, chorusRide, crashAmt, swing, fillMode
    const StyleProfile kProfiles[] =
    {
        { "Pop",
          "9000 0030 8020 0030", "0000 9000 0000 9002", "9090 9090 9090 9090", "0000 0000 0000 0020", "0000 0000 0000 0000",
          0.90f, 0.5f, 0, HatClosed, false, false, false, 0.8f, 0.5f, 0 },

        { "Rock",
          "9000 0030 9020 0010", "0000 9000 0000 9000", "9090 9090 9090 9090", "0000 0020 0000 0020", "0000 0000 0000 0000",
          1.00f, 0.2f, 0, HatClosed, false, false, false, 1.0f, 0.5f, 0 },

        { "Indie",
          "9000 0020 7030 0040", "0000 9000 0000 9001", "9090 9090 9090 9090", "0000 0000 0000 0030", "0000 0000 0000 0000",
          0.85f, 0.6f, 0, HatClosed, false, false, true, 0.7f, 0.5f, 0 },

        { "Funk",
          "9000 0030 0070 0030", "0000 9002 0200 9003", "9595 9595 9595 9595", "0000 0000 0000 0030", "0000 0000 0000 0000",
          0.95f, 1.0f, 0, HatClosed, false, false, false, 0.6f, 0.5f, 0 },

        { "Balada / Ac\xc3\xbastico",
          "9000 0000 7000 0020", "0000 9000 0000 9000", "9040 9040 9040 9040", "0000 0000 0000 0000", "0000 0000 0000 0000",
          0.72f, 0.0f, 1, HatClosed, false, false, false, 0.3f, 0.5f, 1 },

        { "Metal",
          "9030 7030 9030 7030", "0000 9000 0000 9000", "9090 9090 9090 9090", "0000 0000 0000 0000", "0000 0000 0000 0000",
          1.00f, 0.0f, 0, Ride, false, true, false, 1.0f, 0.5f, 0 },

        { "Jazz / Swing",
          "4000 0000 4000 0000", "0000 0020 0000 0030", "9000 9090 9000 9090", "0000 0000 0000 0000", "0000 9000 0000 9000",
          0.62f, 0.9f, 0, Ride, true, false, false, 0.2f, 0.667f, 1 },

        { "Electr\xc3\xb3nica",
          "9000 9000 9000 9000", "0000 9000 0000 9000", "3131 3131 3131 3131", "0090 0090 0090 0090", "0000 0000 0000 0000",
          0.95f, 0.0f, 0, HatClosed, false, false, false, 0.7f, 0.5f, 0 },

        { "Hip-Hop",
          "9000 0030 0080 0020", "0000 9000 0000 9000", "9090 9090 9090 9090", "0000 0000 0000 0020", "0000 0000 0000 0000",
          0.85f, 0.6f, 0, HatClosed, false, false, false, 0.4f, 0.58f, 0 },

        { "Ritmos Latinos",
          "9000 0090 9000 0090", "9009 0090 0090 9000", "9090 9090 9090 9090", "0000 0000 0000 0000", "0000 0000 0000 0000",
          0.80f, 0.0f, 1, HatClosed, false, false, false, 0.5f, 0.5f, 1 },
    };

    std::vector<float> parse (const char* s, int n)
    {
        std::vector<float> v;
        for (const char* c = s; *c != 0; ++c)
            if (*c >= '0' && *c <= '9')
                v.push_back ((float) (*c - '0') / 9.0f);
        v.resize ((size_t) n, 0.0f);
        return v;
    }
}

const StyleProfile& getProfile (int styleId)
{
    const int idx = juce::jlimit (1, (int) StyleCount - 1, styleId) - 1;
    return kProfiles[idx];
}

juce::StringArray getStyleNames()
{
    juce::StringArray a;
    a.add (juce::String::fromUTF8 ("Autom\xc3\xa1tico"));
    for (const auto& p : kProfiles)
        a.add (juce::String::fromUTF8 (p.name));
    return a;
}

StepTemplates getTemplates (const StyleProfile& p, int N, bool compound)
{
    StepTemplates t;
    if (N == 16)
    {
        t.k = parse (p.k16, N);  t.s = parse (p.s16, N);  t.h = parse (p.h16, N);
        t.o = parse (p.o16, N);  t.p = parse (p.p16, N);
    }
    else if (compound)   // 6/8: pulsos en 0 y 6, corcheas en pasos pares
    {
        t.k = parse ("9000 0010 0030", N);  t.s = parse ("0000 0090 0000", N);
        t.h = parse ("9090 9090 9090", N);  t.o = parse ("0000 0000 0020", N);
        t.p = parse ("0000 0000 0000", N);
    }
    else                 // 3/4: pulsos en 0, 4, 8
    {
        t.k = parse ("9000 0000 2000", N);  t.s = parse ("0000 9000 9000", N);
        t.h = parse ("9090 9090 9090", N);  t.o = parse ("0000 0000 0020", N);
        t.p = parse ("0000 0000 0000", N);
        if (p.featherKick)
        {
            t.h = parse ("9000 9090 9090", N);
            t.p = parse ("0000 9000 9000", N);
        }
    }
    return t;
}
} // namespace hd
