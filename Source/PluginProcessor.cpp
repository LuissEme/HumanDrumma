#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DrumMapPresets.h"

#include <algorithm>
#include <cmath>

//==============================================================================
// Hilo de analisis de audio (decodificacion + onsets + tempo)
class HumanDrummaAnalysisThread : public juce::Thread
{
public:
    HumanDrummaAnalysisThread (HumanDrummaProcessor& o, juce::File f, int tokenIn)
        : juce::Thread ("HumanDrumma analysis"), owner (&o), file (std::move (f)), token (tokenIn) {}

    ~HumanDrummaAnalysisThread() override { stopThread (10000); }

    void run() override
    {
        auto result = std::make_shared<hd::AnalysisResult>();
        juce::String err;
        const bool ok = hd::AudioAnalyzer::analyseFile (file, *result, [this] { return threadShouldExit(); }, err);
        if (threadShouldExit()) return;

        juce::WeakReference<HumanDrummaProcessor> weak (owner);
        const int t = token;
        juce::MessageManager::callAsync ([weak, result, ok, err, t]()
        {
            if (auto* p = weak.get())
                p->analysisFinished (t, result, ok, err);
        });
    }

private:
    HumanDrummaProcessor* owner;
    juce::File file;
    int token;
};

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout HumanDrummaProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto pct = [&l] (const char* id, const char* name, float def)
    {
        l.add (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (0.f, 1.f, 0.01f), def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.f)) + " %"; })
                .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100.f; })));
    };

    pct ("kick",    "Kick",           0.5f);
    pct ("snare",   "Snare",          0.5f);
    pct ("cymbals", "Platillos",      0.5f);
    pct ("fills",   "Fills",          0.3f);
    pct ("follow",  "Seguir audio",   0.6f);
    pct ("humvel",  "Humanizar vel.", 0.35f);
    pct ("humtime", "Humanizar tiempo", 0.3f);

    l.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "swing", 1 }, "Swing", NormalisableRange<float> (50.f, 75.f, 0.5f), 50.f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " %"; })
            .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); })));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "swingauto", 1 }, "Swing auto", true));

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "style", 1 }, "Estilo", hd::getStyleNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "meter", 1 }, String::fromUTF8 ("Comp\xc3\xa1s"),
                                                   StringArray { "Auto", "4/4", "3/4", "6/8" }, 0));

    l.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "bpm", 1 }, "BPM", NormalisableRange<float> (0.f, 240.f, 0.1f), 0.f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return v < 20.f ? String ("Auto") : String (v, 1); })
            .withValueFromStringFunction ([] (const String& t) { return t.containsIgnoreCase ("auto") ? 0.f : t.getFloatValue(); })));

    l.add (std::make_unique<AudioParameterInt> (ParameterID { "seed",     1 }, "Variacion",   1, 9999, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "startbar", 1 }, "Compas inicial", 1, 9999, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "midichan", 1 }, "Canal MIDI",  1, 16, 10));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "live", 1 }, "MIDI en vivo", true));

    for (int i = 0; i < hd::NumPieces; ++i)
        l.add (std::make_unique<AudioParameterInt> (ParameterID { String ("n_") + hd::pieceInfo (i).id, 1 },
                                                    String ("Nota ") + hd::pieceInfo (i).label, 0, 127, hd::pieceInfo (i).gmNote));
    return l;
}

//==============================================================================
HumanDrummaProcessor::HumanDrummaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HUMANDRUMMA", createLayout())
{
    auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    pKick = raw ("kick");       pSnare = raw ("snare");   pCym = raw ("cymbals");  pFills = raw ("fills");
    pFollow = raw ("follow");   pSwing = raw ("swing");   pSwingAuto = raw ("swingauto");
    pHumVel = raw ("humvel");   pHumTime = raw ("humtime");
    pStyle = raw ("style");     pMeter = raw ("meter");   pBpm = raw ("bpm");      pSeed = raw ("seed");
    pStartBar = raw ("startbar"); pChannel = raw ("midichan"); pLive = raw ("live");
    for (int i = 0; i < hd::NumPieces; ++i)
        pNotes[(size_t) i] = raw (juce::String ("n_") + hd::pieceInfo (i).id);

    activeNote.fill (-1);
    hd::DrumMapPresets::ensureDefaults();

    for (auto* id : { "kick", "snare", "cymbals", "fills", "follow", "swing", "swingauto", "humvel", "humtime", "style", "seed" })
        apvts.addParameterListener (id, this);
    for (auto* id : { "meter", "bpm" })
        apvts.addParameterListener (id, this);
}

HumanDrummaProcessor::~HumanDrummaProcessor()
{
    cancelPendingUpdate();
    stopAnalysis();
    for (auto* id : { "kick", "snare", "cymbals", "fills", "follow", "swing", "swingauto", "humvel", "humtime", "style", "seed", "meter", "bpm" })
        apvts.removeParameterListener (id, this);
}

void HumanDrummaProcessor::prepareToPlay (double, int)
{
    activeNote.fill (-1);
    wasPlaying = false;
    cursorPattern = nullptr;
    auditionNote = -1;
}

bool HumanDrummaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

juce::AudioProcessorEditor* HumanDrummaProcessor::createEditor()
{
    return new HumanDrummaEditor (*this);
}

//==============================================================================
// Parametros -> regenerar
void HumanDrummaProcessor::parameterChanged (const juce::String& id, float)
{
    if (id == "meter" || id == "bpm")
        gridDirty = true;
    triggerAsyncUpdate();
}

void HumanDrummaProcessor::handleAsyncUpdate()
{
    if (rawAnalysis == nullptr)
        return;

    if (gridDirty.exchange (false) || grid == nullptr)
    {
        const double bpmOverride = (double) pBpm->load();
        const int meter = (int) pMeter->load();
        grid = std::make_shared<const hd::AnalysisResult> (hd::AudioAnalyzer::buildGrid (*rawAnalysis, bpmOverride, meter));
    }
    if (grid == nullptr || ! grid->gridValid)
        return;

    hd::GenSettings gs;
    gs.style     = (int) pStyle->load();
    gs.kick      = pKick->load();
    gs.snare     = pSnare->load();
    gs.cymbals   = pCym->load();
    gs.fills     = pFills->load();
    gs.follow    = pFollow->load();
    gs.swing     = pSwing->load() / 100.f;
    gs.swingAuto = pSwingAuto->load() > 0.5f;
    gs.humVel    = pHumVel->load();
    gs.humTime   = pHumTime->load();
    gs.seed      = (int) pSeed->load();

    publishPattern (std::make_unique<hd::Pattern> (hd::PatternGenerator::generate (*grid, gs)));
    sendChangeMessage();
}

void HumanDrummaProcessor::publishPattern (std::unique_ptr<hd::Pattern> p)
{
    const hd::Pattern* rawPtr = p.get();
    livePattern.store (rawPtr);                 // el hilo de audio pasa al patron nuevo
    if (currentPattern != nullptr)
        retired.push_back (std::move (currentPattern));
    currentPattern = std::move (p);
    while (retired.size() > 6)                  // se conservan unos cuantos por si el audio aun lee uno viejo
        retired.erase (retired.begin());
}

void HumanDrummaProcessor::newVariation()
{
    if (auto* p = apvts.getParameter ("seed"))
    {
        const int s = 1 + juce::Random::getSystemRandom().nextInt (9999);
        p->setValueNotifyingHost (p->convertTo0to1 ((float) s));
    }
}

void HumanDrummaProcessor::applyExternalPattern (std::unique_ptr<hd::Pattern> p, const juce::String& status)
{
    if (p == nullptr)
        return;

    publishPattern (std::move (p));
    if (status.isNotEmpty())
        statusText = status;
    sendChangeMessage();
}



//==============================================================================
// Carga / analisis de audio
void HumanDrummaProcessor::stopAnalysis()
{
    ++loadToken;
    analysisThread.reset();   // el destructor del hilo espera a que termine
}

void HumanDrummaProcessor::loadAudioFile (const juce::File& f)
{
    stopAnalysis();
    audioPath = f.getFullPathName();
    statusText = juce::String::fromUTF8 ("Analizando ") + f.getFileName() + juce::String::fromUTF8 ("\xe2\x80\xa6");
    sendChangeMessage();

    analysisThread = std::make_unique<HumanDrummaAnalysisThread> (*this, f, loadToken.load());
    analysisThread->startThread();
}

void HumanDrummaProcessor::analysisFinished (int token, std::shared_ptr<hd::AnalysisResult> res, bool ok, const juce::String& err)
{
    if (token != loadToken.load())
        return;                                // llego un resultado de una carga anterior

    analysisThread.reset();

    if (! ok || res == nullptr)
    {
        statusText = err.isEmpty() ? juce::String ("Error al analizar el audio") : err;
        sendChangeMessage();
        return;
    }

    rawAnalysis = res;
    gridDirty = true;
    statusText = juce::String::fromUTF8 ("Listo: ") + res->fileName;
    cancelPendingUpdate();
    handleAsyncUpdate();
    sendChangeMessage();
}

//==============================================================================
// Mapa MIDI
int HumanDrummaProcessor::noteFor (int piece) const
{
    return juce::jlimit (0, 127, (int) std::lround (pNotes[(size_t) piece]->load()));
}

hd::DrumMap HumanDrummaProcessor::getDrumMap() const
{
    hd::DrumMap m {};
    for (int i = 0; i < hd::NumPieces; ++i) m[(size_t) i] = noteFor (i);
    return m;
}

void HumanDrummaProcessor::setDrumMap (const hd::DrumMap& map)
{
    for (int i = 0; i < hd::NumPieces; ++i)
        if (auto* p = apvts.getParameter (juce::String ("n_") + hd::pieceInfo (i).id))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) map[(size_t) i]));
}

//==============================================================================
// Exportacion .mid
juce::String HumanDrummaProcessor::suggestedMidiName() const
{
    juce::String base = audioPath.isNotEmpty() ? juce::File (audioPath).getFileNameWithoutExtension() : juce::String ("patron");
    juce::String style = currentPattern != nullptr ? currentPattern->styleName : juce::String();
    const int bpm = currentPattern != nullptr ? (int) std::lround (currentPattern->quarterBpm) : 0;
    return juce::File::createLegalFileName ("HumanDrumma_" + base + "_" + style + "_" + juce::String (bpm) + "bpm");
}

bool HumanDrummaProcessor::writeMidiFile (const juce::File& file) const
{
    if (currentPattern == nullptr || currentPattern->hits.empty())
        return false;
    return hd::MidiExport::write (*currentPattern, getDrumMap(), (int) std::lround (pChannel->load()), file);
}

juce::File HumanDrummaProcessor::exportTempMidi() const
{
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory)
                 .getChildFile ("HumanDrumma").getChildFile (suggestedMidiName() + ".mid");
    return writeMidiFile (f) ? f : juce::File();
}

//==============================================================================
// Audio thread: salida MIDI en vivo
void HumanDrummaProcessor::flushNotes (juce::MidiBuffer& midi, int samplePos, int channel)
{
    for (auto& n : activeNote)
        if (n >= 0)
        {
            midi.addEvent (juce::MidiMessage::noteOff (channel, n), samplePos);
            n = -1;
        }
}

void HumanDrummaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();           // sin motor de samples: audio en silencio
    midi.clear();

    const int numSamples = buffer.getNumSamples();
    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;
    const int ch = juce::jlimit (1, 16, (int) std::lround (pChannel->load()));
    const bool liveOn = pLive->load() > 0.5f;

    // ---- prueba de nota desde el panel MIDI Map
    {
        const int req = auditionReq.exchange (-1);
        if (req >= 0 && req < hd::NumPieces)
        {
            if (auditionNote >= 0) midi.addEvent (juce::MidiMessage::noteOff (ch, auditionNote), 0);
            auditionNote = noteFor (req);
            midi.addEvent (juce::MidiMessage::noteOn (ch, auditionNote, (juce::uint8) 100), 0);
            auditionSamplesLeft = (int) (0.15 * sr);
        }
        else if (auditionNote >= 0)
        {
            const int before = auditionSamplesLeft;
            auditionSamplesLeft -= numSamples;
            if (auditionSamplesLeft <= 0)
            {
                midi.addEvent (juce::MidiMessage::noteOff (ch, auditionNote), juce::jlimit (0, numSamples - 1, before));
                auditionNote = -1;
            }
        }
    }

    // ---- posicion del host
    bool playing = false;
    double ppq = 0.0, bpm = 120.0, barPpq = 4.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) ppq = *p; else playing = false;
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto ts = pos->getTimeSignature())
                if (ts->denominator > 0) barPpq = 4.0 * ts->numerator / ts->denominator;
        }

    const hd::Pattern* pat = livePattern.load();

    if (playing && liveOn && pat != nullptr && bpm > 0.0 && ! pat->live.empty())
    {
        const double offset = ((double) juce::jmax (1, (int) std::lround (pStartBar->load())) - 1.0) * barPpq;
        const double q0 = ppq - offset;
        const double dq = (double) numSamples * bpm / (60.0 * sr);
        const double q1 = q0 + dq;

        const auto& ev = pat->live;
        const bool jumped = wasPlaying && std::abs (ppq - expectedNextPpq) > juce::jmax (0.02, dq * 2.5);

        if (! wasPlaying || jumped || pat != cursorPattern)
        {
            if (jumped || pat != cursorPattern) flushNotes (midi, 0, ch);
            cursor = (size_t) (std::lower_bound (ev.begin(), ev.end(), q0 - 1.0e-6,
                                                 [] (const hd::LiveEvent& e, double v) { return e.ppq < v; }) - ev.begin());
            cursorPattern = pat;
        }
        wasPlaying = true;
        expectedNextPpq = ppq + dq;

        while (cursor < ev.size() && ev[cursor].ppq < q1)
        {
            const auto& e = ev[cursor++];
            const int sample = juce::jlimit (0, numSamples - 1, (int) std::floor ((e.ppq - q0) * 60.0 / bpm * sr));
            const int piece = (int) e.piece;

            if (e.on)
            {
                if (activeNote[(size_t) piece] >= 0)
                    midi.addEvent (juce::MidiMessage::noteOff (ch, activeNote[(size_t) piece]), sample);
                const int note = noteFor (piece);
                midi.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) e.vel), sample);
                activeNote[(size_t) piece] = note;
            }
            else if (activeNote[(size_t) piece] >= 0)
            {
                midi.addEvent (juce::MidiMessage::noteOff (ch, activeNote[(size_t) piece]), sample);
                activeNote[(size_t) piece] = -1;
            }
        }
    }
    else
    {
        if (wasPlaying) flushNotes (midi, 0, ch);
        wasPlaying = false;
    }
}

//==============================================================================
void HumanDrummaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("audioPath", audioPath, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void HumanDrummaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (vt);
            audioPath = vt.getProperty ("audioPath").toString();
            if (audioPath.isNotEmpty())
            {
                juce::File f (audioPath);
                if (f.existsAsFile())
                    loadAudioFile (f);
                else
                    statusText = juce::String::fromUTF8 ("No se encontr\xc3\xb3 el audio: ") + f.getFileName();
            }
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HumanDrummaProcessor();
}
