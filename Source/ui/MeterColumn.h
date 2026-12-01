#pragma once
#include "Neon.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Loudness meter in its own window on the right: LUFS / dB switch, big readout, bars, output gain and
// the loudness sheet (target, match, auto level, limiter).
class MeterColumn : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit MeterColumn (PotatoEQProcessor&);
    ~MeterColumn() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (std::unique_ptr<juce::Component>, juce::Rectangle<int> anchor, bool alignRight)> showPopover;

private:
    void timerCallback() override;
    void drawBar (juce::Graphics&, juce::Rectangle<float>, float value, float hold, float lo, float hi, float warn, const juce::String& label);
    juce::Rectangle<float> barArea() const { return { 0, 128, (float) getWidth(), 252 }; }
    PotatoEQProcessor& proc;
    neon::Segmented units { { "LUFS", "dB" } };
    juce::Slider out;
    std::unique_ptr<APVTS::SliderAttachment> aOut;
    juce::TextButton target;
    arc::LoudnessMeter::Readings r, in;
    float gr = 0;
};
