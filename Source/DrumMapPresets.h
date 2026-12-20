#pragma once

#include "DrumTypes.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

namespace hd
{
//==============================================================================
/** Presets del mapa MIDI guardados como XML en la carpeta de datos del usuario.
    Windows: %APPDATA%\HumanDrumma\DrumMaps   macOS: ~/Library/HumanDrumma/DrumMaps */
struct DrumMapPresets
{
    static constexpr const char* gmName = "General MIDI (GM)";
    static constexpr const char* soloDrumName = "SoloDrum 2";

    static juce::File folder()
    {
        auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                     .getChildFile ("HumanDrumma").getChildFile ("DrumMaps");
        f.createDirectory();
        return f;
    }

    static juce::File fileFor (const juce::String& name)
    {
        return folder().getChildFile (juce::File::createLegalFileName (name) + ".xml");
    }

    static bool save (const juce::String& name, const DrumMap& map)
    {
        juce::XmlElement root ("DrumMap");
        root.setAttribute ("name", name);
        for (int i = 0; i < NumPieces; ++i)
        {
            auto* e = root.createNewChildElement ("Note");
            e->setAttribute ("piece", pieceInfo (i).id);
            e->setAttribute ("note", map[(size_t) i]);
        }
        return root.writeTo (fileFor (name));
    }

    static bool load (const juce::String& name, DrumMap& map)
    {
        if (name == gmName) { map = gmDrumMap(); return true; }

        auto xml = juce::parseXML (fileFor (name));
        if (xml == nullptr || ! xml->hasTagName ("DrumMap")) return false;

        DrumMap m = gmDrumMap();
        for (auto* e : xml->getChildWithTagNameIterator ("Note"))
            for (int i = 0; i < NumPieces; ++i)
                if (e->getStringAttribute ("piece") == pieceInfo (i).id)
                    m[(size_t) i] = juce::jlimit (0, 127, e->getIntAttribute ("note", m[(size_t) i]));
        map = m;
        return true;
    }

    static juce::StringArray list()
    {
        juce::StringArray names;
        names.add (gmName);
        for (const auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.xml"))
            names.addIfNotAlreadyThere (f.getFileNameWithoutExtension());
        return names;
    }

    /** Crea el preset "SoloDrum 2" (copia de GM) la primera vez. */
    static void ensureDefaults()
    {
        if (! fileFor (soloDrumName).existsAsFile())
            save (soloDrumName, gmDrumMap());
    }
};

//==============================================================================
/** Exporta el patron actual como .mid usando el mapa dado (el mismo que la salida en vivo). */
struct MidiExport
{
    static bool write (const Pattern& p, const DrumMap& map, int channel, const juce::File& file)
    {
        if (p.live.empty()) return false;
        constexpr int tpq = 960;

        juce::MidiMessageSequence meta, notes;
        meta.addEvent (juce::MidiMessage::textMetaEvent (3, "HumanDrumma"), 0.0);
        meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::lround (60000000.0 / p.quarterBpm)), 0.0);
        meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (p.sigNum, p.sigDen), 0.0);

        const int ch = juce::jlimit (1, 16, channel);
        for (const auto& e : p.live)
        {
            const int note = juce::jlimit (0, 127, map[(size_t) e.piece]);
            auto m = e.on ? juce::MidiMessage::noteOn (ch, note, (juce::uint8) e.vel)
                          : juce::MidiMessage::noteOff (ch, note);
            m.setTimeStamp (e.ppq * tpq);
            notes.addEvent (m);
        }
        notes.updateMatchedPairs();

        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (tpq);
        mf.addTrack (meta);
        mf.addTrack (notes);

        file.getParentDirectory().createDirectory();
        file.deleteFile();
        juce::FileOutputStream os (file);
        if (! os.openedOk()) return false;
        return mf.writeTo (os, 1);
    }
};
} // namespace hd
