/*
  ==============================================================================

    PluginEditor.h
    Created: 02/06/2026
    Author: Daniel James
    Description: Audio processor for dynamic compressor VST plugin

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

/**
 * @class DynamicCompressorAudioProcessorEditor
 * @brief The GUI editor class for the Dynamic Compressor plugin
 *
 * This class manages the visual interface of the plugin, including all
 * rotary controls, labels, preset selection, and layout management.
 * It connects UI elements to the audio processor's parameters and
 * handles preset loading functionality.
 */
class DynamicCompressorAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    /**
     * @brief Constructs the plugin's GUI editor
     *
     * Initializes all UI components (sliders, labels, combo box) and sets up
     * parameter attachments for automatic value synchronization between the
     * UI and audio processor.
     *
     * @param p Reference to the associated audio processor
     */
    DynamicCompressorAudioProcessorEditor(DynamicCompressorAudioProcessor& p);

    /**
     * @brief Destructor - cleans up GUI resources
     */
    ~DynamicCompressorAudioProcessorEditor() override;

    /**
     * @brief Renders the plugin's graphical interface
     *
     * Draws the background, title, and any non-interactive graphics.
     * Called by the JUCE framework when the component needs repainting.
     *
     * @param g The Graphics context for drawing operations
     */
    void paint(juce::Graphics& g) override;

    /**
     * @brief Handles component layout and positioning
     *
     * Called when the component is resized. Positions all child components
     * (sliders, labels, preset selector) with proper spacing and alignment.
     */
    void resized() override;

private:
    /// @brief Reference to the audio processor for parameter access
    DynamicCompressorAudioProcessor& audioProcessor;

    // Rotary slider controls for compressor parameters
    juce::Slider thresholdSlider;  ///< Controls compression threshold (-60dB to 0dB)
    juce::Slider ratioSlider;      ///< Controls compression ratio (1:1 to 20:1)
    juce::Slider attackSlider;     ///< Controls attack time (0.1ms to 100ms)
    juce::Slider releaseSlider;    ///< Controls release time (10ms to 1000ms)
    juce::Slider makeupSlider;     ///< Controls makeup gain (-12dB to +12dB)

    // Labels for each parameter slider
    juce::Label thresholdLabel;    ///< Display label for threshold control
    juce::Label ratioLabel;        ///< Display label for ratio control
    juce::Label attackLabel;       ///< Display label for attack control
    juce::Label releaseLabel;      ///< Display label for release control
    juce::Label makeupLabel;       ///< Display label for makeup gain control

    /// @brief Dropdown selector for built-in compressor presets
    juce::ComboBox presetSelector;

    // Parameter attachments for automatic UI/processor synchronization
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ratioAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> makeupAttachment;

    /**
     * @brief Loads a preset by ID
     *
     * Sets all parameter controls to predefined values based on the selected
     * preset. Called when the user selects an item from the preset dropdown.
     *
     * @param presetId The ID of the preset to load (1-5)
     */
    void loadPreset(int presetId);

    /// @brief JUCE macro to prevent copying and track memory leaks
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DynamicCompressorAudioProcessorEditor)
};