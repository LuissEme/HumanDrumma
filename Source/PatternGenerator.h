#pragma once

#include "AudioAnalyzer.h"
#include "DrumTypes.h"

namespace hd
{
struct GenSettings
{
    int   style = 0;          // 0 = Automatico
    float kick = 0.5f, snare = 0.5f, cymbals = 0.5f;   // densidad 0..1
    float fills = 0.3f;
    float follow = 0.6f;      // cuanto sigue los acentos del audio
    float swing = 0.5f;       // 0.5 .. 0.75 (se usa si swingAuto == false)
    bool  swingAuto = true;
    float humVel = 0.35f, humTime = 0.3f;
    int   seed = 1;
};

class PatternGenerator
{
public:
    static Pattern generate (const AnalysisResult& grid, const GenSettings& settings);
};
} // namespace hd
