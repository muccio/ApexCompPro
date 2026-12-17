#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "ApexLookAndFeel.h"

namespace apex
{

class RotaryKnob : public juce::Component
{
public:
    RotaryKnob(juce::AudioProcessorValueTreeState& apvts,
               const juce::String& paramId,
               const juce::String& title,
               const juce::String& suffix = "",
               juce::Colour accent = Palette::accentCyan)
        : unitSuffix(suffix)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
        slider.setDoubleClickReturnValue(true, apvts.getParameter(paramId)->convertFrom0to1(
                                                    apvts.getParameter(paramId)->getDefaultValue()));
        addAndMakeVisible(slider);

        titleLabel.setText(title, juce::dontSendNotification);
        titleLabel.setJustificationType(juce::Justification::centred);
        titleLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, Palette::textMuted);
        addAndMakeVisible(titleLabel);

        valueLabel.setJustificationType(juce::Justification::centred);
        valueLabel.setFont(juce::FontOptions(11.0f));
        valueLabel.setColour(juce::Label::textColourId, Palette::textPrimary);
        addAndMakeVisible(valueLabel);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);

        slider.onValueChange = [this] { updateValueText(); };
        updateValueText();
    }

    void resized() override
    {
        auto b = getLocalBounds();
        titleLabel.setBounds(b.removeFromTop(15));
        valueLabel.setBounds(b.removeFromBottom(15));
        slider.setBounds(b);
    }

private:
    void updateValueText()
    {
        const double v = slider.getValue();
        juce::String text;
        if (unitSuffix == ":1")
            text = (v >= 95.0) ? "INF:1" : (juce::String(v, 1) + ":1");
        else if (unitSuffix == "Hz" && v >= 1000.0)
            text = juce::String(v * 0.001, 2) + " kHz";
        else if (std::abs(v) >= 100.0)
            text = juce::String(v, 0) + (unitSuffix.isEmpty() ? "" : " " + unitSuffix);
        else
            text = juce::String(v, 1) + (unitSuffix.isEmpty() ? "" : " " + unitSuffix);

        valueLabel.setText(text, juce::dontSendNotification);
    }

    juce::Slider slider;
    juce::Label titleLabel;
    juce::Label valueLabel;
    juce::String unitSuffix;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

} // namespace apex
