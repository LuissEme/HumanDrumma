#include "GeminiClient.h"

#include <algorithm>
#include <cmath>

namespace hd
{
namespace
{
    juce::File getSettingsFile()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("HumanDrumma")
            .getChildFile ("ai_config.json");
    }
}

void GeminiClient::saveApiKey (const juce::String& key)
{
    auto f = getSettingsFile();
    f.getParentDirectory().createDirectory();

    auto* obj = new juce::DynamicObject();
    obj->setProperty ("geminiApiKey", key.trim());
    f.replaceWithText (juce::JSON::toString (juce::var (obj)));
}

juce::String GeminiClient::loadApiKey()
{
    auto f = getSettingsFile();
    if (! f.existsAsFile())
        return {};

    auto v = juce::JSON::parse (f.loadFileAsString());
    if (auto* obj = v.getDynamicObject())
        return obj->getProperty ("geminiApiKey").toString().trim();

    return {};
}

int GeminiClient::pieceFromName (const juce::String& name)
{
    const auto n = name.trim().toLowerCase();
    if (n == "kick" || n == "bd" || n == "bassdrum")   return Kick;
    if (n == "snare" || n == "sd")                     return Snare;
    if (n == "sidestick" || n == "ss")                 return SideStick;
    if (n == "rimshot" || n == "rs")                   return Rimshot;
    if (n == "hatclosed" || n == "hhc" || n == "hh")   return HatClosed;
    if (n == "hatopen" || n == "hho")                  return HatOpen;
    if (n == "hatpedal" || n == "hhp")                 return HatPedal;
    if (n == "tomhi" || n == "ht")                     return TomHi;
    if (n == "tommid" || n == "mt")                    return TomMid;
    if (n == "tomfloor" || n == "ft")                  return TomFloor;
    if (n == "crash1" || n == "c1" || n == "crash")    return Crash1;
    if (n == "crash2" || n == "c2")                    return Crash2;
    if (n == "ride" || n == "rd")                      return Ride;
    return Snare;
}

juce::String GeminiClient::nameFromPiece (int piece)
{
    switch (piece)
    {
        case Kick:      return "Kick";
        case Snare:     return "Snare";
        case SideStick: return "SideStick";
        case Rimshot:   return "Rimshot";
        case HatClosed: return "HatClosed";
        case HatOpen:   return "HatOpen";
        case HatPedal:  return "HatPedal";
        case TomHi:     return "TomHi";
        case TomMid:    return "TomMid";
        case TomFloor:  return "TomFloor";
        case Crash1:    return "Crash1";
        case Crash2:    return "Crash2";
        case Ride:      return "Ride";
        default:        return "Snare";
    }
}

juce::String GeminiClient::buildPromptText (const Request& req)
{
    juce::String s;
    s << "Eres un baterista de sesion profesional y programador MIDI experto en rock, indie rock y pop.\n"
      << "Devuelve UNICAMENTE un objeto JSON valido con la siguiente estructura exacta:\n"
      << "{\n"
      << "  \"styleName\": \"Nombre corto del estilo\",\n"
      << "  \"hits\": [\n"
      << "    { \"ppq\": 0.0, \"lenPpq\": 0.12, \"piece\": \"Kick\", \"vel\": 104 }\n"
      << "  ]\n"
      << "}\n"
      << "Piezas validas: Kick, Snare, SideStick, Rimshot, HatClosed, HatOpen, HatPedal, TomHi, TomMid, TomFloor, Crash1, Crash2, Ride.\n"
      << "Reglas: vel entre 1 y 127 (usa dinamicas humanas: acentos, ghost notes de 35-55, micro-desplazamientos sutiles de ppq).\n\n";

    if (req.analysis != nullptr)
    {
        const double barPpq = (double) req.analysis->sigNum * (4.0 / (double) req.analysis->sigDen);
        const double safeBarSec = req.analysis->barSec > 0.01 ? req.analysis->barSec : 2.0;
        const int numBars = std::max (1, (int) std::ceil ((req.analysis->durationSec - req.analysis->gridOrigin) / safeBarSec));
        const double maxPpq = barPpq * (double) numBars;

        s << "Contexto del audio:\n"
          << "- BPM: " << juce::String (req.analysis->quarterBpm, 1) << "\n"
          << "- Compas: " << req.analysis->sigNum << "/" << req.analysis->sigDen << "\n"
          << "- Compases totales: " << numBars << " (lengthPpq = " << juce::String (maxPpq, 2) << ")\n";
    }
    else
    {
        s << "Contexto: 4 compases en 4/4 a 120 BPM (lengthPpq = 16.0).\n";
    }

    if (req.humanizeMode && req.currentPattern != nullptr && ! req.currentPattern->hits.empty())
    {
        s << "\nModo: HUMANIZAR / VARIAR el patron actual respetando su groove base.\n"
          << "Patron actual (primeros 120 golpes):\n";
        const int limit = std::min (120, (int) req.currentPattern->hits.size());
        for (int i = 0; i < limit; ++i)
        {
            const auto& h = req.currentPattern->hits[(size_t) i];
            s << "{\"ppq\":" << juce::String (h.ppq, 3)
              << ",\"piece\":\"" << nameFromPiece (h.piece)
              << "\",\"vel\":" << (int) h.vel << "}\n";
        }
    }
    else
    {
        s << "\nModo: GENERAR un patron de bateria nuevo.\n";
    }

    if (req.userPrompt.trim().isNotEmpty())
        s << "\nInstruccion del usuario: " << req.userPrompt.trim() << "\n";

    return s;
}

bool GeminiClient::parsePatternJson (const juce::String& rawText, const AnalysisResult& baseGrid,
                                     const Pattern* currentPat, Pattern& outPat, juce::String& outErr)
{
    const auto root = juce::JSON::parse (rawText);
    if (! root.isObject())
    {
        outErr = "La IA no devolvio un JSON valido.";
        return false;
    }

    auto* obj = root.getDynamicObject();
    const auto hitsVar = obj->getProperty ("hits");
    if (! hitsVar.isArray() || hitsVar.getArray()->isEmpty())
    {
        outErr = "El JSON no contiene el arreglo 'hits'.";
        return false;
    }

    outPat = Pattern {};
    outPat.sigNum     = currentPat ? currentPat->sigNum     : (baseGrid.sigNum > 0 ? baseGrid.sigNum : 4);
    outPat.sigDen     = currentPat ? currentPat->sigDen     : (baseGrid.sigDen > 0 ? baseGrid.sigDen : 4);
    outPat.quarterBpm = currentPat ? currentPat->quarterBpm : (baseGrid.quarterBpm > 20.0 ? baseGrid.quarterBpm : 120.0);
    outPat.styleName  = obj->hasProperty ("styleName") ? obj->getProperty ("styleName").toString() : "Gemini AI";

    const double barPpq = (double) outPat.sigNum * (4.0 / (double) outPat.sigDen);
    const double safeBarSec = baseGrid.barSec > 0.01 ? baseGrid.barSec : (240.0 / outPat.quarterBpm) * ((double) outPat.sigNum / (double) outPat.sigDen);
    const int numBars = currentPat && currentPat->lengthPpq > 0.0
                            ? std::max (1, (int) std::ceil (currentPat->lengthPpq / barPpq))
                            : std::max (1, (int) std::ceil ((baseGrid.durationSec - baseGrid.gridOrigin) / safeBarSec));
    outPat.lengthPpq = barPpq * (double) numBars;

    for (const auto& item : *hitsVar.getArray())
    {
        if (auto* h = item.getDynamicObject())
        {
            const double ppq = std::max (0.0, (double) h->getProperty ("ppq"));
            if (ppq >= outPat.lengthPpq)
                continue;

            DrumEvent e;
            e.ppq    = ppq;
            e.lenPpq = h->hasProperty ("lenPpq") ? (float) (double) h->getProperty ("lenPpq") : 0.12f;
            e.piece  = (juce::uint8) pieceFromName (h->getProperty ("piece").toString());
            e.vel    = (juce::uint8) juce::jlimit (1, 127, (int) h->getProperty ("vel"));
            outPat.hits.push_back (e);
        }
    }

    if (outPat.hits.empty())
    {
        outErr = "No se pudo leer ningun golpe valido.";
        return false;
    }

    std::sort (outPat.hits.begin(), outPat.hits.end(), [] (const DrumEvent& a, const DrumEvent& b)
    {
        return a.ppq < b.ppq;
    });

    outPat.live.reserve (outPat.hits.size() * 2);
    for (const auto& h : outPat.hits)
    {
        outPat.live.push_back ({ h.ppq, h.piece, h.vel, true });
        outPat.live.push_back ({ std::min (outPat.lengthPpq, h.ppq + (double) h.lenPpq), h.piece, 0, false });
    }

    std::sort (outPat.live.begin(), outPat.live.end(), [] (const LiveEvent& a, const LiveEvent& b)
    {
        if (a.ppq != b.ppq)
            return a.ppq < b.ppq;
        return (! a.on && b.on);
    });

    return true;
}

void GeminiClient::generatePatternAsync (
    const Request& req,
    std::function<void (bool ok, Pattern pattern, juce::String errorMsg)> onComplete)
{
    if (req.apiKey.trim().isEmpty())
    {
        juce::MessageManager::callAsync ([onComplete]
        {
            onComplete (false, {}, "Falta la API Key de Gemini.");
        });
        return;
    }

    const juce::String apiKey = req.apiKey.trim();
    const juce::String model  = req.model.trim().isNotEmpty() ? req.model.trim() : "gemini-flash-latest";
    const juce::String prompt = buildPromptText (req);

    AnalysisResult gridCopy;
    if (req.analysis != nullptr)
        gridCopy = *req.analysis;
    else
        gridCopy.durationSec = 8.0;

    const bool hasCurrent = (req.currentPattern != nullptr);
    Pattern patCopy;
    if (hasCurrent)
        patCopy = *req.currentPattern;

    juce::Thread::launch ([apiKey, model, prompt, gridCopy, hasCurrent, patCopy, onComplete]
    {
        auto* partObj = new juce::DynamicObject();
        partObj->setProperty ("text", prompt);

        juce::Array<juce::var> parts;
        parts.add (juce::var (partObj));

        auto* contentObj = new juce::DynamicObject();
        contentObj->setProperty ("parts", parts);

        juce::Array<juce::var> contents;
        contents.add (juce::var (contentObj));

        auto* genCfg = new juce::DynamicObject();
        genCfg->setProperty ("responseMimeType", "application/json");

        auto* bodyObj = new juce::DynamicObject();
        bodyObj->setProperty ("contents", contents);
        bodyObj->setProperty ("generationConfig", juce::var (genCfg));

        const juce::String endpoint = "https://generativelanguage.googleapis.com/v1beta/models/"
                                      + model + ":generateContent?key=" + apiKey;

        juce::URL url (endpoint);
        url = url.withPOSTData (juce::JSON::toString (juce::var (bodyObj)));

        int statusCode = 0;
        auto opts = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                        .withExtraHeaders ("Content-Type: application/json\r\n")
                        .withConnectionTimeoutMs (60000)
                        .withStatusCode (&statusCode);

        auto stream = url.createInputStream (opts);
        if (stream == nullptr)
        {
            juce::MessageManager::callAsync ([onComplete, statusCode]
            {
                onComplete (false, {}, "No se pudo conectar (codigo " + juce::String (statusCode) + "). Revisa internet/timeout.");
            });
            return;
        }

        const auto responseStr = stream->readEntireStreamAsString();
        if (statusCode < 200 || statusCode >= 300)
        {
            juce::String detail = responseStr.replaceCharacters ("\r\n", " ");
            juce::MessageManager::callAsync ([onComplete, statusCode, detail]
            {
                onComplete (false, {}, "HTTP " + juce::String (statusCode) + ": " + detail);
            });
            return;
        }

        const auto respJson = juce::JSON::parse (responseStr);
        juce::String modelText;
        if (auto* root = respJson.getDynamicObject())
        {
            const auto cands = root->getProperty ("candidates");
            if (cands.isArray() && ! cands.getArray()->isEmpty())
            {
                if (auto* c0 = cands.getArray()->getReference (0).getDynamicObject())
                    if (auto* content = c0->getProperty ("content").getDynamicObject())
                    {
                        const auto pArr = content->getProperty ("parts");
                        if (pArr.isArray() && ! pArr.getArray()->isEmpty())
                            if (auto* p0 = pArr.getArray()->getReference (0).getDynamicObject())
                                modelText = p0->getProperty ("text").toString();
                    }
            }
        }

        Pattern outPat;
        juce::String err;
        const bool ok = parsePatternJson (modelText, gridCopy, hasCurrent ? &patCopy : nullptr, outPat, err);

        juce::MessageManager::callAsync ([onComplete, ok, outPat, err]
        {
            onComplete (ok, outPat, err);
        });
    });
}
} // namespace hd
