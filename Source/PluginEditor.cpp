#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace
{
    const juce::Colour kBgTop       { 0xff161922 };
    const juce::Colour kBgBot       { 0xff0d1017 };
    const juce::Colour kPanelTop    { 0xff222736 };
    const juce::Colour kPanelBot    { 0xff191d28 };
    const juce::Colour kBorder      { 0xff343b50 };
    const juce::Colour kAccentBlue  { 0xff3b9eff };
    const juce::Colour kAccentCyan  { 0xff2ee5a5 };
    const juce::Colour kAccentAmber { 0xffff9f43 };
    const juce::Colour kAccentViol  { 0xffa78bfa };
    const juce::Colour kTextMain    { 0xffeef2ff };
    const juce::Colour kTextMuted   { 0xff8d99b3 };

    void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius = 10.0f)
    {
        juce::ColourGradient grad (kPanelTop, r.getX(), r.getY(), kPanelBot, r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, radius);

        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);

        g.setColour (kBorder.withAlpha (0.85f));
        g.drawRoundedRectangle (r, radius, 1.0f);
    }
}

//==============================================================================
StudioLookAndFeel::StudioLookAndFeel()
{
    setColour (juce::Label::textColourId, kTextMain);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff12151e));
    setColour (juce::ComboBox::outlineColourId, kBorder);
    setColour (juce::ComboBox::textColourId, kTextMain);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff181c27));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kAccentBlue.withAlpha (0.35f));
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff10131b));
    setColour (juce::TextEditor::outlineColourId, kBorder);
    setColour (juce::TextEditor::focusedOutlineColourId, kAccentBlue);
    setColour (juce::TextEditor::textColourId, kTextMain);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff10131b));
    setColour (juce::Slider::textBoxOutlineColourId, kBorder);
    setColour (juce::Slider::textBoxTextColourId, kTextMain);
}

void StudioLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float pos, float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto cx = bounds.getCentreX();
    const auto cy = bounds.getCentreY();
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff10131b));
    g.strokePath (bgArc, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        juce::Path valArc;
        valArc.addCentredArc (cx, cy, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (kAccentBlue.withAlpha (0.28f));
        g.strokePath (valArc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (kAccentBlue);
        g.strokePath (valArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float kr = radius - 6.0f;
    juce::ColourGradient knobGrad (juce::Colour (0xff394156), cx, cy - kr,
                                   juce::Colour (0xff151923), cx, cy + kr, false);
    g.setGradientFill (knobGrad);
    g.fillEllipse (cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (cx - kr, cy - kr, kr * 2.0f, kr * 2.0f, 1.5f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.4f, -kr + 3.0f, 2.8f, kr * 0.48f, 1.2f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void StudioLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg,
                                              bool isOver, bool isDown)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto c = bg;
    if (isDown)      c = c.brighter (0.18f);
    else if (isOver) c = c.brighter (0.10f);

    juce::ColourGradient grad (c.brighter (0.08f), r.getX(), r.getY(),
                               c.darker (0.15f), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 6.0f);

    g.setColour (isOver ? kAccentBlue.withAlpha (0.8f) : kBorder);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void StudioLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                      int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.5f);
    g.setColour (juce::Colour (0xff12151e));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (box.isMouseOver() ? kAccentBlue.withAlpha (0.7f) : kBorder);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) width - 16.0f;
    const float ay = (float) height * 0.5f - 2.0f;
    arrow.startNewSubPath (ax, ay);
    arrow.lineTo (ax + 4.5f, ay + 4.5f);
    arrow.lineTo (ax + 9.0f, ay);
    g.setColour (kTextMuted);
    g.strokePath (arrow, juce::PathStrokeType (1.8f));
}

void StudioLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool isOver, bool)
{
    const auto r = b.getLocalBounds().toFloat();
    const auto box = juce::Rectangle<float> (2.0f, (r.getHeight() - 16.0f) * 0.5f, 16.0f, 16.0f);
    g.setColour (b.getToggleState() ? kAccentBlue : juce::Colour (0xff12151e));
    g.fillRoundedRectangle (box, 4.0f);
    g.setColour (isOver || b.getToggleState() ? kAccentBlue : kBorder);
    g.drawRoundedRectangle (box, 4.0f, 1.2f);

    if (b.getToggleState())
    {
        juce::Path check;
        check.startNewSubPath (box.getX() + 3.5f, box.getCentreY());
        check.lineTo (box.getCentreX() - 0.5f, box.getBottom() - 4.0f);
        check.lineTo (box.getRight() - 3.5f, box.getY() + 4.0f);
        g.setColour (juce::Colours::white);
        g.strokePath (check, juce::PathStrokeType (2.0f));
    }

    g.setColour (kTextMain);
    g.setFont (12.5f);
    g.drawText (b.getButtonText(), (int) box.getRight() + 6, 0, b.getWidth() - 24, b.getHeight(),
                juce::Justification::centredLeft);
}

//==============================================================================
EditableTimeline::EditableTimeline (HumanDrummaProcessor& p) : processor (p)
{
    for (int i = 0; i < kNumLanes; ++i)
    {
        muteBtns[i].setButtonText ("M");
        muteBtns[i].setClickingTogglesState (true);
        muteBtns[i].setColour (juce::TextButton::buttonColourId, juce::Colour (0xff232838));
        muteBtns[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe15a4f));
        muteBtns[i].onClick = [this, i] { laneMute[(size_t) i] = muteBtns[i].getToggleState(); repaint(); };
        addAndMakeVisible (muteBtns[i]);

        soloBtns[i].setButtonText ("S");
        soloBtns[i].setClickingTogglesState (true);
        soloBtns[i].setColour (juce::TextButton::buttonColourId, juce::Colour (0xff232838));
        soloBtns[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2ea86e));
        soloBtns[i].onClick = [this, i] { laneSolo[(size_t) i] = soloBtns[i].getToggleState(); repaint(); };
        addAndMakeVisible (soloBtns[i]);
    }
}

int EditableTimeline::laneForPiece (int piece)
{
    switch (piece)
    {
        case hd::HatClosed: case hd::HatOpen: case hd::HatPedal:
        case hd::Crash1: case hd::Crash2: case hd::Ride:
            return 0;
        case hd::TomHi: case hd::TomMid: case hd::TomFloor:
            return 1;
        case hd::Snare: case hd::SideStick: case hd::Rimshot:
            return 2;
        default:
            return 3;
    }
}

int EditableTimeline::defaultPieceForLane (int lane)
{
    switch (lane)
    {
        case 0: return hd::HatClosed;
        case 1: return hd::TomMid;
        case 2: return hd::Snare;
        default: return hd::Kick;
    }
}

juce::String EditableTimeline::laneName (int lane)
{
    static const char* names[kNumLanes] = { "CYM", "TOM", "SNR", "KCK" };
    return names[juce::jlimit (0, kNumLanes - 1, lane)];
}

juce::Colour EditableTimeline::laneColour (int lane)
{
    switch (lane)
    {
        case 0: return kAccentCyan;
        case 1: return kAccentViol;
        case 2: return kAccentBlue;
        default: return kAccentAmber;
    }
}

double EditableTimeline::xToPpq (float x) const
{
    const float w = (float) std::max (1, getWidth() - kHeaderW);
    const double t = juce::jlimit (0.0, 1.0, (double) (x - (float) kHeaderW) / (double) w);
    return viewStartPpq + t * viewLengthPpq;
}

float EditableTimeline::ppqToX (double ppq) const
{
    const float w = (float) std::max (1, getWidth() - kHeaderW);
    return (float) kHeaderW + (float) ((ppq - viewStartPpq) / std::max (0.1, viewLengthPpq)) * w;
}

int EditableTimeline::yToLane (float y) const
{
    const float h = (float) std::max (1, getHeight() - kRulerH);
    const float laneH = h / (float) kNumLanes;
    return juce::jlimit (0, kNumLanes - 1, (int) ((y - (float) kRulerH) / laneH));
}

void EditableTimeline::setZoom (double barsVisible)
{
    const auto* pat = processor.getPattern();
    const double barPpq = pat ? (double) pat->sigNum * (4.0 / (double) pat->sigDen) : 4.0;
    viewLengthPpq = juce::jlimit (barPpq, barPpq * 64.0, barsVisible * barPpq);
    repaint();
}

void EditableTimeline::resized()
{
    const int laneH = std::max (20, (getHeight() - kRulerH) / kNumLanes);
    for (int i = 0; i < kNumLanes; ++i)
    {
        const int ly = kRulerH + i * laneH;
        muteBtns[i].setBounds (42, ly + (laneH - 18) / 2, 19, 18);
        soloBtns[i].setBounds (63, ly + (laneH - 18) / 2, 19, 18);
    }
}

void EditableTimeline::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    drawPanel (g, bounds, 8.0f);

    const float laneH = (float) std::max (1, getHeight() - kRulerH) / (float) kNumLanes;
    const bool anySolo = laneSolo[0] || laneSolo[1] || laneSolo[2] || laneSolo[3];

    g.setColour (juce::Colour (0xff12151f));
    g.fillRoundedRectangle (bounds.getX() + 1, bounds.getY() + 1, bounds.getWidth() - 2, (float) kRulerH, 7.0f);
    g.setColour (kTextMuted);
    g.setFont (10.5f);
    g.drawText ("M / S", 4, 2, kHeaderW - 8, kRulerH - 2, juce::Justification::centredRight);

    const auto* pat = processor.getPattern();
    const double barPpq = pat ? (double) pat->sigNum * (4.0 / (double) pat->sigDen) : 4.0;

    const double endPpq = viewStartPpq + viewLengthPpq;
    for (double p = std::floor (viewStartPpq / barPpq) * barPpq; p <= endPpq; p += barPpq * 0.25)
    {
        if (p < viewStartPpq) continue;
        const float x = ppqToX (p);
        const bool isBar = std::abs (std::fmod (p, barPpq)) < 0.001;
        g.setColour (isBar ? juce::Colours::white.withAlpha (0.14f) : juce::Colours::white.withAlpha (0.04f));
        g.drawVerticalLine ((int) x, (float) kRulerH, bounds.getBottom() - 2.0f);
        if (isBar)
        {
            const int barNum = (int) std::round (p / barPpq) + 1;
            g.setColour (kTextMuted);
            g.drawText (juce::String (barNum), (int) x + 3, 2, 28, kRulerH - 4, juce::Justification::centredLeft);
        }
    }

    for (int i = 0; i < kNumLanes; ++i)
    {
        const float y = (float) kRulerH + (float) i * laneH;
        g.setColour (i % 2 == 0 ? juce::Colour (0xff191d29) : juce::Colour (0xff151923));
        g.fillRect ((float) kHeaderW, y, bounds.getWidth() - (float) kHeaderW - 1.0f, laneH);

        g.setColour (laneColour (i));
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (laneName (i), 8, (int) y, 34, (int) laneH, juce::Justification::centredLeft);

        g.setColour (kBorder.withAlpha (0.5f));
        g.drawHorizontalLine ((int) (y + laneH), 1.0f, bounds.getRight() - 1.0f);
    }

    if (pat == nullptr)
    {
        g.setColour (kTextMuted);
        g.setFont (13.0f);
        g.drawText (juce::String::fromUTF8 ("Carga un audio o genera un patrón con IA — Clic: agregar | Clic der.: borrar | Arrastrar vert.: velocidad"),
                    kHeaderW, kRulerH, getWidth() - kHeaderW, getHeight() - kRulerH, juce::Justification::centred);
        return;
    }

    for (const auto& h : pat->hits)
    {
        if (h.ppq < viewStartPpq || h.ppq > endPpq)
            continue;

        const int lane = laneForPiece (h.piece);
        const bool audible = anySolo ? laneSolo[(size_t) lane] : ! laneMute[(size_t) lane];
        const float x = ppqToX (h.ppq);
        const float yTop = (float) kRulerH + (float) lane * laneH;
        const float normVel = (float) h.vel / 127.0f;
        const float barH = std::max (5.0f, (laneH - 6.0f) * normVel);
        const float y = yTop + laneH - 3.0f - barH;

        g.setColour (laneColour (lane).withAlpha (audible ? (0.45f + 0.55f * normVel) : 0.14f));
        g.fillRoundedRectangle (x - 2.5f, y, 5.0f, barH, 2.0f);
    }
}

int EditableTimeline::findHitIndexAt (juce::Point<float> pos) const
{
    const auto* pat = processor.getPattern();
    if (pat == nullptr || pos.x < (float) kHeaderW || pos.y < (float) kRulerH)
        return -1;

    const int lane = yToLane (pos.y);
    int bestIdx = -1;
    float bestDist = 7.0f;

    for (int i = 0; i < (int) pat->hits.size(); ++i)
    {
        const auto& h = pat->hits[(size_t) i];
        if (laneForPiece (h.piece) != lane)
            continue;
        const float d = std::abs (ppqToX (h.ppq) - pos.x);
        if (d < bestDist)
        {
            bestDist = d;
            bestIdx = i;
        }
    }
    return bestIdx;
}

void EditableTimeline::commitPatternChange (std::unique_ptr<hd::Pattern> updated, const juce::String& status)
{
    if (! updated) return;

    std::sort (updated->hits.begin(), updated->hits.end(), [] (const hd::DrumEvent& a, const hd::DrumEvent& b)
    {
        return a.ppq < b.ppq;
    });

    updated->live.clear();
    updated->live.reserve (updated->hits.size() * 2);
    for (const auto& h : updated->hits)
    {
        updated->live.push_back ({ h.ppq, h.piece, h.vel, true });
        updated->live.push_back ({ std::min (updated->lengthPpq, h.ppq + (double) h.lenPpq), h.piece, 0, false });
    }
    std::sort (updated->live.begin(), updated->live.end(), [] (const hd::LiveEvent& a, const hd::LiveEvent& b)
    {
        if (a.ppq != b.ppq) return a.ppq < b.ppq;
        return (! a.on && b.on);
    });

    processor.applyExternalPattern (std::move (updated), status);
}

void EditableTimeline::mouseDown (const juce::MouseEvent& e)
{
    if (e.position.x < (float) kHeaderW || e.position.y < (float) kRulerH)
        return;

    const auto* pat = processor.getPattern();
    if (pat == nullptr)
        return;

    const int idx = findHitIndexAt (e.position);

    if (e.mods.isRightButtonDown())
    {
        if (idx >= 0)
        {
            auto copy = std::make_unique<hd::Pattern> (*pat);
            copy->hits.erase (copy->hits.begin() + idx);
            commitPatternChange (std::move (copy), "Golpe eliminado (" + juce::String ((int) pat->hits.size() - 1) + ")");
        }
        return;
    }

    if (idx >= 0)
    {
        dragHitIndex = idx;
        dragStartVel = (int) pat->hits[(size_t) idx].vel;
        dragStartY = e.position.y;
        dragPatternCopy = std::make_unique<hd::Pattern> (*pat);
        return;
    }

    const int lane = yToLane (e.position.y);
    const double rawPpq = xToPpq (e.position.x);
    const double snapPpq = std::max (0.0, std::round (rawPpq * 4.0) * 0.25);

    auto copy = std::make_unique<hd::Pattern> (*pat);
    hd::DrumEvent ev;
    ev.ppq = snapPpq;
    ev.lenPpq = 0.12f;
    ev.piece = (juce::uint8) defaultPieceForLane (lane);
    ev.vel = 100;
    copy->hits.push_back (ev);

    commitPatternChange (std::move (copy), "Golpe agregado en " + laneName (lane));
}

void EditableTimeline::mouseDrag (const juce::MouseEvent& e)
{
    if (dragHitIndex < 0 || ! dragPatternCopy)
        return;

    const int deltaVel = (int) std::round ((dragStartY - e.position.y) * 1.4f);
    dragPatternCopy->hits[(size_t) dragHitIndex].vel = (juce::uint8) juce::jlimit (1, 127, dragStartVel + deltaVel);
    repaint();
}

void EditableTimeline::mouseUp (const juce::MouseEvent&)
{
    if (dragHitIndex >= 0 && dragPatternCopy)
    {
        const int newVel = (int) dragPatternCopy->hits[(size_t) dragHitIndex].vel;
        commitPatternChange (std::move (dragPatternCopy), "Velocidad ajustada a " + juce::String (newVel));
    }
    dragHitIndex = -1;
}

void EditableTimeline::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const auto* pat = processor.getPattern();
    const double maxLen = pat ? std::max (16.0, pat->lengthPpq) : 64.0;
    if (std::abs (wheel.deltaY) > 0.001f)
    {
        const double factor = wheel.deltaY > 0 ? 0.85 : 1.18;
        viewLengthPpq = juce::jlimit (4.0, maxLen, viewLengthPpq * factor);
        viewStartPpq = juce::jlimit (0.0, std::max (0.0, maxLen - viewLengthPpq), viewStartPpq);
        repaint();
    }
}

//==============================================================================
HumanDrummaEditor::HumanDrummaEditor (HumanDrummaProcessor& p)
    : AudioProcessorEditor (&p), processor (p), timeline (p)
{
    setLookAndFeel (&studioLnf);
    setSize (920, 560);

    titleLabel.setText ("HumanDrumma", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    addAndMakeVisible (titleLabel);

    statusLabel.setColour (juce::Label::textColourId, kTextMuted);
    statusLabel.setFont (12.5f);
    addAndMakeVisible (statusLabel);

    for (auto* b : { &tabGrooveBtn, &tabMapBtn, &tabAiBtn })
    {
        b->setClickingTogglesState (false);
        addAndMakeVisible (*b);
    }
    tabGrooveBtn.onClick = [this] { setActiveTab (Tab::Groove); };
    tabMapBtn.onClick    = [this] { setActiveTab (Tab::MidiMap); };
    tabAiBtn.onClick     = [this] { setActiveTab (Tab::GeminiAI); };

    addAndMakeVisible (timeline);

    loadAudioBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Selecciona un audio", juce::File {}, "*.wav;*.mp3;*.flac;*.aiff");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f.existsAsFile())
                    processor.loadAudioFile (f);
            });
    };
    addAndMakeVisible (loadAudioBtn);

    newVarBtn.onClick = [this] { processor.newVariation(); };
    addAndMakeVisible (newVarBtn);

    audioNameLabel.setColour (juce::Label::textColourId, kTextMuted);
    audioNameLabel.setText ("Sin audio cargado", juce::dontSendNotification);
    addAndMakeVisible (audioNameLabel);

    styleLabel.setText ("Estilo", juce::dontSendNotification);
    meterLabel.setText (juce::String::fromUTF8 ("Compás"), juce::dontSendNotification);
    bpmLabel.setText ("BPM", juce::dontSendNotification);
    infoFooterLabel.setColour (juce::Label::textColourId, kTextMuted);
    for (auto* l : { &styleLabel, &meterLabel, &bpmLabel, &infoFooterLabel })
        addAndMakeVisible (*l);

    if (auto* st = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("style")))
        styleBox.addItemList (st->choices, 1);
    if (auto* mt = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("meter")))
        meterBox.addItemList (mt->choices, 1);
    addAndMakeVisible (styleBox);
    addAndMakeVisible (meterBox);

    bpmSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 22);
    bpmSlider.setNumDecimalPlacesToDisplay (1);
    addAndMakeVisible (bpmSlider);
    addAndMakeVisible (bpmAutoBtn);

    setupKnob (kickKnob,    kickLbl,    "KICK");
    setupKnob (snareKnob,   snareLbl,   "SNARE");
    setupKnob (cymKnob,     cymLbl,     "CYMBALS");
    setupKnob (fillsKnob,   fillsLbl,   "FILLS");
    setupKnob (followKnob,  followLbl,  "FOLLOW");
    setupKnob (swingKnob,   swingLbl,   "SWING");
    setupKnob (humVelKnob,  humVelLbl,  "HUM VEL");
    setupKnob (humTimeKnob, humTimeLbl, "HUM TIME");

    kickKnob.setNumDecimalPlacesToDisplay (0);
    snareKnob.setNumDecimalPlacesToDisplay (0);
    cymKnob.setNumDecimalPlacesToDisplay (0);
    fillsKnob.setNumDecimalPlacesToDisplay (0);
    followKnob.setNumDecimalPlacesToDisplay (0);
    swingKnob.setNumDecimalPlacesToDisplay (1);
    humVelKnob.setNumDecimalPlacesToDisplay (0);
    humTimeKnob.setNumDecimalPlacesToDisplay (0);

    dragMidiBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff274975));
    dragMidiBtn.onClick = [this]
    {
        auto tmp = processor.exportTempMidi();
        if (tmp.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ tmp.getFullPathName() }, false, this);
    };
    addAndMakeVisible (dragMidiBtn);

    exportMidiBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Guardar archivo MIDI",
                                                           juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                                                               .getChildFile (processor.suggestedMidiName()),
                                                           "*.mid");
        fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f != juce::File {})
                    processor.writeMidiFile (f.withFileExtension (".mid"));
            });
    };
    addAndMakeVisible (exportMidiBtn);

    startBarLbl.setText ("Inicio", juce::dontSendNotification);
    channelLbl.setText ("Canal", juce::dontSendNotification);
    addAndMakeVisible (startBarLbl);
    addAndMakeVisible (channelLbl);

    for (auto* s : { &startBarSlider, &channelSlider })
    {
        s->setSliderStyle (juce::Slider::IncDecButtons);
        s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 24);
        s->setNumDecimalPlacesToDisplay (0);
        addAndMakeVisible (*s);
    }

    swingAutoBtn.setButtonText ("Swing auto");
    addAndMakeVisible (swingAutoBtn);
    addAndMakeVisible (liveMidiBtn);

    kickAtt      = std::make_unique<SliderAtt> (processor.apvts, "kick", kickKnob);
    snareAtt     = std::make_unique<SliderAtt> (processor.apvts, "snare", snareKnob);
    cymAtt       = std::make_unique<SliderAtt> (processor.apvts, "cym", cymKnob);
    fillsAtt     = std::make_unique<SliderAtt> (processor.apvts, "fills", fillsKnob);
    followAtt    = std::make_unique<SliderAtt> (processor.apvts, "follow", followKnob);
    swingAtt     = std::make_unique<SliderAtt> (processor.apvts, "swing", swingKnob);
    humVelAtt    = std::make_unique<SliderAtt> (processor.apvts, "humVel", humVelKnob);
    humTimeAtt   = std::make_unique<SliderAtt> (processor.apvts, "humTime", humTimeKnob);
    bpmAtt       = std::make_unique<SliderAtt> (processor.apvts, "bpm", bpmSlider);
    startBarAtt  = std::make_unique<SliderAtt> (processor.apvts, "startBar", startBarSlider);
    channelAtt   = std::make_unique<SliderAtt> (processor.apvts, "channel", channelSlider);
    styleAtt     = std::make_unique<ComboAtt>  (processor.apvts, "style", styleBox);
    meterAtt     = std::make_unique<ComboAtt>  (processor.apvts, "meter", meterBox);
    swingAutoAtt = std::make_unique<ButtonAtt> (processor.apvts, "swingAuto", swingAutoBtn);
    liveMidiAtt  = std::make_unique<ButtonAtt> (processor.apvts, "live", liveMidiBtn);

    mapHintLabel.setText ("Ajusta la nota MIDI de cada pieza para que coincida con SoloDrum 2 (ej. Kick = 36, Snare = 38).",
                          juce::dontSendNotification);
    mapHintLabel.setColour (juce::Label::textColourId, kTextMuted);
    addChildComponent (mapHintLabel);

    auto map = processor.getDrumMap();
    for (int i = 0; i < hd::NumPieces; ++i)
    {
        mapPieceLabels[(size_t) i].setText ("Pieza " + juce::String (i + 1), juce::dontSendNotification);
        addChildComponent (mapPieceLabels[(size_t) i]);

        auto& ns = mapNoteSliders[(size_t) i];
        ns.setRange (0, 127, 1);
        ns.setValue ((double) map[(size_t) i], juce::dontSendNotification);
        ns.setSliderStyle (juce::Slider::IncDecButtons);
        ns.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 24);
        ns.setNumDecimalPlacesToDisplay (0);
        ns.onValueChange = [this, i]
        {
            auto m = processor.getDrumMap();
            m[(size_t) i] = (int) mapNoteSliders[(size_t) i].getValue();
            processor.setDrumMap (m);
        };
        addChildComponent (ns);

        auto& ab = mapAuditionBtns[(size_t) i];
        ab.setButtonText (juce::String::fromUTF8 ("▶"));
        ab.onClick = [this, i] { processor.auditionPiece (i); };
        addChildComponent (ab);
    }

    aiTitleLbl.setText (juce::String::fromUTF8 ("Asistente IA - Gemini"), juce::dontSendNotification);
    aiTitleLbl.setFont (juce::FontOptions (15.0f, juce::Font::bold));

    aiModelBox.addItem ("gemini-flash-latest", 1);
    aiModelBox.addItem ("gemini-flash-lite-latest", 2);
    aiModelBox.addItem ("gemini-2.5-flash", 3);
    aiModelBox.addItem ("gemini-2.5-pro", 4);
    aiModelBox.setEditableText (true);
    aiModelBox.setSelectedId (1, juce::dontSendNotification);

    aiKeyLbl.setText ("API Key de Gemini (se guarda en tu PC):", juce::dontSendNotification);
    aiPromptLbl.setText (juce::String::fromUTF8 ("Instrucción musical (estilo, vibra, fills, ghost notes):"), juce::dontSendNotification);
    aiResultLbl.setColour (juce::Label::textColourId, kAccentCyan);
    aiResultLbl.setText ("Listo para generar o humanizar.", juce::dontSendNotification);

    aiKeyEdit.setPasswordCharacter ('*');
    aiKeyEdit.setText (hd::GeminiClient::loadApiKey());
    aiKeyEdit.setTextToShowWhenEmpty ("Pega tu API Key de Google AI Studio...", kTextMuted);

    aiPromptEdit.setMultiLine (true);
    aiPromptEdit.setReturnKeyStartsNewLine (true);
    aiPromptEdit.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Ej: Indie rock tipo Arctic Monkeys, bombo firme, ghost notes suaves en tarola y fill en el compás 8."), kTextMuted);

    aiSaveKeyBtn.onClick = [this]
    {
        hd::GeminiClient::saveApiKey (aiKeyEdit.getText());
        aiResultLbl.setText ("API Key guardada localmente.", juce::dontSendNotification);
    };
    aiGenerateBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff275ea8));
    aiGenerateBtn.onClick = [this] { runGemini (false); };
    aiHumanizeBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff21785b));
    aiHumanizeBtn.onClick = [this] { runGemini (true); };

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &aiTitleLbl, &aiModelBox, &aiKeyLbl, &aiKeyEdit, &aiSaveKeyBtn,
             &aiPromptLbl, &aiPromptEdit, &aiGenerateBtn, &aiHumanizeBtn, &aiResultLbl })
        addChildComponent (*c);

    processor.addChangeListener (this);
    setActiveTab (Tab::Groove);
    updateStatusAndPattern();
}

HumanDrummaEditor::~HumanDrummaEditor()
{
    processor.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void HumanDrummaEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 20);
    s.setTextValueSuffix (suffix);
    addAndMakeVisible (s);

    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    l.setColour (juce::Label::textColourId, kTextMuted);
    addAndMakeVisible (l);
}

void HumanDrummaEditor::setActiveTab (Tab t)
{
    activeTab = t;
    tabGrooveBtn.setColour (juce::TextButton::buttonColourId, t == Tab::Groove   ? kAccentBlue : juce::Colour (0xff242938));
    tabMapBtn.setColour    (juce::TextButton::buttonColourId, t == Tab::MidiMap  ? kAccentBlue : juce::Colour (0xff242938));
    tabAiBtn.setColour     (juce::TextButton::buttonColourId, t == Tab::GeminiAI ? kAccentBlue : juce::Colour (0xff242938));

    const bool g = (t == Tab::Groove);
    const bool m = (t == Tab::MidiMap);
    const bool a = (t == Tab::GeminiAI);

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &loadAudioBtn, &newVarBtn, &audioNameLabel, &styleLabel, &meterLabel,
             &bpmLabel, &infoFooterLabel, &styleBox, &meterBox, &bpmSlider, &bpmAutoBtn,
             &kickKnob, &snareKnob, &cymKnob, &fillsKnob, &followKnob, &swingKnob, &humVelKnob, &humTimeKnob,
             &kickLbl, &snareLbl, &cymLbl, &fillsLbl, &followLbl, &swingLbl, &humVelLbl, &humTimeLbl,
             &dragMidiBtn, &exportMidiBtn, &startBarLbl, &channelLbl, &startBarSlider, &channelSlider,
             &swingAutoBtn, &liveMidiBtn })
        c->setVisible (g);

    bpmAutoBtn.setVisible (false);

    mapHintLabel.setVisible (m);
    for (int i = 0; i < hd::NumPieces; ++i)
    {
        mapPieceLabels[(size_t) i].setVisible (m);
        mapNoteSliders[(size_t) i].setVisible (m);
        mapAuditionBtns[(size_t) i].setVisible (m);
    }

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &aiTitleLbl, &aiModelBox, &aiKeyLbl, &aiKeyEdit, &aiSaveKeyBtn,
             &aiPromptLbl, &aiPromptEdit, &aiGenerateBtn, &aiHumanizeBtn, &aiResultLbl })
        c->setVisible (a);

    repaint();
}

void HumanDrummaEditor::runGemini (bool humanizeMode)
{
    if (aiBusy) return;
    aiBusy = true;
    aiGenerateBtn.setEnabled (false);
    aiHumanizeBtn.setEnabled (false);
    aiResultLbl.setText (juce::String::fromUTF8 (humanizeMode ? "Humanizando patrón con Gemini..." : "Generando patrón con IA..."),
                         juce::dontSendNotification);

    hd::GeminiClient::Request req;
    req.apiKey = aiKeyEdit.getText().trim();
    req.model = aiModelBox.getText().trim();
    req.userPrompt = aiPromptEdit.getText();
    req.analysis = processor.getGrid().get();
    req.currentPattern = processor.getPattern();
    req.humanizeMode = humanizeMode;

    hd::GeminiClient::saveApiKey (req.apiKey);

    juce::Component::SafePointer<HumanDrummaEditor> safeThis (this);
    hd::GeminiClient::generatePatternAsync (req, [safeThis] (bool ok, hd::Pattern pat, juce::String err)
    {
        if (! safeThis) return;
        safeThis->aiBusy = false;
        safeThis->aiGenerateBtn.setEnabled (true);
        safeThis->aiHumanizeBtn.setEnabled (true);

        if (! ok)
        {
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                    "Error de Gemini",
                                                    err);
            safeThis->aiResultLbl.setText ("Error: " + err.substring (0, 60), juce::dontSendNotification);
            return;
        }

        auto ptr = std::make_unique<hd::Pattern> (std::move (pat));
        const int count = (int) ptr->hits.size();
        safeThis->processor.applyExternalPattern (std::move (ptr), "IA: " + juce::String (count) + " golpes generados");
        safeThis->aiResultLbl.setText (juce::String::fromUTF8 ("¡Listo! Se aplicaron ") + juce::String (count) + " golpes al timeline.",
                                       juce::dontSendNotification);
    });
}

void HumanDrummaEditor::updateStatusAndPattern()
{
    statusLabel.setText (processor.getStatusText(), juce::dontSendNotification);
    const auto path = processor.getAudioPath();
    if (path.isNotEmpty())
        audioNameLabel.setText (juce::File (path).getFileName(), juce::dontSendNotification);

    if (const auto* p = processor.getPattern())
        infoFooterLabel.setText (juce::String (p->quarterBpm, 1) + " BPM  |  "
                                 + juce::String (p->sigNum) + "/" + juce::String (p->sigDen)
                                 + "  |  " + p->styleName, juce::dontSendNotification);

    timeline.repaint();
}

void HumanDrummaEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    updateStatusAndPattern();
}

bool HumanDrummaEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".mp3") || f.endsWithIgnoreCase (".flac"))
            return true;
    return false;
}

void HumanDrummaEditor::filesDropped (const juce::StringArray& files, int, int)
{
    for (const auto& f : files)
        if (juce::File (f).existsAsFile())
        {
            processor.loadAudioFile (juce::File (f));
            break;
        }
}

void HumanDrummaEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient bg (kBgTop, 0, 0, kBgBot, 0, (float) getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();

    if (activeTab == Tab::Groove)
    {
        drawPanel (g, { 16.0f, 250.0f, 254.0f, 294.0f });
        drawPanel (g, { 282.0f, 250.0f, 434.0f, 294.0f });
        drawPanel (g, { 728.0f, 250.0f, 176.0f, 294.0f });
    }
    else
    {
        drawPanel (g, { 16.0f, 250.0f, 888.0f, 294.0f });
    }
}

void HumanDrummaEditor::resized()
{
    titleLabel.setBounds (18, 12, 180, 32);
    tabGrooveBtn.setBounds (200, 14, 92, 30);
    tabMapBtn.setBounds    (298, 14, 96, 30);
    tabAiBtn.setBounds     (400, 14, 114, 30);
    statusLabel.setBounds  (526, 16, 380, 26);

    timeline.setBounds (16, 56, 888, 182);

    audioNameLabel.setBounds (28, 262, 230, 22);
    loadAudioBtn.setBounds   (28, 288, 230, 32);
    newVarBtn.setBounds      (28, 328, 230, 32);
    styleLabel.setBounds     (28, 376, 62, 24);
    styleBox.setBounds       (92, 376, 166, 26);
    meterLabel.setBounds     (28, 412, 62, 24);
    meterBox.setBounds       (92, 412, 166, 26);
    bpmLabel.setBounds       (28, 448, 42, 24);
    bpmSlider.setBounds      (70, 448, 188, 24);
    infoFooterLabel.setBounds (28, 504, 230, 24);

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y)
    {
        l.setBounds (x, y, 92, 18);
        s.setBounds (x + 2, y + 18, 88, 102);
    };
    const int kx0 = 304;
    placeKnob (kickKnob,    kickLbl,    kx0 + 0,   270);
    placeKnob (snareKnob,   snareLbl,   kx0 + 100, 270);
    placeKnob (cymKnob,     cymLbl,     kx0 + 200, 270);
    placeKnob (fillsKnob,   fillsLbl,   kx0 + 300, 270);
    placeKnob (followKnob,  followLbl,  kx0 + 0,   406);
    placeKnob (swingKnob,   swingLbl,   kx0 + 100, 406);
    placeKnob (humVelKnob,  humVelLbl,  kx0 + 200, 406);
    placeKnob (humTimeKnob, humTimeLbl, kx0 + 300, 406);

    dragMidiBtn.setBounds   (740, 266, 152, 48);
    exportMidiBtn.setBounds (740, 326, 152, 32);
    startBarLbl.setBounds   (740, 376, 48, 24);
    startBarSlider.setBounds (792, 376, 100, 24);
    channelLbl.setBounds    (740, 412, 48, 24);
    channelSlider.setBounds (792, 412, 100, 24);
    swingAutoBtn.setBounds  (740, 456, 140, 24);
    liveMidiBtn.setBounds   (740, 488, 150, 24);

    mapHintLabel.setBounds (32, 262, 850, 24);
    const int cols = 4;
    for (int i = 0; i < hd::NumPieces; ++i)
    {
        const int col = i % cols;
        const int row = i / cols;
        const int x = 32 + col * 214;
        const int y = 300 + row * 48;
        mapPieceLabels[(size_t) i].setBounds (x, y, 68, 24);
        mapNoteSliders[(size_t) i].setBounds (x + 70, y, 96, 24);
        mapAuditionBtns[(size_t) i].setBounds (x + 170, y, 30, 24);
    }

    aiTitleLbl.setBounds    (34, 266, 220, 26);
    aiModelBox.setBounds    (264, 266, 230, 26);
    aiKeyLbl.setBounds      (34, 302, 280, 22);
    aiKeyEdit.setBounds     (34, 326, 690, 28);
    aiSaveKeyBtn.setBounds  (736, 326, 148, 28);
    aiPromptLbl.setBounds   (34, 368, 450, 22);
    aiPromptEdit.setBounds  (34, 392, 850, 82);
    aiGenerateBtn.setBounds (34, 488, 220, 36);
    aiHumanizeBtn.setBounds (266, 488, 220, 36);
    aiResultLbl.setBounds   (500, 494, 384, 24);
}
