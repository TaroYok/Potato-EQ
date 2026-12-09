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
    juce::String offText { juce::CharPointer_UTF8 ("\xe2\x80\x93") };   // shown instead of the value while disabled
};

// Hold to hear only this band; drag sideways while holding to sweep its frequency.
class SoloButton : public neon::IconButton
{
public:
    SoloButton() : neon::IconButton ("Solo: hold to hear only what this band works on (for cuts: what it removes). Drag sideways to sweep the frequency.", neon::Icon::solo) {}
    void mouseDown (const juce::MouseEvent& e) override { neon::IconButton::mouseDown (e); if (isEnabled() && e.mods.isLeftButtonDown()) hold (true); }
    void mouseDrag (const juce::MouseEvent& e) override { if (held && onSweep) onSweep ((float) e.getDistanceFromDragStartX() * (e.mods.isShiftDown() ? 0.15f : 1.0f)); }
    void mouseUp (const juce::MouseEvent& e) override { hold (false); neon::IconButton::mouseUp (e); }
    void hold (bool on) { if (on == held) return; held = on; setToggleState (on, juce::dontSendNotification); if (onHold) onHold (on); }
    std::function<void (bool)> onHold;
    std::function<void (float)> onSweep;   // pixels from where the drag started
private:
    bool held = false;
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

// FabFilter-style on/off dot with a label (used in the node popover).
class DotToggle : public juce::Button
{
public:
    DotToggle (const juce::String& label, const juce::String& tip) : juce::Button (label) { setTooltip (tip); setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour accent = neon::violet;
    bool warn = false;          // amber ring: on, but nothing is coming in
    juce::String shownText;     // overrides the label when set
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
    SoloButton solo;
    double soloStartFreq = 0;
    neon::IconButton dyn { "Dynamic EQ: moves only when this band gets louder than the threshold", neon::Icon::dynamic },
                     sc { "Sidechain: dynamics listen to the sidechain input", neon::Icon::sidechain },
                     spec { "Spectral: only the frequencies that poke out are reduced", neon::Icon::spectral },
                     power { "Band on", neon::Icon::power },
                     del { "Delete band", neon::Icon::trash },
                     more { "More: auto threshold, attack, release and spectral settings", neon::Icon::more };
    std::unique_ptr<APVTS::SliderAttachment> aFreq, aGain, aQ, aThr, aRange;
    std::unique_ptr<APVTS::ButtonAttachment> aDyn, aSc, aSpec;
    bool lastDynamic = false;
    const bool compact;
    double snapHz = 0;
    DotToggle dynDot { "Dynamic", "Dynamic EQ: the band moves only when this frequency range gets louder than the threshold. "
                                  "Threshold and Range appear in the dock below." },
              specDot { "Spectral", "Spectral: only the frequencies that poke out are reduced (it switches Dynamic on)." },
              scDot { "Sidechain", "Sidechain: the band listens to another track instead of this one. In FL Studio: select the other "
                                   "track in the mixer, right-click this track's send arrow, choose \"Sidechain to this track\", then in this "
                                   "plugin's wrapper settings (gear) > Processing > Connections set the sidechain input to that track." };
    std::unique_ptr<APVTS::ButtonAttachment> aDynDot, aSpecDot, aScDot;
    float scEnv = 0.0f;
    void showCompactMore();
};
