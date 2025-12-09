#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

#if _MSC_VER
#pragma float_control(precise, off)
#pragma fp_contract(on)
#endif

// ==============================================================================
// Constructor
ViaU2AudioProcessor::ViaU2AudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

// ==============================================================================
// isBusesLayoutSupported
bool ViaU2AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

// ==============================================================================
// prepareToPlay
void ViaU2AudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    // Reset state
    currentVU.store(-100.0f, std::memory_order_relaxed);
    heldVU.store(-100.0f, std::memory_order_relaxed);
    vuIntegrator = 0.0f;

    // Calculate IIR filter coefficient (alpha) for 300ms time constant.
    // NOTE: This 1st-order IIR is a widely used digital approximation of the 300ms time constant,
    // although it does not perfectly replicate the 2nd-order overshoot specified by the IEC standard.
    constexpr float vuTimeConstantSeconds = 0.3f; // 300ms
    alpha = std::exp(-2.2f / (static_cast<float>(sampleRate) * vuTimeConstantSeconds));

    // Peak hold duration: 1.5 seconds
    peakHoldDuration = static_cast<int>(sampleRate * 1.5);
    peakHoldSamples = 0;

    setLatencySamples(0);
}

// ==============================================================================
// releaseResources
void ViaU2AudioProcessor::releaseResources()
{
}

// ==============================================================================
// processBlock (DSP Core)
void ViaU2AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numSamples == 0) return;

    // === VU Meter Calculation (300ms integration) ===
    float maxIntegratedInBlock = 0.0f;
    float currentIntegrator = vuIntegrator;
    const float oneMinusAlpha = 1.0f - alpha;

    for (int n = 0; n < numSamples; ++n)
    {
        float sumRectified = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            // 🔴 FIX: Use full-wave rectification (absolute value) for each channel
            sumRectified += std::abs(buffer.getSample(ch, n));
        }

        // 🔴 FIX: Calculate the average rectified value across all channels
        float averageRectified = sumRectified / static_cast<float>(numChannels);

        // Apply 1st order IIR smoothing filter (VU ballistics approximation)
        currentIntegrator = alpha * currentIntegrator + oneMinusAlpha * averageRectified;

        // Track the highest integrated value encountered during this block for display
        maxIntegratedInBlock = juce::jmax(maxIntegratedInBlock, currentIntegrator);
    }

    // Store the integrator state for the next block
    vuIntegrator = currentIntegrator;

    // Convert the integrated value to dB (relative to digital full scale)
    const float gainRatio = maxIntegratedInBlock;

    // 🔴 FIX: Apply Digital Headroom Offset (0 VU = -18 dBFS)
    const float vuDb = juce::Decibels::gainToDecibels(gainRatio, -100.0f) + digitalHeadroomdB;
    currentVU.store(vuDb, std::memory_order_relaxed);

    // === VU Peak Hold Logic (applied to the VU dB value) ===
    float currentHeld = heldVU.load(std::memory_order_relaxed);
    if (vuDb > currentHeld)
    {
        heldVU.store(vuDb, std::memory_order_relaxed);
        peakHoldSamples = peakHoldDuration;
    }
    else
    {
        peakHoldSamples -= numSamples;
        if (peakHoldSamples <= 0)
        {
            // Phosphor decay formula
            const float decayRate = 0.9995f;
            const float decayed = currentHeld * std::pow(decayRate, static_cast<float>(numSamples));
            heldVU.store(decayed, std::memory_order_relaxed);
        }
    }
}

// ==============================================================================
// createEditor
juce::AudioProcessorEditor* ViaU2AudioProcessor::createEditor()
{
    return new ViaU2AudioProcessorEditor(*this);
}

// ==============================================================================
// getStateInformation - Simplified (no parameters to save)
void ViaU2AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ignoreUnused(destData);
}

// ==============================================================================
// setStateInformation - Simplified (no parameters to load)
void ViaU2AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

// juce_createPluginFilter
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ViaU2AudioProcessor();
}