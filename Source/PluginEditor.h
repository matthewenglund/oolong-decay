#pragma once

#include "PluginProcessor.h"
#include "Faders.h"

// Compact combo boxes (the stock arrow area is too wide for the narrow cells) and faders
class OolongDecayLook : public juce::LookAndFeel_V4
{
public:
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float, float,
                           juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        FaderDrawing::draw (g, x, y, width, height, sliderPos, slider);
    }
    int getSliderThumbRadius (juce::Slider&) override { return FaderDrawing::thumbRadius; }
    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* label = juce::LookAndFeel_V4::createSliderTextBox (slider);
        label->setFont (juce::FontOptions (13.0f));
        return label;
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (13.0f); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions (14.0f); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (2, 1, box.getWidth() - 16, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (bounds, 4.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);
        juce::Path arrow;
        const float x = (float) width - 11.0f, y = (float) height * 0.5f;
        arrow.addTriangle (x - 4.0f, y - 2.0f, x + 4.0f, y - 2.0f, x, y + 3.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }
};

// Fixed-size panel holding every control. The editor scales it as a whole,
// so zoom and window resizing keep the layout identical at any size.
class OolongDecayCanvas : public juce::Component
{
public:
    static constexpr int width = 1200, height = 708;

    explicit OolongDecayCanvas (OolongDecayProcessor&);
    ~OolongDecayCanvas() override;

    void paint (juce::Graphics&) override;
    void setSeqStep (int step);

    juce::ComboBox presetBox, zoomBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

private:
    // Layout helpers: a titled panel, a column of "label | control" rows, and a row of vertical faders
    juce::Rectangle<int> addSection (const juce::String& title, juce::Rectangle<int> area);
    void addRows (juce::Rectangle<int> area, const juce::StringArray& controls, int labelWidth);
    void addFaders (juce::Rectangle<int> area, const juce::StringArray& controls);
    juce::Component* addControl (const juce::String& id, const juce::String& label, juce::Rectangle<int> area,
                                 bool vertical, int labelWidth);

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    OolongDecayProcessor& proc;
    OolongDecayLook lnf;

    std::vector<std::pair<juce::String, juce::Rectangle<int>>> sectionAreas;
    juce::OwnedArray<juce::Component> controls;
    juce::OwnedArray<juce::Label> labels;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<ComboAttachment>> comboAttachments;
    std::array<juce::Component*, OolongDecayProcessor::numSeqSteps> seqControls {};
    int seqStep = -1;
};

class OolongDecayEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit OolongDecayEditor (OolongDecayProcessor&);
    ~OolongDecayEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setScale (float scale);

    OolongDecayProcessor& proc;
    OolongDecayCanvas canvas;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OolongDecayEditor)
};
