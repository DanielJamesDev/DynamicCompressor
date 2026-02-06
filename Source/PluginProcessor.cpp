/*
  ==============================================================================

    PluginProcessor.cpp
    Created: 02/06/2026
    Author: Daniel James
    Description: Audio processor for dynamic compressor VST plugin

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
/**
 * @brief Constructs the Dynamic Compressor audio processor
 *
 * Initializes the plugin with stereo input/output buses and sets up all
 * compressor parameters with their ranges, default values, and display formatting.
 * The parameters are stored in an AudioProcessorValueTreeState for automatic
 * state management and host automation.
 */
DynamicCompressorAudioProcessor::DynamicCompressorAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)    // Stereo input bus
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)), // Stereo output bus
    parameters(*this, nullptr, "PARAMETERS", // Initialize parameter tree
        {
            // Threshold parameter: controls when compression begins
            // Range: -60dB to 0dB, default: -24dB, step: 1dB
            // Display: shows value with "dB" suffix
            std::make_unique<juce::AudioParameterFloat>("threshold", "Threshold",
                juce::NormalisableRange<float>(-60.0f, 0.0f, 1.0f), -24.0f,
                juce::String(),
                juce::AudioProcessorParameter::genericParameter,
                [](float value, int) { return juce::String(value, 0) + " dB"; }),

                // Ratio parameter: controls compression intensity
                // Range: 1:1 to 20:1, default: 2:1, skewed for more precision at lower ratios
                // Display: shows "INF" for ratios near 20:1, otherwise "X:1"
                std::make_unique<juce::AudioParameterFloat>("ratio", "Ratio",
                    juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f, 0.3f), 2.0f,
                    juce::String(),
                    juce::AudioProcessorParameter::genericParameter,
                    [](float value, int) {
                        if (value >= 19.9f) return juce::String("INF");
                        return juce::String(value, 1) + ":1";
                    }),

        // Attack parameter: controls how quickly compression responds
        // Range: 0.1ms to 100ms, default: 10ms, skewed for more precision at lower values
        // Display: shows value with "ms" suffix
        std::make_unique<juce::AudioParameterFloat>("attack", "Attack",
            juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.3f), 10.0f,
            juce::String(),
            juce::AudioProcessorParameter::genericParameter,
            [](float value, int) { return juce::String(value, 1) + " ms"; }),

                        // Release parameter: controls how quickly compression stops
                        // Range: 10ms to 1000ms, default: 100ms, skewed for more precision at lower values
                        // Display: shows value with "ms" suffix
                        std::make_unique<juce::AudioParameterFloat>("release", "Release",
                            juce::NormalisableRange<float>(10.0f, 1000.0f, 0.1f, 0.3f), 100.0f,
                            juce::String(),
                            juce::AudioProcessorParameter::genericParameter,
                            [](float value, int) { return juce::String(value, 0) + " ms"; }),

                        // Makeup Gain parameter: compensates for volume loss from compression
                        // Range: -12dB to +12dB, default: 0dB, step: 0.1dB
                        // Display: shows value with "dB" suffix
                        std::make_unique<juce::AudioParameterFloat>("makeup", "Makeup",
                            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
                            juce::String(),
                            juce::AudioProcessorParameter::genericParameter,
                            [](float value, int) { return juce::String(value, 1) + " dB"; })
        })
{
}

                    //==============================================================================
                    /**
                     * @brief Destructor - cleans up processor resources
                     */
                    DynamicCompressorAudioProcessor::~DynamicCompressorAudioProcessor() {}

                    //==============================================================================
                    /**
                     * @brief Prepares the processor for audio playback
                     *
                     * Called by the host before audio processing begins. Initializes the compressor
                     * instances for each audio channel with the current sample rate.
                     *
                     * @param sampleRate The sample rate for audio processing
                     * @param samplesPerBlock The expected maximum buffer size
                     */
                    void DynamicCompressorAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
                    {
                        currentSampleRate = sampleRate;

                        // Initialize compressors for each output channel
                        int numChannels = getTotalNumOutputChannels();
                        compressors.resize(numChannels);

                        // Prepare each compressor instance with the current sample rate
                        for (auto& compressor : compressors)
                        {
                            compressor.prepare(sampleRate);
                        }
                    }

                    //==============================================================================
                    /**
                     * @brief Releases processing resources when playback stops
                     *
                     * Called by the host when audio processing ends. Clears all compressor
                     * instances to free memory.
                     */
                    void DynamicCompressorAudioProcessor::releaseResources()
                    {
                        compressors.clear();
                    }

                    //==============================================================================
#ifndef JucePlugin_PreferredChannelConfigurations
/**
 * @brief Validates audio bus configurations
 *
 * Ensures the plugin only supports symmetric input/output configurations
 * (same number of input and output channels).
 *
 * @param layouts The bus layout configuration to validate
 * @return true if input and output channel sets match, false otherwise
 */
                    bool DynamicCompressorAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
                    {
                        return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
                    }
#endif

                    //==============================================================================
                    /**
                     * @brief Main audio processing function
                     *
                     * Processes incoming audio through the compressor algorithm. Each channel is
                     * processed independently with the current parameter settings.
                     *
                     * @param buffer The audio buffer containing input samples
                     * @param midiMessages MIDI messages (unused in this plugin)
                     */
                    void DynamicCompressorAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
                    {
                        // Prevents denormal numbers which can cause CPU spikes
                        juce::ScopedNoDenormals noDenormals;
                        auto totalNumInputChannels = getTotalNumInputChannels();

                        // Retrieve current parameter values from the ValueTreeState
                        float thresholdValue = parameters.getRawParameterValue("threshold")->load();
                        float ratioValue = parameters.getRawParameterValue("ratio")->load();
                        float attackValue = parameters.getRawParameterValue("attack")->load();
                        float releaseValue = parameters.getRawParameterValue("release")->load();
                        float makeupValue = parameters.getRawParameterValue("makeup")->load();

                        // Convert makeup gain from dB to linear scale
                        float makeupGain = std::pow(10.0f, makeupValue / 20.0f);

                        // Process each audio channel independently
                        for (int channel = 0; channel < totalNumInputChannels; ++channel)
                        {
                            auto* channelData = buffer.getWritePointer(channel);

                            // Ensure we have a compressor instance for this channel
                            if (channel < static_cast<int>(compressors.size()))
                            {
                                // Process each sample in the buffer
                                for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                                {
                                    // Apply compression to the current sample
                                    channelData[sample] = compressors[channel].processSample(
                                        channelData[sample],      // Input sample
                                        thresholdValue,           // Current threshold setting
                                        ratioValue,               // Current ratio setting
                                        attackValue,              // Current attack time
                                        releaseValue              // Current release time
                                    );

                                    // Apply makeup gain to compensate for volume reduction
                                    channelData[sample] *= makeupGain;
                                }
                            }
                        }

                        // Clear any unused output channels (if output channels > input channels)
                        for (int channel = totalNumInputChannels; channel < getTotalNumOutputChannels(); ++channel)
                        {
                            buffer.clear(channel, 0, buffer.getNumSamples());
                        }
                    }

                    //==============================================================================
                    /**
                     * @brief Saves plugin state to persistent storage
                     *
                     * Serializes all parameter values to XML format and copies to the provided
                     * memory block. This is called by the host when saving projects.
                     *
                     * @param destData Memory block to store serialized state data
                     */
                    void DynamicCompressorAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
                    {
                        auto state = parameters.copyState();
                        std::unique_ptr<juce::XmlElement> xml(state.createXml());
                        copyXmlToBinary(*xml, destData);
                    }

                    //==============================================================================
                    /**
                     * @brief Loads plugin state from persistent storage
                     *
                     * Restores parameter values from previously saved XML data. This is called
                     * by the host when loading projects.
                     *
                     * @param data Pointer to the serialized state data
                     * @param sizeInBytes Size of the state data in bytes
                     */
                    void DynamicCompressorAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
                    {
                        std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
                        if (xmlState != nullptr && xmlState->hasTagName(parameters.state.getType()))
                            parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
                    }

                    //==============================================================================
                    /**
                     * @brief Creates the plugin's graphical user interface
                     *
                     * Called by the host when it needs to display the plugin's editor.
                     *
                     * @return Pointer to a new editor instance (caller takes ownership)
                     */
                    juce::AudioProcessorEditor* DynamicCompressorAudioProcessor::createEditor()
                    {
                        return new DynamicCompressorAudioProcessorEditor(*this);
                    }

                    //==============================================================================
                    /**
                     * @brief Factory function for creating plugin instances
                     *
                     * This is the entry point for the host to create new instances of the plugin.
                     * Required for VST/AU compatibility.
                     *
                     * @return Pointer to a new processor instance
                     */
                    juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
                    {
                        return new DynamicCompressorAudioProcessor();
                    }

