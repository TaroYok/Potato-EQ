#include "Header.h"
#include "../Presets.h"

using namespace juce;

// ---------------------------------------------------------------- presets
String PresetManager::Entry::key() const { return user ? "U:" + file.getFileName() : "F:" + name; }

File PresetManager::userFolder()
{
    return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Potato EQ").getChildFile ("Presets");
}

void PresetManager::refresh()
{
    list.clear();
    const auto& all = presets::all();
    for (int i = 0; i < (int) all.size(); ++i)
        list.push_back ({ all[(size_t) i].name, all[(size_t) i].category, false, i, {} });
    auto dir = userFolder();
    if (dir.isDirectory())
    {
        auto files = dir.findChildFiles (File::findFiles, false, "*.potatoeq");
        std::sort (files.begin(), files.end(), [] (const File& a, const File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
        for (auto& f : files) list.push_back ({ f.getFileNameWithoutExtension(), "User", true, -1, f });
    }
}

int PresetManager::currentIndex() const
{
    const auto& st = proc.apvts.state;
    const String file = st[neon::presetFile].toString(), name = st[neon::presetName].toString();
    for (int i = 0; i < (int) list.size(); ++i)
        if (list[(size_t) i].user ? (file.isNotEmpty() && list[(size_t) i].file.getFullPathName() == file)
                                  : (file.isEmpty() && list[(size_t) i].name == name))
            return i;
    return -1;
}

String PresetManager::currentName() const
{
    const String n = proc.apvts.state[neon::presetName].toString();
    return n.isNotEmpty() ? n : String ("Default (flat)");
}

String PresetManager::currentCategory() const
{
    const String c = proc.apvts.state[neon::presetCat].toString();
    return c.isNotEmpty() ? c : String ("General");
}

void PresetManager::load (int index)
{
    if (! isPositiveAndBelow (index, (int) list.size())) return;
    const auto e = list[(size_t) index];
    proc.undo.beginNewTransaction();
    auto& st = proc.apvts.state;
    if (! e.user)
    {
        const auto& p = presets::all()[(size_t) e.factory];
        proc.applyPreset (e.factory);
        st.setProperty (neon::presetFile, String(), nullptr);
        if (onLoaded) onLoaded (p.selectBand, String (p.hint).isNotEmpty() ? String (p.name) + ":  " + p.hint : String());
    }
    else
    {
        auto xml = XmlDocument::parse (e.file);
        if (xml == nullptr) { if (onLoaded) onLoaded (-1, "Couldn't read " + e.file.getFileName()); return; }
        proc.loadParametersFrom (ValueTree::fromXml (*xml));
        st.setProperty (neon::presetFile, e.file.getFullPathName(), nullptr);
        if (onLoaded) onLoaded (-1, {});
    }
    st.setProperty (neon::presetName, e.name, nullptr);
    st.setProperty (neon::presetCat, e.category, nullptr);
}

void PresetManager::step (int delta)
{
    if (list.empty()) return;
    int i = currentIndex();
    i = i < 0 ? (delta > 0 ? 0 : (int) list.size() - 1) : (i + delta + (int) list.size()) % (int) list.size();
    load (i);
}

static ValueTree parametersOnly (const ValueTree& state)
{
    ValueTree t (state.getType());
    for (const auto& c : state) if (c.hasType ("PARAM")) t.appendChild (c.createCopy(), nullptr);
    return t;
}

bool PresetManager::saveCurrentOver()
{
    const File f (proc.apvts.state[neon::presetFile].toString());
    if (! f.existsAsFile()) return false;
    if (auto xml = parametersOnly (proc.apvts.copyState()).createXml()) return xml->writeTo (f);
    return false;
}

bool PresetManager::saveAs (const String& rawName)
{
    const String name = File::createLegalFileName (rawName.trim()).substring (0, 80);
    if (name.isEmpty()) return false;
    auto dir = userFolder();
    if (! dir.createDirectory()) return false;
    const File f = dir.getChildFile (name + ".potatoeq");
    auto xml = parametersOnly (proc.apvts.copyState()).createXml();
    if (xml == nullptr || ! xml->writeTo (f)) return false;
    auto& st = proc.apvts.state;
    st.setProperty (neon::presetName, name, nullptr);
    st.setProperty (neon::presetCat, String ("User"), nullptr);
    st.setProperty (neon::presetFile, f.getFullPathName(), nullptr);
    refresh();
    return true;
}

bool PresetManager::exportTo (const File& f)
{
    auto xml = parametersOnly (proc.apvts.copyState()).createXml();
    return xml != nullptr && xml->writeTo (f.withFileExtension ("potatoeq"));
}

bool PresetManager::importFrom (const File& f)
{
    if (f.getSize() > 4 * 1024 * 1024) return false;   // presets are small; refuse anything odd
    auto xml = XmlDocument::parse (f);
    if (xml == nullptr || ! ValueTree::fromXml (*xml).hasType (proc.apvts.state.getType())) return false;
    auto dir = userFolder();
    if (! dir.createDirectory()) return false;
    const File dest = dir.getNonexistentChildFile (File::createLegalFileName (f.getFileNameWithoutExtension()), ".potatoeq", false);
    if (! xml->writeTo (dest)) return false;
    refresh();
    for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].file == dest) { load (i); break; }
    return true;
}

bool PresetManager::isFavourite (const Entry& e) const
{
    return StringArray::fromLines (neon::globalSettings().getValue ("favourites")).contains (e.key());
}

void PresetManager::toggleFavourite (const Entry& e)
{
    auto favs = StringArray::fromLines (neon::globalSettings().getValue ("favourites"));
    favs.removeEmptyStrings();
    if (favs.contains (e.key())) favs.removeString (e.key()); else favs.add (e.key());
    neon::globalSettings().setValue ("favourites", favs.joinIntoString ("\n"));
    neon::globalSettings().saveIfNeeded();
}

StringArray PresetManager::categories() const
{
    StringArray c;
    for (auto& p : presets::all()) c.addIfNotAlreadyThere (p.category);
    return c;
}

// ---------------------------------------------------------------- header
void HeaderBar::PresetButton::paintButton (Graphics& g, bool over, bool down)
{
    neon::drawGlassButton (g, getLocalBounds().toFloat(), open ? neon::ButtonLook::open : neon::ButtonLook::normal, neon::violet, over, down);
    auto r = getLocalBounds().reduced (12, 0).withTrimmedRight (14);
    g.setFont (neon::font (13.0f, true));
    const int w = jmin (r.getWidth() - 60, GlyphArrangement::getStringWidthInt (neon::font (13.0f, true), name) + 2);
    g.setColour (neon::text); g.drawText (name, r.removeFromLeft (w), Justification::centredLeft, true);
    r.removeFromLeft (8);
    g.setColour (neon::textFaint); g.setFont (neon::font (11.0f));
    g.drawText (category, r, Justification::centredLeft, true);
    neon::drawChevron (g, { (float) getWidth() - 14.0f, (float) getHeight() * 0.5f }, neon::textMid);
}

HeaderBar::HeaderBar (PotatoEQProcessor& p, PresetManager& pm) : proc (p), presets (pm)
{
    for (auto* b : { &prev, &next, &save, &copy, &undoB, &redoB, &cog }) addAndMakeVisible (*b);
    addAndMakeVisible (presetBtn); addAndMakeVisible (ab); addChildComponent (autoEq);
    prev.onClick = [this] { presets.step (-1); refresh(); };
    next.onClick = [this] { presets.step (1); refresh(); };
    presetBtn.onClick = [this] { if (onPresets) onPresets(); };
    save.onClick = [this] { if (! presets.saveCurrentOver() && onSaveAs) onSaveAs(); };
    save.setTooltip ("Save preset (saves over your own preset, or asks for a name)");
    ab.setTooltip ("A/B: two versions of your settings to compare");
    ab.onChange = [this] (int i) { proc.selectAB (i); };
    copy.onClick = [this] { proc.copyABToOther(); };
    undoB.onClick = [this] { proc.undo.undo(); };
    redoB.onClick = [this] { proc.undo.redo(); };
    cog.onClick = [this] { if (onSettings) onSettings(); };
    autoEq.setTooltip ("Experimental Auto EQ");
    autoEq.onClick = [this] { if (onAutoEq) onAutoEq(); };
    refresh();
    startTimerHz (8);
}

HeaderBar::~HeaderBar() { stopTimer(); }

void HeaderBar::refresh()
{
    presetBtn.name = presets.currentName();
    presetBtn.category = presets.currentCategory();
    presetBtn.repaint();
}

void HeaderBar::setOpen (int which)
{
    presetBtn.open = which == 1; cog.openLook = which == 2;
    autoEq.setToggleState (which == 3, dontSendNotification);
    presetBtn.repaint(); cog.repaint();
}

void HeaderBar::timerCallback()
{
    undoB.setEnabled (proc.undo.canUndo());
    redoB.setEnabled (proc.undo.canRedo());
    ab.setSelected (proc.abSlot());
    autoEq.setVisible (proc.apvts.getRawParameterValue (params::id::experimental)->load() > 0.5f);
    if (presetBtn.name != presets.currentName() || presetBtn.category != presets.currentCategory()) refresh();
}

void HeaderBar::paint (Graphics& g)
{
    // Same logo as Spud Sampler: brushed metal letters pressed into the glass (shadow on the upper lip,
    // light catching the lower one), with the neon tube's violet reflected along the bottom of the metal.
    GlyphArrangement ga;
    ga.addLineOfText (neon::font (27.0f, true), "Potato EQ", 104.0f, getHeight() * 0.5f + 10.0f);
    Path logo;
    ga.createPath (logo);
    const auto b = logo.getBounds();
    g.setColour (Colours::black.withAlpha (0.28f));                       // the recess cut into the glass
    g.strokePath (logo, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Colours::white.withAlpha (0.30f));                       // lower lip catches the light
    g.fillPath (logo, AffineTransform::translation (0.6f, 1.8f));
    g.setColour (Colours::black.withAlpha (0.85f));                       // upper lip in shadow
    g.fillPath (logo, AffineTransform::translation (-0.4f, -1.5f));
    ColourGradient metal (Colour (0xfff7f5ff), 0, b.getY(), Colour (0xff5d5870).interpolatedWith (neon::violet, 0.55f * glow), 0, b.getBottom(), false);
    metal.addColour (0.42, Colour (0xffc9c4d8));
    metal.addColour (0.50, Colour (0xff77728a));                         // the horizon line of polished metal
    metal.addColour (0.58, Colour (0xffdcd6ea).interpolatedWith (neon::core, 0.25f * glow));
    g.setGradientFill (metal);
    g.fillPath (logo);
    {   // fine brushed grain across the letters
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (logo);
        g.setColour (Colours::white.withAlpha (0.07f));
        for (float y = b.getY(); y < b.getBottom(); y += 1.5f) g.drawHorizontalLine ((int) y, b.getX(), b.getRight());
        g.setColour (Colours::black.withAlpha (0.10f));
        for (float y = b.getY() + 0.75f; y < b.getBottom(); y += 3.0f) g.drawHorizontalLine ((int) y, b.getX(), b.getRight());
    }
    g.setColour (Colours::black.withAlpha (0.45f));
    g.strokePath (logo, PathStrokeType (0.6f));
}

void HeaderBar::resized()
{
    const int y = getHeight() / 2 - 15;
    prev.setBounds (426, y, 30, 30);
    presetBtn.setBounds (462, y, 240, 30);
    next.setBounds (708, y, 30, 30);
    save.setBounds (744, y, 30, 30);
    ab.setBounds (810, y, 64, 30);
    copy.setBounds (880, y, 30, 30);
    undoB.setBounds (930, y, 30, 30);
    redoB.setBounds (966, y, 30, 30);
    autoEq.setBounds (1183, y, 86, 30);
    cog.setBounds (1277, y - 1, 34, 32);
}

// ---------------------------------------------------------------- preset browser
class PresetBrowser::List : public Component
{
public:
    List (PresetManager& pm, std::function<void()> close) : presets (pm), closeMe (std::move (close)) {}
    std::vector<int> shown;
    static constexpr int rowH = 30;
    void paint (Graphics& g) override
    {
        const int cur = presets.currentIndex();
        for (int r = 0; r < (int) shown.size(); ++r)
        {
            const auto& e = presets.entries()[(size_t) shown[(size_t) r]];
            auto row = Rectangle<float> (0, (float) (r * rowH), (float) getWidth(), (float) rowH).reduced (0, 1);
            const bool sel = shown[(size_t) r] == cur;
            neon::drawMenuRow (g, row, sel, r == hover);
            if (sel) neon::drawIcon (g, neon::Icon::check, Rectangle<float> (12, 12).withCentre ({ 16, row.getCentreY() }), neon::core, 1.7f);
            g.setColour (sel ? Colours::white : neon::textSoft); g.setFont (neon::font (12.5f, sel));
            g.drawText (e.name, row.withTrimmedLeft (30).withTrimmedRight (110), Justification::centredLeft, true);
            g.setColour (neon::textFaint); g.setFont (neon::font (10.5f));
            g.drawText (e.user ? "User" : "Factory", row.withTrimmedRight (34), Justification::centredRight);
            const bool fav = presets.isFavourite (e);
            neon::drawIcon (g, neon::Icon::star, Rectangle<float> (14, 14).withCentre ({ row.getRight() - 16, row.getCentreY() }),
                            fav ? neon::core : neon::textOff, 1.3f, fav);
        }
    }
    void mouseMove (const MouseEvent& e) override { const int h = e.y / rowH; if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const MouseEvent& e) override
    {
        const int r = e.y / rowH;
        if (! isPositiveAndBelow (r, (int) shown.size())) return;
        const auto& entry = presets.entries()[(size_t) shown[(size_t) r]];
        if (e.x > getWidth() - 32) { presets.toggleFavourite (entry); repaint(); return; }
        presets.load (shown[(size_t) r]);
        repaint();
    }
    void mouseDoubleClick (const MouseEvent&) override { if (closeMe) closeMe(); }
private:
    PresetManager& presets;
    std::function<void()> closeMe;
    int hover = -1;
};

PresetBrowser::PresetBrowser (PresetManager& pm, std::function<void()> close, std::function<void()> saveAs)
    : presets (pm), closeMe (std::move (close)), saveAsFn (std::move (saveAs))
{
    presets.refresh();
    cats.addArray ({ "All presets", "Favorites", "Factory", "User", "-" });
    cats.addArray (presets.categories());
    const String curCat = presets.currentCategory();
    cat = jmax (0, cats.indexOf (curCat));
    search.setTextToShowWhenEmpty ("Search presets", neon::textOff);
    search.setFont (neon::font (12.5f));
    search.setIndents (30, 8);
    search.onTextChange = [this] { rebuild(); };
    addAndMakeVisible (search);
    list = std::make_unique<List> (presets, closeMe);
    view.setViewedComponent (list.get(), false);
    view.setScrollBarsShown (true, false);
    view.setScrollBarThickness (8);
    addAndMakeVisible (view);
    for (auto* b : { &saveAsB, &importB, &exportB }) addAndMakeVisible (*b);
    saveAsB.onClick = [this] { if (saveAsFn) saveAsFn(); };
    importB.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Import a Potato EQ preset", File(), "*.potatoeq;*.xml");
        SafePointer<PresetBrowser> safe (this);
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == File()) return;
            if (! safe->presets.importFrom (fc.getResult()))
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Import", "That file isn't a Potato EQ preset.");
            safe->rebuild();
        });
    };
    exportB.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Export this preset", File::getSpecialLocation (File::userDocumentsDirectory)
                                                     .getChildFile (File::createLegalFileName (presets.currentName()) + ".potatoeq"), "*.potatoeq");
        SafePointer<PresetBrowser> safe (this);
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [safe] (const FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == File()) return;
            safe->presets.exportTo (fc.getResult());
        });
    };
    setSize (470, 458);
    rebuild();
}

PresetBrowser::~PresetBrowser() = default;

void PresetBrowser::rebuild()
{
    list->shown.clear();
    const String q = search.getText().trim();
    const String c = cats[cat];
    const auto& es = presets.entries();
    for (int i = 0; i < (int) es.size(); ++i)
    {
        const auto& e = es[(size_t) i];
        bool ok = c == "All presets" || (c == "Favorites" && presets.isFavourite (e)) || (c == "Factory" && ! e.user) || (c == "User" && e.user) || e.category == c;
        if (q.isNotEmpty()) ok = (e.name.containsIgnoreCase (q) || e.category.containsIgnoreCase (q));   // search looks everywhere
        if (ok) list->shown.push_back (i);
    }
    list->setSize (view.getMaximumVisibleWidth() > 0 ? view.getMaximumVisibleWidth() : 290, jmax (1, (int) list->shown.size() * List::rowH));
    list->repaint();
    repaint();
}

void PresetBrowser::paint (Graphics& g)
{
    neon::PopoverPanel::paint (g);
    neon::drawIcon (g, neon::Icon::search, Rectangle<float> (14, 14).withCentre ({ 32.0f, 28.0f }), neon::textFaint, 1.5f);
    auto ca = catArea();
    int y = ca.getY();
    for (int i = 0; i < cats.size(); ++i)
    {
        if (cats[i] == "-") { g.setColour (Colour (0xffdccdff).withAlpha (0.10f)); g.fillRect (ca.getX() + 8, y + 5, ca.getWidth() - 16, 1); y += 12; continue; }
        auto r = Rectangle<float> ((float) ca.getX(), (float) y, (float) ca.getWidth(), 27.0f);
        neon::drawMenuRow (g, r, i == cat, false);
        g.setColour (i == cat ? Colours::white : neon::textMid); g.setFont (neon::font (12.5f, i == cat));
        g.drawText (cats[i], r.withTrimmedLeft (10), Justification::centredLeft);
        y += 27;
    }
    g.setColour (Colour (0xffdccdff).withAlpha (0.10f));
    g.fillRect (154, 56, 1, getHeight() - 112);
    g.fillRect (0, getHeight() - 48, getWidth(), 1);
    g.setColour (neon::textFaint); g.setFont (neon::font (11.0f));
    g.drawText (String ((int) list->shown.size()) + (list->shown.size() == 1 ? " preset" : " presets"), getLocalBounds().removeFromBottom (48).withTrimmedRight (16), Justification::centredRight);
}

void PresetBrowser::mouseDown (const MouseEvent& e)
{
    auto ca = catArea();
    if (! ca.contains (e.getPosition())) return;
    int y = ca.getY();
    for (int i = 0; i < cats.size(); ++i)
    {
        const int h = cats[i] == "-" ? 12 : 27;
        if (e.y >= y && e.y < y + h && cats[i] != "-") { cat = i; search.clear(); rebuild(); return; }
        y += h;
    }
}

void PresetBrowser::resized()
{
    search.setBounds (12, 12, getWidth() - 24, 32);
    view.setBounds (162, 56, getWidth() - 172, getHeight() - 112);
    list->setSize (view.getMaximumVisibleWidth(), jmax (1, (int) list->shown.size() * List::rowH));
    saveAsB.setBounds (12, getHeight() - 40, 96, 30);
    importB.setBounds (114, getHeight() - 40, 80, 30);
    exportB.setBounds (200, getHeight() - 40, 80, 30);
}

// ---------------------------------------------------------------- settings
class SettingsSheet::Content : public Component
{
public:
    Content (PotatoEQProcessor& p, Callbacks c) : proc (p), cb (std::move (c))
    {
        auto& st = proc.apvts.state;
        theme = (int) st.getProperty (neon::themeId, 0);
        section ("Neon");
        pump.setToggleState ((int) st.getProperty (neon::pumpOn, 1) != 0, dontSendNotification);
        pump.onClick = [this] { proc.apvts.state.setProperty (neon::pumpOn, pump.getToggleState() ? 1 : 0, nullptr); };
        amount.setSliderStyle (Slider::LinearHorizontal); amount.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        amount.setRange (0.0, 1.0, 0.01);
        amount.setValue ((double) (int) st.getProperty (neon::pumpAmount, 70) / 100.0, dontSendNotification);
        amount.onValueChange = [this] { proc.apvts.state.setProperty (neon::pumpAmount, roundToInt (amount.getValue() * 100), nullptr); };
        brightS.setSliderStyle (Slider::LinearHorizontal); brightS.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        brightS.setRange (0.4, 1.0, 0.01);
        brightS.setValue ((double) (int) st.getProperty (neon::brightness, 85) / 100.0, dontSendNotification);
        brightS.onValueChange = [this] { proc.apvts.state.setProperty (neon::brightness, roundToInt (brightS.getValue() * 100), nullptr); };
        addRow ("Brightness", &brightS);
        addRow ("Light pump", &pump, "The glow follows loud peaks");
        addRow ("Pump amount", &amount);
        section ("Analyzer");
        seg ("Show", { "Off", "Pre", "Post", "Both" }, (int) param (params::id::analyzer), [this] (int i) { setParam (params::id::analyzer, i); });
        seg ("EQ range", { String (CharPointer_UTF8 ("\xc2\xb1" "3")), String (CharPointer_UTF8 ("\xc2\xb1" "6")), String (CharPointer_UTF8 ("\xc2\xb1" "12")), String (CharPointer_UTF8 ("\xc2\xb1" "30")) },
             (int) param (params::id::range), [this] (int i) { setParam (params::id::range, i); });
        anaSeg ("Spectrum range", { "60 dB", "90 dB", "120 dB" }, ana::range, 1);
        anaSeg ("Speed", { "Slow", "Medium", "Fast" }, ana::speed, 1);
        anaSeg ("Resolution", { "Low", "Med", "High", "Max" }, ana::resolution, 2);
        anaSeg ("Tilt", { "0", "3", "4.5", "6 dB/oct" }, ana::tilt, 2);
        anaSeg ("Smoothing", { "Off", "1/24", "1/12", "1/6", "1/3" }, ana::smoothing, 2);
        anaSeg ("View", { "Spectrum", "Spectrogram" }, ana::view, 0);
        {
            static const int fillMap[] = { 1, 0, 2, 3 };   // shown order: Gel, Line, Heat, Slices
            const int cur = ana::get (st, ana::fill, 1);
            int shown = 0; for (int i = 0; i < 4; ++i) if (fillMap[i] == cur) shown = i;
            seg ("Fill", { "Gel", "Line", "Heat", "Slices" }, shown, [this] (int i) { proc.apvts.state.setProperty (ana::fill, fillMap[i], nullptr); });
        }
        anaSwitch ("Peak hold", ana::peakHold, 0, true);
        anaSwitch ("Note grid (C1, C2 ...)", ana::noteGrid, 1);
        anaSwitch ("Sidechain spectrum", ana::showSc, 1);
        anaSwitch ("Highlight collisions", ana::collide, 1);
        {
            auto* s = makeSwitch (ana::get (st, ana::freeze, 0) != 0);
            s->onClick = [this, s] { proc.apvts.state.setProperty (ana::freeze, s->getToggleState() ? 1 : 0, nullptr); };
            addRow ("Freeze analyzer", s);
        }
        // processing + output
        section ("Processing");
        seg ("Phase", { "Zero latency", "Linear phase" }, (int) param (params::id::phaseMode), [this] (int i) { setParam (params::id::phaseMode, i); });
        {
            scaleS.setSliderStyle (Slider::LinearHorizontal); scaleS.setTextBoxStyle (Slider::TextBoxRight, false, 52, 20);
            aScale = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, params::id::gainScale, scaleS);
            scaleS.setTextValueSuffix (" %");
            addRow ("Gain scale", &scaleS, "Scales every band's gain", 190);
            aAutoGain = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, params::id::autoGain, autoGain);
            addRow ("Auto gain", &autoGain, "Keeps the level steady while you EQ");
        }
        section ("Tools");
        {
            aExp = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, params::id::experimental, experimental);
            addRow ("Experimental tools", &experimental, "Shows the Auto EQ in the header");
        }
        section ("Interface");
        {
            const float sc = (float) neon::globalSettings().getDoubleValue ("uiScale", 1.0);
            int cur = 2; for (int i = 0; i < (int) neon::scales.size(); ++i) if (std::abs (neon::scales[(size_t) i] - sc) < 0.01f) cur = i;
            seg ("Size", neon::scaleNames, cur, [this] (int i) { if (cb.scale) cb.scale (i); });
        }
        layoutRows();
    }

    void paint (Graphics& g) override
    {
        g.setColour (neon::textDim); g.setFont (neon::font (11.5f, true));
        g.drawText ("Theme", 16, 8, 200, 16, Justification::centredLeft);
        for (int t = 0; t < 2; ++t)
        {
            auto card = themeCard (t);
            {
                Graphics::ScopedSaveState ss (g);
                Path clip; clip.addRoundedRectangle (card, 12.0f);
                g.reduceClipRegion (clip);
                g.setOpacity (1.0f);
                g.drawImage (neon::themeThumb (t), card, RectanglePlacement::fillDestination);
            }
            if (t == theme)
            {
                g.setColour (neon::violet.withAlpha (0.35f)); g.drawRoundedRectangle (card.expanded (2.0f), 14.0f, 3.0f);
                g.setColour (neon::violet); g.drawRoundedRectangle (card, 12.0f, 1.5f);
                auto tick = Rectangle<float> (18, 18).withCentre ({ card.getRight() - 15, card.getY() + 15 });
                g.setColour (neon::violet); g.fillEllipse (tick);
                neon::drawIcon (g, neon::Icon::check, tick.reduced (4), Colours::white, 2.0f);
            }
            else { g.setColour (Colour (0xffdccdff).withAlpha (0.16f)); g.drawRoundedRectangle (card, 12.0f, 1.0f); }
            g.setColour (t == theme ? Colours::white : neon::textMid); g.setFont (neon::font (12.5f, t == theme));
            g.drawText (neon::themeNames[t], card.withY (card.getBottom() + 6).withHeight (16), Justification::centredLeft);
        }
        for (auto& r : rows)
        {
            if (r.isSection)
            {
                g.setColour (neon::textDim); g.setFont (neon::font (11.5f, true));
                g.drawText (r.label, 16, r.y + 6, 300, 16, Justification::centredLeft);
                continue;
            }
            g.setColour (neon::textSoft); g.setFont (neon::font (12.5f));
            const int lh = r.hint.isNotEmpty() ? 16 : 34;
            g.drawText (r.label, 16, r.hint.isNotEmpty() ? r.y + 2 : r.y, 160, lh, Justification::centredLeft);
            if (r.hint.isNotEmpty()) { g.setColour (neon::textFaint); g.setFont (neon::font (10.5f)); g.drawText (r.hint, 16, r.y + 18, 200, 14, Justification::centredLeft); }
        }
    }
    void mouseDown (const MouseEvent& e) override
    {
        for (int t = 0; t < 2; ++t)
            if (themeCard (t).contains (e.position) && t != theme) { theme = t; repaint(); if (cb.theme) cb.theme (t); }
    }
    int totalHeight = 0;

private:
    struct Row { String label, hint; Component* c = nullptr; int width = 0; bool isSection = false; int y = 0; };
    Rectangle<float> themeCard (int t) const { return { 16.0f + (float) t * 176.0f, 30.0f, 166.0f, 86.0f }; }
    float param (const String& id) { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const String& id, int i) { proc.undo.beginNewTransaction(); proc.setParam (id, (float) i); }
    void addRow (const String& label, Component* c, const String& hint = {}, int width = 0)
    {
        rows.push_back ({ label, hint, c, width, false, 0 });
        addAndMakeVisible (c);
    }
    void section (const String& t) { rows.push_back ({ t, {}, nullptr, 0, true, 0 }); }
    neon::Switch* makeSwitch (bool on) { auto* s = switches.add (new neon::Switch()); s->setToggleState (on, dontSendNotification); return s; }
    void seg (const String& label, const StringArray& opts, int sel, std::function<void (int)> fn)
    {
        auto* s = segs.add (new neon::Segmented (opts));
        s->setSelected (jlimit (0, opts.size() - 1, sel));
        s->onChange = std::move (fn);
        rows.push_back ({ label, {}, s, 0, false, 0 });
        addAndMakeVisible (s);
    }
    void anaSeg (const String& label, const StringArray& opts, const Identifier& id, int def)
    {
        seg (label, opts, ana::get (proc.apvts.state, id, def), [this, id] (int i) { proc.apvts.state.setProperty (id, i, nullptr); });
    }
    void anaSwitch (const String& label, const Identifier& id, int def, bool clearsPeak = false)
    {
        auto* s = makeSwitch (ana::get (proc.apvts.state, id, def) != 0);
        s->onClick = [this, s, id, clearsPeak]
        {
            proc.apvts.state.setProperty (id, s->getToggleState() ? 1 : 0, nullptr);
            if (clearsPeak && cb.clearPeak) cb.clearPeak();
        };
        addRow (label, s);
    }
    void layoutRows()
    {
        int y = 146;
        bool first = true;
        for (auto& r : rows)
        {
            if (r.isSection) { y += first ? 0 : 8; r.y = y; y += 26; first = false; continue; }
            r.y = y;
            if (r.c != nullptr)
            {
                if (dynamic_cast<neon::Segmented*> (r.c) != nullptr) r.c->setBounds (getWidthOr() - 16 - 196, y + 3, 196, 28);
                else if (dynamic_cast<Slider*> (r.c) != nullptr) r.c->setBounds (getWidthOr() - 16 - (r.width > 0 ? r.width : 150), y + 6, r.width > 0 ? r.width : 150, 22);
                else r.c->setBounds (getWidthOr() - 16 - 40, y + 7, 40, 20);
            }
            y += 34;
        }
        totalHeight = y + 12;
    }
    int getWidthOr() const { return getWidth() > 0 ? getWidth() : 364; }
public:
    void resized() override { layoutRows(); }
private:
    PotatoEQProcessor& proc;
    Callbacks cb;
    int theme = 0;
    std::vector<Row> rows;
    OwnedArray<neon::Segmented> segs;
    OwnedArray<neon::Switch> switches;
    neon::Switch pump;
    Slider amount, scaleS, brightS;
    neon::Switch autoGain, experimental;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> aScale;
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> aAutoGain, aExp;
};

SettingsSheet::SettingsSheet (PotatoEQProcessor& p, Callbacks cb)
{
    content = std::make_unique<Content> (p, std::move (cb));
    content->setSize (364, 10);
    content->resized();
    content->setSize (364, content->totalHeight);
    view.setViewedComponent (content.get(), false);
    view.setScrollBarsShown (true, false);
    view.setScrollBarThickness (8);
    addAndMakeVisible (view);
    setSize (380, jmin (640, content->totalHeight + 16));
}

SettingsSheet::~SettingsSheet() = default;

void SettingsSheet::resized()
{
    view.setBounds (getLocalBounds().reduced (0, 8));
    content->setSize (view.getMaximumVisibleWidth(), content->totalHeight);
}
