#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/CompressorCore.h"
#include "ApexLookAndFeel.h"

namespace apex
{

/**
 * Real-Time Transfer Curve Display (Slides 3, 5, 9, 17, 26):
 *  Draws Input dB (-60..0) vs Output dB (-60..0), unity 1:1 reference line,
 *  threshold crosshair, active hard/soft knee transfer curve, and live operating dot.
 */
class TransferCurveDisplay : public juce::Component
{
public:
    void update(const CompressorCore::Settings& s, float liveInputDb)
    {
        settings = s;
        currentInDb = std::clamp(liveInputDb, -60.0f, 0.0f);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(juce::Colour(0xff0b0e14));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(Palette::panelBorder);
        g.drawRoundedRectangle(area, 6.0f, 1.0f);

        const auto plot = area.reduced(16.0f, 14.0f);
        auto dbToX = [&](float db) { return plot.getX() + ((db + 60.0f) / 60.0f) * plot.getWidth(); };
        auto dbToY = [&](float db) { return plot.getBottom() - ((db + 60.0f) / 60.0f) * plot.getHeight(); };

        // Grid lines every 12 dB
        g.setColour(Palette::panelBorder.withAlpha(0.45f));
        for (float db = -48.0f; db <= 0.0f; db += 12.0f)
        {
            const float x = dbToX(db);
            const float y = dbToY(db);
            g.drawVerticalLine(static_cast<int>(x), plot.getY(), plot.getBottom());
            g.drawHorizontalLine(static_cast<int>(y), plot.getX(), plot.getRight());
        }

        // Unity 1:1 dashed reference
        g.setColour(Palette::textMuted.withAlpha(0.35f));
        const float dash[2] = { 4.0f, 4.0f };
        g.drawDashedLine(juce::Line<float>(dbToX(-60.0f), dbToY(-60.0f), dbToX(0.0f), dbToY(0.0f)), dash, 2, 1.0f);

        // Threshold crosshair
        const float tx = dbToX(std::clamp(settings.thresholdDb, -60.0f, 0.0f));
        g.setColour(Palette::accentAmber.withAlpha(0.45f));
        g.drawDashedLine(juce::Line<float>(tx, plot.getY(), tx, plot.getBottom()), dash, 2, 1.0f);

        // Transfer curve
        juce::Path curve;
        const float makeup = settings.makeupDb + CompressorCore::computeAutoGainDb(settings);
        bool first = true;
        for (int i = 0; i <= 120; ++i)
        {
            const float inDb = -60.0f + static_cast<float>(i) * 0.5f;
            const float grDb = CompressorCore::computeStaticGainChangeDb(inDb, settings);
            const float outDb = std::clamp(inDb + grDb + makeup, -60.0f, 0.0f);
            const float px = dbToX(inDb);
            const float py = dbToY(outDb);
            if (first) { curve.startNewSubPath(px, py); first = false; }
            else       { curve.lineTo(px, py); }
        }

        const auto curveCol = (settings.style == CompressorStyle::Upward) ? Palette::accentViolet : Palette::accentCyan;
        g.setColour(curveCol);
        g.strokePath(curve, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Live operating point dot
        const float liveGr  = CompressorCore::computeStaticGainChangeDb(currentInDb, settings);
        const float liveOut = std::clamp(currentInDb + liveGr + makeup, -60.0f, 0.0f);
        const float dotX = dbToX(currentInDb);
        const float dotY = dbToY(liveOut);

        g.setColour(curveCol.withAlpha(0.3f));
        g.fillEllipse(dotX - 7.0f, dotY - 7.0f, 14.0f, 14.0f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(dotX - 3.5f, dotY - 3.5f, 7.0f, 7.0f);

        // Title label
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.setColour(Palette::textMuted);
        g.drawText("TRANSFER CURVE (dB)", area.reduced(8.0f, 4.0f), juce::Justification::topLeft);
    }

private:
    CompressorCore::Settings settings;
    float currentInDb = -60.0f;
};

} // namespace apex
