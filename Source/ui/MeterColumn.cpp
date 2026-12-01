#include "MeterColumn.h"

using namespace juce;

static String minus() { return String (CharPointer_UTF8 ("\xe2\x88\x92")); }
static String num (float v, int dp = 1, float floor = -69.9f)
{
    if (v <= floor) return String (CharPointer_UTF8 ("\xe2\x80\x93"));
    const String s = String (std::abs (v), dp);
    return (v < -0.049f ? minus() : String()) + s;
}

// ---------------------------------------------------------------- loudness sheet
class LoudnessSheet : public neon::PopoverPanel, private Timer
{
public:
    explicit LoudnessSheet (PotatoEQProcessor& p) : proc (p)
    {
        auto& s = proc.apvts;
        for (int i = 0; i < (int) params::lufsTargets().size(); ++i) target.addItem (params::lufsTargets()[(size_t) i].name, i + 1);
        aTarget = std::make_unique<APVTS::ComboBoxAttachment> (s, params::id::lufsTarget, target);
        for (auto* sl : { &custom, &ceiling })
        {
            sl->setSliderStyle (Slider::LinearHorizontal);
            sl->setTextBoxStyle (Slider::TextBoxRight, false, 74, 20);
            addAndMakeVisible (*sl);
        }
        ceiling.setColour (Slider::trackColourId, neon::rose);
        aCustom = std::make_unique<APVTS::SliderAttachment> (s, params::id::lufsCustom, custom);
        aCeiling = std::make_unique<APVTS::SliderAttachment> (s, params::id::ceiling, ceiling);
        aAutoLevel = std::make_unique<APVTS::ButtonAttachment> (s, params::id::autoLevel, autoLevel);
        aLimiter = std::make_unique<APVTS::ButtonAttachment> (s, params::id::limiter, limiter);
        for (int i = 0; i < 2; ++i) mode.addItem (s.getParameter (params::id::levelMode)->getAllValueStrings()[i], i + 1);
        aMode = std::make_unique<APVTS::ComboBoxAttachment> (s, params::id::levelMode, mode);
        match.setTooltip ("Sets the output gain so the integrated loudness hits the target, without pushing the true peak above -1 dBTP.");
        match.onClick = [this]
        {
            proc.undo.beginNewTransaction();
            const auto m = proc.matchLoudnessToTarget();
            if (! m.ok) status = "Play some audio first.";
            else if (m.limitedByPeak) status = "Applied " + String (m.appliedDb, 1) + " of " + String (m.wantedDb, 1) + " dB. Turn on the limiter to go louder.";
            else status = "Output gain changed by " + String (m.appliedDb, 1) + " dB.";
            repaint();
        };
        reset.onClick = [this] { proc.resetMeter(); status = "Meter reset."; repaint(); };
        relearn.onClick = [this] { proc.relearnLevel(); };
        autoLevel.setTooltip ("Sets the gain so the track lands on the loudness target. Turn the limiter on for loud targets.");
        mode.setTooltip ("Ride continuously: keeps adjusting.  Learn, then lock: listens for about 15 s, then keeps one gain (saved with the project).");
        limiter.setTooltip ("Look-ahead limiter at the end of the chain. Catches peaks so loud targets don't clip.");
        for (auto* c : { (Component*) &target, (Component*) &match, (Component*) &reset, (Component*) &autoLevel, (Component*) &mode,
                         (Component*) &relearn, (Component*) &limiter })
            addAndMakeVisible (*c);
        setSize (340, 418);
        timerCallback();
        startTimerHz (10);
    }
    ~LoudnessSheet() override { stopTimer(); }

    void paint (Graphics& g) override
    {
        neon::PopoverPanel::paint (g);
        auto label = [&] (const String& t, int y) { g.setColour (neon::textDim); g.setFont (neon::font (11.5f, true)); g.drawText (t, 16, y, 300, 16, Justification::centredLeft); };
        auto row = [&] (const String& t, int y) { g.setColour (neon::textSoft); g.setFont (neon::font (12.5f)); g.drawText (t, 16, y, 120, 28, Justification::centredLeft); };
        label ("Loudness target", 12);
        row ("Custom", 72);
        g.setColour (neon::textFaint); g.setFont (neon::font (11.0f));
        g.drawFittedText (status, 16, 140, 308, 16, Justification::centredLeft, 1);
        label ("Auto level", 166);
        g.setColour (neon::textFaint); g.setFont (neon::font (11.0f));
        g.drawFittedText (levelText, 16, 252, 308, 16, Justification::centredLeft, 1);
        label ("Limiter", 284);
        row ("Ceiling", 338);
        g.setColour (neon::textFaint); g.setFont (neon::font (11.0f));
        g.drawText ("Gain reduction now: " + num (-proc.limiterReductionDb(), 1, -99.0f) + " dB", 16, 380, 300, 16, Justification::centredLeft);
    }
    void resized() override
    {
        target.setBounds (16, 34, 308, 30);
        custom.setBounds (90, 72, 234, 28);
        match.setBounds (16, 106, 150, 28); reset.setBounds (174, 106, 150, 28);
        autoLevel.setBounds (16, 186, 308, 26);
        mode.setBounds (16, 218, 200, 28); relearn.setBounds (224, 218, 100, 28);
        limiter.setBounds (16, 304, 308, 26);
        ceiling.setBounds (90, 338, 234, 28);
    }
private:
    void timerCallback() override
    {
        const int t = jlimit (0, (int) params::lufsTargets().size() - 1, target.getSelectedId() - 1);
        custom.setEnabled (params::lufsTargets()[(size_t) t].lufs > 0);
        mode.setEnabled (autoLevel.getToggleState());
        relearn.setEnabled (autoLevel.getToggleState() && mode.getSelectedItemIndex() == 1);
        ceiling.setEnabled (limiter.getToggleState());
        const auto ls = proc.levelState();
        if (! autoLevel.getToggleState()) levelText = "Off";
        else if (ls.lockMode && ls.locked) levelText = "Locked at " + String (ls.lockedDb, 1) + " dB";
        else if (ls.lockMode) levelText = "Listening: " + String (roundToInt (ls.progress * 100)) + "%";
        else levelText = "Riding: " + String (proc.autoLevelDb(), 1) + " dB";
        repaint (0, 240, getWidth(), 170);
    }
    PotatoEQProcessor& proc;
    ComboBox target, mode;
    Slider custom, ceiling;
    TextButton match { "Match target" }, reset { "Reset meter" }, relearn { "Re-learn" };
    ToggleButton autoLevel { "Auto level to target" }, limiter { "Limiter" };
    std::unique_ptr<APVTS::ComboBoxAttachment> aTarget, aMode;
    std::unique_ptr<APVTS::SliderAttachment> aCustom, aCeiling;
    std::unique_ptr<APVTS::ButtonAttachment> aAutoLevel, aLimiter;
    String status, levelText;
};

// ---------------------------------------------------------------- meter column
MeterColumn::MeterColumn (PotatoEQProcessor& p) : proc (p)
{
    addAndMakeVisible (units);
    units.setTooltip ("Show loudness in LUFS (what streaming services measure) or plain levels in dB");
    units.onChange = [this] (int i) { proc.apvts.state.setProperty (ana::units, i, nullptr); };
    out.setSliderStyle (Slider::LinearHorizontal);
    out.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    out.setTooltip ("Output gain");
    out.setDoubleClickReturnValue (true, 0.0);
    out.onValueChange = [this] { repaint (0, 452, getWidth(), 40); };
    aOut = std::make_unique<APVTS::SliderAttachment> (proc.apvts, params::id::outGain, out);
    addAndMakeVisible (out);
    target.setTooltip ("Loudness target, match, auto level and limiter");
    target.onClick = [this] { if (showPopover) showPopover (std::make_unique<LoudnessSheet> (proc), target.getBounds(), true); };
    addAndMakeVisible (target);
    setTooltip ("Click the bars to reset the meter");
    startTimerHz (30);
}

MeterColumn::~MeterColumn() { stopTimer(); }

void MeterColumn::resized()
{
    units.setBounds (12, 12, 146, 26);
    out.setBounds (12, 470, 146, 20);
    target.setBounds (12, 506, 146, 30);
}

void MeterColumn::mouseDown (const MouseEvent& e)
{
    if (barArea().contains (e.position)) proc.resetMeter();
}

void MeterColumn::timerCallback()
{
    r = proc.meter.get();
    in = proc.inMeter.get();
    gr = jmax (proc.limiterReductionDb(), gr * 0.85f);
    units.setSelected (ana::get (proc.apvts.state, ana::units, 0) == 1 ? 1 : 0);
    const String t = "Target " + num (proc.targetLufs(), proc.targetLufs() == std::round (proc.targetLufs()) ? 0 : 1) + " LUFS";
    if (target.getButtonText() != t) target.setButtonText (t);
    repaint (0, 44, getWidth(), 420);
}

void MeterColumn::drawBar (Graphics& g, Rectangle<float> b, float value, float hold, float lo, float hi, float warn, const String& label)
{
    auto f = [lo, hi] (float v) { return (jlimit (lo, hi, v) - lo) / (hi - lo); };
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.035f), 0, b.getY(), Colours::white.withAlpha (0.015f), 0, b.getBottom(), false));
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (Colour (0xffdccdff).withAlpha (0.09f)); g.drawRoundedRectangle (b, 5.0f, 1.0f);
    auto inner = b.reduced (2.0f);
    const float fh = inner.getHeight() * f (value);
    if (fh > 0.5f)
    {
        auto fill = inner.withTop (inner.getBottom() - fh);
        ColourGradient grad (Colour (0xffd7b5ff), 0, inner.getY() + inner.getHeight() * 0.2f, Colour (0xff5a2aa8), 0, inner.getBottom(), false);
        grad.addColour (0.45, neon::violet);
        g.setColour (neon::violet.withAlpha (0.25f)); g.fillRoundedRectangle (fill.expanded (2.0f, 0), 4.0f);
        g.setGradientFill (grad); g.fillRoundedRectangle (fill, 3.0f);
        if (value > warn)
        {   // over the warning level: hatched and brighter, so it isn't colour alone
            auto over = inner.withTop (inner.getBottom() - fh).withBottom (inner.getBottom() - inner.getHeight() * f (warn));
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (over.toNearestInt());
            g.setColour (neon::rose); g.fillRect (over);
            g.setColour (Colour (0xffff8fc4));
            for (float x = over.getX() - over.getHeight(); x < over.getRight(); x += 6.0f)
                g.drawLine (x, over.getBottom(), x + over.getHeight(), over.getY(), 2.0f);
        }
    }
    const float hy = inner.getBottom() - inner.getHeight() * f (hold);
    if (hold > lo)
    {
        g.setColour (Colours::white.withAlpha (0.3f)); g.fillRoundedRectangle (b.getX() - 2, hy - 2, b.getWidth() + 4, 4, 2);
        g.setColour (Colours::white); g.fillRoundedRectangle (b.getX() - 2, hy - 1, b.getWidth() + 4, 2, 1);
    }
    g.setColour (neon::textMid); g.setFont (neon::font (11.0f, true));
    g.drawText (label, Rectangle<float> (b.getX() - 12, b.getBottom() + 6, b.getWidth() + 24, 14), Justification::centred);
}

void MeterColumn::paint (Graphics& g)
{
    neon::drawScreen (g, getLocalBounds().toFloat());
    const bool db = ana::get (proc.apvts.state, ana::units, 0) == 1;
    const float W = (float) getWidth();

    // big readout
    g.setColour (neon::text); g.setFont (neon::font (34.0f, true));
    g.drawText (db ? num (r.peakHoldDb, 1, -99.0f) : (r.integratedValid ? num (r.integrated) : String (CharPointer_UTF8 ("\xe2\x80\x93"))),
                Rectangle<float> (0, 50, W, 38), Justification::centred);
    g.setFont (neon::font (11.0f));
    g.setColour (db && r.clipped ? neon::rose : neon::textDim);
    g.drawText (db ? (r.clipped ? String ("Output clipped: click to reset") : String ("Output peak dB")) : String ("Integrated LUFS"),
                Rectangle<float> (0, 90, W, 14), Justification::centred);

    // scale + bars
    const auto area = barArea();
    const float top = area.getY(), h = area.getHeight();
    const float lo = db ? -60.0f : -36.0f, hi = 0.0f, step = db ? 12.0f : 6.0f;
    g.setFont (neon::font (10.0f));
    for (float v = hi; v >= lo - 0.01f; v -= step)
    {
        const float y = top + h * (hi - v) / (hi - lo);
        g.setColour (neon::textFaint);
        g.drawText (v == 0 ? String ("0") : minus() + String ((int) -v), Rectangle<float> (4, y - 7, 26, 14), Justification::centredRight);
        g.setColour (Colour (0xffdccdff).withAlpha (0.25f)); g.fillRect (34.0f, y, 4.0f, 1.0f);
    }
    if (! db)
    {
        drawBar (g, { 44, top, 22, h }, r.momentaryFast, r.momentaryMax, lo, hi, 1.0f, "M");
        drawBar (g, { 74, top, 22, h }, r.shortTerm, r.shortTermMax, lo, hi, 1.0f, "S");
        drawBar (g, { 112, top, 22, h }, r.truePeakDb, r.truePeakDb, lo, hi, -1.0f, "TP");
        const float tl = proc.targetLufs();
        const float ty = top + h * (hi - tl) / (hi - lo);
        Path dash; dash.startNewSubPath (40, ty); dash.lineTo (100, ty);
        Path dd; const float dl[] = { 4.0f, 3.0f };
        PathStrokeType (1.5f).createDashedStroke (dd, dash, dl, 2);
        g.setColour (Colours::white.withAlpha (0.75f)); g.fillPath (dd);
        g.fillRect (32.0f, ty - 0.75f, 8.0f, 1.5f);
        g.setColour (Colours::white); g.setFont (neon::font (10.0f, true));
        g.drawText (num (tl, tl == std::round (tl) ? 0 : 1), Rectangle<float> (4, ty - 7, 26, 14), Justification::centredRight);
    }
    else
    {
        const bool lim = proc.apvts.getRawParameterValue (params::id::limiter)->load() > 0.5f;
        drawBar (g, { 46, top, 24, h }, in.rmsDb, in.peakHoldDb, lo, hi, -1.0f, "In");
        drawBar (g, { 80, top, 24, h }, r.rmsDb, r.peakHoldDb, lo, hi, -1.0f, "Out");
        if (lim)
        {   // gain reduction hangs from the top
            auto b = Rectangle<float> (118, top, 16, h);
            g.setColour (Colours::white.withAlpha (0.03f)); g.fillRoundedRectangle (b, 4.0f);
            const float gh = (h - 4) * jlimit (0.0f, 1.0f, gr / 24.0f);
            g.setColour (neon::rose.withAlpha (0.85f)); g.fillRoundedRectangle (b.reduced (2).withHeight (gh), 3.0f);
            g.setColour (neon::textMid); g.setFont (neon::font (11.0f, true));
            g.drawText ("GR", Rectangle<float> (b.getX() - 8, b.getBottom() + 6, b.getWidth() + 16, 14), Justification::centred);
        }
    }

    // readouts
    g.setColour (Colour (0xffdccdff).withAlpha (0.10f)); g.fillRect (12.0f, 404.0f, W - 24, 1.0f);
    auto stat = [&] (float x, const String& label, const String& value, bool warn = false)
    {
        g.setColour (neon::textFaint); g.setFont (neon::font (10.5f)); g.drawText (label, Rectangle<float> (x, 412, 74, 14), Justification::centredLeft);
        g.setColour (warn ? neon::rose : neon::text); g.setFont (neon::font (13.5f, true)); g.drawText (value, Rectangle<float> (x, 426, 78, 18), Justification::centredLeft);
    };
    if (! db)
    {
        stat (14, "Range", String (r.lra, 1) + " LU");
        stat (90, "True peak", num (r.truePeakDb, 1, -99.0f) + " dB", r.truePeakDb > -1.0f);
    }
    else
    {
        stat (14, "In peak", num (in.peakHoldDb, 1, -99.0f) + " dB", in.peakHoldDb > -1.0f);
        stat (90, "Out peak", num (r.peakHoldDb, 1, -99.0f) + " dB", r.peakHoldDb > -1.0f);
    }
    // output gain
    g.setColour (neon::textFaint); g.setFont (neon::font (10.5f));
    g.drawText ("Output", Rectangle<float> (14, 452, 70, 14), Justification::centredLeft);
    const float o = (float) out.getValue();
    g.setColour (neon::text); g.setFont (neon::font (11.5f, true));
    g.drawText ((o > 0.049f ? "+" : String()) + num (o, 1, -99.0f) + " dB", Rectangle<float> (70, 452, 86, 14), Justification::centredRight);
}
