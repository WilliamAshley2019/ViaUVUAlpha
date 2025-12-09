#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

class ViaU2AudioProcessor final : public juce::AudioProcessor
{
public:
    ViaU2AudioProcessor();
    ~ViaU2AudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Thread-safe accessors
    // Values are now calibrated to the VU standard (0 VU = -18 dBFS)
    float getCurrentVU() const noexcept { return currentVU.load(std::memory_order_relaxed); }
    float getHeldVU() const noexcept { return heldVU.load(std::memory_order_relaxed); }

private:
    // VU Ballistics (300ms integration)
    float vuIntegrator = 0.0f;
    float alpha = 0.0f;

    // --- Calibration Constant ---
    // 0 VU (+4 dBu) is commonly aligned with -18 dBFS digital.
    static constexpr float digitalHeadroomdB = 18.0f;

    // VU Peak hold tracking (1.5s duration) - applied to the integrated VU value
    int peakHoldSamples = 0;
    int peakHoldDuration = 0;

    // Thread-safe data exchange
    std::atomic<float> currentVU{ -100.0f };
    std::atomic<float> heldVU{ -100.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ViaU2AudioProcessor)
};