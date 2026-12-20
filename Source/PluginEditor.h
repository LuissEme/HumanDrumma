#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

#include <array>
#include <functional>
#include <memory>
#include <vector>

//==============================================================================
class HdLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HdLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

//==============================================================================
/** Forma de onda del audio + rejilla de compases + pistas con los golpes de bateria generados. */
class TimelineView : public juce::Component
{
public:
    explicit TimelineView (HumanDrummaProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    bool dragHover = false;

private:
    HumanDrummaProcessor& proc;
};

//==============================================================================
/** Zona para arrastrar el .mid directamente a una pista de Cubase. */
class MidiDragPad : public juce::Component
{
public:
    std::function<juce::File()> prepareFile;
    std::function<bool()> isReady;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragStarted = false; repaint(); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragStarted = false; repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }

private:
    bool dragStarted = false, hover = false;
};

//==============================================================================
class MidiMapPanel : public juce::Component
{
public:
    explicit MidiMapPanel (HumanDrummaProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Row
    {
        juce::Label name, noteName;
        juce::Slider note { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
        juce::TextButton test { "Probar" };
        std::unique_ptr<juce::SliderParameterAttachment> att;
    };

    void refreshPresets (const juce::String& select);
    void applyPreset (const juce::String& name);
    void saveAs (const juce::String& name);
    void askNameAndSave();

    HumanDrummaProcessor& proc;
    juce::Label title, presetLabel, hint;
    juce::ComboBox presetBox;
    juce::TextButton saveBtn { "Guardar" }, saveAsBtn { "Guardar como..." },
                     saveSoloBtn { "Guardar como SoloDrum 2" }, gmBtn { "Restaurar GM" };
    std::array<Row, hd::NumPieces> rows;
};

//==============================================================================
class HumanDrummaEditor : public juce::AudioProcessorEditor,
                          public juce::FileDragAndDropTarget,
                          private juce::ChangeListener
{
public:
    explicit HumanDrummaEditor (HumanDrummaProcessor&);
    ~HumanDrummaEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { timeline.dragHover = true; timeline.repaint(); }
    void fileDragExit (const juce::StringArray&) override { timeline.dragHover = false; timeline.repaint(); }

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::SliderParameterAttachment> att;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void makeKnob (Knob&, const juce::String& text, const char* paramId);
    void showTab (int tab);
    void updateInfo();
    void chooseAudio();
    void exportMidi();

    HumanDrummaProcessor& proc;
    HdLookAndFeel laf;

    juce::TextButton tabGroove { "GROOVE" }, tabMap { "MIDI MAP" };
    juce::Label statusLabel, infoLabel, fileLabel, styleL, meterL, bpmL, startL, chanL;
    TimelineView timeline;
    juce::TextButton loadBtn { "Cargar audio..." }, regenBtn { "Nueva variaci\xc3\xb3n" }, exportBtn { "Exportar .mid" };
    juce::ComboBox styleBox, meterBox;
    juce::Slider bpmSlider { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Slider startBar { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Slider chanSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::ToggleButton swingAutoBtn { "Auto" }, liveBtn { "MIDI en vivo" };
    Knob kKick, kSnare, kCym, kFills, kFollow, kSwing, kHumVel, kHumTime;
    MidiDragPad dragPad;
    MidiMapPanel mapPanel;

    std::vector<juce::Component*> grooveComps;
    juce::Rectangle<int> leftPanel, knobPanel, outPanel;
    std::unique_ptr<juce::FileChooser> chooser;

    std::unique_ptr<juce::ComboBoxParameterAttachment> styleAtt, meterAtt;
    std::unique_ptr<juce::SliderParameterAttachment> bpmAtt, startAtt, chanAtt;
    std::unique_ptr<juce::ButtonParameterAttachment> swingAutoAtt, liveAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HumanDrummaEditor)
};
