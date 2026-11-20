#include "PluginEditor.h"

namespace
{
    constexpr int margin = 12;
    constexpr int gap = 8;
    constexpr int cellHeight = 96;
    constexpr int titleHeight = 26;
    constexpr float zoomLevels[] = { 0.75f, 1.0f, 1.25f, 1.5f, 2.0f };

    const juce::Colour background { 0xff17181c };
    const juce::Colour panel { 0xff25272d };
    const juce::Colour accent { 0xffe8b04a };
    const juce::Colour text { 0xffd8d8d8 };
}

//==============================================================================

OolongDecayCanvas::OolongDecayCanvas (OolongDecayProcessor& p) : proc (p)
{
    lnf.setColour (juce::Slider::rotarySliderFillColourId, accent);
    lnf.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3d45));
    lnf.setColour (juce::Slider::thumbColourId, accent.brighter (0.3f));
    lnf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    lnf.setColour (juce::Slider::textBoxTextColourId, text);
    lnf.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1d1f24));
    lnf.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a3d45));
    lnf.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff33363e));
    lnf.setColour (juce::TextButton::buttonOnColourId, accent);
    lnf.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    lnf.setColour (juce::Label::textColourId, text);
    lnf.setColour (juce::ComboBox::arrowColourId, accent);
    lnf.setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1d1f24));
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
    lnf.setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
    setLookAndFeel (&lnf);

    // Top bar
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setBounds (390, 12, 260, 28);
    prevButton.setBounds (358, 12, 28, 28);
    nextButton.setBounds (654, 12, 28, 28);
    for (int i = 0; i < (int) std::size (zoomLevels); ++i)
        zoomBox.addItem (juce::String (juce::roundToInt (zoomLevels[i] * 100.0f)) + "%", i + 1);
    zoomBox.setBounds (width - margin - 90, 12, 90, 28);
    for (auto* c : { (juce::Component*) &presetBox, (juce::Component*) &prevButton, (juce::Component*) &nextButton, (juce::Component*) &zoomBox })
        addAndMakeVisible (c);

    const int row1 = 52;
    const int row2 = row1 + 2 * cellHeight + titleHeight + 4 + gap;
    const int row3 = row2 + 2 * cellHeight + titleHeight + 4 + gap;

    addRow (row1, 2, {
        { "OSC 1", 3, { "o1Wave|Wave", "o1Oct|Octave", "o1Level|Level", "o1Pw|Pulse Width", "subOct|Sub", "subLevel|Sub Level" } },
        { "OSC 2", 5, { "o2Wave|Wave", "o2Oct|Octave", "o2Semi|Semi", "o2Detune|Detune", "o2Level|Level",
                        "o2Pw|Pulse Width", "sync|Sync", "xmod|Cross Mod", "noise|Noise", "" } },
        { "FILTER", 3, { "cutoff|Cutoff", "reso|Resonance", "drive|Drive", "fEnvAmt|Env Amount", "keyTrack|Key Track" } },
        { "VOICE", 3, { "mode|Mode", "voices|Voices", "glide|Glide", "bend|Bend", "velSens|Velocity", "volume|Volume" } } });

    addRow (row2, 2, {
        { "FILTER ENV", 2, { "fA|Attack", "fD|Decay", "fS|Sustain", "fR|Release" } },
        { "AMP ENV", 2, { "aA|Attack", "aD|Decay", "aS|Sustain", "aR|Release" } },
        { "LFO", 4, { "lfoWave|Wave", "lfoRate|Rate", "lfoSync|Sync", "lfoDiv|Division", "lfoPitch|> Pitch", "lfoCutoff|> Cutoff", "lfoPwm|> PWM", "" } },
        { "SEQUENCER", 8, { "seqOn|Seq", "seqDiv|Division", "seqSteps|Steps", "seqGate|Gate", "", "", "", "",
                            "seq1|1", "seq2|2", "seq3|3", "seq4|4", "seq5|5", "seq6|6", "seq7|7", "seq8|8" } } });

    addRow (row3, 1, {
        { "DRIVE", 2, { "distDrive|Drive", "distMix|Mix" } },
        { "PHASER", 3, { "phRate|Rate", "phDepth|Depth", "phMix|Mix" } },
        { "CHORUS / FLANGER", 4, { "chMode|Mode", "chRate|Rate", "chDepth|Depth", "chMix|Mix" } },
        { "ECHO", 3, { "dlyTime|Time", "dlyFb|Feedback", "dlyMix|Mix" } },
        { "REVERB", 2, { "revSize|Size", "revMix|Mix" } } });

    setSize (width, height);
}

OolongDecayCanvas::~OolongDecayCanvas()
{
    setLookAndFeel (nullptr);
}

void OolongDecayCanvas::addRow (int y, int rows, const std::vector<SectionSpec>& sections)
{
    // Sections share the row width in proportion to their column counts
    int totalCols = 0;
    for (const auto& s : sections)
        totalCols += s.cols;
    const float colWidth = (float) (width - 2 * margin - gap * ((int) sections.size() - 1)) / (float) totalCols;

    float x = (float) margin;
    for (const auto& s : sections)
    {
        const int w = juce::roundToInt (colWidth * (float) s.cols);
        const juce::Rectangle<int> area ((int) x, y, w, rows * cellHeight + titleHeight + 4);
        sectionAreas.emplace_back (s.title, area);

        const int cellWidth = (w - 8) / s.cols;
        for (int i = 0; i < s.controls.size(); ++i)
        {
            if (s.controls[i].isEmpty())
                continue;
            const auto cell = juce::Rectangle<int> (area.getX() + 4 + (i % s.cols) * cellWidth,
                                                    area.getY() + titleHeight + (i / s.cols) * cellHeight,
                                                    cellWidth, cellHeight);
            addControl (s.controls[i].upToFirstOccurrenceOf ("|", false, false),
                        s.controls[i].fromFirstOccurrenceOf ("|", false, false), cell);
        }
        x += (float) w + gap;
    }
}

void OolongDecayCanvas::addControl (const juce::String& id, const juce::String& labelText, juce::Rectangle<int> cell)
{
    auto* param = proc.apvts.getParameter (id);
    jassert (param != nullptr);
    if (param == nullptr)
        return;

    auto addLabel = [&] (juce::Rectangle<int> area)
    {
        auto* label = labels.add (new juce::Label ({}, labelText));
        label->setJustificationType (juce::Justification::centred);
        label->setFont (juce::FontOptions (12.0f));
        label->setBounds (area);
        addAndMakeVisible (label);
    };

    juce::Component* control = nullptr;

    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
    {
        auto* box = new juce::ComboBox();
        box->addItemList (choice->choices, 1);
        comboAttachments.push_back (std::make_unique<ComboAttachment> (proc.apvts, id, *box));
        addLabel (cell.removeFromTop (18));
        box->setBounds (cell.reduced (4, 0).withSizeKeepingCentre (cell.getWidth() - 8, 26).withY (cell.getY() + 14));
        control = box;
    }
    else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
    {
        auto* button = new juce::TextButton (labelText);
        button->setClickingTogglesState (true);
        buttonAttachments.push_back (std::make_unique<ButtonAttachment> (proc.apvts, id, *button));
        button->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 12, 28).withY (cell.getY() + 32));
        control = button;
    }
    else
    {
        auto* knob = new juce::Slider (juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow);
        knob->setTextBoxStyle (juce::Slider::TextBoxBelow, false, cell.getWidth() - 4, 16);
        knob->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (proc.apvts, id, *knob));
        addLabel (cell.removeFromTop (16));
        knob->setBounds (cell.reduced (2, 2));
        control = knob;
    }

    controls.add (control);
    addAndMakeVisible (control);

    if (id.startsWith ("seq") && id.getTrailingIntValue() >= 1 && id.substring (3).containsOnly ("0123456789"))
        seqControls[(size_t) (id.getTrailingIntValue() - 1)] = control;
}

void OolongDecayCanvas::setSeqStep (int step)
{
    if (step != seqStep)
    {
        seqStep = step;
        repaint();
    }
}

void OolongDecayCanvas::paint (juce::Graphics& g)
{
    g.fillAll (background);

    g.setColour (accent);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("OOLONG DECAY", margin, 10, 270, 32, juce::Justification::centredLeft);
    g.setColour (text.withAlpha (0.6f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("PRESET", 290, 12, 62, 28, juce::Justification::centredRight);
    g.drawText ("ZOOM", width - margin - 150, 12, 54, 28, juce::Justification::centredRight);

    for (const auto& [title, area] : sectionAreas)
    {
        g.setColour (panel);
        g.fillRoundedRectangle (area.toFloat(), 6.0f);
        g.setColour (accent.withAlpha (0.85f));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (title, area.getX() + 10, area.getY() + 4, area.getWidth() - 20, 18, juce::Justification::centredLeft);
    }

    if (juce::isPositiveAndBelow (seqStep, (int) seqControls.size()) && seqControls[(size_t) seqStep] != nullptr)
    {
        g.setColour (accent.withAlpha (0.25f));
        g.fillRoundedRectangle (seqControls[(size_t) seqStep]->getBounds().expanded (2, 20).withTrimmedBottom (18).toFloat(), 5.0f);
    }
}

//==============================================================================

OolongDecayEditor::OolongDecayEditor (OolongDecayProcessor& p)
    : AudioProcessorEditor (&p), proc (p), canvas (p)
{
    // Read the saved zoom first: setting resize limits below triggers resized(), which overwrites it
    const auto savedScale = (float) (double) proc.apvts.state.getProperty ("uiScale", 1.0);
    addAndMakeVisible (canvas);

    canvas.presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    canvas.presetBox.onChange = [this]
    {
        const int index = canvas.presetBox.getSelectedId() - 1;
        if (index >= 0 && index != proc.getCurrentProgram())
            proc.setCurrentProgram (index);
    };
    auto step = [this] (int delta)
    {
        const int n = proc.getNumPrograms();
        proc.setCurrentProgram ((proc.getCurrentProgram() + delta + n) % n);
        canvas.presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    };
    canvas.prevButton.onClick = [step] { step (-1); };
    canvas.nextButton.onClick = [step] { step (1); };
    canvas.zoomBox.onChange = [this]
    {
        const int index = canvas.zoomBox.getSelectedId() - 1;
        if (juce::isPositiveAndBelow (index, (int) std::size (zoomLevels)))
            setScale (zoomLevels[index]);
    };

    setResizable (true, true);
    setResizeLimits (OolongDecayCanvas::width / 2, OolongDecayCanvas::height / 2,
                     OolongDecayCanvas::width * 5 / 2, OolongDecayCanvas::height * 5 / 2);
    getConstrainer()->setFixedAspectRatio ((double) OolongDecayCanvas::width / OolongDecayCanvas::height);

    setScale (savedScale);
    startTimerHz (30);
}

void OolongDecayEditor::setScale (float scale)
{
    scale = juce::jlimit (0.5f, 2.5f, scale);
    setSize (juce::roundToInt (OolongDecayCanvas::width * scale), juce::roundToInt (OolongDecayCanvas::height * scale));
}

void OolongDecayEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
}

void OolongDecayEditor::resized()
{
    const float scale = (float) getWidth() / (float) OolongDecayCanvas::width;
    canvas.setBounds (0, 0, OolongDecayCanvas::width, OolongDecayCanvas::height);
    canvas.setTransform (juce::AffineTransform::scale (scale));
    proc.apvts.state.setProperty ("uiScale", scale, nullptr);

    int zoomId = 0;
    for (int i = 0; i < (int) std::size (zoomLevels); ++i)
        if (std::abs (zoomLevels[i] - scale) < 0.01f)
            zoomId = i + 1;
    canvas.zoomBox.setSelectedId (zoomId, juce::dontSendNotification);
}

void OolongDecayEditor::timerCallback()
{
    canvas.setSeqStep (proc.seqStepUi.load (std::memory_order_relaxed));
    if (canvas.presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        canvas.presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}
