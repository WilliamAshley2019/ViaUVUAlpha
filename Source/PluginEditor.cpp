#include "PluginEditor.h"
#include "PluginProcessor.h" // Full definition is included here.
#include <cmath>

// ==============================================================================
ViaU2AudioProcessorEditor::ViaU2AudioProcessorEditor(ViaU2AudioProcessor& p)
    : juce::AudioProcessorEditor(&p),
    processor(p)
{
    setSize(400, 150);
    startTimerHz(30);
    setResizable(true, true);
}

// ==============================================================================
void ViaU2AudioProcessorEditor::resized()
{
    // Layout is simple as there are no controls
}

// ==============================================================================
void ViaU2AudioProcessorEditor::timerCallback()
{
    const float newVU = processor.getCurrentVU();
    const float newHeldVU = processor.getHeldVU();

    // Meter Smoothing: Slower visual update for a more "needle-like" feel
    vuValue = juce::jlimit(-100.0f, 3.0f, vuValue * 0.8f + newVU * 0.2f);

    // Held VU smoothing is faster to track the true peak level
    heldVUValue = juce::jlimit(-100.0f, 3.0f, heldVUValue * 0.5f + newHeldVU * 0.5f);

    // Repaint only if either value has changed significantly
    if (std::abs(vuValue - newVU) > 0.1f || std::abs(heldVUValue - newHeldVU) > 0.1f)
        repaint();
}

// ==============================================================================
void ViaU2AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1a1a1a));

    auto area = getLocalBounds().toFloat().reduced(12.0f);

    // Title bar
    auto titleArea = area.removeFromTop(30.0f);
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions().withHeight(18.0f));
    g.drawText("VIA U2 VU Meter", titleArea, juce::Justification::centredLeft);

    area.removeFromTop(10.0f);  // Spacer

    const float meterHeight = 80.0f;

    // Display VU Meter
    auto vuBounds = area.removeFromTop(meterHeight);
    drawVUMeter(g, vuBounds, vuValue, heldVUValue);
}

// ==============================================================================
juce::Colour ViaU2AudioProcessorEditor::interpolateColour(float val, float start, float end,
    juce::Colour startCol, juce::Colour endCol)
{
    const float t = juce::jlimit(0.0f, 1.0f, (val - start) / (end - start));
    return startCol.interpolatedWith(endCol, t);
}

// ==============================================================================
void ViaU2AudioProcessorEditor::drawMeterBackground(juce::Graphics& g,
    juce::Rectangle<float> bounds, const juce::String& label)
{
    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillRoundedRectangle(bounds, 6.0f);

    g.setColour(juce::Colour(0xff3a3a3a));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    auto labelArea = bounds.removeFromLeft(60.0f).reduced(4.0f);
    g.setColour(juce::Colours::white.withAlpha(0.7f));
    g.setFont(juce::FontOptions().withHeight(13.0f));
    g.drawText(label, labelArea, juce::Justification::centredLeft);
}

// ==============================================================================
void ViaU2AudioProcessorEditor::drawHorizontalBar(juce::Graphics& g,
    juce::Rectangle<float> bounds, float value, float minDb, float maxDb, bool isVU)
{
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRoundedRectangle(bounds, 4.0f);

    const float range = maxDb - minDb;
    const float norm = juce::jlimit(0.0f, 1.0f, (value - minDb) / range);
    auto fillBounds = bounds.withWidth(bounds.getWidth() * norm);

    juce::Colour fillColor;
    if (isVU)
    {
        // Color mapping: 0 VU (-3 dBFS) is the threshold for yellow/red.
        if (value < -12.0f)
            fillColor = juce::Colours::green;
        else if (value < 0.0f)
            fillColor = interpolateColour(value, -12.0f, 0.0f, juce::Colours::green, juce::Colours::yellow);
        else
            fillColor = interpolateColour(value, 0.0f, 3.0f, juce::Colours::yellow, juce::Colours::red);
    }
    else
    {
        fillColor = juce::Colours::lightgrey;
    }

    juce::ColourGradient gradient(fillColor.brighter(0.2f), fillBounds.getX(), fillBounds.getCentreY(),
        fillColor.darker(0.3f), fillBounds.getRight(), fillBounds.getCentreY(), false);
    g.setGradientFill(gradient);
    g.fillRoundedRectangle(fillBounds.reduced(1.0f), 3.0f);

    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.setFont(juce::FontOptions().withHeight(10.0f));

    // Standard VU ticks: -20 VU to +3 VU, extended range down to -60 VU
    std::vector<float> ticks = { -60.0f, -40.0f, -20.0f, -10.0f, -6.0f, -3.0f, 0.0f, 3.0f };

    for (float tick : ticks)
    {
        const float tickNorm = (tick - minDb) / range;
        if (tickNorm < 0.0f || tickNorm > 1.0f) continue;

        const float x = bounds.getX() + bounds.getWidth() * tickNorm;
        g.drawVerticalLine((int)x, bounds.getY() - 3.0f, bounds.getY());
        g.drawVerticalLine((int)x, bounds.getBottom(), bounds.getBottom() + 3.0f);

        juce::String label = juce::String((int)tick);
        if (tick == 0.0f) label = "0 VU";
        if (tick == 3.0f) label = "+3";
        if (tick == -60.0f) label = "-60";

        g.drawText(label, (int)x - 10, (int)bounds.getBottom() + 4, 20, 12, juce::Justification::centred);
    }
}

// ==============================================================================
void ViaU2AudioProcessorEditor::drawVUMeter(juce::Graphics& g,
    juce::Rectangle<float> bounds, float vu, float heldVU)
{
    drawMeterBackground(g, bounds, "VU");

    auto meterArea = bounds.reduced(4.0f);
    meterArea.removeFromLeft(60.0f);

    auto readoutArea = meterArea.removeFromRight(100.0f);
    // Readout text shows the VU level
    const juce::String vuText = (vu <= -90.0f) ? "-inf" : juce::String(vu, 1);

    // Readout color
    g.setColour(vu >= 0.0f ? juce::Colours::yellow : juce::Colours::white);
    g.setFont(juce::FontOptions().withHeight(16.0f));
    g.drawText(vuText + " VU", readoutArea, juce::Justification::centredRight);

    meterArea.removeFromRight(8.0f);

    auto barArea = meterArea.removeFromTop(24.0f);

    // 🔴 EXTENDED VU Range: -60 VU to +3 VU
    const float minDb = -60.0f;
    const float maxDb = 3.0f;
    drawHorizontalBar(g, barArea, vu, minDb, maxDb, true);

    // Draw Held VU indicator (cyan line)
    if (heldVU > -90.0f)
    {
        const float range = maxDb - minDb;
        const float heldNorm = juce::jlimit(0.0f, 1.0f, (heldVU - minDb) / range);
        const float heldX = barArea.getX() + barArea.getWidth() * heldNorm;

        g.setColour(juce::Colours::cyan.withAlpha(0.8f));
        g.fillRect(heldX - 1.0f, barArea.getY(), 2.0f, barArea.getHeight());
    }
}