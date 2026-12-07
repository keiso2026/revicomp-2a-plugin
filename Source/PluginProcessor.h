#pragma once
#include <JuceHeader.h>
#include "ParameterSnapshot.h"
#include "OptoDSP.h"
class ReviComp2AAudioProcessor final : public juce::AudioProcessor
{
public:
    ReviComp2AAudioProcessor(); ~ReviComp2AAudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    float getCurrentGRdB() const { return currentGRdB.load(); }
    float getMemoryCharge() const { return opto.memory; }
    rc2a::ParameterSnapshot captureParameterSnapshot();
    void applyParameterSnapshot (const rc2a::ParameterSnapshot& snapshot);
    int getActiveABSlot() const { return activeABSlot; }
    void setActiveABSlot (int slot);
    void copyABSlotAToB();
    const rc2a::ParameterSnapshot& getABSlot (int slot) const { return slot == 1 ? abSlotB : abSlotA; }
    juce::StringArray getUserPresetNames() const { return rc2a::listUserPresetNames(); }
    bool userPresetExists (const juce::String& name) const { return rc2a::userPresetExists (name); }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name) { return rc2a::deleteUserPreset (name); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID = "bypass";
    static constexpr const char* peakReductionParameterID = "peakReduction";
    static constexpr const char* gainParameterID = "gain";
    static constexpr const char* modeParameterID = "mode";
    static constexpr const char* mixParameterID = "mix";
    static constexpr const char* presetParameterID = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter=nullptr; std::atomic<float>* peakReductionParameter=nullptr;
    std::atomic<float>* gainParameter=nullptr; std::atomic<float>* modeParameter=nullptr;
    std::atomic<float>* mixParameter=nullptr; std::atomic<float>* presetParameter=nullptr;
    int lastPreset=-1;
    rc2a::ParameterSnapshot abSlotA, abSlotB; int activeABSlot=0;
    double currentSampleRate=44100.0;
    rc2a::OptoCell opto; float lastGrDb=0.0f; std::atomic<float> currentGRdB{0.0f}; float meterGR=0.0f;
    juce::dsp::Oversampling<float> oversampling { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::AudioBuffer<float> wetBuffer;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPeakReduction, smoothedGain, smoothedMix, smoothedBypassGain;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReviComp2AAudioProcessor)
};
