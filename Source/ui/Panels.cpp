#include "Panels.h"
#include "BinaryData.h"

using namespace juce;

static void setupSmallSlider (Component& parent, Slider& sl, Label& l, const String& text, Colour c)
{
    sl.setSliderStyle (Slider::LinearHorizontal);
    sl.setTextBoxStyle (Slider::TextBoxRight, false, 74, 16);
    sl.setColour (Slider::trackColourId, c);
    l.setText (text, dontSendNotification);
    l.setFont (theme::font (11.0f));
    l.setColour (Label::textColourId, theme::textDim);
    parent.addAndMakeVisible (sl); parent.addAndMakeVisible (l);
}

void fillCombo (ComboBox& c, APVTS& s, const String& paramId)
{
    c.clear (dontSendNotification);
    if (auto* p = dynamic_cast<AudioParameterChoice*> (s.getParameter (paramId)))
        c.addItemList (p->choices, 1);
}

// ---------------------------------------------------------------- auto EQ panel (experimental)
AutoPanel::AutoPanel (PotatoEQProcessor& p) : proc (p)
{
    fillCombo (profile, proc.apvts, params::id::autoProfile);
    fillCombo (mode, proc.apvts, params::id::autoMode);
    aProfile = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, params::id::autoProfile, profile);
    aMode = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, params::id::autoMode, mode);
    amount.setSliderStyle (Slider::LinearHorizontal);
    amount.setTextBoxStyle (Slider::TextBoxRight, false, 52, 18);
    amount.setColour (Slider::trackColourId, theme::autoCol);
    amount.setTextValueSuffix (" %");
    aAmount = std::make_unique<APVTS::SliderAttachment> (proc.apvts, params::id::autoAmount, amount);
    for (auto* c : { (Component*) &profile, (Component*) &mode, (Component*) &amount, (Component*) &relearn, (Component*) &commit }) addAndMakeVisible (*c);

    setupSmallSlider (*this, tilt, tiltL, "Brightness", theme::autoCol);
    setupSmallSlider (*this, bass, bassL, "Low end", theme::autoCol);
    setupSmallSlider (*this, boost, boostL, "Max boost", theme::autoCol);
    setupSmallSlider (*this, cut, cutL, "Max cut", theme::autoCol);
    aTilt = std::make_unique<APVTS::SliderAttachment> (proc.apvts, params::id::autoTilt, tilt);
    aBass = std::make_unique<APVTS::SliderAttachment> (proc.apvts, params::id::autoBass, bass);
    aBoost = std::make_unique<APVTS::SliderAttachment> (proc.apvts, params::id::autoMaxBoost, boost);
    aCut = std::make_unique<APVTS::SliderAttachment> (proc.apvts, params::id::autoMaxCut, cut);
    fillCombo (smooth, proc.apvts, params::id::autoSmooth);
    aSmooth = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, params::id::autoSmooth, smooth);
    addAndMakeVisible (smooth);
    tilt.setTooltip ("Tilts the target curve: negative = darker/warmer, positive = brighter.");
    bass.setTooltip ("Asks for more (or less) low end than the profile.");
    smooth.setTooltip ("Broad follows only the overall tonal balance; Fine also corrects narrower bumps.");
    mode.setTooltip ("Learn: listens for ~12 s of audio, then holds the EQ.  Live: keeps listening and adapts as the song changes.");
    commit.setTooltip ("Copies the auto EQ into regular bands you can tweak, then switches the auto EQ off.");
    relearn.onClick = [this] { proc.startLearning(); status = "Listening..."; };
    addChildComponent (loadRef);
    loadRef.setTooltip ("Pick a finished song you like (WAV, AIFF, FLAC, OGG or MP3). The Auto EQ steers your track toward its tonal balance.");
    loadRef.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Choose a reference track", File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f.existsAsFile()) { proc.loadReference (f); status = {}; }
        });
    };
    commit.onClick = [this]
    {
        const int n = proc.commitAutoToBands();
        status = n > 0 ? "Added " + String (n) + " band" + (n == 1 ? "" : "s") + ". Auto EQ is now off." : "Nothing to convert yet.";
    };
    startTimerHz (10);
}

AutoPanel::~AutoPanel() { stopTimer(); }

void AutoPanel::timerCallback()
{
    snap = proc.autoSnapshot();
    if (proc.usingReference() != refShown) { refShown = proc.usingReference(); loadRef.setVisible (refShown); resized(); }
    if (refShown) status = proc.referenceStatus();
    const int m = mode.getSelectedId() - 1;
    relearn.setEnabled (m != params::autoOff);
    commit.setEnabled (m != params::autoOff && snap.result.valid);
    repaint();
}

void AutoPanel::paint (Graphics& g)
{
    theme::drawGlassPanel (g, getLocalBounds().toFloat());
    auto r = getLocalBounds().reduced (12, 10);
    g.setColour (theme::text); g.setFont (theme::font (13.0f, true));
    g.drawText ("AUTO EQ", r.removeFromTop (18), Justification::centredLeft);
    r.removeFromTop (24 + 6 + 24 + 6 + 22 + 6 + 5 * 22 + 6);

    auto graph = r.removeFromTop (r.getHeight() - 40).toFloat();
    g.setColour (theme::bg); g.fillRoundedRectangle (graph, 4);
    const int m = mode.getSelectedId() - 1;

    auto xFor = [&] (int i) { return graph.getX() + graph.getWidth() * (float) i / (arc::kSpecBins - 1); };
    if (m == params::autoOff)
    {
        g.setColour (theme::textDim); g.setFont (theme::font (12.0f));
        g.drawFittedText ("Pick what you're EQing, then set the mode to Learn (or Live) and play the track.", graph.reduced (10).toNearestInt(), Justification::centred, 3);
    }
    else if (! snap.result.valid)
    {
        g.setColour (theme::textDim); g.setFont (theme::font (12.0f));
        g.drawText ("Listening...  play your audio", graph.withTrimmedBottom (graph.getHeight() / 2), Justification::centredBottom);
        auto bar = graph.withSizeKeepingCentre (graph.getWidth() - 40, 6).translated (0, 10);
        g.setColour (theme::grid); g.fillRoundedRectangle (bar, 3);
        g.setColour (theme::autoCol); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * snap.progress), 3);
    }
    else
    {
        // measured vs target (normalised), and the correction
        double lo = 1e9, hi = -1e9;
        for (int i = 0; i < arc::kSpecBins; ++i)
        {
            lo = jmin (lo, jmin (snap.result.measuredDb[(size_t) i], snap.result.targetDb[(size_t) i]));
            hi = jmax (hi, jmax (snap.result.measuredDb[(size_t) i], snap.result.targetDb[(size_t) i]));
        }
        lo = jmax (lo, hi - 48.0);
        auto yFor = [&] (double v) { return graph.getBottom() - 6 - (graph.getHeight() - 12) * (float) jlimit (0.0, 1.0, (v - lo) / jmax (1.0, hi - lo)); };
        auto line = [&] (const std::array<double, arc::kSpecBins>& a, Colour c, float w)
        {
            Path p;
            for (int i = 0; i < arc::kSpecBins; ++i) { const float y = yFor (a[(size_t) i]); if (i == 0) p.startNewSubPath (xFor (i), y); else p.lineTo (xFor (i), y); }
            g.setColour (c); g.strokePath (p, PathStrokeType (w));
        };
        line (snap.result.targetDb, theme::textDim, 1.5f);
        line (snap.result.measuredDb, theme::postSpec, 1.5f);
        const float zero = graph.getCentreY();
        Path c;
        for (int i = 0; i < arc::kSpecBins; ++i)
        {
            const float y = zero - (float) snap.result.correctionDb[(size_t) i] * graph.getHeight() / 30.0f;
            if (i == 0) c.startNewSubPath (xFor (i), y); else c.lineTo (xFor (i), y);
        }
        g.setColour (theme::autoCol); g.strokePath (c, PathStrokeType (1.8f));
        g.setFont (theme::font (10.0f));
        auto legend = graph.reduced (6, 3).removeFromBottom (12);
        g.setColour (theme::postSpec); g.drawText ("your audio", legend.removeFromLeft (64), Justification::left);
        g.setColour (theme::textDim);  g.drawText ("target", legend.removeFromLeft (44), Justification::left);
        g.setColour (theme::autoCol);  g.drawText ("correction", legend.removeFromLeft (64), Justification::left);
        if (snap.learning || (m == params::autoLearn && snap.progress < 1.0f))
        {
            g.setColour (theme::textDim);
            g.drawText ("learning " + String ((int) (snap.progress * 100)) + "%", graph.reduced (6, 3), Justification::bottomRight);
        }
        else if (m == params::autoLive)
        {
            g.setColour (theme::autoCol.withAlpha (0.8f));
            g.drawText ("live", graph.reduced (6, 3), Justification::bottomRight);
        }
    }

    g.setColour (theme::textDim); g.setFont (theme::font (11.0f));
    g.drawText ("Detail", smooth.getBounds().withX (getLocalBounds().getX() + 15).withWidth (70), Justification::centredLeft);
    if (status.isNotEmpty())
        g.drawText (status, getLocalBounds().reduced (12, 6).removeFromBottom (14), Justification::centredLeft);
}

void AutoPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    r.removeFromTop (18);
    auto prow = r.removeFromTop (24);
    if (refShown) { loadRef.setBounds (prow.removeFromRight (104)); prow.removeFromRight (6); }
    profile.setBounds (prow); r.removeFromTop (6);
    auto row = r.removeFromTop (24);
    mode.setBounds (row.removeFromLeft (row.getWidth() / 2 - 3)); row.removeFromLeft (6); relearn.setBounds (row);
    r.removeFromTop (6);
    amount.setBounds (r.removeFromTop (22));
    r.removeFromTop (6);
    for (auto pr : { std::pair<Label*, Slider*> { &tiltL, &tilt }, { &bassL, &bass }, { &boostL, &boost }, { &cutL, &cut } })
    {
        auto row2 = r.removeFromTop (22);
        pr.first->setBounds (row2.removeFromLeft (80)); pr.second->setBounds (row2);
    }
    auto srow = r.removeFromTop (22).reduced (0, 1);
    smooth.setBounds (srow.withTrimmedLeft (80));
    auto bottom = getLocalBounds().reduced (12, 8).withTrimmedBottom (16).removeFromBottom (24);
    commit.setBounds (bottom);
}

// ---------------------------------------------------------------- fonts
void theme::setUiFont (int index)
{
    struct Pair { const char* r; int rn; const char* b; int bn; };
    const Pair fonts[] = {
        { nullptr, 0, nullptr, 0 },
        { BinaryData::NunitoRegular_ttf, BinaryData::NunitoRegular_ttfSize, BinaryData::NunitoBold_ttf, BinaryData::NunitoBold_ttfSize },
        { BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize, BinaryData::InterBold_ttf, BinaryData::InterBold_ttfSize },
        { BinaryData::DMSansRegular_ttf, BinaryData::DMSansRegular_ttfSize, BinaryData::DMSansBold_ttf, BinaryData::DMSansBold_ttfSize },
        { BinaryData::ManropeRegular_ttf, BinaryData::ManropeRegular_ttfSize, BinaryData::ManropeBold_ttf, BinaryData::ManropeBold_ttfSize },
        { BinaryData::QuicksandRegular_ttf, BinaryData::QuicksandRegular_ttfSize, BinaryData::QuicksandBold_ttf, BinaryData::QuicksandBold_ttfSize } };
    const auto& f = fonts[jlimit (0, (int) std::size (fonts) - 1, index)];
    uiRegular() = f.r != nullptr ? Typeface::createSystemTypefaceFor (f.r, (size_t) f.rn) : nullptr;
    uiBold() = f.b != nullptr ? Typeface::createSystemTypefaceFor (f.b, (size_t) f.bn) : nullptr;
    const float scales[] = { 1.0f, 1.16f, 1.06f, 1.14f, 1.10f, 1.16f };   // match the classic font's visual size
    uiFontScale() = scales[jlimit (0, (int) std::size (scales) - 1, index)];
}
