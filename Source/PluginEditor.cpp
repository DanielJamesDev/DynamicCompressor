/*
  ==============================================================================

    PluginEditor.cpp
    Created: 02/06/2026
    Author: Daniel James
    Description: Audio processor for dynamic compressor VST plugin

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
/**
 * @brief Constructs the Dynamic Compressor GUI editor
 *
 * Initializes all UI components including 5 rotary sliders, their labels,
 * and a preset dropdown selector. Sets up the visual properties, parameter
 * attachments for automatic synchronization, and the preset loading callback.
 *
 * @param p Reference to the associated audio processor for parameter access
 */
DynamicCompressorAudioProcessorEditor::DynamicCompressorAudioProcessorEditor(DynamicCompressorAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)  // Initialize base class and processor reference
{
    // Set the initial window size (550x260 pixels) for optimal component spacing
    setSize(550, 260);

    /**
     * @brief Lambda function for consistent slider and label setup
     *
     * Configures rotary slider appearance, text box styling, colors, and
     * attaches corresponding labels with consistent formatting.
     *
     * @param slider Reference to the slider component to configure
     * @param label Reference to the label component to configure
     * @param text Display text for the label
     */
    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        // Configure rotary slider style and appearance
        slider.setSliderStyle(juce::Slider::Rotary);                         // Circular rotary control
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);   // Value display below knob
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00ffff));  // Cyan fill
        slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);                 // White knob pointer
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colours::darkgrey); // Dark grey outline
        addAndMakeVisible(slider);  // Make slider visible in the component hierarchy

        // Configure corresponding label
        label.setText(text, juce::dontSendNotification);     // Set label text without triggering notifications
        label.setJustificationType(juce::Justification::centred);  // Center-align text
        label.setColour(juce::Label::textColourId, juce::Colours::white);  // White text color
        addAndMakeVisible(label);  // Make label visible in the component hierarchy
    };

    // Initialize all compressor parameter sliders with their labels
    setupSlider(thresholdSlider, thresholdLabel, "Threshold");  // Controls compression threshold
    setupSlider(ratioSlider, ratioLabel, "Ratio");              // Controls compression ratio
    setupSlider(attackSlider, attackLabel, "Attack");           // Controls attack time
    setupSlider(releaseSlider, releaseLabel, "Release");        // Controls release time
    setupSlider(makeupSlider, makeupLabel, "Makeup");           // Controls makeup gain

    // Initialize preset dropdown selector with built-in presets
    presetSelector.addItem("Default", 1);      // Preset 1: Default compressor settings
    presetSelector.addItem("Vocal", 2);        // Preset 2: Optimized for vocals
    presetSelector.addItem("Drum", 3);         // Preset 3: Optimized for drums
    presetSelector.addItem("Bass", 4);         // Preset 4: Optimized for bass
    presetSelector.addItem("Master Bus", 5);   // Preset 5: Optimized for mix bus
    presetSelector.setSelectedId(1, juce::dontSendNotification);  // Start with Default preset selected

    // Connect preset selection change to loadPreset function
    presetSelector.onChange = [this] {
        loadPreset(presetSelector.getSelectedId());  // Load preset when dropdown selection changes
    };
    addAndMakeVisible(presetSelector);  // Make dropdown visible

    // Create parameter attachments for automatic UI/processor synchronization
    // Each attachment connects a slider to its corresponding parameter in the ValueTree
    thresholdAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.parameters, "threshold", thresholdSlider);
    ratioAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.parameters, "ratio", ratioSlider);
    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.parameters, "attack", attackSlider);
    releaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.parameters, "release", releaseSlider);
    makeupAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.parameters, "makeup", makeupSlider);
}

//==============================================================================
/**
 * @brief Destructor - cleans up GUI resources
 *
 * Default destructor as all resources are managed by JUCE's parent-child
 * component system and smart pointers for parameter attachments.
 */
DynamicCompressorAudioProcessorEditor::~DynamicCompressorAudioProcessorEditor() {}

//==============================================================================
/**
 * @brief Renders the plugin's background and static graphics
 *
 * Called by the JUCE framework whenever the component needs repainting.
 * Draws a black background with a white title at the top.
 *
 * @param g The Graphics context for drawing operations
 */
void DynamicCompressorAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Fill entire component area with black background
    g.fillAll(juce::Colours::black);

    // Set drawing color to white for the title
    g.setColour(juce::Colours::white);
    g.setFont(24.0f);  // 24-point font for the title

    // Draw centered title text in the top 40 pixels of the component
    g.drawFittedText("Dynamic Compressor", getLocalBounds().removeFromTop(40),
        juce::Justification::centred, 1);  // Centered horizontally, single line
}

//==============================================================================
/**
 * @brief Handles component layout and positioning
 *
 * Called when the component is resized. Calculates positions for all
 * child components (title area, preset dropdown, knobs, labels) with
 * proper spacing and alignment. Ensures knobs are horizontally centered.
 */
void DynamicCompressorAudioProcessorEditor::resized()
{
    // Start with component bounds minus 10-pixel margin on all sides
    auto bounds = getLocalBounds().reduced(10);

    // Reserve top 40 pixels for the title area
    auto titleArea = bounds.removeFromTop(40);

    // Reserve next 30 pixels for the preset dropdown selector
    auto presetArea = bounds.removeFromTop(30);
    presetSelector.setBounds(presetArea.reduced(5));  // Dropdown with 5-pixel internal padding

    // Add 10 pixels of empty space between dropdown and knobs for visual separation
    bounds.removeFromTop(10);

    // Reserve bottom 25 pixels for margin, use rest for knob area
    auto knobArea = bounds.withTrimmedBottom(25);

    // Calculate horizontal centering for 5 knobs with spacing
    int sliderWidth = 80;     // Width of each rotary slider
    int sliderHeight = 100;   // Height of each rotary slider
    int spacing = 20;         // Horizontal space between knobs
    int labelHeight = 20;     // Height of parameter labels
    int totalWidth = (5 * sliderWidth) + (4 * spacing);  // Total width of all knobs + spacing

    // Calculate starting X position to center knobs horizontally
    int startX = (knobArea.getWidth() - totalWidth) / 2;
    int yPos = knobArea.getY();  // Vertical position for knobs

    // Position each rotary slider with equal spacing
    thresholdSlider.setBounds(startX, yPos, sliderWidth, sliderHeight);
    ratioSlider.setBounds(startX + sliderWidth + spacing, yPos, sliderWidth, sliderHeight);
    attackSlider.setBounds(startX + 2 * (sliderWidth + spacing), yPos, sliderWidth, sliderHeight);
    releaseSlider.setBounds(startX + 3 * (sliderWidth + spacing), yPos, sliderWidth, sliderHeight);
    makeupSlider.setBounds(startX + 4 * (sliderWidth + spacing), yPos, sliderWidth, sliderHeight);

    // Position labels 8 pixels below their corresponding knobs
    thresholdLabel.setBounds(thresholdSlider.getX(), thresholdSlider.getBottom() + 8,
        sliderWidth, labelHeight);
    ratioLabel.setBounds(ratioSlider.getX(), ratioSlider.getBottom() + 8,
        sliderWidth, labelHeight);
    attackLabel.setBounds(attackSlider.getX(), attackSlider.getBottom() + 8,
        sliderWidth, labelHeight);
    releaseLabel.setBounds(releaseSlider.getX(), releaseSlider.getBottom() + 8,
        sliderWidth, labelHeight);
    makeupLabel.setBounds(makeupSlider.getX(), makeupSlider.getBottom() + 8,
        sliderWidth, labelHeight);
}

//==============================================================================
/**
 * @brief Loads predefined compressor presets
 *
 * Sets all parameter sliders to specific values based on the selected preset.
 * Each preset provides optimized settings for different instrument types or
 * processing scenarios. Called when user selects an item from the preset dropdown.
 *
 * @param presetId Numeric ID of the preset to load (1-5)
 */
void DynamicCompressorAudioProcessorEditor::loadPreset(int presetId)
{
    switch (presetId)
    {
    case 1: // Default - Gentle, transparent compression for general use
        thresholdSlider.setValue(-24.0);  // Moderate threshold
        ratioSlider.setValue(2.0);        // Light 2:1 ratio
        attackSlider.setValue(10.0);      // Medium attack
        releaseSlider.setValue(100.0);    // Medium release
        makeupSlider.setValue(0.0);       // No makeup gain
        break;

    case 2: // Vocal - Smooth vocal compression with added presence
        thresholdSlider.setValue(-20.0);  // Slightly higher threshold
        ratioSlider.setValue(3.0);        // Moderate 3:1 ratio
        attackSlider.setValue(15.0);      // Slower attack preserves transients
        releaseSlider.setValue(150.0);    // Longer release for smoothness
        makeupSlider.setValue(3.0);       // Moderate makeup gain
        break;

    case 3: // Drum - Punchy drum compression with fast attack
        thresholdSlider.setValue(-30.0);  // Low threshold for aggressive compression
        ratioSlider.setValue(4.0);        // Strong 4:1 ratio
        attackSlider.setValue(5.0);       // Fast attack controls peaks
        releaseSlider.setValue(50.0);     // Medium-fast release
        makeupSlider.setValue(6.0);       // Significant makeup gain
        break;

    case 4: // Bass - Smooth bass compression for consistent low-end
        thresholdSlider.setValue(-18.0);  // Moderate threshold
        ratioSlider.setValue(2.5);        // Gentle 2.5:1 ratio
        attackSlider.setValue(20.0);      // Slow attack preserves pluck
        releaseSlider.setValue(200.0);    // Long release for sustain
        makeupSlider.setValue(4.0);       // Moderate makeup gain
        break;

    case 5: // Master Bus - Gentle bus compression for mix glue
        thresholdSlider.setValue(-12.0);  // High threshold for subtle compression
        ratioSlider.setValue(1.5);        // Very gentle 1.5:1 ratio
        attackSlider.setValue(30.0);      // Slow attack preserves transients
        releaseSlider.setValue(300.0);    // Long release for smoothness
        makeupSlider.setValue(2.0);       // Light makeup gain
        break;
    }
}