#include "PluginProcessor.h"
#include "PluginEditor.h"
// Layout (window 640x400, padding 16 -> inner 608 wide, y 16..384):
//  title 30 + gap6 + selector 28 + gap10 + rowA big knobs 130
//  (label 20 + slider 110) + gap8 + rowB 110 (label20+slider90)
//  = 322 <= 368, leaving 46 px spare at the bottom; version label
//  sits in the bottom-right corner strip.
//  Selector row: Preset label 56+6 + combo 200 + gap8 + A26+4+copy22
//  +4+B26 = 352, plus ON toggle 76 + gap8 on the right = 436 <= 608.
//  RowA: 2 big knobs x 304 = 608. Text boxes 110 wide inside 304.
//  RowB: Mix knob 180 + Mode 248 + GR meter 180 = 608.
//  Mode cell: label 20 + two 110-wide buttons + 8 gap = 228 <= 248.
//  GR cell: label 20 + bar 24 + value 20 = 64 <= 110.
ReviComp2AAudioProcessorEditor::ReviComp2AAudioProcessorEditor (ReviComp2AAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();
    titleLabel.setText ("ReviComp 2A", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);
    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    presetBox.onChange = [this] { handlePresetSelection(); };
    for (auto* b : { &abButtonA, &abButtonB })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        b->setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        b->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (*b);
    }
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    abCopyButton.setButtonText (juce::String::fromUTF8 ("\xe2\x86\x92"));
    abCopyButton.setTitle ("Copy A to B"); abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
    abCopyButton.setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);
    updateABButtons();
    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    powerToggle.setToggleState (apvts.getRawParameterValue (ReviComp2AAudioProcessor::bypassParameterID)->load() < 0.5f, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviComp2AAudioProcessor::bypassParameterID))
        { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f)); param->endChangeGesture(); }
    };
    addAndMakeVisible (powerToggle);
    setupRotarySlider (peakSlider.slider, peakSlider.label, "Peak Reduction", 110, 20, true);
    setupRotarySlider (gainSlider.slider, gainSlider.label, "Gain", 110, 20, true);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 90, 20, false);
    peakAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp2AAudioProcessor::peakReductionParameterID, peakSlider.slider);
    gainAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp2AAudioProcessor::gainParameterID, gainSlider.slider);
    mixAttachment = std::make_unique<SliderAttachment> (apvts, ReviComp2AAudioProcessor::mixParameterID, mixSlider.slider);
    modeLabel.setText ("Mode", juce::dontSendNotification);
    modeLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    modeLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modeLabel);
    static const char* modeNames[2] = { "Compress", "Limit" };
    for (int i = 0; i < 2; ++i)
    {
        modeButtons[i].setButtonText (modeNames[i]);
        modeButtons[i].setClickingTogglesState (true);
        modeButtons[i].setRadioGroupId (1002);
        modeButtons[i].setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        modeButtons[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        modeButtons[i].setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        modeButtons[i].setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        modeButtons[i].onClick = [this, i]
        {
            if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviComp2AAudioProcessor::modeParameterID))
            { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 ((float) i)); param->endChangeGesture(); }
        };
        addAndMakeVisible (modeButtons[i]);
    }
    updateModeButtons();
    grLabel.setText ("GR", juce::dontSendNotification);
    grLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    grLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (grLabel);
    grBar.setColour (juce::ProgressBar::backgroundColourId, juce::Colour (0xff2a2a2e));
    grBar.setColour (juce::ProgressBar::foregroundColourId, juce::Colour (0xffffb74d));
    grBar.setPercentageDisplay (false);
    addAndMakeVisible (grBar);
    grValueLabel.setText ("0.0 dB", juce::dontSendNotification);
    grValueLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    grValueLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (grValueLabel);
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);
    setSize (640, 400);
    startTimerHz (15);
}
ReviComp2AAudioProcessorEditor::~ReviComp2AAudioProcessorEditor() { stopTimer(); }
void ReviComp2AAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name, int tw, int th, bool)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, tw, th);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffffb74d));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}
void ReviComp2AAudioProcessorEditor::timerCallback()
{
    const bool on = audioProcessor.getValueTreeState().getRawParameterValue (ReviComp2AAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != on) powerToggle.setToggleState (on, juce::dontSendNotification);
    updateABButtons(); updateModeButtons();
    if (currentUserPresetName.isEmpty()) refreshPresetSelectionDisplay();
    const float gr = audioProcessor.getCurrentGRdB();
    grLevel = juce::jlimit (0.0, 1.0, (double) (-gr / 20.0f));
    grValueLabel.setText (juce::String (gr, 1) + " dB", juce::dontSendNotification);
}
void ReviComp2AAudioProcessorEditor::updateModeButtons()
{
    const int idx = (int) audioProcessor.getValueTreeState().getRawParameterValue (ReviComp2AAudioProcessor::modeParameterID)->load();
    for (int i = 0; i < 2; ++i)
        if (modeButtons[i].getToggleState() != (i == idx)) modeButtons[i].setToggleState (i == idx, juce::dontSendNotification);
}
namespace { constexpr int userPresetIdBase = 1000; constexpr int saveActionId = 9001; constexpr int deleteActionId = 9002;
const juce::StringArray factoryPresetNames { "Init","Vocal Smooth","Vocal Upfront","Bass Levelling","Bass Firm","Acoustic Guitar Gentle","Piano Even","String Pad Smooth","Voiceover Steady","Broadcast Limit","Parallel Vocal Glow","Barely There" }; }
void ReviComp2AAudioProcessorEditor::rebuildPresetMenu()
{
    userPresetNames = audioProcessor.getUserPresetNames();
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < factoryPresetNames.size(); ++i) presetBox.addItem (factoryPresetNames[i], i + 1);
    if (! userPresetNames.isEmpty()) { presetBox.addSeparator(); presetBox.addSectionHeading ("User Presets"); for (int i = 0; i < userPresetNames.size(); ++i) presetBox.addItem ("User: " + userPresetNames[i], userPresetIdBase + i); }
    presetBox.addSeparator();
    presetBox.addItem ("Save Current as User Preset...", saveActionId);
    presetBox.addItem ("Delete User Preset...", deleteActionId);
    refreshPresetSelectionDisplay();
}
void ReviComp2AAudioProcessorEditor::refreshPresetSelectionDisplay()
{
    int wantedId = 0;
    if (currentUserPresetName.isNotEmpty()) { const int idx = userPresetNames.indexOf (currentUserPresetName); if (idx >= 0) wantedId = userPresetIdBase + idx; else currentUserPresetName.clear(); }
    if (wantedId == 0) { const int fi = (int) audioProcessor.getValueTreeState().getRawParameterValue (ReviComp2AAudioProcessor::presetParameterID)->load(); wantedId = juce::jlimit (0, factoryPresetNames.size() - 1, fi) + 1; }
    if (presetBox.getSelectedId() != wantedId) presetBox.setSelectedId (wantedId, juce::dontSendNotification);
}
void ReviComp2AAudioProcessorEditor::handlePresetSelection()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1 && id <= factoryPresetNames.size()) { currentUserPresetName.clear(); if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviComp2AAudioProcessor::presetParameterID)) { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1))); param->endChangeGesture(); } return; }
    if (id >= userPresetIdBase && id < userPresetIdBase + userPresetNames.size()) { const auto name = userPresetNames[id - userPresetIdBase]; if (audioProcessor.loadUserPreset (name)) currentUserPresetName = name; refreshPresetSelectionDisplay(); return; }
    if (id == saveActionId) { saveUserPresetFlow(); return; }
    if (id == deleteActionId) { deleteUserPresetFlow(); return; }
}
void ReviComp2AAudioProcessorEditor::saveUserPresetFlow()
{
    auto* window = new juce::AlertWindow ("Save User Preset", "Enter a name for the current settings:", juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", currentUserPresetName);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        if (result != 1) { refreshPresetSelectionDisplay(); return; }
        const auto name = rc2a::sanitiseUserPresetName (window->getTextEditorContents ("name"));
        if (name.isEmpty()) { refreshPresetSelectionDisplay(); return; }
        auto doSave = [this, name] { if (audioProcessor.saveUserPreset (name)) currentUserPresetName = name; rebuildPresetMenu(); };
        if (audioProcessor.userPresetExists (name) && name != currentUserPresetName)
            juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon, "Overwrite User Preset?", "A user preset named \"" + name + "\" already exists. Overwrite it?", "Overwrite", "Cancel", nullptr, juce::ModalCallbackFunction::create ([this, doSave] (int c) { if (c == 1) doSave(); else refreshPresetSelectionDisplay(); }));
        else doSave();
    }), true);
}
void ReviComp2AAudioProcessorEditor::deleteUserPresetFlow()
{
    if (userPresetNames.isEmpty()) { juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon, "Delete User Preset", "There are no user presets to delete."); refreshPresetSelectionDisplay(); return; }
    auto* window = new juce::AlertWindow ("Delete User Preset", "Choose the user preset to delete:", juce::AlertWindow::NoIcon);
    window->addComboBox ("presetList", userPresetNames);
    if (currentUserPresetName.isNotEmpty()) if (auto* box = window->getComboBoxComponent ("presetList")) box->setSelectedItemIndex (userPresetNames.indexOf (currentUserPresetName), juce::dontSendNotification);
    window->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        if (result != 1) { refreshPresetSelectionDisplay(); return; }
        juce::String name;
        if (auto* box = window->getComboBoxComponent ("presetList")) { const int idx = box->getSelectedItemIndex(); if (idx >= 0 && idx < userPresetNames.size()) name = userPresetNames[idx]; }
        if (name.isEmpty()) { refreshPresetSelectionDisplay(); return; }
        juce::AlertWindow::showOkCancelBox (juce::AlertWindow::WarningIcon, "Delete User Preset?", "Delete the user preset \"" + name + "\"? This cannot be undone.", "Delete", "Cancel", nullptr, juce::ModalCallbackFunction::create ([this, name] (int c) { if (c == 1) { audioProcessor.deleteUserPreset (name); if (currentUserPresetName == name) currentUserPresetName.clear(); } rebuildPresetMenu(); }));
    }), true);
}
void ReviComp2AAudioProcessorEditor::updateABButtons()
{
    const bool aActive = audioProcessor.getActiveABSlot() == 0;
    if (abButtonA.getToggleState() != aActive) abButtonA.setToggleState (aActive, juce::dontSendNotification);
    if (abButtonB.getToggleState() == aActive) abButtonB.setToggleState (! aActive, juce::dontSendNotification);
}
void ReviComp2AAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }
void ReviComp2AAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 608 wide, 368 high
    titleLabel.setBounds (area.removeFromTop (30)); area.removeFromTop (6);
    auto selectorRow = area.removeFromTop (28);
    powerToggle.setBounds (selectorRow.removeFromRight (76)); selectorRow.removeFromRight (8);
    abButtonB.setBounds (selectorRow.removeFromRight (26)); selectorRow.removeFromRight (4);
    abCopyButton.setBounds (selectorRow.removeFromRight (22)); selectorRow.removeFromRight (4);
    abButtonA.setBounds (selectorRow.removeFromRight (26)); selectorRow.removeFromRight (8);
    presetLabel.setBounds (selectorRow.removeFromLeft (56)); selectorRow.removeFromLeft (6);
    presetBox.setBounds (selectorRow.removeFromLeft (200));
    area.removeFromTop (10);
    auto rowA = area.removeFromTop (130);
    const int knobA = rowA.getWidth() / 2; // 304
    for (auto* item : { &peakSlider, &gainSlider }) { auto col = rowA.removeFromLeft (knobA); item->label.setBounds (col.removeFromTop (20)); item->slider.setBounds (col.removeFromTop (110)); }
    area.removeFromTop (8);
    auto rowB = area.removeFromTop (110);
    { auto col = rowB.removeFromLeft (180); mixSlider.label.setBounds (col.removeFromTop (20)); mixSlider.slider.setBounds (col.removeFromTop (90)); }
    { auto col = rowB.removeFromLeft (248); modeLabel.setBounds (col.removeFromTop (20)); auto btnRow = col.removeFromTop (36); modeButtons[0].setBounds (btnRow.removeFromLeft (110)); btnRow.removeFromLeft (8); modeButtons[1].setBounds (btnRow.removeFromLeft (110)); }
    { auto col = rowB.removeFromLeft (180); grLabel.setBounds (col.removeFromTop (20)); grBar.setBounds (col.removeFromTop (24).reduced (8, 2)); grValueLabel.setBounds (col.removeFromTop (20)); }
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
