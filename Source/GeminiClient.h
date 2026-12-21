#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include "PatternGenerator.h"

#include <functional>

namespace hd
{
class GeminiClient
{
public:
    struct Request
    {
        juce::String apiKey;
        juce::String model = "gemini-flash-latest";
        juce::String userPrompt;
        const AnalysisResult* analysis = nullptr;
        const Pattern* currentPattern = nullptr; // nullptr si generas desde cero
        bool humanizeMode = false;               // true = ajustar el patrón actual
    };

    static void generatePatternAsync (
        const Request& req,
        std::function<void (bool ok, Pattern pattern, juce::String errorMsg)> onComplete);

    static void saveApiKey (const juce::String& key);
    static juce::String loadApiKey();

private:
    static juce::String buildPromptText (const Request& req);
    static bool parsePatternJson (const juce::String& rawText, const AnalysisResult& baseGrid,
                                  const Pattern* currentPat, Pattern& outPat, juce::String& outErr);
    static int pieceFromName (const juce::String& name);
    static juce::String nameFromPiece (int piece);
};
} // namespace hd
