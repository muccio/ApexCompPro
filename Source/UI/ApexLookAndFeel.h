#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace apex
{

namespace Palette
{
    inline const juce::Colour bgDark       = juce::Colour(0xff0d1016);
    inline const juce::Colour panelBg      = juce::Colour(0xff151a24);
    inline const juce::Colour panelBorder  = juce::Colour(0xff252e40);
    inline const juce::Colour headerBg     = juce::Colour(0xff11151e);
    inline const juce::Colour textPrimary  = juce::Colour(0xffe8eef7);
    inline const juce::Colour textMuted    = juce::Colour(0xff8c9ab2);
    inline const juce::Colour accentCyan   = juce::Colour(0xff26d0ce);
    inline const juce::Colour accentAmber  = juce::Colour(0xfff5a623);
    inline const juce::Colour accentCoral  = juce::Colour(0xffff5263);
    inline const juce::Colour accentGreen  = juce::Colour(0xff2ee59d);
    inline const juce::Colour accentViolet = juce::Colour(0xff9b72ff);
    inline const juce::Colour trackDark    = juce::Colour(0xff222a3a);
}

class ApexLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ApexLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, Palette::bgDark);
        setColour(juce::Label::textColourId, Palette::textPrimary);
        setColour(juce::ComboBox::backgroundColourId, Palette::trackDark);
        setColour(juce::ComboBox::outlineColourId, Palette::panelBorder);
        setColour(juce::ComboBox::textColourId, Palette::textPrimary);
        setColour(juce::ComboBox::arrowColourId, Palette::accentCyan);
        setColour(juce::PopupMenu::backgroundColourId, Palette::panelBg);
        setColour(juce::PopupMenu::textColourId, Palette::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::accentCyan.withAlpha(0.25f));
        setColour(juce::TextButton::buttonColourId, Palette::trackDark);
        setColour(juce::TextButton::buttonOnColourId, Palette::accentCyan);
        setColour(juce::TextButton::textColourOffId, Palette::textMuted);
        setColour(juce::TextButton::textColourOnId, Palette::bgDark);
        setColour(juce::ToggleButton::textColourId, Palette::textPrimary);
        setColour(juce::ToggleButton::tickColourId, Palette::accentCyan);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const auto activeCol = accent.isTransparent() ? Palette::accentCyan : accent;

        // Background track arc
        const float arcRadius = radius - 3.0f;
        const float lineW = 3.2f;
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(Palette::trackDark);
        g.strokePath(bgArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(activeCol);
        g.strokePath(valArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Inner metallic dial body
        const float bodyR = radius - 8.5f;
        if (bodyR > 4.0f)
        {
            juce::ColourGradient grad(juce::Colour(0xff232b3b), cx, cy - bodyR,
                                      juce::Colour(0xff12161f), cx, cy + bodyR, false);
            g.setGradientFill(grad);
            g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

            g.setColour(Palette::panelBorder);
            g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

            // Indicator pointer
            juce::Path pointer;
            const float pLen = bodyR * 0.72f;
            pointer.addRoundedRectangle(-1.25f, -pLen, 2.5f, pLen * 0.55f, 1.0f);
            pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
            g.setColour(activeCol);
            g.fillPath(pointer);
        }
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        auto col = backgroundColour;
        if (shouldDrawButtonAsDown) col = col.brighter(0.15f);
        else if (shouldDrawButtonAsHighlighted) col = col.brighter(0.08f);

        g.setColour(col);
        g.fillRoundedRectangle(bounds, 5.0f);

        g.setColour(button.getToggleState() ? col.brighter(0.25f) : Palette::panelBorder);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    }
};

} // namespace apex
