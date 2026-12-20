#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace hd
{
//==============================================================================
// Piezas de bateria (independientes del numero de nota MIDI: el mapa se aplica al emitir/exportar)
enum Piece
{
    Kick = 0, Snare, SideStick, Rimshot,
    HatClosed, HatPedal, HatOpen,
    TomHi, TomMid, TomLo, TomFloor,
    Crash1, Crash2, Ride, RideBell,
    NumPieces
};

struct PieceInfo { const char* id; const char* label; int gmNote; };

inline const PieceInfo& pieceInfo (int p)
{
    static const PieceInfo infos[NumPieces] = {
        { "kick",      "Kick",              36 },
        { "snare",     "Snare (centro)",    38 },
        { "sidestick", "Sidestick",         37 },
        { "rimshot",   "Rimshot",           40 },
        { "hatclosed", "Hi-Hat cerrado",    42 },
        { "hatpedal",  "Hi-Hat pedal",      44 },
        { "hatopen",   "Hi-Hat abierto",    46 },
        { "tomhi",     "Tom 1 (agudo)",     48 },
        { "tommid",    "Tom 2",             45 },
        { "tomlo",     "Tom 3",             43 },
        { "tomfloor",  "Tom suelo",         41 },
        { "crash1",    "Crash 1",           49 },
        { "crash2",    "Crash 2",           57 },
        { "ride",      "Ride",              51 },
        { "ridebell",  "Ride Bell",         53 } };
    return infos[p];
}

using DrumMap = std::array<int, NumPieces>;

inline DrumMap gmDrumMap()
{
    DrumMap m {};
    for (int i = 0; i < NumPieces; ++i)
        m[(size_t) i] = pieceInfo (i).gmNote;
    return m;
}

//==============================================================================
enum StyleId
{
    StyleAuto = 0, StylePop, StyleRock, StyleIndie, StyleFunk, StyleBallad,
    StyleMetal, StyleJazz, StyleElectronic, StyleHipHop, StyleLatin, StyleCount
};

struct StyleProfile
{
    const char* name;
    const char* k16;   // kick   (16 pasos, digitos 0-9 = probabilidad; 9 = ancla fija)
    const char* s16;   // snare
    const char* h16;   // hi-hat / ride
    const char* o16;   // hi-hat abierto
    const char* p16;   // hi-hat pedal
    float velScale;
    float ghost;       // 0..1 notas fantasma de caja
    int   snareArt;    // 0 caja, 1 sidestick, 2 rimshot
    int   hatPiece;    // HatClosed o Ride
    bool  featherKick;
    bool  doubleKick;
    bool  chorusRide;
    float crashAmt;
    float defaultSwing; // 0.5 recto .. 0.667 tresillo
    int   fillMode;     // 0 completo, 1 ligero
};

struct StepTemplates { std::vector<float> k, s, h, o, p; };

const StyleProfile& getProfile (int styleId);          // 1..10
juce::StringArray   getStyleNames();                   // [0] = Automatico
StepTemplates       getTemplates (const StyleProfile&, int stepsPerBar, bool compound);

//==============================================================================
struct DrumEvent  { double ppq = 0.0; float lenPpq = 0.1f; juce::uint8 piece = 0; juce::uint8 vel = 100; };
struct LiveEvent  { double ppq = 0.0; juce::uint8 piece = 0; juce::uint8 vel = 0; bool on = true; };

struct Pattern
{
    std::vector<DrumEvent> hits;   // ordenado por ppq
    std::vector<LiveEvent> live;   // note-on / note-off ordenados por ppq
    double lengthPpq  = 0.0;
    double quarterBpm = 120.0;
    int    sigNum = 4, sigDen = 4;
    int    styleId = StylePop;
    juce::String styleName;
};
} // namespace hd
