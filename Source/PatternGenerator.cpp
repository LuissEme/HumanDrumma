#include "PatternGenerator.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace hd
{
namespace
{
    double clampVel (double v)
    {
        return juce::jlimit (1.0, 127.0, v);
    }

    float rand01 (std::mt19937& rng)
    {
        std::uniform_real_distribution<float> dist (0.0f, 1.0f);
        return dist (rng);
    }

    float randSigned (std::mt19937& rng)
    {
        std::uniform_real_distribution<float> dist (-1.0f, 1.0f);
        return dist (rng);
    }

    void addHit (Pattern& pat, double ppq, float lenPpq, int piece, float vel)
    {
        if (ppq < 0.0)
            ppq = 0.0;
        if (pat.lengthPpq > 0.0 && ppq >= pat.lengthPpq)
            return;

        DrumEvent e;
        e.ppq    = ppq;
        e.lenPpq = lenPpq;
        e.piece  = (juce::uint8) juce::jlimit (0, NumPieces - 1, piece);
        e.vel    = (juce::uint8) juce::roundToInt (clampVel (vel));
        pat.hits.push_back (e);
    }
}

Pattern PatternGenerator::generate (const AnalysisResult& grid, const GenSettings& settings)
{
    Pattern pat;

    const int chosenStyle = (settings.style > 0 && settings.style < StyleCount)
                                ? settings.style
                                : (grid.suggestedStyle > 0 && grid.suggestedStyle < StyleCount
                                       ? grid.suggestedStyle
                                       : StylePop);

    const StyleProfile& prof = getProfile (chosenStyle);
    pat.styleId   = chosenStyle;
    pat.styleName = prof.name;

    pat.sigNum     = grid.sigNum > 0 ? grid.sigNum : 4;
    pat.sigDen     = grid.sigDen > 0 ? grid.sigDen : 4;
    pat.quarterBpm = grid.quarterBpm > 20.0 ? grid.quarterBpm : 120.0;

    const bool compound = (pat.sigDen == 8 && (pat.sigNum == 6 || pat.sigNum == 9 || pat.sigNum == 12));
    const int stepsPerBar = grid.stepsPerBar > 0 ? grid.stepsPerBar : (compound ? 12 : 16);
    const double safeBarSec = grid.barSec > 0.01 ? grid.barSec : (240.0 / pat.quarterBpm) * ((double) pat.sigNum / (double) pat.sigDen);
    const int numBars = std::max (1, (int) std::ceil ((grid.durationSec - grid.gridOrigin) / safeBarSec));

    const double barPpq = (double) pat.sigNum * (4.0 / (double) pat.sigDen);
    const double stepPpq = barPpq / (double) stepsPerBar;
    const double safeStepSec = grid.stepSec > 0.001 ? grid.stepSec : (safeBarSec / (double) stepsPerBar);
    pat.lengthPpq = barPpq * (double) numBars;

    // Precalcula energia maxima por paso a partir de grid.onsets
    std::vector<float> stepEnergy ((size_t) (numBars * stepsPerBar), 0.0f);
    for (const auto& o : grid.onsets)
    {
        const int idx = (int) std::floor ((o.time - grid.gridOrigin) / safeStepSec);
        if (idx >= 0 && idx < (int) stepEnergy.size())
            stepEnergy[(size_t) idx] = std::max (stepEnergy[(size_t) idx], juce::jlimit (0.0f, 1.0f, o.strength));
    }

    const auto tpl = getTemplates (prof, stepsPerBar, compound);
    const float swing = settings.swingAuto ? prof.defaultSwing : juce::jlimit (0.5f, 0.75f, settings.swing);
    const float swingOffsetMax = (swing - 0.5f) * 2.0f * (float) stepPpq;

    std::mt19937 rng ((uint32_t) (settings.seed * 7919 + chosenStyle * 131 + 17));

    const float kickScale   = juce::jlimit (0.0f, 1.0f, settings.kick);
    const float snareScale  = juce::jlimit (0.0f, 1.0f, settings.snare);
    const float cymScale    = juce::jlimit (0.0f, 1.0f, settings.cymbals);
    const float followAmt   = juce::jlimit (0.0f, 1.0f, settings.follow);
    const float fillProb    = juce::jlimit (0.0f, 1.0f, settings.fills);
    const float humVelAmt   = juce::jlimit (0.0f, 1.0f, settings.humVel);
    const float humTimeAmt  = juce::jlimit (0.0f, 1.0f, settings.humTime);

    auto getStepEnergy = [&] (int bar, int step) -> float
    {
        const int idx = bar * stepsPerBar + step;
        if (idx >= 0 && idx < (int) stepEnergy.size())
            return stepEnergy[(size_t) idx];
        return 0.0f;
    };

    auto timeHumanize = [&] (double basePpq, int stepInBar) -> double
    {
        double t = basePpq;
        if ((stepInBar % 2) == 1)
            t += (double) swingOffsetMax;
        t += (double) (randSigned (rng) * humTimeAmt * 0.035f * (float) stepPpq);
        return std::max (0.0, t);
    };

    auto velHumanize = [&] (float baseVel) -> float
    {
        return (float) clampVel ((baseVel + randSigned (rng) * humVelAmt * 18.0f) * prof.velScale);
    };

    const int mainSnare = (prof.snareArt == 1) ? SideStick : (prof.snareArt == 2 ? Rimshot : Snare);
    const int mainHat   = (prof.hatPiece == Ride) ? Ride : HatClosed;

    for (int bar = 0; bar < numBars; ++bar)
    {
        const bool isFillBar = (numBars >= 2 && ((bar + 1) % 4 == 0 || bar == numBars - 1) && rand01 (rng) < fillProb);

        // Crash en el tiempo 1 del primer compas o inicio de seccion
        if (bar == 0 || (bar % 4 == 0 && rand01 (rng) < prof.crashAmt * cymScale))
        {
            const int crashPiece = (bar % 8 == 4) ? Crash2 : Crash1;
            addHit (pat, timeHumanize (bar * barPpq, 0), 0.5f, crashPiece, velHumanize (108.0f));
        }

        for (int s = 0; s < stepsPerBar; ++s)
        {
            const double stepStart = bar * barPpq + s * stepPpq;
            const float energy = getStepEnergy (bar, s);
            const bool inFillZone = isFillBar && (s >= stepsPerBar - (prof.fillMode == 1 ? 2 : 4));

            if (inFillZone)
            {
                const int fillStep = s - (stepsPerBar - (prof.fillMode == 1 ? 2 : 4));
                const int toms[] = { Snare, TomHi, TomMid, TomFloor };
                const int piece = toms[juce::jlimit (0, 3, fillStep)];
                if (rand01 (rng) < 0.75f + 0.25f * snareScale)
                {
                    const float fVel = 82.0f + 26.0f * ((float) fillStep / 3.0f);
                    addHit (pat, timeHumanize (stepStart, s), 0.12f, piece, velHumanize (fVel));
                }
                continue;
            }

            // Kick
            const float kBase = (s < (int) tpl.k.size()) ? tpl.k[(size_t) s] : 0.0f;
            float kProb = kBase * (0.35f + 0.9f * kickScale);
            if (followAmt > 0.0f && energy > 0.25f)
                kProb += energy * followAmt * 0.55f;
            if (kBase >= 0.89f || rand01 (rng) < kProb)
                addHit (pat, timeHumanize (stepStart, s), 0.12f, Kick, velHumanize (92.0f + 26.0f * energy));

            // Snare
            const float sBase = (s < (int) tpl.s.size()) ? tpl.s[(size_t) s] : 0.0f;
            float sProb = sBase * (0.35f + 0.9f * snareScale);
            if (sBase >= 0.89f || rand01 (rng) < sProb)
            {
                addHit (pat, timeHumanize (stepStart, s), 0.12f, mainSnare, velHumanize (96.0f + 20.0f * energy));
            }
            else if (prof.ghost > 0.0f && snareScale > 0.25f && rand01 (rng) < prof.ghost * 0.25f * snareScale)
            {
                addHit (pat, timeHumanize (stepStart, s), 0.08f, Snare, velHumanize (38.0f + 16.0f * rand01 (rng)));
            }

            // Platillos / Hi-Hat
            if (cymScale > 0.05f)
            {
                const float oBase = (s < (int) tpl.o.size()) ? tpl.o[(size_t) s] : 0.0f;
                const float hBase = (s < (int) tpl.h.size()) ? tpl.h[(size_t) s] : 0.0f;
                const float pBase = (s < (int) tpl.p.size()) ? tpl.p[(size_t) s] : 0.0f;

                if (oBase > 0.0f && rand01 (rng) < oBase * (0.4f + 0.8f * cymScale))
                    addHit (pat, timeHumanize (stepStart, s), 0.22f, HatOpen, velHumanize (78.0f + 20.0f * energy));
                else if (hBase > 0.0f && rand01 (rng) < hBase * (0.35f + 0.9f * cymScale))
                {
                    const int cymPiece = (prof.chorusRide && (bar % 8 >= 4)) ? Ride : mainHat;
                    const float accent = ((s % 4) == 0) ? 14.0f : ((s % 2) == 0 ? 4.0f : -12.0f);
                    addHit (pat, timeHumanize (stepStart, s), 0.1f, cymPiece, velHumanize (74.0f + accent + 16.0f * energy));
                }

                if (pBase > 0.0f && rand01 (rng) < pBase * (0.4f + 0.8f * cymScale))
                    addHit (pat, timeHumanize (stepStart, s), 0.08f, HatPedal, velHumanize (64.0f + 12.0f * rand01 (rng)));
            }
        }
    }

    // Ordenar hits y construir eventos live (note-on / note-off)
    std::sort (pat.hits.begin(), pat.hits.end(), [] (const DrumEvent& a, const DrumEvent& b)
    {
        return a.ppq < b.ppq;
    });

    pat.live.reserve (pat.hits.size() * 2);
    for (const auto& h : pat.hits)
    {
        pat.live.push_back ({ h.ppq, h.piece, h.vel, true });
        pat.live.push_back ({ std::min (pat.lengthPpq, h.ppq + (double) h.lenPpq), h.piece, 0, false });
    }

    std::sort (pat.live.begin(), pat.live.end(), [] (const LiveEvent& a, const LiveEvent& b)
    {
        if (a.ppq != b.ppq)
            return a.ppq < b.ppq;
        return (! a.on && b.on);
    });

    return pat;
}
} // namespace hd
