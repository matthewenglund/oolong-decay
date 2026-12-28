#include "PluginEditor.h"

namespace
{
    constexpr int margin = 12;
    constexpr int gap = 8;
    constexpr int rowHeight = 26;
    constexpr int rowGap = 2;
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
    lnf.setColour (juce::Slider::thumbColourId, juce::Colour (0xffeeeeee));
    lnf.setColour (juce::Slider::trackColourId, accent);
    lnf.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff3a3d45));
    lnf.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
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

    // Three bands of panels. Most controls are "label | slider | value" rows;
    // the envelopes and sequencer steps are vertical faders.
    const int top = 52;
    const int bandA = titleHeight + 8 * (rowHeight + rowGap) + 6;
    const int bandB = titleHeight + 7 * (rowHeight + rowGap) + 6;
    const int bandC = titleHeight + 4 * (rowHeight + rowGap) + 6;
    const int full = width - 2 * margin;

    {
        const int w = (full - 3 * gap) / 4;
        juce::Rectangle<int> band (margin, top, full, bandA);
        addRows (addSection ("OSC 1", band.removeFromLeft (w)),
                 { "o1Wave|Wave", "o1Oct|Octave", "o1Level|Level", "o1Pw|Pulse Width", "subOct|Sub", "subLevel|Sub Level", "noise|Noise" }, 78);
        band.removeFromLeft (gap);
        addRows (addSection ("OSC 2", band.removeFromLeft (w)),
                 { "o2Wave|Wave", "o2Oct|Octave", "o2Semi|Semi", "o2Detune|Detune", "o2Level|Level", "o2Pw|Pulse Width",
                   "sync|Sync", "xmod|Cross Mod" }, 78);
        band.removeFromLeft (gap);
        addRows (addSection ("FILTER", band.removeFromLeft (w)),
                 { "cutoff|Cutoff", "reso|Resonance", "drive|Drive", "fEnvAmt|Env Amount", "keyTrack|Key Track" }, 78);
        band.removeFromLeft (gap);
        addRows (addSection ("VOICE", band), { "mode|Mode", "voices|Voices", "glide|Glide", "bend|Bend", "velSens|Velocity", "volume|Volume" }, 78);
    }

    {
        juce::Rectangle<int> band (margin, top + bandA + gap, full, bandB);
        addFaders (addSection ("FILTER ENV", band.removeFromLeft (190)), { "fA|A", "fD|D", "fS|S", "fR|R" });
        band.removeFromLeft (gap);
        addFaders (addSection ("AMP ENV", band.removeFromLeft (190)), { "aA|A", "aD|D", "aS|S", "aR|R" });
        band.removeFromLeft (gap);
        addRows (addSection ("LFO", band.removeFromLeft (270)),
                 { "lfoWave|Wave", "lfoRate|Rate", "lfoSync|Tempo Sync", "lfoDiv|Division", "lfoPitch|> Pitch", "lfoCutoff|> Cutoff", "lfoPwm|> PWM" }, 78);
        band.removeFromLeft (gap);
        auto seq = addSection ("SEQUENCER", band);
        addRows (seq.removeFromLeft (230), { "seqOn|Sequencer", "seqDiv|Division", "seqSteps|Steps", "seqGate|Gate" }, 72);
        seq.removeFromLeft (8);
        addFaders (seq, { "seq1|1", "seq2|2", "seq3|3", "seq4|4", "seq5|5", "seq6|6", "seq7|7", "seq8|8" });
    }

    {
        const int w = (full - 4 * gap) / 5;
        juce::Rectangle<int> band (margin, top + bandA + bandB + 2 * gap, full, bandC);
        addRows (addSection ("DRIVE", band.removeFromLeft (w)), { "distDrive|Drive", "distMix|Mix" }, 52);
        band.removeFromLeft (gap);
        addRows (addSection ("PHASER", band.removeFromLeft (w)), { "phRate|Rate", "phDepth|Depth", "phMix|Mix" }, 52);
        band.removeFromLeft (gap);
        addRows (addSection ("CHORUS / FLANGER", band.removeFromLeft (w)), { "chMode|Mode", "chRate|Rate", "chDepth|Depth", "chMix|Mix" }, 52);
        band.removeFromLeft (gap);
        addRows (addSection ("ECHO", band.removeFromLeft (w)), { "dlyTime|Time", "dlyFb|Feedback", "dlyMix|Mix" }, 62);
        band.removeFromLeft (gap);
        addRows (addSection ("REVERB", band), { "revSize|Size", "revMix|Mix" }, 52);
    }

    setSize (width, height);
}

OolongDecayCanvas::~OolongDecayCanvas()
{
    setLookAndFeel (nullptr);
}

juce::Rectangle<int> OolongDecayCanvas::addSection (const juce::String& title, juce::Rectangle<int> area)
{
    sectionAreas.emplace_back (title, area);
    return area.withTrimmedTop (titleHeight).reduced (8, 0).withTrimmedBottom (6);
}

void OolongDecayCanvas::addRows (juce::Rectangle<int> area, const juce::StringArray& ids, int labelWidth)
{
    for (const auto& spec : ids)
    {
        auto row = area.removeFromTop (rowHeight);
        area.removeFromTop (rowGap);
        addControl (spec.upToFirstOccurrenceOf ("|", false, false), spec.fromFirstOccurrenceOf ("|", false, false),
                    row, false, labelWidth);
    }
}

void OolongDecayCanvas::addFaders (juce::Rectangle<int> area, const juce::StringArray& ids)
{
    const int w = area.getWidth() / ids.size();
    for (const auto& spec : ids)
    {
        const auto id = spec.upToFirstOccurrenceOf ("|", false, false);
        auto* control = addControl (id, spec.fromFirstOccurrenceOf ("|", false, false), area.removeFromLeft (w), true, 0);

        if (id.startsWith ("seq") && id.substring (3).containsOnly ("0123456789"))
            seqControls[(size_t) (id.getTrailingIntValue() - 1)] = control;
    }
}

juce::Component* OolongDecayCanvas::addControl (const juce::String& id, const juce::String& labelText, juce::Rectangle<int> area,
                                                bool vertical, int labelWidth)
{
    auto* param = proc.apvts.getParameter (id);
    jassert (param != nullptr);
    if (param == nullptr)
        return nullptr;

    auto* label = labels.add (new juce::Label ({}, labelText));
    label->setFont (juce::FontOptions (13.0f));
    label->setJustificationType (vertical ? juce::Justification::centred : juce::Justification::centredLeft);
    label->setBounds (vertical ? area.removeFromTop (18) : area.removeFromLeft (labelWidth));
    addAndMakeVisible (label);

    juce::Component* control = nullptr;

    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
    {
        auto* box = new juce::ComboBox();
        box->addItemList (choice->choices, 1);
        comboAttachments.push_back (std::make_unique<ComboAttachment> (proc.apvts, id, *box));
        box->setBounds (area.withSizeKeepingCentre (area.getWidth(), 24));
        control = box;
    }
    else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
    {
        auto* button = new juce::TextButton ("On");
        button->setClickingTogglesState (true);
        buttonAttachments.push_back (std::make_unique<ButtonAttachment> (proc.apvts, id, *button));
        button->setBounds (area.withSizeKeepingCentre (area.getWidth(), 24).withWidth (56));
        control = button;
    }
    else
    {
        auto* fader = new FaderSlider (vertical);
        if (vertical)
            fader->setTextBoxStyle (juce::Slider::TextBoxBelow, false, area.getWidth(), 18);
        else
            fader->setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 22);
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (proc.apvts, id, *fader));
        fader->setupFrom (*param);
        fader->setBounds (area);
        control = fader;
    }

    controls.add (control);
    addAndMakeVisible (control);
    return control;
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
        g.fillRoundedRectangle (seqControls[(size_t) seqStep]->getBounds().withTrimmedTop (-18).expanded (1, 2).toFloat(), 5.0f);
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
