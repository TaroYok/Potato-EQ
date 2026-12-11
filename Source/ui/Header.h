#pragma once
#include "Neon.h"

// Factory presets plus the user's own (saved as files), favourites, and which one is loaded.
class PresetManager
{
public:
    struct Entry { juce::String name, category; bool user = false; int factory = -1; juce::File file; juce::String key() const; };
    explicit PresetManager (PotatoEQProcessor& p) : proc (p) { refresh(); }
    void refresh();
    const std::vector<Entry>& entries() const { return list; }
    int currentIndex() const;                       // -1 if the current settings aren't a listed preset
    juce::String currentName() const;
    juce::String currentCategory() const;
    void load (int index);
    void step (int delta);
    bool saveCurrentOver();                         // re-saves the loaded user preset; false if it isn't one
    bool saveAs (const juce::String& name);
    bool exportTo (const juce::File&);
    bool importFrom (const juce::File&);
    bool isFavourite (const Entry&) const;
    void toggleFavourite (const Entry&);
    juce::StringArray categories() const;           // factory categories in order
    static juce::File userFolder();
    std::function<void (int selectBand, const juce::String& message)> onLoaded;
private:
    PotatoEQProcessor& proc;
    std::vector<Entry> list;
};

// The header on the glass above the tube.
class HeaderBar : public juce::Component, private juce::Timer
{
public:
    HeaderBar (PotatoEQProcessor&, PresetManager&);
    ~HeaderBar() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onPresets, onSettings, onAutoEq, onSaveAs;
    float glow = 0.0f;   // neon light x pump, set by the editor; tints the logo's metal
    juce::Rectangle<int> presetBounds() const { return presetBtn.getBounds(); }
    juce::Rectangle<int> cogBounds() const { return cog.getBounds(); }
    juce::Rectangle<int> autoEqBounds() const { return autoEq.getBounds(); }
    void setOpen (int which);   // 0 none, 1 presets, 2 settings, 3 auto EQ
    void refresh();

private:
    void timerCallback() override;
    class PresetButton : public juce::Button
    {
    public:
        PresetButton() : juce::Button ("Presets") { setTooltip ("Presets"); }
        void paintButton (juce::Graphics&, bool over, bool down) override;
        juce::String name, category;
        bool open = false;
    };
    PotatoEQProcessor& proc;
    PresetManager& presets;
    neon::IconButton prev { "Previous preset", neon::Icon::prev }, next { "Next preset", neon::Icon::next },
                     save { "Save preset", neon::Icon::save }, copy { "Copy this side to the other (A/B)", neon::Icon::copy },
                     undoB { "Undo", neon::Icon::undo }, redoB { "Redo", neon::Icon::redo }, cog { "Settings", neon::Icon::cog };
    juce::TextButton autoEq { "Auto EQ" };
    PresetButton presetBtn;
    neon::Segmented ab { { "A", "B" } };
};

// Preset browser (popover): search, categories, list with favourite stars, Save as / Import / Export.
class PresetBrowser : public neon::PopoverPanel
{
public:
    PresetBrowser (PresetManager&, std::function<void()> close, std::function<void()> saveAs);
    ~PresetBrowser() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    class List;
    void rebuild();
    PresetManager& presets;
    std::function<void()> closeMe, saveAsFn;
    juce::TextEditor search;
    juce::StringArray cats;
    int cat = 0;
    std::unique_ptr<List> list;
    juce::Viewport view;
    juce::TextButton saveAsB { "Save as..." }, importB { "Import" }, exportB { "Export" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> catArea() const { return { 10, 56, 140, getHeight() - 112 }; }
};

class EqDisplay;
// Settings sheet (popover from the cog).
class SettingsSheet : public neon::PopoverPanel
{
public:
    struct Callbacks { std::function<void (int)> theme, scale; std::function<void()> clearPeak; };
    SettingsSheet (PotatoEQProcessor&, Callbacks);
    ~SettingsSheet() override;
    void resized() override;
private:
    class Content;
    juce::Viewport view;
    std::unique_ptr<Content> content;
};
