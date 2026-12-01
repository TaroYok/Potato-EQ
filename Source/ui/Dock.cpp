#include "Dock.h"

using namespace juce;

// ---------------------------------------------------------------- knob
DockKnob::DockKnob (const String& cap) : caption (cap)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setDoubleClickReturnValue (false, 0.0);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
}

void DockKnob::resized()
{
    slider.setBounds (0, (getHeight() - knobSize) / 2, knobSize, knobSize);
}

void DockKnob::paint (Graphics& g)
{
    auto r = getLocalBounds().withTrimmedLeft (knobSize + 4);
    const bool compact = knobSize < 56;
    auto block = r.withSizeKeepingCentre (r.getWidth(), 34);
    if (showValue && slider.isEnabled())
    {
        g.setColour (neon::text); g.setFont (neon::font (compact ? 12.5f : 14.0f, true));
        g.drawFittedText (slider.getTextFromValue (slider.getValue()), block.removeFromTop (18), Justification::centredLeft, 1, 0.8f);
    }
    else
    {
        g.setColour (neon::textOff); g.setFont (neon::font (compact ? 12.5f : 14.0f, true));
        g.drawText (showValue ? String (CharPointer_UTF8 ("\xe2\x80\x93")) : String(), block.removeFromTop (18), Justification::centredLeft);
    }
    g.setColour (slider.isEnabled() && showValue ? neon::textDim : neon::textOff);
    g.setFont (neon::font (11.0f));
    g.drawFittedText (caption, block, Justification::centredLeft, 1, 0.8f);
}

// ---------------------------------------------------------------- menu button
void MenuButton::paintButton (Graphics& g, bool over, bool down)
{
    using namespace neon;
    drawGlassButton (g, getLocalBounds().toFloat(), ! isEnabled() ? ButtonLook::dim : (open ? ButtonLook::open : ButtonLook::normal), accent, over, down);
    auto r = getLocalBounds().toFloat().withTrimmedRight (14.0f).withTrimmedLeft (6.0f);
    const auto col = isEnabled() ? accent : textOff;
    if (! glyph.isEmpty())
    {
        auto gr = r.withSizeKeepingCentre (28, 16);
        g.setColour (Colour (0xffdccdff).withAlpha (0.14f));
        g.drawHorizontalLine ((int) gr.getCentreY(), gr.getX(), gr.getRight());
        auto p = glyph; p.applyTransform (AffineTransform::translation (gr.getX(), gr.getY()));
        g.setColour (isEnabled() ? col : textOff);
        g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    else if (ic.has_value() && text.isEmpty())
        drawIcon (g, *ic, Rectangle<float> (16, 16).withCentre (r.getCentre()), isEnabled() ? textMid : textOff);
    else
    {
        g.setColour (isEnabled() ? text == "-" ? textOff : neon::text : textOff);
        g.setFont (font (12.0f, true));
        g.drawFittedText (text, r.toNearestInt(), Justification::centred, 1, 0.8f);
    }
    drawChevron (g, { (float) getWidth() - 11.0f, (float) getHeight() * 0.5f }, isEnabled() ? textMid : textOff);
}

// ---------------------------------------------------------------- dock
BandDock::BandDock (PotatoEQProcessor& p, bool isCompact) : proc (p), compact (isCompact)
{
    if (compact)
    {   // node popover: shape / slope / stereo menus, Dynamic / Spectral / Sidechain dots, on, delete, more
        for (auto* d : { &dynDot, &specDot, &scDot }) addAndMakeVisible (*d);
        specDot.onClick = [this]
        {
            if (band < 0 || ! specDot.getToggleState()) return;
            proc.setParam (params::bandId (band, "dyn"), 1.0f);
            if (std::abs (proc.bandSettings (band).rangeDb) < 0.5) proc.setParam (params::bandId (band, "range"), -6.0f);
        };
        dynDot.onClick = [this]
        {   // a new dynamic band starts with some range, so it does something
            if (band < 0 || ! dynDot.getToggleState()) return;
            if (std::abs (proc.bandSettings (band).rangeDb) < 0.5) proc.setParam (params::bandId (band, "range"), -6.0f);
        };
        scDot.onClick = [this]
        {   // sidechain needs a dynamic band
            if (band < 0 || ! scDot.getToggleState()) return;
            if (! proc.bandSettings (band).dynamic) dynDot.setToggleState (true, sendNotification);
        };
        setSize (668, 56);
    }
    for (auto* b : { &shape, &slope, &place }) addAndMakeVisible (*b);
    place.ic = neon::Icon::stereo;
    shape.onClick = [this] { showShapeMenu(); };
    slope.onClick = [this] { showSlopeMenu(); };
    place.onClick = [this] { showPlaceMenu(); };
    for (auto* k : { &freq, &gain, &q, &thr, &range }) addAndMakeVisible (*k);
    thr.slider.setTooltip ("Threshold: above this level the dynamic band starts to move.");
    range.slider.setTooltip ("Range: how far the dynamic band can move (negative = turn down when loud).");
    for (auto* b : { &dyn, &sc, &spec }) { b->setClickingTogglesState (true); addAndMakeVisible (*b); }
    for (auto* b : { &power, &del, &more }) addAndMakeVisible (*b);
    power.onClick = [this]
    {
        if (band < 0) return;
        proc.undo.beginNewTransaction();
        proc.setParam (params::bandId (band, "bypass"), proc.bandSettings (band).bypass ? 0.0f : 1.0f);
    };
    del.onClick = [this] { if (band >= 0 && onDelete) { proc.undo.beginNewTransaction(); onDelete (band); } };
    more.onClick = [this] { if (compact) showCompactMore(); else showMore(); };
    spec.onClick = [this]
    {
        if (band < 0 || ! spec.getToggleState()) return;
        proc.setParam (params::bandId (band, "dyn"), 1.0f);   // spectral is a kind of dynamic band
        if (std::abs (proc.bandSettings (band).rangeDb) < 0.5) proc.setParam (params::bandId (band, "range"), -6.0f);
    };
    setBand (-1);
    startTimerHz (15);
}

BandDock::~BandDock() { stopTimer(); }

void BandDock::setBand (int b)
{
    aDynDot.reset(); aSpecDot.reset(); aScDot.reset();
    aFreq.reset(); aGain.reset(); aQ.reset(); aThr.reset(); aRange.reset(); aDyn.reset(); aSc.reset(); aSpec.reset();
    band = b;
    if (b >= 0)
    {
        auto& s = proc.apvts;
        aFreq = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "freq"), freq.slider);
        aGain = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "gain"), gain.slider);
        aQ = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "q"), q.slider);
        aThr = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "thr"), thr.slider);
        aRange = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "range"), range.slider);
        aDyn = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "dyn"), dyn);
        aSc = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "sc"), sc);
        aSpec = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "spec"), spec);
        if (compact)
        {
            aDynDot = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "dyn"), dynDot);
            aSpecDot = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "spec"), specDot);
            aScDot = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "sc"), scDot);
        }
    }
    else
    {
        for (auto* k : { &freq, &gain, &q, &thr, &range }) k->slider.setValue (k->slider.getMinimum() + (k->slider.getMaximum() - k->slider.getMinimum()) * 0.5, dontSendNotification);
        for (auto* t : { &dyn, &sc, &spec }) t->setToggleState (false, dontSendNotification);
    }
    refreshLook();
    timerCallback();
    resized();
    repaint();
}

void BandDock::refreshLook()
{
    const auto c = band >= 0 ? neon::bandColour (band) : neon::violet;
    for (auto* k : { &freq, &gain, &q, &thr, &range }) k->slider.setColour (Slider::rotarySliderFillColourId, c);
    for (auto* b : { &dyn, &sc, &spec, &power, &del, &more }) b->accent = c;
    for (auto* b : { &shape, &slope, &place }) b->accent = c;
    for (auto* d : { &dynDot, &specDot, &scDot }) d->accent = c;
}

void BandDock::timerCallback()
{
    const bool has = band >= 0;
    if (has && ! proc.bandSettings (band).used)
    {
        if (compact) { if (onBandGone) onBandGone(); return; }
        setBand (-1); return;
    }
    const auto s = has ? proc.bandSettings (band) : arc::BandSettings {};
    const bool dynOk = has && arc::typeSupportsDynamic (s.type);
    const bool dynOn = dynOk && s.dynamic;
    shape.setEnabled (has); place.setEnabled (has);
    slope.setEnabled (has && arc::typeHasSlope (s.type));
    shape.glyph = neon::shapeGlyph (has ? s.type : arc::BandType::Bell);
    slope.text = arc::typeHasSlope (s.type) && has ? String (s.slope) + " dB/oct" : String ("12 dB/oct");
    static const char* placeShort[] = { "", "L", "R", "M", "S" };
    place.text = has ? String (placeShort[jlimit (0, 4, (int) s.place)]) : String();
    for (auto* k : { &freq, &gain, &q, &thr, &range }) k->showValue = has;
    freq.slider.setEnabled (has); q.slider.setEnabled (has);
    gain.slider.setEnabled (has && arc::typeHasGain (s.type));
    thr.slider.setEnabled (dynOn && ! (s.isSpectral() && s.specAuto)); range.slider.setEnabled (dynOn);
    dyn.setEnabled (dynOk); spec.setEnabled (dynOk); sc.setEnabled (dynOn);
    power.setEnabled (has); del.setEnabled (has); more.setEnabled (dynOk);
    power.setToggleState (has && ! s.bypass, dontSendNotification);
    if (dynOn != lastDynamic) { lastDynamic = dynOn; resized(); }
    for (auto* b : { (Component*) &shape, (Component*) &slope, (Component*) &place }) b->repaint();
    for (auto* k : { &freq, &gain, &q, &thr, &range }) k->repaint();
    if (compact)
    {
        snapHz = has ? 440.0 * std::pow (2.0, std::round (12.0 * std::log2 (s.freq / 440.0)) / 12.0) : 0.0;
        dynDot.setEnabled (dynOk); specDot.setEnabled (dynOk); scDot.setEnabled (dynOk);
        // is the sidechain getting anything? (hold for about 2 s so gaps between hits don't flicker)
        const float pk = proc.takeSidechainPeak();
        scEnv = jmax (pk, scEnv * 0.93f);
        const bool scOn = has && s.dynamic && s.sidechain;
        const bool silent = Decibels::gainToDecibels (scEnv, -120.0f) < -70.0f;
        scDot.warn = scOn && silent;
        scDot.shownText = scDot.warn ? "No sidechain" : "";
        for (auto* d : { &dynDot, &specDot, &scDot }) d->repaint();
        repaint (0, 0, 44, getHeight());
    }
    else repaint (0, 0, 46, getHeight());
}

void BandDock::paint (Graphics& g)
{
    if (compact)
    {
        neon::drawPopover (g, getLocalBounds().toFloat());
        if (band < 0) return;
        neon::drawNode (g, { 24.0f, (float) getHeight() * 0.5f }, band, band + 1, false, false, proc.bandSettings (band).bypass, 1.0f);
        g.setColour (Colour (0xffdccdff).withAlpha (0.10f));
        g.fillRect (258, 14, 1, getHeight() - 28);
        g.fillRect (534, 14, 1, getHeight() - 28);
        return;
    }
    neon::drawScreen (g, getLocalBounds().toFloat());
    g.setColour (Colour (0xffdccdff).withAlpha (0.10f));
    g.fillRect (270, 14, 1, getHeight() - 28);
    g.fillRect (768, 14, 1, getHeight() - 28);
    if (band >= 0)
        neon::drawNode (g, { 28.0f, (float) getHeight() * 0.5f }, band, band + 1, false, false, proc.bandSettings (band).bypass, 1.0f);
}

void BandDock::resized()
{
    if (compact)
    {
        for (auto* k : { &freq, &gain, &q, &thr, &range }) k->setVisible (false);
        for (auto* b : { &dyn, &sc, &spec }) b->setVisible (false);
        const int y0 = (getHeight() - 32) / 2;
        shape.setBounds (44, y0, 50, 32);
        slope.setBounds (100, y0, 98, 32);
        place.setBounds (204, y0, 46, 32);
        dynDot.setBounds (266, y0, 82, 32); specDot.setBounds (350, y0, 80, 32); scDot.setBounds (432, y0, 98, 32);
        power.setBounds (544, y0 + 1, 34, 30); del.setBounds (582, y0 + 1, 34, 30); more.setBounds (620, y0 + 1, 34, 30);
        return;
    }
    const int y0 = (getHeight() - 32) / 2;
    shape.setBounds (52, y0, 50, 32);
    slope.setBounds (108, y0, 98, 32);
    place.setBounds (212, y0, 46, 32);
    const bool five = lastDynamic;
    thr.setVisible (five); range.setVisible (five);
    if (five)
    {
        int x = 280;
        for (auto* k : { &freq, &gain, &q, &thr, &range }) { k->knobSize = 50; k->setBounds (x, 0, 97, getHeight()); x += 97; }
    }
    else
    {
        int x = 286;
        for (auto* k : { &freq, &gain, &q }) { k->knobSize = 62; k->setBounds (x, 0, 156, getHeight()); x += 158; }
    }
    dyn.setBounds (784, 14, 34, 30); sc.setBounds (822, 14, 34, 30); spec.setBounds (860, 14, 34, 30);
    power.setBounds (784, 52, 34, 30); del.setBounds (822, 52, 34, 30); more.setBounds (860, 52, 34, 30);
}

// ---------------------------------------------------------------- menus
static std::unique_ptr<Drawable> glyphDrawable (arc::BandType t, Colour c)
{
    auto p = neon::shapeGlyph (t);
    p.startNewSubPath (0, 0); p.startNewSubPath (28, 16);   // fixes the box so every glyph has the same size
    auto d = std::make_unique<DrawablePath>();
    d->setPath (p);
    d->setFill (FillType (Colours::transparentBlack));
    d->setStrokeFill (FillType (c));
    d->setStrokeType (PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
    return d;
}

void BandDock::showShapeMenu()
{
    if (band < 0) return;
    PopupMenu m;
    const auto cur = proc.bandSettings (band).type;
    const auto c = neon::bandColour (band);
    for (int i = 0; i < (int) arc::BandType::Count; ++i)
    {
        const auto t = (arc::BandType) i;
        m.addItem (i + 1, arc::bandTypeName (t), true, t == cur, glyphDrawable (t, t == cur ? c : neon::textMid));
    }
    shape.open = true; shape.repaint();
    SafePointer<BandDock> safe (this);
    const int b = band;
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&shape).withMinimumWidth (190), [safe, b] (int r)
    {
        if (safe == nullptr) return;
        safe->shape.open = false; safe->shape.repaint();
        if (r <= 0 || b != safe->band) return;
        safe->proc.undo.beginNewTransaction();
        safe->proc.setParam (params::bandId (b, "type"), (float) (r - 1));
    });
}

void BandDock::showSlopeMenu()
{
    if (band < 0) return;
    PopupMenu m;
    const int cur = proc.bandSettings (band).slope;
    for (int i = 0; i < (int) arc::kSlopes.size(); ++i)
        m.addItem (i + 1, String (arc::kSlopes[(size_t) i]) + " dB/oct", true, arc::kSlopes[(size_t) i] == cur);
    slope.open = true; slope.repaint();
    SafePointer<BandDock> safe (this);
    const int b = band;
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&slope).withMinimumWidth (150), [safe, b] (int r)
    {
        if (safe == nullptr) return;
        safe->slope.open = false; safe->slope.repaint();
        if (r <= 0 || b != safe->band) return;
        safe->proc.undo.beginNewTransaction();
        safe->proc.setParam (params::bandId (b, "slope"), (float) (r - 1));
    });
}

void BandDock::showPlaceMenu()
{
    if (band < 0) return;
    PopupMenu m;
    const int cur = (int) proc.bandSettings (band).place;
    for (int i = 0; i < (int) arc::Placement::Count; ++i) m.addItem (i + 1, arc::placementName ((arc::Placement) i), true, i == cur);
    place.open = true; place.repaint();
    SafePointer<BandDock> safe (this);
    const int b = band;
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&place).withMinimumWidth (140), [safe, b] (int r)
    {
        if (safe == nullptr) return;
        safe->place.open = false; safe->place.repaint();
        if (r <= 0 || b != safe->band) return;
        safe->proc.undo.beginNewTransaction();
        safe->proc.setParam (params::bandId (b, "place"), (float) (r - 1));
    });
}

// Spectral and dynamics extras for the selected band.
class BandMore : public neon::PopoverPanel, private Timer
{
public:
    BandMore (PotatoEQProcessor& p, int b) : proc (p), band (b)
    {
        auto& s = proc.apvts;
        for (auto* t : { &autoT, &tiltT }) addAndMakeVisible (*t);
        aAuto = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "specAuto"), autoT);
        aTilt = std::make_unique<APVTS::ButtonAttachment> (s, params::bandId (b, "specTilt"), tiltT);
        autoT.setTooltip ("Threshold, attack and release follow the audio.");
        tiltT.setTooltip ("Adds 3 dB/oct before detection so higher frequencies trigger a little more easily.");
        for (int i = 0; i < 3; ++i) res.addItem (s.getParameter (params::id::specRes)->getAllValueStrings()[i], i + 1);
        aRes = std::make_unique<APVTS::ComboBoxAttachment> (s, params::id::specRes, res);
        res.setTooltip ("Spectral resolution (all spectral bands): higher is more precise in the lows but adds latency.");
        addAndMakeVisible (res);
        for (auto* k : { &atk, &rel, &dens }) { k->knobSize = 46; k->slider.setColour (Slider::rotarySliderFillColourId, neon::bandColour (b)); addAndMakeVisible (*k); }
        aAtk = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "specAtk"), atk.slider);
        aRel = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "specRel"), rel.slider);
        aDens = std::make_unique<APVTS::SliderAttachment> (s, params::bandId (b, "specDens"), dens.slider);
        setSize (330, 238);
        timerCallback();
        startTimerHz (10);
    }
    ~BandMore() override { stopTimer(); }
    void paint (Graphics& g) override
    {
        neon::PopoverPanel::paint (g);
        g.setColour (neon::text); g.setFont (neon::font (14.0f, true));
        g.drawText ("Band " + String (band + 1) + ": spectral dynamics", 16, 12, 300, 20, Justification::centredLeft);
        const auto s = proc.bandSettings (band);
        g.setColour (neon::textFaint); g.setFont (neon::font (11.0f));
        if (! s.isSpectral())
            g.drawText ("Turn on Spectral in the dock to use these.", 16, 32, 300, 16, Justification::centredLeft);
        else
        {
            const float d = proc.spectralDynamics().activity (band);
            g.drawText ("Working now: " + String (d > 0 ? "+" : "") + String (d, 1) + " dB", 16, 32, 300, 16, Justification::centredLeft);
        }
        g.setColour (neon::textSoft); g.setFont (neon::font (12.5f));
        g.drawText ("Resolution", 16, 120, 100, 28, Justification::centredLeft);
    }
    void resized() override
    {
        autoT.setBounds (16, 56, 140, 26); tiltT.setBounds (174, 56, 140, 26);
        res.setBounds (110, 120, 204, 28);
        atk.setBounds (16, 162, 100, 62); rel.setBounds (116, 162, 100, 62); dens.setBounds (216, 162, 100, 62);
    }
private:
    void timerCallback() override
    {
        const auto s = proc.bandSettings (band);
        const bool on = s.isSpectral();
        for (Component* c : { (Component*) &autoT, (Component*) &tiltT, (Component*) &res, (Component*) &dens }) c->setEnabled (on);
        atk.slider.setEnabled (on && ! s.specAuto); rel.slider.setEnabled (on && ! s.specAuto); dens.slider.setEnabled (on);
        for (auto* k : { &atk, &rel, &dens }) { k->showValue = true; k->repaint(); }
        repaint (0, 28, getWidth(), 24);
    }
    PotatoEQProcessor& proc;
    int band;
    ToggleButton autoT { "Auto" }, tiltT { "Tilt" };
    ComboBox res;
    DockKnob atk { "Attack" }, rel { "Release" }, dens { "Density" };
    std::unique_ptr<APVTS::ButtonAttachment> aAuto, aTilt;
    std::unique_ptr<APVTS::ComboBoxAttachment> aRes;
    std::unique_ptr<APVTS::SliderAttachment> aAtk, aRel, aDens;
};

void BandDock::showMore()
{
    if (band < 0 || ! showPopover) return;
    showPopover (std::make_unique<BandMore> (proc, band), more.getBounds(), true);
}

void BandDock::showCompactMore()
{
    if (band < 0) return;
    PopupMenu m;
    m.addItem (1, "Snap to " + theme::noteName (snapHz), snapHz > 0);
    m.addItem (2, "Spectral settings...", proc.bandSettings (band).isSpectral());
    SafePointer<BandDock> safe (this);
    const int b = band;
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&more).withMinimumWidth (170), [safe, b] (int r)
    {
        if (safe == nullptr || r <= 0 || b != safe->band) return;
        if (r == 1) { safe->proc.undo.beginNewTransaction(); safe->proc.setParam (params::bandId (b, "freq"), (float) safe->snapHz); }
        if (r == 2) safe->showMore();
    });
}

// ---------------------------------------------------------------- dot toggle
void DotToggle::paintButton (Graphics& g, bool over, bool)
{
    using namespace neon;
    const bool on = getToggleState() && isEnabled();
    auto r = getLocalBounds().toFloat();
    if (over && isEnabled()) { g.setColour (Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (r.reduced (0, 2), 8.0f); }
    const Point<float> c (r.getX() + 13.0f, r.getCentreY());
    const auto col = warn ? Colour (0xffffb000) : accent;
    if (on)
    {
        for (int i = 3; i >= 1; --i) { g.setColour (col.withAlpha (0.10f)); g.fillEllipse (Rectangle<float> (9.0f + i * 3.0f, 9.0f + i * 3.0f).withCentre (c)); }
        g.setColour (col); g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (c));
        g.setColour (Colours::white.withAlpha (0.55f)); g.fillEllipse (Rectangle<float> (3.0f, 3.0f).withCentre (c.translated (-1.2f, -1.2f)));
    }
    else
    {
        g.setColour ((warn ? col : (isEnabled() ? textDim : textOff)).withAlpha (0.9f));
        g.drawEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (c), 1.3f);
    }
    g.setColour (! isEnabled() ? textOff : warn ? col : on ? neon::text : textMid);
    g.setFont (font (12.0f, on));
    g.drawText (shownText.isNotEmpty() ? shownText : getName(), r.withTrimmedLeft (24.0f).toNearestInt(), Justification::centredLeft, true);
}
