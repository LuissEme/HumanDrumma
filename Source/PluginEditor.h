#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "GeminiClient.h"

#include <array>
#include <memory>

//==============================================================================
// LookAndFeel estilo hardware de estudio (oscuro, biseles, perillas LED)
class StudioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StudioLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& bg,
                               bool isMouseOver, bool isButtonDown) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool isMouseOver, bool isButtonDown) override;
};

//==============================================================================
// Timeline interactivo con 4 carriles (CYM / TOM / SNR / KCK), Mute/Solo y edición directa
class EditableTimeline : public juce::Component
{
public:
    explicit EditableTimeline (HumanDrummaProcessor& p);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    void setZoom (double barsVisible);

private:
    static constexpr int kHeaderW = 86;
    static constexpr int kRulerH  = 22;
    static constexpr int kNumLanes = 4; // 0: CYM, 1: TOM, 2: SNR, 3: KCK

    static int laneForPiece (int piece);
    static int defaultPieceForLane (int lane);
    static juce::String laneName (int lane);
    static juce::Colour laneColour (int lane);

    double xToPpq (float x) const;
    float  ppqToX (double ppq) const;
    int    yToLane (float y) const;
    int    findHitIndexAt (juce::Point<float> pos) const;
    void   commitPatternChange (std::unique_ptr<hd::Pattern> updated, const juce::String& status);

    HumanDrummaProcessor& processor;
    std::array<bool, kNumLanes> laneMute { false, false, false, false };
    std::array<bool, kNumLanes> laneSolo { false, false, false, false };

    double viewStartPpq = 0.0;
    double viewLengthPpq = 32.0; // 8 compases en 4/4 por defecto

    int dragHitIndex = -1;
    int dragStartVel = 100;
    float dragStartY = 0.0f;
    std::unique_ptr<hd::Pattern> dragPatternCopy;

    juce::TextButton muteBtns[kNumLanes], soloBtns[kNumLanes];
};

//==============================================================================
// Editor principal de HumanDrumma
class HumanDrummaEditor : public juce::AudioProcessorEditor,
                          public juce::ChangeListener,
                          public juce::FileDragAndDropTarget
{
public:
    explicit HumanDrummaEditor (HumanDrummaProcessor&);
    ~HumanDrummaEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    enum class Tab { Groove, MidiMap, GeminiAI };

    void setActiveTab (Tab t);
    void updateStatusAndPattern();
    void runGemini (bool humanizeMode);
    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text, const juce::String& suffix = {});

    HumanDrummaProcessor& processor;
    StudioLookAndFeel studioLnf;

    Tab activeTab = Tab::Groove;

    // Header
    juce::Label titleLabel, statusLabel;
    juce::TextButton tabGrooveBtn { "GROOVE" }, tabMapBtn { "MIDI MAP" }, tabAiBtn { "IA (GEMINI)" };

    // Timeline compartido
    EditableTimeline timeline;

    // --- Tab: GROOVE ---
    juce::TextButton loadAudioBtn { "Cargar audio..." };
    juce::TextButton newVarBtn { "Nueva variación" };
    juce::Label audioNameLabel, styleLabel, meterLabel, bpmLabel, infoFooterLabel;
    juce::ComboBox styleBox, meterBox;
    juce::Slider bpmSlider;
    juce::ToggleButton bpmAutoBtn { "Auto" };

    juce::Slider kickKnob, snareKnob, cymKnob, fillsKnob, followKnob, swingKnob, humVelKnob, humTimeKnob;
    juce::Label  kickLbl,  snareLbl,  cymLbl,  fillsLbl,  followLbl,  swingLbl,  humVelLbl,  humTimeLbl;

    juce::TextButton dragMidiBtn { "Arrastrar .mid a Cubase" };
    juce::TextButton exportMidiBtn { "Exportar .mid" };
    juce::Label startBarLbl, channelLbl;
    juce::Slider startBarSlider, channelSlider;
    juce::ToggleButton swingAutoBtn { "Auto" }, liveMidiBtn { "MIDI en vivo" };

    // --- Tab: MIDI MAP ---
    juce::Label mapHintLabel;
    std::array<juce::Label, hd::NumPieces> mapPieceLabels;
    std::array<juce::Slider, hd::NumPieces> mapNoteSliders;
    std::array<juce::TextButton, hd::NumPieces> mapAuditionBtns;

    // --- Tab: IA (GEMINI) ---
    juce::Label aiTitleLbl, aiKeyLbl, aiPromptLbl, aiResultLbl;
    juce::TextEditor aiKeyEdit, aiPromptEdit;
    juce::TextButton aiSaveKeyBtn { "Guardar Key" };
    juce::TextButton aiGenerateBtn { "Generar patrón con IA" };
    juce::TextButton aiHumanizeBtn { "Humanizar / Variar con IA" };
    bool aiBusy = false;

    // APVTS attachments
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> kickAtt, snareAtt, cymAtt, fillsAtt, followAtt, swingAtt, humVelAtt, humTimeAtt;
    std::unique_ptr<SliderAtt> bpmAtt, startBarAtt, channelAtt;
    std::unique_ptr<ComboAtt>  styleAtt, meterAtt;
    std::unique_ptr<ButtonAtt> swingAutoAtt, liveMidiAtt;

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HumanDrummaEditor)
};
