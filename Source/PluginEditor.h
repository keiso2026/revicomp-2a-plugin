#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class ReviComp2AAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ReviComp2AAudioProcessorEditor (ReviComp2AAudioProcessor& processor);
    ~ReviComp2AAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name, int textBoxWidth, int textBoxHeight, bool big);
    void rebuildPresetMenu(); void refreshPresetSelectionDisplay(); void handlePresetSelection();
    void saveUserPresetFlow(); void deleteUserPresetFlow(); void updateABButtons(); void updateModeButtons();
    ReviComp2AAudioProcessor& audioProcessor;
    juce::Label titleLabel, presetLabel, versionLabel, modeLabel, grLabel, grValueLabel;
    juce::ComboBox presetBox;
    juce::ToggleButton powerToggle { "ON" };
    juce::TextButton abButtonA { "A" }, abCopyButton, abButtonB { "B" };
    juce::TextButton modeButtons[2];
    double grLevel = 0.0;
    juce::ProgressBar grBar { grLevel };
    juce::StringArray userPresetNames;
    juce::String currentUserPresetName;
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel peakSlider, gainSlider, mixSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> peakAttachment, gainAttachment, mixAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReviComp2AAudioProcessorEditor)
};
