#pragma once
#include "PluginProcessor.h"
#include "ui/EqDisplay.h"
#include "ui/Panels.h"
#include "ui/Neon.h"
#include "ui/Dock.h"
#include "ui/MeterColumn.h"
#include "ui/Header.h"

// Redesign 2: one sheet of smoked glass (pre-rendered per theme) with a neon tube around three windows -
// the analyzer, the band dock and the loudness meter - and a header above the tube.
class PotatoEQEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PotatoEQEditor (PotatoEQProcessor&);
    ~PotatoEQEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;   // every click starts a new undo step

    void setTheme (int);          // 0 Topography, 1 Soft black pearl
    void setUiScaleIndex (int);   // neon::scales
    EqDisplay& getDisplay() { return display; }
    BandDock& getDock() { return dock; }
    void showSettings();
    void showBandPopover (int band, juce::Point<float> nodeInDisplay);
    void showPresets();

private:
    class Glass : public juce::Component
    {
    public:
        explicit Glass (PotatoEQEditor& e) : ed (e) { setOpaque (true); }
        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        PotatoEQEditor& ed;
    private:
        // the artwork, resized once to the screen's pixel size so painting is a plain copy
        struct Cache { float ps = 0; int theme = -1; juce::Image off, rest, peak, ovOff, ovOn; };
        Cache cache;
        const Cache& sized (juce::Graphics&);
        void blit (juce::Graphics&, const juce::Image&, float alpha) const;
    };
    void timerCallback() override;
    void showPopover (std::unique_ptr<juce::Component>, juce::Rectangle<int> anchor, bool alignRight, int which = 0);
    void showAutoEq();
    void askPresetName();
    void repaintFrame();
    int themeIndex() const;

    PotatoEQProcessor& proc;
    neon::LookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    PresetManager presets { proc };
    Glass glass { *this };
    HeaderBar header { proc, presets };
    EqDisplay display;
    BandDock dock;
    MeterColumn meter;
    neon::PopoverHost popovers;
    juce::Component menuLayer;   // menus open in here, above everything
    float scale = 1.0f;

    // lights: off with no bands, a short flicker when the first band appears; pump follows loud peaks
    float light = 0.0f, pump = 0.0f, env = 0.0f, lastPump = -1.0f, bright = 0.85f;
    double lightTime = 0.0;
    bool lightsOn = false;
    juce::uint32 lastTick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PotatoEQEditor)
};
