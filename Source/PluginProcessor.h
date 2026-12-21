#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "AudioAnalyzer.h"
#include "DrumTypes.h"
#include "PatternGenerator.h"

#include <atomic>
#include <memory>
#include <vector>

class HumanDrummaAnalysisThread;

class HumanDrummaProcessor : public juce::AudioProcessor,
                             public juce::AsyncUpdater,
                             public juce::ChangeBroadcaster,
                             private juce::AudioProcessorValueTreeState::Listener
{
public:
    HumanDrummaProcessor();
    ~HumanDrummaProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "HumanDrumma"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==========================================================================
    // API para la interfaz (hilo de mensajes)
    void loadAudioFile (const juce::File& file);
    void analysisFinished (int token, std::shared_ptr<hd::AnalysisResult> result, bool ok, const juce::String& error);

    std::shared_ptr<const hd::AnalysisResult> getGrid() const { return grid; }
    const hd::Pattern* getPattern() const { return currentPattern.get(); }
    juce::String getStatusText() const { return statusText; }
    juce::String getAudioPath() const { return audioPath; }

    hd::DrumMap getDrumMap() const;
    void setDrumMap (const hd::DrumMap& map);
    void auditionPiece (int piece) { auditionReq.store (piece); }

    bool writeMidiFile (const juce::File& file) const;
    juce::File exportTempMidi() const;          // para arrastrar a Cubase
    juce::String suggestedMidiName() const;

    void newVariation();
    void applyExternalPattern (std::unique_ptr<hd::Pattern> p, const juce::String& status = {});


    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String& id, float newValue) override;
    void handleAsyncUpdate() override;
    void publishPattern (std::unique_ptr<hd::Pattern> p);
    void stopAnalysis();
    void flushNotes (juce::MidiBuffer&, int samplePos, int channel);
    int  noteFor (int piece) const;

    // --- estado en el hilo de mensajes
    std::shared_ptr<const hd::AnalysisResult> rawAnalysis, grid;
    std::unique_ptr<hd::Pattern> currentPattern;
    std::vector<std::unique_ptr<hd::Pattern>> retired;
    std::unique_ptr<HumanDrummaAnalysisThread> analysisThread;
    std::atomic<int> loadToken { 0 };
    std::atomic<bool> gridDirty { false };
    juce::String statusText { juce::String::fromUTF8 ("Arrastra un audio (.wav / .mp3) para empezar") };
    juce::String audioPath;

    // --- compartido con el hilo de audio
    std::atomic<const hd::Pattern*> livePattern { nullptr };
    std::atomic<int> auditionReq { -1 };

    // --- solo hilo de audio
    std::array<int, hd::NumPieces> activeNote;
    size_t cursor = 0;
    const hd::Pattern* cursorPattern = nullptr;
    bool wasPlaying = false;
    double expectedNextPpq = 0.0;
    int auditionNote = -1, auditionSamplesLeft = 0;

    // --- parametros (punteros a valores atomicos)
    std::atomic<float> *pKick, *pSnare, *pCym, *pFills, *pFollow, *pSwing, *pSwingAuto, *pHumVel, *pHumTime,
                       *pStyle, *pMeter, *pBpm, *pSeed, *pStartBar, *pChannel, *pLive;
    std::array<std::atomic<float>*, hd::NumPieces> pNotes;

    JUCE_DECLARE_WEAK_REFERENCEABLE (HumanDrummaProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HumanDrummaProcessor)
};
