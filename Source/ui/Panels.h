#pragma once
#include "../PluginProcessor.h"
#include "Theme.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Fills a ComboBox with the choices of a choice parameter (ids start at 1).
void fillCombo (juce::ComboBox&, APVTS&, const juce::String& paramId);

class AutoPanel : public juce::Component, private juce::Timer
{
public:
    AutoPanel (PotatoEQProcessor&);
    ~AutoPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    PotatoEQProcessor& proc;
    juce::ComboBox profile, mode;
    juce::Slider amount;
    juce::TextButton relearn { "Re-learn" }, commit { "Turn into bands" }, loadRef { "Load track..." };
    std::unique_ptr<juce::FileChooser> chooser;
    bool refShown = false;
    std::unique_ptr<APVTS::ComboBoxAttachment> aProfile, aMode, aSmooth;
    std::unique_ptr<APVTS::SliderAttachment> aAmount, aTilt, aBass, aBoost, aCut;
    juce::Slider tilt, bass, boost, cut;
    juce::Label tiltL, bassL, boostL, cutL;
    juce::ComboBox smooth;
    PotatoEQProcessor::AutoSnapshot snap;
    juce::String status;
};
