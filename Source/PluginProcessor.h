/*
  ==============================================================================

    PluginProcessor.h
    Created: 02/06/2026
    Author: Daniel James
    Description: Audio processor for dynamic compressor VST plugin

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

/**
 * @class DynamicCompressorAudioProcessor
 * @brief Main audio processor class for the Dynamic Compressor plugin
 *
 * This class handles all audio processing logic, parameter management, and
 * plugin state persistence for the Dynamic Compressor VST/AU plugin.
 * It uses a custom compressor implementation for clean, transparent dynamics processing.
 */
class DynamicCompressorAudioProcessor : public juce::AudioProcessor
{
public:
    /**
     * @brief Constructor - initializes the audio processor and its parameters
     *
     * Sets up the plugin's audio buses (stereo in/out) and initializes all
     * compressor parameters with their default values and ranges.
     */
    DynamicCompressorAudioProcessor();

    /**
     * @brief Destructor - cleans up processor resources
     */
    ~DynamicCompressorAudioProcessor() override;

    /**
     * @brief Called by the host to prepare the processor for playback
     *
     * Initializes the compressor for the current sample rate and buffer size.
     *
     * @param sampleRate The sample rate for audio processing
     * @param samplesPerBlock The expected maximum buffer size
     */
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;

    /**
     * @brief Called by the host when playback stops
     *
     * Cleans up processing resources and resets internal state.
     */
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    /**
     * @brief Validates audio bus configurations
     *
     * Ensures the plugin only supports symmetric input/output channel layouts.
     *
     * @param layouts The bus layout configuration to validate
     * @return true if the layout is supported, false otherwise
     */
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    /**
     * @brief Main audio processing function
     *
     * Processes incoming audio buffers through the compressor algorithm,
     * applying threshold, ratio, attack, release, and makeup gain settings.
     *
     * @param buffer The audio buffer to process
     * @param midiMessages MIDI messages (unused in this plugin)
     */
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    /**
     * @brief Creates the plugin's GUI editor
     *
     * @return A pointer to a new editor instance
     */
    juce::AudioProcessorEditor* createEditor() override;

    /**
     * @brief Indicates that this plugin has a GUI editor
     * @return true
     */
    bool hasEditor() const override { return true; }

    /**
     * @brief Returns the plugin's name
     * @return The plugin name as defined in JucePlugin_Name
     */
    const juce::String getName() const override { return JucePlugin_Name; }

    // Plugin capabilities
    bool acceptsMidi() const override { return false; }      ///< Plugin does not accept MIDI
    bool producesMidi() const override { return false; }     ///< Plugin does not produce MIDI
    bool isMidiEffect() const override { return false; }     ///< Plugin is not a MIDI effect
    double getTailLengthSeconds() const override { return 0.0; } ///< Plugin has no tail

    // Program management (presets)
    int getNumPrograms() override { return 1; }              ///< Single program (preset) bank
    int getCurrentProgram() override { return 0; }           ///< Always returns first program
    void setCurrentProgram(int index) override {}            ///< No program change functionality
    const juce::String getProgramName(int index) override { return "Default"; } ///< Default program name
    void changeProgramName(int index, const juce::String& newName) override {} ///< No program renaming

    /**
     * @brief Saves plugin state to memory
     *
     * Serializes all parameter values to XML and stores them in the provided memory block.
     *
     * @param destData Destination memory block for state data
     */
    void getStateInformation(juce::MemoryBlock& destData) override;

    /**
     * @brief Loads plugin state from memory
     *
     * Restores parameter values from previously saved XML data.
     *
     * @param data Pointer to state data
     * @param sizeInBytes Size of the state data
     */
    void setStateInformation(const void* data, int sizeInBytes) override;

    /// @brief ValueTree for storing and managing plugin parameters
    juce::AudioProcessorValueTreeState parameters;

private:
    /**
     * @class WorkingCompressor
     * @brief Custom compressor implementation with envelope follower
     *
     * Implements a feed-forward compressor with configurable threshold,
     * ratio, attack, and release times. Uses a simple envelope follower
     * for level detection.
     */
    class WorkingCompressor
    {
    public:
        /**
         * @brief Initializes the compressor for a specific sample rate
         * @param sr The sample rate for envelope calculations
         */
        void prepare(double sr)
        {
            sampleRate = sr;
            envelope = 0.0f;    ///< Current envelope value (0-1)
            gain = 1.0f;        ///< Current gain reduction (0-1)
            sampleCount = 0;    ///< Sample counter for timing
            holdSamples = 0;    ///< Hold time in samples
        }

        /**
         * @brief Processes a single audio sample through the compressor
         *
         * @param input The input sample to process
         * @param thresholdDb Threshold in decibels
         * @param ratio Compression ratio (e.g., 4.0 = 4:1)
         * @param attackMs Attack time in milliseconds
         * @param releaseMs Release time in milliseconds
         * @return The compressed output sample
         */
        float processSample(float input, float thresholdDb, float ratio,
            float attackMs, float releaseMs)
        {
            // Convert input to absolute value for envelope detection
            float inputAbs = std::abs(input);

            // Convert threshold from dB to linear scale
            float thresholdLinear = std::pow(10.0f, thresholdDb / 20.0f);

            // Envelope follower with different attack/release coefficients
            if (inputAbs > envelope)
            {
                // Attack phase - exponential approach to higher levels
                float attackCoeff = std::exp(-1000.0f / (attackMs * sampleRate));
                envelope = attackCoeff * envelope + (1.0f - attackCoeff) * inputAbs;
            }
            else
            {
                // Release phase - exponential decay to lower levels
                float releaseCoeff = std::exp(-1000.0f / (releaseMs * sampleRate));
                envelope = releaseCoeff * envelope + (1.0f - releaseCoeff) * inputAbs;
            }

            // Apply compression curve if signal exceeds threshold
            if (envelope > thresholdLinear && ratio > 1.0f)
            {
                // Calculate how much we're over the threshold (in dB)
                float overDb = 20.0f * std::log10(envelope / thresholdLinear);

                // Apply compression ratio to calculate gain reduction
                float gainReductionDb = overDb - (overDb / ratio);

                // Convert gain reduction from dB to linear gain
                gain = std::pow(10.0f, -gainReductionDb / 20.0f);
            }
            else
            {
                // No compression applied - unity gain
                gain = 1.0f;
            }

            // Apply gain reduction to input signal
            return input * gain;
        }

        /// @brief Returns the current gain reduction value
        float getCurrentGain() const { return gain; }

    private:
        double sampleRate = 44100.0;  ///< Current sample rate for timing calculations
        float envelope = 0.0f;        ///< Current envelope follower value
        float gain = 1.0f;            ///< Current gain reduction multiplier
        int sampleCount = 0;          ///< Sample counter for timing operations
        int holdSamples = 0;          ///< Hold time remaining in samples
    };

    std::vector<WorkingCompressor> compressors; ///< One compressor per audio channel
    double currentSampleRate = 44100.0;         ///< Current sample rate for all compressors

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DynamicCompressorAudioProcessor)
};
