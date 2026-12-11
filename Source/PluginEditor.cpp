#include "PluginEditor.h"

using namespace juce;
namespace L = neon::layout;

PotatoEQEditor::PotatoEQEditor (PotatoEQProcessor& p)
    : AudioProcessorEditor (&p), proc (p), display (p), dock (p), meter (p)
{
    ++theme::openEditors();
    theme::setUiFont (2);   // Inter
    theme::applyNeon();
    setLookAndFeel (&lnf);
    auto& st = proc.apvts.state;
    if (! st.hasProperty (neon::themeId)) st.setProperty (neon::themeId, neon::globalSettings().getIntValue ("theme", 0), nullptr);
    if (! st.hasProperty (ana::fill)) st.setProperty (ana::fill, 1, nullptr);   // neon gel spectrum
    st.setProperty (ana::freeze, 0, nullptr);                                     // freeze is momentary (not saved)

    addAndMakeVisible (glass);
    glass.addAndMakeVisible (header);
    glass.addAndMakeVisible (display);
    glass.addAndMakeVisible (dock);
    glass.addAndMakeVisible (meter);
    addChildComponent (popovers);   // above the glass, so its reflections don't paint over menus
    menuLayer.setInterceptsMouseClicks (false, true);
    menuLayer.setAlwaysOnTop (true);
    addAndMakeVisible (menuLayer);
    lnf.menuLayer = &menuLayer;
    glass.addMouseListener (this, true);
    popovers.addMouseListener (this, true);

    display.onSelectionChanged = [this] (int b) { dock.setBand (b); };
    dock.onDelete = [this] (int b)
    {
        proc.setParam (params::bandId (b, "used"), 0.0f);
        proc.setParam (params::bandId (b, "gain"), 0.0f);
        display.setSelected (-1);
    };
    dock.showPopover = [this] (std::unique_ptr<Component> c, Rectangle<int> a, bool right) { showPopover (std::move (c), a + dock.getPosition(), right); };
    display.onBandMenu = [this] (int b, Point<float> node) { showBandPopover (b, node); };
    meter.showPopover = [this] (std::unique_ptr<Component> c, Rectangle<int> a, bool right) { showPopover (std::move (c), a + meter.getPosition(), right); };
    header.onPresets = [this] { showPresets(); };
    header.onSettings = [this] { showSettings(); };
    header.onAutoEq = [this] { showAutoEq(); };
    header.onSaveAs = [this] { askPresetName(); };
    popovers.onClose = [this] { header.setOpen (0); };
    presets.onLoaded = [this] (int sel, const String& msg)
    {
        display.setSelected (sel);
        if (msg.isNotEmpty()) display.showMessage (msg);
        header.refresh();
    };

    // controls don't hold on to the keyboard, so the space bar reaches the host (play/stop)
    setWantsKeyboardFocus (false);
    neon::passKeysToHost (*this);

    lightsOn = false;
    for (int b = 0; b < arc::kNumBands; ++b) if (proc.bandSettings (b).used) lightsOn = true;
    light = lightsOn ? 1.0f : 0.0f;
    lightTime = 1.0;

    setResizable (false, false);
    const float sc = (float) neon::globalSettings().getDoubleValue ("uiScale", 1.0);
    int idx = 2;
    for (int i = 0; i < (int) neon::scales.size(); ++i) if (std::abs (neon::scales[(size_t) i] - sc) < 0.01f) idx = i;
    setUiScaleIndex (idx);
    lastTick = Time::getMillisecondCounter();
    startTimerHz (30);
}

PotatoEQEditor::~PotatoEQEditor()
{
    stopTimer();
    lnf.menuLayer = nullptr;
    glass.removeMouseListener (this);
    popovers.removeMouseListener (this);
    setLookAndFeel (nullptr);
    if (--theme::openEditors() == 0) { theme::uiRegular() = nullptr; theme::uiBold() = nullptr; }
}

int PotatoEQEditor::themeIndex() const { return jlimit (0, 1, (int) proc.apvts.state.getProperty (neon::themeId, 0)); }

void PotatoEQEditor::setTheme (int t)
{
    proc.apvts.state.setProperty (neon::themeId, jlimit (0, 1, t), nullptr);
    neon::globalSettings().setValue ("theme", jlimit (0, 1, t));
    neon::globalSettings().saveIfNeeded();
    glass.repaint();
}

void PotatoEQEditor::setUiScaleIndex (int i)
{
    i = jlimit (0, (int) neon::scales.size() - 1, i);
    scale = neon::scales[(size_t) i];
    neon::globalSettings().setValue ("uiScale", (double) scale);
    neon::globalSettings().saveIfNeeded();
    setSize (roundToInt (L::width * scale), roundToInt (L::height * scale));
    resized();
}

void PotatoEQEditor::resized()
{
    glass.setBounds (0, 0, L::width, L::height);
    glass.setTransform (AffineTransform::scale (scale));
    header.setBounds (0, L::headerCentre - 30, L::width, 60);
    display.setBounds (L::analyzer);
    dock.setBounds (L::dock);
    meter.setBounds (L::meter);
    popovers.setBounds (0, 0, L::width, L::height);
    popovers.setTransform (AffineTransform::scale (scale));
    menuLayer.setBounds (0, 0, L::width, L::height);
    menuLayer.setTransform (AffineTransform::scale (scale));
}

void PotatoEQEditor::paint (Graphics& g) { g.fillAll (neon::page); }

void PotatoEQEditor::mouseDown (const MouseEvent&) { proc.undo.beginNewTransaction(); }

// ---------------------------------------------------------------- glass
const PotatoEQEditor::Glass::Cache& PotatoEQEditor::Glass::sized (Graphics& g)
{
    const float ps = jlimit (0.25f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int t = ed.themeIndex();
    if (std::abs (ps - cache.ps) > 0.001f || t != cache.theme)
    {
        cache.ps = ps; cache.theme = t;
        const int w = roundToInt (L::width * ps), h = roundToInt (L::height * ps);
        auto fit = [w, h] (const Image& src) { return src.rescaled (w, h, Graphics::highResamplingQuality); };
        cache.off = fit (neon::panelImage (t, 0));
        cache.rest = fit (neon::panelImage (t, 1));
        cache.peak = fit (neon::panelImage (t, 2));
        if (cache.ovOff.getWidth() != w) { cache.ovOff = fit (neon::overlayImage (false)); cache.ovOn = fit (neon::overlayImage (true)); }
    }
    return cache;
}

void PotatoEQEditor::Glass::blit (Graphics& g, const Image& img, float alpha) const
{
    if (alpha <= 0.002f || ! img.isValid()) return;
    g.setOpacity (jlimit (0.0f, 1.0f, alpha));
    g.drawImageTransformed (img, AffineTransform::scale (1.0f / cache.ps));
    g.setOpacity (1.0f);
}

void PotatoEQEditor::Glass::paint (Graphics& g)
{
    const auto& c = sized (g);
    g.setOpacity (1.0f);
    g.drawImageTransformed (c.off, AffineTransform::scale (1.0f / c.ps));
    blit (g, c.rest, ed.light * ed.bright);
    blit (g, c.peak, ed.light * ed.pump * ed.bright);
}

void PotatoEQEditor::Glass::paintOverChildren (Graphics& g)
{
    // faint sheet reflections over the windows (the glass covers everything)
    const auto& c = sized (g);
    blit (g, c.ovOff, 1.0f - ed.light);
    blit (g, c.ovOn, ed.light);
}

void PotatoEQEditor::repaintFrame()
{   // only the glass around the windows: the windows themselves don't change with the pump
    glass.repaint (0, 0, L::width, L::analyzer.getY());
    glass.repaint (0, L::dock.getBottom(), L::width, L::height - L::dock.getBottom());
    glass.repaint (0, L::analyzer.getY(), L::analyzer.getX(), L::dock.getBottom() - L::analyzer.getY());
    glass.repaint (L::analyzer.getX(), L::analyzer.getBottom(), L::analyzer.getWidth(), L::dock.getY() - L::analyzer.getBottom());
    glass.repaint (L::analyzer.getRight(), L::analyzer.getY(), L::meter.getX() - L::analyzer.getRight(), L::dock.getBottom() - L::analyzer.getY());
    glass.repaint (L::meter.getRight(), L::analyzer.getY(), L::width - L::meter.getRight(), L::dock.getBottom() - L::analyzer.getY());
}

void PotatoEQEditor::timerCallback()
{
    const auto now = Time::getMillisecondCounter();
    const float dt = jlimit (0.001f, 0.2f, (float) (now - lastTick) / 1000.0f);
    lastTick = now;

    // lights follow the bands: off with none, a short flicker as the first one appears
    bool any = false;
    for (int b = 0; b < arc::kNumBands && ! any; ++b) any = proc.bandSettings (b).used;
    if (any != lightsOn) { lightsOn = any; lightTime = 0.0; }
    const float before = light;
    if (lightTime < 1.0)
    {
        lightTime += dt;
        const float t = (float) lightTime;
        if (lightsOn)
        {   // warm up over ~400 ms with one soft flicker
            if (t < 0.14f) light = 0.55f * t / 0.14f;
            else if (t < 0.17f) light = 0.55f - (0.17f * (t - 0.14f) / 0.03f);
            else if (t < 0.40f) light = 0.38f + 0.62f * (t - 0.17f) / 0.23f;
            else { light = 1.0f; lightTime = 1.0; }
        }
        else
        {
            light = jmax (0.0f, 1.0f - t / 0.25f);
            if (t >= 0.25f) lightTime = 1.0;
        }
    }
    else light = lightsOn ? 1.0f : 0.0f;

    // light pump: peaks above about -6 dBFS push the tube up to its full brightness, ~15 ms in, ~300 ms out
    const auto& st = proc.apvts.state;
    const bool pumpOn = (int) st.getProperty (neon::pumpOn, 1) != 0;
    const float amount = (float) (int) st.getProperty (neon::pumpAmount, 70) / 100.0f;
    const float br = jlimit (0.4f, 1.0f, (float) (int) st.getProperty (neon::brightness, 85) / 100.0f);
    const bool brChanged = std::abs (br - bright) > 0.001f;
    bright = br;
    const float pk = proc.takeOutputPeak();
    const float pkDb = Decibels::gainToDecibels (pk, -100.0f);
    const float k = jlimit (0.0f, 1.0f, (pkDb + 6.0f) / 6.0f);
    env = jmax (k, env * std::exp (-dt / 0.3f));
    pump = pumpOn ? env * amount : 0.0f;

    if (std::abs (light - before) > 0.0005f || brChanged) glass.repaint();
    else if (std::abs (pump - lastPump) > 0.01f && light > 0.001f) repaintFrame();
    if (std::abs (pump - lastPump) > 0.01f) lastPump = pump;

    const float glow = light * (0.55f + 0.45f * pump);
    if (std::abs (glow - header.glow) > 0.01f) { header.glow = glow; header.repaint(); }
}

// ---------------------------------------------------------------- popovers
void PotatoEQEditor::showBandPopover (int b, Point<float> nodeInDisplay)
{
    auto c = std::make_unique<BandDock> (proc, true);
    auto* raw = c.get();
    raw->setBand (b);
    SafePointer<PotatoEQEditor> safe (this);
    raw->onDelete = [safe] (int band)
    {
        if (safe == nullptr) return;
        safe->dock.onDelete (band);
        safe->popovers.close();
    };
    raw->onBandGone = [safe] { if (safe != nullptr) MessageManager::callAsync ([safe] { if (safe != nullptr) safe->popovers.close(); }); };
    raw->showPopover = [safe, raw] (std::unique_ptr<Component> more, Rectangle<int> a, bool right)
    {
        if (safe == nullptr) return;
        const auto anchor = a + raw->getPosition();
        safe->showPopover (std::move (more), anchor, right);
    };
    const auto p = (nodeInDisplay + display.getPosition().toFloat()).roundToInt();
    showPopover (std::move (c), Rectangle<int> (raw->getWidth(), 22).withCentre (p), false);
}

void PotatoEQEditor::showPopover (std::unique_ptr<Component> c, Rectangle<int> anchor, bool alignRight, int which)
{
    popovers.show (std::move (c), anchor, alignRight);
    header.setOpen (which);
}

void PotatoEQEditor::showPresets()
{
    if (popovers.isOpen() && dynamic_cast<PresetBrowser*> (popovers.content()) != nullptr) { popovers.close(); return; }
    SafePointer<PotatoEQEditor> safe (this);
    auto b = std::make_unique<PresetBrowser> (presets, [safe] { if (safe != nullptr) safe->popovers.close(); },
                                              [safe] { if (safe != nullptr) { safe->popovers.close(); safe->askPresetName(); } });
    showPopover (std::move (b), header.presetBounds().translated (-36, header.getY()), false, 1);
}

void PotatoEQEditor::showSettings()
{
    if (popovers.isOpen() && dynamic_cast<SettingsSheet*> (popovers.content()) != nullptr) { popovers.close(); return; }
    SafePointer<PotatoEQEditor> safe (this);
    SettingsSheet::Callbacks cb;
    cb.theme = [safe] (int t) { if (safe != nullptr) safe->setTheme (t); };
    cb.scale = [safe] (int i)
    {   // resize after the click has been handled
        MessageManager::callAsync ([safe, i] { if (safe != nullptr) { safe->popovers.close(); safe->setUiScaleIndex (i); } });
    };
    cb.clearPeak = [safe] { if (safe != nullptr) safe->display.clearPeakHold(); };
    showPopover (std::make_unique<SettingsSheet> (proc, std::move (cb)), header.cogBounds().translated (0, header.getY()), true, 2);
}

class AutoEqSheet : public neon::PopoverPanel
{
public:
    explicit AutoEqSheet (PotatoEQProcessor& p) : panel (p) { addAndMakeVisible (panel); setSize (320, 470); }
    void resized() override { panel.setBounds (getLocalBounds().reduced (8)); }
    AutoPanel panel;
};

void PotatoEQEditor::showAutoEq()
{
    if (popovers.isOpen() && dynamic_cast<AutoEqSheet*> (popovers.content()) != nullptr) { popovers.close(); return; }
    showPopover (std::make_unique<AutoEqSheet> (proc), header.autoEqBounds().translated (0, header.getY()), true, 3);
}

void PotatoEQEditor::askPresetName()
{
    auto* w = new AlertWindow ("Save preset", "Name for this preset:", MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", presets.currentName() == "Default (flat)" ? String ("My preset") : presets.currentName());
    w->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<PotatoEQEditor> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe != nullptr && r == 1)
        {
            if (! safe->presets.saveAs (w->getTextEditorContents ("name")))
                safe->display.showMessage ("Couldn't save the preset. Try another name.");
            else safe->display.showMessage ("Saved " + safe->presets.currentName());
            safe->header.refresh();
        }
    }), true);
}
