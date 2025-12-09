#pragma once

// FIX: Added the missing header for juce::AudioProcessorEditor
#include <juce_audio_processors/juce_audio_processors.h> 
#include <juce_gui_extra/juce_gui_extra.h>

// FIX: Forward declaration to break the circular dependency (C1014 error)
class ViaU2AudioProcessor;

class ViaU2AudioProcessorEditor final : public juce::AudioProcessorEditor,
    private juce::Timer
{
public:
    explicit ViaU2AudioProcessorEditor(ViaU2AudioProcessor&);
    ~ViaU2AudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    // Drawing Helpers 
    void drawVUMeter(juce::Graphics& g, juce::Rectangle<float> bounds, float vu, float heldVU);
    void drawMeterBackground(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& label);
    void drawHorizontalBar(juce::Graphics& g, juce::Rectangle<float> bounds, float value,
        float minDb, float maxDb, bool isVU);

    juce::Colour interpolateColour(float val, float start, float end,
        juce::Colour startCol, juce::Colour endCol);

    ViaU2AudioProcessor& processor;

    // UI State - smoothed values for display
    float vuValue = -100.0f;
    float heldVUValue = -100.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ViaU2AudioProcessorEditor)
};