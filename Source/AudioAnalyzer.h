#pragma once

#include <juce_core/juce_core.h>
#include <functional>
#include <vector>

namespace hd
{
struct Onset
{
    double time = 0.0;     // segundos desde el inicio del audio
    float  strength = 0.f; // 0..1
    float  low = 0.f;      // fraccion de energia en graves (0..1)
};

struct AnalysisResult
{
    // --- datos crudos (etapa 1, costosa) ---
    bool   valid = false;
    juce::String fileName;
    double durationSec = 0.0;
    std::vector<Onset> onsets;
    std::vector<float> peaks;          // forma de onda para la interfaz
    double autoBeatPeriod = 0.5;       // segundos por pulso detectado
    float  centroidNorm = 0.f;         // brillo espectral 0..1
    float  lowShare = 0.f;

    // --- rejilla (etapa 2, barata; depende de los overrides de BPM/compas) ---
    bool   gridValid = false;
    double beatPeriod = 0.5;
    double quarterBpm = 120.0;         // BPM referido a negras (el que usa el MIDI)
    double stepSec = 0.125;            // duracion de 1 paso (semicorchea)
    double barSec = 2.0;
    double gridOrigin = 0.0;           // inicio (s) del compas 0; <= 0
    int    sigNum = 4, sigDen = 4;
    int    stepsPerBar = 16;
    bool   tripletFeel = false;
    float  suggestedSwing = 0.5f;      // 0.5 recto .. 0.667 tresillo
    int    suggestedStyle = 1;
    float  onsetsPerBeat = 0.f, beatShare = 0.f, eighthShare = 0.f, syncShare = 0.f;
};

class AudioAnalyzer
{
public:
    /** Decodifica (wav/mp3/aif/flac), detecta golpes (spectral flux) y estima el tempo. Apta para hilo en segundo plano. */
    static bool analyseFile (const juce::File& file, AnalysisResult& out,
                             const std::function<bool()>& shouldCancel, juce::String& error);

    /** Calcula fase, compas, rejilla y estilo sugerido. bpmOverride <= 0 = automatico.
        meterOverride: 0 auto, 1 = 4/4, 2 = 3/4, 3 = 6/8. */
    static AnalysisResult buildGrid (const AnalysisResult& raw, double bpmOverride, int meterOverride);
};
} // namespace hd
