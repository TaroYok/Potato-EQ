#pragma once
#include "Neon.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Knob for the dock: black anodised face, value ring in the band colour, value and caption to the right.
class DockKnob : public juce::Component
{
public:
    explicit DockKnob (const juce::String& cap);
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Slider slider;
    juce::String caption;
    bool showValue = true;
    int knobSize = 62;
};

// Glass menu button: shows a filter-shape glyph, an icon or text, with a small chevron.
class MenuButton : public juce::Button
{
public:
    MenuButton (const juce::String& name) : juce::Button (name) { setTooltip (name); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Path glyph;           // used when not empty
    std::optional<neon::Icon> ic;
    juce::String text;
    juce::Colour accent = neon::violet;
    bool open = false;
};

// The knob dock under the analyzer: everything for the selected band.
class BandDock : public juce::Component, private juce::Timer
{
public:
    // compact = the right-click popover on a node (same controls, laid out in two rows on popover glass)
    explicit BandDock (PotatoEQProcessor&, bool compact = false);
    ~BandDock() override;
    void setBand (int b);
    int getBand() const { return band; }
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void (int)> onDelete;
    std::function<void()> onBandGone;   // compact: the band was deleted elsewhere
    std::function<void (std::unique_ptr<juce::Component>, juce::Rectangle<int> anchorInDock, bool alignRight)> showPopover;

private:
    void timerCallback() override;
    void showShapeMenu();
    void showSlopeMenu();
    void showPlaceMenu();
    void showMore();
    void refreshLook();
    PotatoEQProcessor& proc;
    int band = -1;
    MenuButton shape { "Filter shape" }, slope { "Slope" }, place { "Stereo placement" };
    DockKnob freq { "Frequency" }, gain { "Gain" }, q { "Q" }, thr { "Threshold" }, range { "Range" };
    neon::IconButton dyn { "Dynamic EQ: moves only when this band gets louder than the threshold", neon::Icon::dynamic },
                     sc { "Sidechain: dynamics listen to the sidechain input", neon::Icon::sidechain },
                     spec { "Spectral: only the frequencies that poke out are reduced", neon::Icon::spectral },
                     power { "Band on", neon::Icon::power },
                     del { "Delete band", neon::Icon::trash },
                     more { "More: spectral and dynamics settings", neon::Icon::more };
    std::unique_ptr<APVTS::SliderAttachment> aFreq, aGain, aQ, aThr, aRange;
    std::unique_ptr<APVTS::ButtonAttachment> aDyn, aSc, aSpec;
    bool lastDynamic = false;
    const bool compact;
    juce::TextButton snap;
    double snapHz = 0;
};
