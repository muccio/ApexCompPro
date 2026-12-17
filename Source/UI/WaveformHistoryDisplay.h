#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/DspUtils.h"
#include "ApexLookAndFeel.h"

namespace apex
{

/**
 * FabFilter Pro-C 3 Style Real-Time Scrolling Waveform & Gain Reduction Trace:
 *  - Translucent Input Peak waveform
 *  - Bright Output Peak waveform
 *  - Vivid Coral/Amber Gain Reduction curve overlaid from top (0 dB down to -24 dB)
 *  - Threshold horizontal reference line
 */
class WaveformHistoryDisplay : public juce::Component
{
public:
    void update(const MeteringData& meters, float thresholdDb, bool isUpward)
    {
        const int wIdx = meters.historyWriteIdx.load(std::memory_order_acquire);
        for (int i = 0; i < MeteringData::kHistorySize; ++i)
        {
            const int src = (wIdx + i) % MeteringData::kHistorySize;
            inPts[static_cast<size_t>(i)]  = meters.inHistory[static_cast<size_t>(src)].load(std::memory_order_relaxed);
            outPts[static_cast<size_t>(i)] = meters.outHistory[static_cast<size_t>(src)].load(std::memory_order_relaxed);
            grPts[static_cast<size_t>(i)]  = meters.grHistory[static_cast<size_t>(src)].load(std::memory_order_relaxed);
        }
        threshDb = thresholdDb;
        upwardMode = isUpward;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(juce::Colour(0xff0b0e14));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(Palette::panelBorder);
        g.drawRoundedRectangle(area, 6.0f, 1.0f);

        const auto plot = area.reduced(10.0f, 16.0f);
        auto levelToY = [&](float db) {
            const float norm = std::clamp((db + 60.0f) / 60.0f, 0.0f, 1.0f);
            return plot.getBottom() - norm * plot.getHeight();
        };
        auto grToY = [&](float grDb) {
            const float norm = std::clamp(std::abs(grDb) / 24.0f, 0.0f, 1.0f);
            return plot.getY() + norm * (plot.getHeight() * 0.75f);
        };

        // Horizontal dB grid
        g.setColour(Palette::panelBorder.withAlpha(0.35f));
        for (float db = -48.0f; db <= 0.0f; db += 12.0f)
            g.drawHorizontalLine(static_cast<int>(levelToY(db)), plot.getX(), plot.getRight());

        // Input & Output filled traces
        juce::Path inPath, outPath, grPath, grFill;
        const float stepX = plot.getWidth() / static_cast<float>(MeteringData::kHistorySize - 1);

        inPath.startNewSubPath(plot.getX(), plot.getBottom());
        outPath.startNewSubPath(plot.getX(), plot.getBottom());
        grFill.startNewSubPath(plot.getX(), plot.getY());

        for (int i = 0; i < MeteringData::kHistorySize; ++i)
        {
            const float x = plot.getX() + static_cast<float>(i) * stepX;
            const float yIn  = levelToY(inPts[static_cast<size_t>(i)]);
            const float yOut = levelToY(outPts[static_cast<size_t>(i)]);
            const float yGr  = grToY(grPts[static_cast<size_t>(i)]);

            inPath.lineTo(x, yIn);
            outPath.lineTo(x, yOut);
            grFill.lineTo(x, yGr);
            if (i == 0) grPath.startNewSubPath(x, yGr);
            else        grPath.lineTo(x, yGr);
        }

        inPath.lineTo(plot.getRight(), plot.getBottom());
        inPath.closeSubPath();
        outPath.lineTo(plot.getRight(), plot.getBottom());
        outPath.closeSubPath();
        grFill.lineTo(plot.getRight(), plot.getY());
        grFill.closeSubPath();

        // Draw Input (subtle blue-grey), Output (cyan), and GR trace (coral/violet)
        g.setColour(Palette::textMuted.withAlpha(0.18f));
        g.fillPath(inPath);

        g.setColour(Palette::accentCyan.withAlpha(0.28f));
        g.fillPath(outPath);

        const auto grCol = upwardMode ? Palette::accentViolet : Palette::accentCoral;
        g.setColour(grCol.withAlpha(0.22f));
        g.fillPath(grFill);
        g.setColour(grCol);
        g.strokePath(grPath, juce::PathStrokeType(2.0f));

        // Threshold dashed line
        const float ty = levelToY(threshDb);
        const float dash[2] = { 5.0f, 4.0f };
        g.setColour(Palette::accentAmber.withAlpha(0.7f));
        g.drawDashedLine(juce::Line<float>(plot.getX(), ty, plot.getRight(), ty), dash, 2, 1.2f);

        // Header label
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.setColour(Palette::textMuted);
        g.drawText("REAL-TIME DYNAMICS & GAIN REDUCTION HISTORY", area.reduced(8.0f, 3.0f), juce::Justification::topLeft);
    }

private:
    std::array<float, MeteringData::kHistorySize> inPts {};
    std::array<float, MeteringData::kHistorySize> outPts {};
    std::array<float, MeteringData::kHistorySize> grPts {};
    float threshDb = -18.0f;
    bool upwardMode = false;
};

} // namespace apex
