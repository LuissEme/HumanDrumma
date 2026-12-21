#include "PluginEditor.h"
#include "DrumMapPresets.h"

#include <cmath>

namespace
{
    const juce::Colour kBg        (0xff14161b);
    const juce::Colour kPanel     (0xff1d2028);
    const juce::Colour kBorder    (0xff2e3442);
    const juce::Colour kAccent    (0xff4f9cff);
    const juce::Colour kAccent2   (0xffff8a4c);
    const juce::Colour kText      (0xffe9edf5);
    const juce::Colour kMuted     (0xff8e96a8);

    juce::String utf8 (const char* s)
    {
        return juce::String (juce::CharPointer_UTF8 (s));
    }
}

//==============================================================================
HdLookAndFeel::HdLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, kBg);
    setColour (juce::Label::textColourId, kText);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff272b36));
    setColour (juce::TextButton::buttonOnColourId, kAccent);
    setColour (juce::TextButton::textColourOffId, kText);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff232732));
    setColour (juce::ComboBox::outlineColourId, kBorder);
    setColour (juce::ComboBox::textColourId, kText);
    setColour (juce::Slider::textBoxTextColourId, kText);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff12141a));
    setColour (juce::Slider::textBoxOutlineColourId, kBorder);
    setColour (juce::Slider::trackColourId, kAccent);
    setColour (juce::Slider::thumbColourId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, kText);
    setColour (juce::ToggleButton::tickColourId, kAccent);
}

void HdLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = startAngle + pos * (endAngle - startAngle);

    g.setColour (juce::Colour (0xff252934));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    juce::Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f, startAngle, endAngle, true);
    g.setColour (kBorder);
    g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f, startAngle, angle, true);
    g.setColour (kAccent);
    g.strokePath (valArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    const float len = radius * 0.65f;
    pointer.addRoundedRectangle (-1.5f, -len, 3.0f, len * 0.55f, 1.5f);
    g.setColour (kText);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

//==============================================================================
void TimelineView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff101217));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (dragHover ? kAccent : kBorder);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, dragHover ? 2.0f : 1.0f);

    const auto inner = r.reduced (10.0f);
    const float labelColW = 42.0f;
    const auto gridArea = inner.withTrimmedLeft (labelColW);
    const float laneH = gridArea.getHeight() / 4.0f;

    // 4 carriles: Platillos, Toms, Caja, Bombo (siempre visibles estilo Bandmate)
    const char* laneNames[4] = { "CYM", "TOM", "SNR", "KCK" };
    const juce::Colour laneCols[4] = {
        juce::Colour (0xff4ad9a8),
        juce::Colour (0xff9b7bff),
        kAccent,
        kAccent2
    };

    for (int l = 0; l < 4; ++l)
    {
        const auto laneRect = juce::Rectangle<float> (inner.getX(), gridArea.getY() + l * laneH, inner.getWidth(), laneH);
        if ((l % 2) == 1)
        {
            g.setColour (juce::Colour (0xff14171f));
            g.fillRect (laneRect);
        }

        g.setColour (laneCols[l].withAlpha (0.85f));
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (laneNames[l], (int) inner.getX(), (int) laneRect.getY(), (int) labelColW - 4, (int) laneH,
                    juce::Justification::centredLeft);

        g.setColour (juce::Colour (0xff1f2430));
        g.drawHorizontalLine ((int) laneRect.getBottom(), inner.getX(), inner.getRight());
    }

    const auto* pat = proc.getPattern();
    if (pat == nullptr || pat->lengthPpq <= 0.0 || pat->hits.empty())
    {
        g.setColour (dragHover ? kAccent : kMuted);
        g.setFont (juce::FontOptions (14.5f));
        g.drawFittedText (utf8 ("Arrastra un archivo .wav o .mp3 aqu\xc3\xad\no pulsa \"Cargar audio...\""),
                          gridArea.toNearestInt().reduced (16), juce::Justification::centred, 3);
        return;
    }

    const double len = pat->lengthPpq;
    const double barPpq = (double) pat->sigNum * (4.0 / (double) pat->sigDen);
    const int numBars = std::max (1, (int) std::ceil (len / barPpq));

    // Rejilla de compases
    for (int b = 0; b <= numBars; ++b)
    {
        const float x = gridArea.getX() + (float) ((b * barPpq) / len) * gridArea.getWidth();
        g.setColour (juce::Colour (0xff262b36));
        g.drawVerticalLine ((int) x, gridArea.getY(), gridArea.getBottom());
    }

    for (const auto& h : pat->hits)
    {
        int lane = 3;
        if (h.piece == hd::Kick)
            lane = 3;
        else if (h.piece == hd::Snare || h.piece == hd::SideStick || h.piece == hd::Rimshot)
            lane = 2;
        else if (h.piece >= hd::TomHi && h.piece <= hd::TomFloor)
            lane = 1;
        else
            lane = 0;

        const float x = gridArea.getX() + (float) (h.ppq / len) * gridArea.getWidth();
        const float y = gridArea.getY() + (float) lane * laneH + laneH * 0.16f;
        const float maxH = laneH * 0.68f;
        const float bh = maxH * juce::jlimit (0.35f, 1.0f, (float) h.vel / 127.0f);
        g.setColour (laneCols[lane].withAlpha (0.88f));
        g.fillRoundedRectangle (x, y + (maxH - bh), 4.5f, bh, 1.5f);
    }
}

//==============================================================================
void MidiDragPad::paint (juce::Graphics& g)
{
    const bool ready = isReady && isReady();
    auto r = getLocalBounds().toFloat();
    g.setColour (ready ? (hover ? juce::Colour (0xff2b4770) : juce::Colour (0xff22334d))
                       : juce::Colour (0xff1a1d24));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (ready ? kAccent : kBorder);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.2f);
    g.setColour (ready ? kText : kMuted);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawFittedText (ready ? "Arrastrar .mid a Cubase" : "Sin groove generado",
                      getLocalBounds(), juce::Justification::centred, 2);
}

void MidiDragPad::mouseDrag (const juce::MouseEvent&)
{
    if (dragStarted || ! prepareFile || ! isReady || ! isReady())
        return;

    const auto f = prepareFile();
    if (! f.existsAsFile())
        return;

    dragStarted = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

//==============================================================================
MidiMapPanel::MidiMapPanel (HumanDrummaProcessor& p) : proc (p)
{
    title.setText ("MIDI Map (adaptable para SoloDrum 2)", juce::dontSendNotification);
    title.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    addAndMakeVisible (title);

    presetLabel.setText ("Preset:", juce::dontSendNotification);
    addAndMakeVisible (presetLabel);

    hint.setText ("Edita cualquier nota MIDI y guarda el preset para Cubase / SoloDrum 2.", juce::dontSendNotification);
    hint.setColour (juce::Label::textColourId, kMuted);
    addAndMakeVisible (hint);

    addAndMakeVisible (presetBox);
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            applyPreset (presetBox.getText());
    };

    saveBtn.onClick = [this] { saveAs (presetBox.getText()); };
    saveAsBtn.onClick = [this] { askNameAndSave(); };
    saveSoloBtn.onClick = [this] { saveAs (hd::DrumMapPresets::soloDrumName); };
    gmBtn.onClick = [this]
    {
        const auto gm = hd::gmDrumMap();
        for (int i = 0; i < hd::NumPieces; ++i)
            rows[(size_t) i].note.setValue (gm[(size_t) i], juce::sendNotification);
    };

    addAndMakeVisible (saveBtn);
    addAndMakeVisible (saveAsBtn);
    addAndMakeVisible (saveSoloBtn);
    addAndMakeVisible (gmBtn);

    for (int i = 0; i < hd::NumPieces; ++i)
    {
        auto& row = rows[(size_t) i];
        const auto& info = hd::pieceInfo (i);
        row.name.setText (info.label, juce::dontSendNotification);
        row.note.setRange (0, 127, 1);
        row.note.setNumDecimalPlacesToDisplay (0);
        row.noteName.setColour (juce::Label::textColourId, kMuted);
        row.note.onValueChange = [this, i]
        {
            const int n = (int) rows[(size_t) i].note.getValue();
            rows[(size_t) i].noteName.setText (juce::MidiMessage::getMidiNoteName (n, true, true, 3),
                                               juce::dontSendNotification);
        };
        row.test.onClick = [this, i] { proc.auditionPiece (i); };

        addAndMakeVisible (row.name);
        addAndMakeVisible (row.note);
        addAndMakeVisible (row.noteName);
        addAndMakeVisible (row.test);

        const auto paramId = juce::String ("map_") + info.id;
        if (auto* param = proc.apvts.getParameter (paramId))
            row.att = std::make_unique<juce::SliderParameterAttachment> (*param, row.note);

        const int n = (int) row.note.getValue();
        row.noteName.setText (juce::MidiMessage::getMidiNoteName (n, true, true, 3), juce::dontSendNotification);
    }

    refreshPresets (hd::DrumMapPresets::gmName);
}

void MidiMapPanel::paint (juce::Graphics& g)
{
    g.setColour (kPanel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    g.setColour (kBorder);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8.0f, 1.0f);
}

void MidiMapPanel::resized()
{
    auto r = getLocalBounds().reduced (14);
    title.setBounds (r.removeFromTop (24));
    hint.setBounds (r.removeFromTop (20));
    r.removeFromTop (8);

    auto topBar = r.removeFromTop (28);
    presetLabel.setBounds (topBar.removeFromLeft (55));
    presetBox.setBounds (topBar.removeFromLeft (180));
    topBar.removeFromLeft (8);
    saveBtn.setBounds (topBar.removeFromLeft (80));
    topBar.removeFromLeft (6);
    saveAsBtn.setBounds (topBar.removeFromLeft (115));
    topBar.removeFromLeft (6);
    saveSoloBtn.setBounds (topBar.removeFromLeft (165));
    topBar.removeFromLeft (6);
    gmBtn.setBounds (topBar.removeFromLeft (110));

    r.removeFromTop (12);
    const int cols = 2;
    const int colW = r.getWidth() / cols;
    const int rowH = 30;
    const int perCol = (hd::NumPieces + 1) / 2;

    for (int i = 0; i < hd::NumPieces; ++i)
    {
        const int c = i / perCol;
        const int rr = i % perCol;
        auto line = juce::Rectangle<int> (r.getX() + c * colW, r.getY() + rr * rowH, colW - 12, rowH - 4);
        auto& row = rows[(size_t) i];
        row.name.setBounds (line.removeFromLeft (130));
        row.note.setBounds (line.removeFromLeft (88));
        row.noteName.setBounds (line.removeFromLeft (46));
        row.test.setBounds (line.removeFromLeft (66));
    }
}

void MidiMapPanel::refreshPresets (const juce::String& select)
{
    presetBox.clear (juce::dontSendNotification);
    const auto names = hd::DrumMapPresets::list();
    int id = 1, selId = 1;
    for (const auto& n : names)
    {
        presetBox.addItem (n, id);
        if (n == select)
            selId = id;
        ++id;
    }
    if (presetBox.getNumItems() > 0)
        presetBox.setSelectedId (selId, juce::dontSendNotification);
}

void MidiMapPanel::applyPreset (const juce::String& name)
{
    hd::DrumMap m {};
    if (hd::DrumMapPresets::load (name, m))
        for (int i = 0; i < hd::NumPieces; ++i)
            rows[(size_t) i].note.setValue (m[(size_t) i], juce::sendNotification);
}

void MidiMapPanel::saveAs (const juce::String& name)
{
    if (name.trim().isEmpty())
        return;
    hd::DrumMap m {};
    for (int i = 0; i < hd::NumPieces; ++i)
        m[(size_t) i] = (int) rows[(size_t) i].note.getValue();
    hd::DrumMapPresets::save (name.trim(), m);
    refreshPresets (name.trim());
}

void MidiMapPanel::askNameAndSave()
{
    auto* aw = new juce::AlertWindow ("Guardar preset MIDI", "Nombre del preset:", juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("name", hd::DrumMapPresets::soloDrumName);
    aw->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int res)
    {
        if (res == 1)
            saveAs (aw->getTextEditorContents ("name"));
    }), true);
}

//==============================================================================
HumanDrummaEditor::HumanDrummaEditor (HumanDrummaProcessor& p)
    : AudioProcessorEditor (&p), proc (p), timeline (p), mapPanel (p)
{
    setLookAndFeel (&laf);
    setSize (920, 560);

    tabGroove.setClickingTogglesState (true);
    tabMap.setClickingTogglesState (true);
    tabGroove.setRadioGroupId (101);
    tabMap.setRadioGroupId (101);
    tabGroove.setToggleState (true, juce::dontSendNotification);
    tabGroove.onClick = [this] { showTab (0); };
    tabMap.onClick = [this] { showTab (1); };
    addAndMakeVisible (tabGroove);
    addAndMakeVisible (tabMap);

    statusLabel.setColour (juce::Label::textColourId, kMuted);
    infoLabel.setColour (juce::Label::textColourId, kText);
    fileLabel.setColour (juce::Label::textColourId, kMuted);
    addAndMakeVisible (statusLabel);
    addAndMakeVisible (infoLabel);
    addAndMakeVisible (fileLabel);

    auto addGroove = [this] (juce::Component& c)
    {
        addAndMakeVisible (c);
        grooveComps.push_back (&c);
    };

    addGroove (timeline);
    addGroove (loadBtn);
    addGroove (regenBtn);
    addGroove (exportBtn);
    addGroove (dragPad);

    regenBtn.setButtonText (utf8 ("Nueva variaci\xc3\xb3n"));
    styleL.setText ("Estilo", juce::dontSendNotification);
    meterL.setText (utf8 ("Comp\xc3\xa1s"), juce::dontSendNotification);
    bpmL.setText ("BPM", juce::dontSendNotification);
    startL.setText ("Inicio", juce::dontSendNotification);
    chanL.setText ("Canal", juce::dontSendNotification);
    addGroove (styleL);  addGroove (styleBox);
    addGroove (meterL);  addGroove (meterBox);
    addGroove (bpmL);    addGroove (bpmSlider);
    addGroove (startL);  addGroove (startBar);
    addGroove (chanL);   addGroove (chanSlider);
    addGroove (swingAutoBtn);
    addGroove (liveBtn);

    const auto styles = hd::getStyleNames();
    for (int i = 0; i < styles.size(); ++i)
        styleBox.addItem (styles[i], i + 1);
    meterBox.addItemList ({ "Auto", "4/4", "3/4", "6/8" }, 1);

    makeKnob (kKick,    "KICK",     "kick");
    makeKnob (kSnare,   "SNARE",    "snare");
    makeKnob (kCym,     "CYMBALS",  "cymbals");
    makeKnob (kFills,   "FILLS",    "fills");
    makeKnob (kFollow,  "FOLLOW",   "follow");
    makeKnob (kSwing,   "SWING",    "swing");
    makeKnob (kHumVel,  "HUM VEL",  "humVel");
    makeKnob (kHumTime, "HUM TIME", "humTime");

    if (auto* param = proc.apvts.getParameter ("style"))
        styleAtt = std::make_unique<juce::ComboBoxParameterAttachment> (*param, styleBox);
    if (auto* param = proc.apvts.getParameter ("meter"))
        meterAtt = std::make_unique<juce::ComboBoxParameterAttachment> (*param, meterBox);
    if (auto* param = proc.apvts.getParameter ("bpm"))
        bpmAtt = std::make_unique<juce::SliderParameterAttachment> (*param, bpmSlider);
    if (auto* param = proc.apvts.getParameter ("startBar"))
        startAtt = std::make_unique<juce::SliderParameterAttachment> (*param, startBar);
    if (auto* param = proc.apvts.getParameter ("midiChannel"))
        chanAtt = std::make_unique<juce::SliderParameterAttachment> (*param, chanSlider);
    if (auto* param = proc.apvts.getParameter ("swingAuto"))
        swingAutoAtt = std::make_unique<juce::ButtonParameterAttachment> (*param, swingAutoBtn);
    if (auto* param = proc.apvts.getParameter ("liveOut"))
        liveAtt = std::make_unique<juce::ButtonParameterAttachment> (*param, liveBtn);

    // Formato limpio sin 0.0000000
    bpmSlider.setNumDecimalPlacesToDisplay (1);
    startBar.setNumDecimalPlacesToDisplay (0);
    chanSlider.setNumDecimalPlacesToDisplay (0);

    loadBtn.onClick = [this] { chooseAudio(); };
    regenBtn.onClick = [this] { proc.newVariation(); };
    exportBtn.onClick = [this] { exportMidi(); };

    dragPad.isReady = [this]
    {
        const auto* pat = proc.getPattern();
        return pat != nullptr && ! pat->hits.empty();
    };
    dragPad.prepareFile = [this] { return proc.exportTempMidi(); };

    addChildComponent (mapPanel);
    proc.addChangeListener (this);
    showTab (0);
    updateInfo();
}

HumanDrummaEditor::~HumanDrummaEditor()
{
    proc.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void HumanDrummaEditor::makeKnob (Knob& k, const juce::String& text, const char* paramId)
{
    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, kMuted);
    k.label.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18);
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    grooveComps.push_back (&k.slider);
    grooveComps.push_back (&k.label);

    if (auto* param = proc.apvts.getParameter (paramId))
        k.att = std::make_unique<juce::SliderParameterAttachment> (*param, k.slider);

    // Evita que los parametros 0..1 o 0..100 muestren 0.0000...
    if (k.slider.getMaximum() <= 1.01)
        k.slider.setNumDecimalPlacesToDisplay (2);
    else
        k.slider.setNumDecimalPlacesToDisplay (0);
}

void HumanDrummaEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);

    g.setColour (kText);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("HumanDrumma", 18, 12, 200, 28, juce::Justification::centredLeft);

    if (tabGroove.getToggleState())
    {
        g.setColour (kPanel);
        g.fillRoundedRectangle (leftPanel.toFloat(), 8.0f);
        g.fillRoundedRectangle (knobPanel.toFloat(), 8.0f);
        g.fillRoundedRectangle (outPanel.toFloat(), 8.0f);
        g.setColour (kBorder);
        g.drawRoundedRectangle (leftPanel.toFloat().reduced (0.5f), 8.0f, 1.0f);
        g.drawRoundedRectangle (knobPanel.toFloat().reduced (0.5f), 8.0f, 1.0f);
        g.drawRoundedRectangle (outPanel.toFloat().reduced (0.5f), 8.0f, 1.0f);
    }
}

void HumanDrummaEditor::resized()
{
    auto r = getLocalBounds().reduced (14);
    auto header = r.removeFromTop (34);
    header.removeFromLeft (180);
    tabGroove.setBounds (header.removeFromLeft (100).reduced (2));
    tabMap.setBounds (header.removeFromLeft (100).reduced (2));
    statusLabel.setBounds (header.reduced (8, 0));

    r.removeFromTop (10);
    mapPanel.setBounds (r);

    auto top = r.removeFromTop (210);
    timeline.setBounds (top);
    r.removeFromTop (10);

    auto bottom = r;
    leftPanel = bottom.removeFromLeft (260);
    bottom.removeFromLeft (10);
    outPanel = bottom.removeFromRight (210);
    bottom.removeFromRight (10);
    knobPanel = bottom;

    auto lp = leftPanel.reduced (12);
    fileLabel.setBounds (lp.removeFromTop (20));
    loadBtn.setBounds (lp.removeFromTop (30));
    lp.removeFromTop (6);
    regenBtn.setBounds (lp.removeFromTop (28));
    lp.removeFromTop (10);
    auto row1 = lp.removeFromTop (26);
    styleL.setBounds (row1.removeFromLeft (60)); styleBox.setBounds (row1);
    lp.removeFromTop (6);
    auto row2 = lp.removeFromTop (26);
    meterL.setBounds (row2.removeFromLeft (60)); meterBox.setBounds (row2);
    lp.removeFromTop (6);
    auto row3 = lp.removeFromTop (26);
    bpmL.setBounds (row3.removeFromLeft (60)); bpmSlider.setBounds (row3);
    lp.removeFromTop (8);
    infoLabel.setBounds (lp);

    auto kp = knobPanel.reduced (10);
    Knob* knobs[8] = { &kKick, &kSnare, &kCym, &kFills, &kFollow, &kSwing, &kHumVel, &kHumTime };
    const int kw = kp.getWidth() / 4;
    const int kh = kp.getHeight() / 2;
    for (int i = 0; i < 8; ++i)
    {
        auto cell = juce::Rectangle<int> (kp.getX() + (i % 4) * kw, kp.getY() + (i / 4) * kh, kw, kh).reduced (4);
        knobs[i]->label.setBounds (cell.removeFromTop (16));
        knobs[i]->slider.setBounds (cell);
    }

    auto op = outPanel.reduced (12);
    dragPad.setBounds (op.removeFromTop (72));
    op.removeFromTop (8);
    exportBtn.setBounds (op.removeFromTop (30));
    op.removeFromTop (10);
    auto or1 = op.removeFromTop (26);
    startL.setBounds (or1.removeFromLeft (55)); startBar.setBounds (or1);
    op.removeFromTop (6);
    auto or2 = op.removeFromTop (26);
    chanL.setBounds (or2.removeFromLeft (55)); chanSlider.setBounds (or2);
    op.removeFromTop (8);
    swingAutoBtn.setBounds (op.removeFromTop (24));
    liveBtn.setBounds (op.removeFromTop (24));
}

bool HumanDrummaEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".mp3"))
            return true;
    return false;
}

void HumanDrummaEditor::filesDropped (const juce::StringArray& files, int, int)
{
    timeline.dragHover = false;
    if (! files.isEmpty())
        proc.loadAudioFile (juce::File (files[0]));
}

void HumanDrummaEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    updateInfo();
    timeline.repaint();
    dragPad.repaint();
}

void HumanDrummaEditor::showTab (int tab)
{
    const bool groove = (tab == 0);
    for (auto* c : grooveComps)
        c->setVisible (groove);
    mapPanel.setVisible (! groove);
    repaint();
}

void HumanDrummaEditor::updateInfo()
{
    const auto* pat = proc.getPattern();
    if (pat == nullptr || pat->hits.empty())
    {
        infoLabel.setText ("Sin audio analizado", juce::dontSendNotification);
        statusLabel.setText (proc.getStatusText(), juce::dontSendNotification);
    }
    else
    {
        infoLabel.setText (juce::String (pat->quarterBpm, 1) + " BPM | "
                           + juce::String (pat->sigNum) + "/" + juce::String (pat->sigDen)
                           + " | " + pat->styleName, juce::dontSendNotification);
        statusLabel.setText (juce::String ((int) pat->hits.size()) + " golpes MIDI generados",
                             juce::dontSendNotification);
    }

    const auto path = proc.getAudioPath();
    fileLabel.setText (path.isNotEmpty() ? juce::File (path).getFileName() : juce::String(),
                       juce::dontSendNotification);
}

void HumanDrummaEditor::chooseAudio()
{
    chooser = std::make_unique<juce::FileChooser> ("Selecciona un archivo de audio",
                                                   juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   "*.wav;*.mp3");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f.existsAsFile())
                                  proc.loadAudioFile (f);
                          });
}

void HumanDrummaEditor::exportMidi()
{
    chooser = std::make_unique<juce::FileChooser> ("Exportar groove MIDI",
                                                   juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                                                       .getChildFile (proc.suggestedMidiName()),
                                                   "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f != juce::File())
                                  proc.writeMidiFile (f);
                          });
}
