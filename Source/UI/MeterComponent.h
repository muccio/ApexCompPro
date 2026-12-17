#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "ApexLookAndFeel.h"

namespace apex
{

/**
 * Precision Vertical Meter (IN / GR / OUT) with Peak, RMS, Peak-Hold, and dB Readout.
 */
class MeterComponent : public juce::Component
{
public:
    enum class Kind { Level, GainReduction };

    MeterComponent(const juce::String& lbl, Kind k) : label(lbl), kind(k) {}

    void setValues(float peakDb, float rmsDb = -96.0f)
    {
        // Smooth visual ballistics
        if (kind == Kind::Level)
        {
            dispPeak = (peakDb > dispPeak) ? peakDb : (dispPeak * 0.86f + peakDb * 0.14f);
            dispRms  = dispRms * 0.82f + rmsDb * 0.18f;
            if (dispPeak > peakHold) { peakHold = dispPeak; holdFrames = 35; }
            else if (--holdFrames <= 0) { peakHold = std::max(dispPeak, peakHold - 0.5f); }
        }
        else
        {
            dispPeak = (std::abs(peakDb) > std::abs(dispPeak)) ? peakDb : (dispPeak * 0.85f + peakDb * 0.15f);
            if (std::abs(dispPeak) > std::abs(peakHold)) { peakHold = dispPeak; holdFrames = 35; }
            else if (--holdFrames <= 0) { peakHold *= 0.92f; }
        }
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        auto top = b.removeFromTop(16.0f);
        auto bot = b.removeFromBottom(16.0f);
        auto bar = b.reduced(6.0f, 2.0f);

        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.setColour(Palette::textMuted);
        g.drawText(label, top, juce::Justification::centred);

        g.setColour(juce::Colour(0xff0b0e14));
        g.fillRoundedRectangle(bar, 4.0f);
        g.setColour(Palette::panelBorder);
        g.drawRoundedRectangle(bar, 4.0f, 1.0f);

        auto inner = bar.reduced(2.0f);

        if (kind == Kind::Level)
        {
            const float normPk  = std::clamp((dispPeak + 60.0f) / 60.0f, 0.0f, 1.0f);
            const float normRms = std::clamp((dispRms + 60.0f) / 60.0f, 0.0f, 1.0f);
            const float normHld = std::clamp((peakHold + 60.0f) / 60.0f, 0.0f, 1.0f);

            const float hPk = inner.getHeight() * normPk;
            juce::ColourGradient grad(Palette::accentGreen, inner.getX(), inner.getBottom(),
                                      Palette::accentCoral, inner.getX(), inner.getY(), false);
            grad.addColour(0.75, Palette::accentAmber);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(inner.getX(), inner.getBottom() - hPk, inner.getWidth(), hPk, 2.0f);

            // RMS inner bar
            const float hRms = inner.getHeight() * normRms;
            g.setColour(juce::Colours::white.withAlpha(0.28f));
            g.fillRect(inner.getX() + 2.0f, inner.getBottom() - hRms, inner.getWidth() - 4.0f, hRms);

            // Peak hold tick
            const float yHld = inner.getBottom() - inner.getHeight() * normHld;
            g.setColour(peakHold >= -0.2f ? Palette::accentCoral : juce::Colours::white);
            g.fillRect(inner.getX(), yHld, inner.getWidth(), 2.0f);

            g.setFont(juce::FontOptions(10.0f));
            g.setColour(peakHold >= -0.2f ? Palette::accentCoral : Palette::textPrimary);
            g.drawText(dispPeak <= -59.5f ? "-inf" : juce::String(dispPeak, 1), bot, juce::Justification::centred);
        }
        else // Gain Reduction (fills from top down for downward, bottom up for upward)
        {
            const float norm = std::clamp(std::abs(dispPeak) / 24.0f, 0.0f, 1.0f);
            const float h = inner.getHeight() * norm;
            const auto col = (dispPeak > 0.05f) ? Palette::accentViolet : Palette::accentCoral;
            g.setColour(col);
            if (dispPeak > 0.05f)
                g.fillRoundedRectangle(inner.getX(), inner.getBottom() - h, inner.getWidth(), h, 2.0f);
            else
                g.fillRoundedRectangle(inner.getX(), inner.getY(), inner.getWidth(), h, 2.0f);

            g.setFont(juce::FontOptions(10.0f));
            g.setColour(std::abs(dispPeak) > 0.1f ? col : Palette::textMuted);
            g.drawText(juce::String(dispPeak, 1), bot, juce::Justification::centred);
        }
    }

private:
    juce::String label;
    Kind kind;
    float dispPeak = -96.0f;
    float dispRms  = -96.0f;
    float peakHold = -96.0f;
    int holdFrames = 0;
};

} // namespace apex
