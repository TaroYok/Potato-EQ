#include "EqDisplay.h"
#include "Neon.h"
#include <algorithm>

using namespace juce;

static constexpr double kLoHz = 20.0, kHiHz = 20000.0;
static constexpr int kColStep = 2;
static constexpr uint32 kGrabRestMs = 2000;   // how long the mouse rests on a peak before spectrum grab starts

EqDisplay::EqDisplay (PotatoEQProcessor& p) : proc (p)
{
    for (auto* s : { &pre, &post, &side }) s->ring.assign (kMaxSize, 0.0f);
    fftData.assign (2 * kMaxSize, 0.0f);
    setOpaque (false);   // rounded corners
    addAndMakeVisible (compareBtn);
    compareBtn.setTooltip ("Compare this track with other Potato EQs in your project and see where they collide "
                           "(both strong at the same frequencies). Red = clash. Right-click a red area to make room.");
    compareBtn.onClick = [this] { showCompareMenu(); };
    startTimerHz (30);
}

EqDisplay::~EqDisplay() { stopTimer(); }

Rectangle<float> EqDisplay::plotArea() const { return getLocalBounds().toFloat().withTrimmedBottom ((float) kFreqStrip); }
float EqDisplay::xForFreq (double f) const { auto a = plotArea(); return a.getX() + a.getWidth() * (float) (std::log (f / kLoHz) / std::log (kHiHz / kLoHz)); }
double EqDisplay::freqForX (float x) const { auto a = plotArea(); return kLoHz * std::pow (kHiHz / kLoHz, (double) ((x - a.getX()) / a.getWidth())); }
double EqDisplay::displayRange() const
{
    static const double r[] = { 3, 6, 12, 30 };
    return r[jlimit (0, 3, (int) proc.apvts.getRawParameterValue (params::id::range)->load())];
}
float EqDisplay::yForGain (double db) const { auto a = plotArea(); return a.getCentreY() - (float) (db / displayRange()) * (a.getHeight() * 0.46f); }
double EqDisplay::gainForY (float y) const { auto a = plotArea(); return (a.getCentreY() - y) / (a.getHeight() * 0.46f) * displayRange(); }
float EqDisplay::yForSpectrum (double db) const
{
    const double range = ana::rangeValues[jlimit (0, 2, setting (ana::range, 1))];
    auto a = plotArea();
    return a.getY() + a.getHeight() * (float) jlimit (0.0, 1.0, (6.0 - db) / (range + 6.0));
}

void EqDisplay::resized()
{
    {
        const auto a = plotArea();
        compareBtn.setBounds (Rectangle<int> ((int) a.getX() + 10, (int) a.getY() + 9, 150, 26));
    }
    const int cols = jmax (1, (int) plotArea().getWidth() / kColStep + 1);
    for (auto* s : { &pre, &post, &side }) { s->display.assign ((size_t) cols, -150.0f); s->peak.assign ((size_t) cols, -150.0f); }
}

void EqDisplay::clearPeakHold()
{
    for (auto* s : { &pre, &post }) std::fill (s->peak.begin(), s->peak.end(), -150.0f);
}

void EqDisplay::pullSpectrum (SampleFifo& fifo, Spectrum& s, bool analyse)
{
    float tmp[4096];
    int got;
    while ((got = fifo.pull (tmp, 4096)) > 0)
        for (int i = 0; i < got; ++i) { s.ring[(size_t) s.pos] = tmp[i]; s.pos = (s.pos + 1) % kMaxSize; }
    if (! analyse || s.display.empty()) return;

    const int order = fftOrder, size = 1 << order;
    if (ffts[(size_t) order] == nullptr) ffts[(size_t) order] = std::make_unique<dsp::FFT> (order);
    if ((int) window.size() != size)
    {
        window.resize ((size_t) size);
        for (int i = 0; i < size; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * (float) i / (float) size);
    }
    for (int i = 0; i < size; ++i) fftData[(size_t) i] = s.ring[(size_t) ((s.pos - size + i + kMaxSize) % kMaxSize)] * window[(size_t) i];
    std::fill (fftData.begin() + size, fftData.begin() + 2 * size, 0.0f);
    ffts[(size_t) order]->performFrequencyOnlyForwardTransform (fftData.data(), true);

    const double fs = proc.getFs(), binHz = fs / size;
    s.bins.assign (fftData.begin(), fftData.begin() + size / 2 + 1);
    s.binHz = binHz;
    const double tilt = ana::tiltValues[jlimit (0, 3, setting (ana::tilt, 2))];
    static const float release[] = { 0.05f, 0.12f, 0.3f }, attack[] = { 0.45f, 0.6f, 0.9f };
    const int sp = jlimit (0, 2, setting (ana::speed, 1));
    const bool hold = setting (ana::peakHold, 0) != 0;
    // Fractional-octave smoothing: average the *power* over a band around each column
    // (prefix sums make this O(1) per column). Averaging power instead of picking single
    // bins removes the spiky look at the low end, where there are fewer bins than pixels.
    static const double widthOct[] = { 1.0 / 48.0, 1.0 / 24.0, 1.0 / 12.0, 1.0 / 6.0, 1.0 / 3.0 };
    const double width = widthOct[jlimit (0, 4, setting (ana::smoothing, 2))];
    const int nb = size / 2 + 1;
    cum.resize ((size_t) nb + 1);
    cum[0] = 0.0;
    const double norm = 4.0 / size;
    for (int k = 0; k < nb; ++k) { const double amp = fftData[(size_t) k] * norm; cum[(size_t) k + 1] = cum[(size_t) k] + (k < 2 ? 0.0 : amp * amp); }
    auto energyUpTo = [&] (double x)   // integral of bin power from 0 to x (bin k covers [k-0.5, k+0.5])
    {
        const double p = jlimit (0.0, (double) nb, x + 0.5);
        const int i = jmin (nb - 1, (int) p);
        return cum[(size_t) i] + (p - i) * (cum[(size_t) i + 1] - cum[(size_t) i]);
    };
    const auto a = plotArea();
    for (size_t c = 0; c < s.display.size(); ++c)
    {
        const float x0 = a.getX() + (float) c * kColStep;
        const double f0 = freqForX (x0), f1 = freqForX (x0 + kColStep);
        const double fcol = std::sqrt (f0 * f1);
        double lo = fcol * std::pow (2.0, -width / 2) / binHz, hi = fcol * std::pow (2.0, width / 2) / binHz;
        if (hi - lo < 2.0) { const double mid = 0.5 * (lo + hi); lo = mid - 1.0; hi = mid + 1.0; }   // at least the window's main lobe
        lo = jmax (1.5, lo);
        const double power = hi > lo ? (energyUpTo (hi) - energyUpTo (lo)) / (hi - lo) : 0.0;
        const float m = (float) std::sqrt (jmax (0.0, power)) / (float) norm;   // back to the FFT magnitude scale used below

        const double db = Decibels::gainToDecibels (m * 4.0f / (float) size, -150.0f) + tilt * std::log2 (fcol / 1000.0);
        auto& d = s.display[c];
        d = (float) (db > d ? d + (db - d) * attack[sp] : d + (db - d) * release[sp]);
        s.peak[c] = hold ? jmax (s.peak[c], d) : -150.0f;
    }
}

void EqDisplay::timerCallback()
{
    const int mode = (int) proc.apvts.getRawParameterValue (params::id::analyzer)->load();
    const bool frozen = setting (ana::freeze, 0) != 0 || grabbing || grabMode;
    const int wantOrder = 11 + jlimit (0, 3, setting (ana::resolution, 2));
    if (wantOrder != fftOrder) fftOrder = wantOrder;
    pullSpectrum (proc.preFifo, pre, ! frozen && (mode == 1 || mode == 3));
    pullSpectrum (proc.postFifo, post, ! frozen && (mode == 2 || mode == 3));
    pullSpectrum (proc.scFifo, side, ! frozen && mode != 0 && proc.sidechainActive() && setting (ana::showSc, 1) != 0);
    if (setting (ana::view, 0) == 1 && ! frozen)
    {
        const Spectrum* src = (mode == 2 || mode == 3) ? &post : (mode == 1 ? &pre : nullptr);
        if (src != nullptr) updateWaterfall (*src);
    }
    for (int b = 0; b < arc::kNumBands; ++b) bands[(size_t) b] = proc.bandSettings (b);
    {   // spectral dynamics: what the spectral bands are doing right now, per display column
        const auto a = plotArea();
        const int cols = (int) (a.getWidth() / 3) + 2;
        if ((int) specCol.size() != cols) specCol.assign ((size_t) cols, 0.0f);
        const bool on = proc.spectralActive();
        const auto& sd = proc.spectralDynamics();
        const double bh = sd.binHz();
        const int nb = sd.numBins();
        for (int i = 0; i < cols; ++i)
        {
            float v = 0.0f;
            if (on)
            {
                const double k = freqForX (a.getX() + (float) i * 3) / bh;
                const int k0 = jlimit (0, nb - 2, (int) k);
                const float t = (float) jlimit (0.0, 1.0, k - k0);
                v = sd.shownGainDb (k0) * (1 - t) + sd.shownGainDb (k0 + 1) * t;
            }
            auto& c = specCol[(size_t) i];
            c += (v - c) * (std::abs (v) > std::abs (c) ? 0.7f : 0.2f);   // quick to show, calm to fall back
        }
    }
    updateCollisions();
    if (mouseInside && dragging < 0 && ! grabMode && Time::getMillisecondCounter() - restSince > kGrabRestMs
        && hovered < 0 && ! pull.valid && ! newBandAt (mousePos).onCurve)
    {
        findPeakNear (mousePos);
        if (hoverPeak.valid && std::abs (hoverPeak.pt.y - mousePos.y) < 25.0f) { grabMode = true; updateHover(); }
        else hoverPeak = {};
    }
    repaint();
}

// ---------------------------------------------------------------- collisions with other Potato EQs
StringArray EqDisplay::compareNames() const
{
    return StringArray::fromLines (proc.apvts.state.getProperty (ana::cmpWith).toString());
}

void EqDisplay::setCompareNames (const StringArray& names)
{
    StringArray clean;
    for (auto& n : names) if (n.trim().isNotEmpty()) clean.addIfNotAlreadyThere (n.trim());
    proc.apvts.state.setProperty (ana::cmpWith, clean.joinIntoString ("\n"), nullptr);
    updateCollisions();
    repaint();
}

void EqDisplay::updateCollisions()
{
    namespace cl = arc::collide;
    const auto all = share::Registry::get().all();
    const auto names = compareNames();
    me.reset(); compared.clear();
    for (auto& sn : all)
    {
        if (sn.id == proc.shareId()) me = sn;
        else if (names.contains (sn.name)) compared.push_back (sn);
    }
    {   // smooth the compared spectra like the analyzer: over frequency (power average, at least 1/3 octave wide)
        // and over time (quick rise, gentle fall), so the overlay glides instead of jumping between updates
        static const double widthOct[] = { 1.0 / 48.0, 1.0 / 24.0, 1.0 / 12.0, 1.0 / 6.0, 1.0 / 3.0 };
        const double w = jmax (1.0 / 3.0, widthOct[jlimit (0, 4, setting (ana::smoothing, 2))] * 2.0);
        const int half = jmax (1, (int) std::round (w * 12.0 / 2.0));   // bands each side (12 bands per octave)
        static const float release[] = { 0.05f, 0.1f, 0.2f }, attack[] = { 0.25f, 0.35f, 0.5f };
        const int sp = jlimit (0, 2, setting (ana::speed, 1));
        std::map<int, arc::collide::Spectrum> next;
        for (auto& o : compared)
        {
            arc::collide::Spectrum sm {};
            for (int i = 0; i < arc::collide::kBands; ++i)
            {
                double p = 0, wsum = 0;
                for (int j = jmax (0, i - half); j <= jmin (arc::collide::kBands - 1, i + half); ++j)
                {
                    const double wt = 1.0 - std::abs (j - i) / (half + 1.0);   // triangular window
                    p += wt * std::pow (10.0, o.db[(size_t) j] / 10.0); wsum += wt;
                }
                sm[(size_t) i] = (float) (10.0 * std::log10 (p / wsum + 1e-30));
            }
            auto it = otherShown.find (o.id);
            if (it == otherShown.end()) next[o.id] = sm;
            else
            {
                auto cur = it->second;
                for (int i = 0; i < arc::collide::kBands; ++i)
                {
                    auto& c = cur[(size_t) i];
                    const float v = o.live() ? sm[(size_t) i] : -150.0f;
                    c += (v - c) * (v > c ? attack[sp] : release[sp]);
                }
                next[o.id] = cur;
            }
        }
        otherShown.swap (next);
    }
    String label = "Compare";
    if (! compared.empty()) label = "vs " + compared.front().name + (compared.size() > 1 ? " +" + String ((int) compared.size() - 1) : String());
    if (compareBtn.getButtonText() != label) compareBtn.setButtonText (label);

    // line the shared spectra up with this analyzer's own scale (they're measured differently)
    const auto a = plotArea();
    const double tilt = ana::tiltValues[jlimit (0, 3, setting (ana::tilt, 2))];
    if (me && me->live() && ! post.display.empty())
    {
        std::vector<float> d;
        for (int i = 0; i < cl::kBands; ++i)
        {
            const double f = cl::bandFreq (i);
            if (me->db[(size_t) i] < -90.0f || f < kLoHz || f > kHiHz) continue;
            const int col = (int) ((xForFreq (f) - a.getX()) / kColStep);
            if (col < 0 || col >= (int) post.display.size() || post.display[(size_t) col] < -120.0f) continue;
            d.push_back (post.display[(size_t) col] - (float) (me->db[(size_t) i] - 10.0 * std::log10 (f / 1000.0) + tilt * std::log2 (f / 1000.0)));
        }
        if (d.size() > 10)
        {
            std::nth_element (d.begin(), d.begin() + (long) d.size() / 2, d.end());
            otherOffset += (d[d.size() / 2] - otherOffset) * 0.1f;
        }
    }

    cl::Spectrum now {};
    std::array<int, cl::kBands> who; who.fill (-1);
    const bool on = setting (ana::collide, 1) != 0 && me && me->live();
    const float sens = (float) jlimit (0, 2, setting (ana::cmpSens, 1));
    if (on)
        for (size_t j = 0; j < compared.size(); ++j)
        {
            if (! compared[j].live()) continue;
            const auto r = cl::find (me->db, compared[j].db, sens);
            for (int i = 0; i < cl::kBands; ++i)
                if (r.amount[(size_t) i] > now[(size_t) i]) { now[(size_t) i] = r.amount[(size_t) i]; who[(size_t) i] = (int) j; }
        }
    for (int i = 0; i < cl::kBands; ++i)
    {
        auto& c = collShown[(size_t) i];
        if (now[(size_t) i] >= c) { c = now[(size_t) i]; if (who[(size_t) i] >= 0) collWho[(size_t) i] = who[(size_t) i]; }
        else c *= 0.9f;   // fades out over ~1/3 s
        if (c < 0.02f) c = 0.0f;
    }
    collRegions.clear();
    for (int i = 0; i < cl::kBands;)
    {
        if (collShown[(size_t) i] < 0.25f) { ++i; continue; }
        cl::Region g; g.lo = g.peak = i;
        while (i < cl::kBands && collShown[(size_t) i] >= 0.25f) { if (collShown[(size_t) i] > collShown[(size_t) g.peak]) g.peak = i; ++i; }
        g.hi = i - 1; g.amount = collShown[(size_t) g.peak];
        const int w = collWho[(size_t) g.peak];
        CollRegion cr { g, "another track", theme::bad };
        if (w >= 0 && w < (int) compared.size()) { cr.with = compared[(size_t) w].name; cr.colour = compared[(size_t) w].colour; }
        collRegions.push_back (cr);
    }
}

int EqDisplay::regionAt (float x) const
{
    const double f = freqForX (x);
    for (size_t i = 0; i < collRegions.size(); ++i)
        if (f >= arc::collide::bandLo (collRegions[i].region.lo) && f <= arc::collide::bandHi (collRegions[i].region.hi)) return (int) i;
    return -1;
}

void EqDisplay::makeRoom (int ri, bool spectral)
{
    if (! isPositiveAndBelow (ri, (int) collRegions.size())) return;
    const auto cr = collRegions[(size_t) ri];
    const auto sug = arc::collide::suggestCut (cr.region);
    const int b = addBand (arc::BandType::Bell, sug.freq, spectral ? 0.0 : sug.gainDb, sug.q);
    if (b < 0) { showMessage ("All 24 bands are in use"); return; }
    if (spectral)
    {
        proc.setParam (params::bandId (b, "dyn"), 1.0f);
        proc.setParam (params::bandId (b, "spec"), 1.0f);
        proc.setParam (params::bandId (b, "specAuto"), 1.0f);
        proc.setParam (params::bandId (b, "range"), (float) (2.0 * sug.gainDb));
    }
    bands[(size_t) b] = proc.bandSettings (b);
    showMessage ("Made room for " + cr.with + " around " + theme::freqText (sug.freq)
                 + (spectral ? " (spectral: only when this track pokes out there)" : ""));
}

void EqDisplay::showCompareMenu()
{
    const auto all = share::Registry::get().all();
    const auto selectedNames = compareNames();
    StringArray others; std::vector<bool> live;
    for (auto& sn : all) if (sn.id != proc.shareId()) { others.add (sn.name); live.push_back (sn.live()); }
    PopupMenu m, sens;
    m.addSectionHeader ("This track: " + proc.instanceName());
    if (others.isEmpty())
    {
        m.addItem (-1, "No other Potato EQs in this project yet", false);
        m.addItem (-2, "(add one to another track; a plugin running \"bridged\" can't be seen)", false);
    }
    else
    {
        m.addSectionHeader ("Compare with");
        for (int k = 0; k < others.size(); ++k)
            m.addItem (100 + k, others[k] + (live[(size_t) k] ? String() : String ("   (not playing)")), true, selectedNames.contains (others[k]));
        m.addItem (2, "All of them");
        m.addItem (3, "None", ! selectedNames.isEmpty());
    }
    m.addSeparator();
    m.addItem (4, "Highlight collisions in red", true, setting (ana::collide, 1) != 0);
    const int sv = setting (ana::cmpSens, 1);
    sens.addItem (10, "Low (only the biggest clashes)", true, sv == 0);
    sens.addItem (11, "Normal", true, sv == 1);
    sens.addItem (12, "High (milder overlaps too)", true, sv == 2);
    m.addSubMenu ("Collision sensitivity", sens);
    m.addSeparator();
    m.addItem (5, "Rename this track's Potato EQ...");
    SafePointer<EqDisplay> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&compareBtn), [safe, others, selectedNames] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& st = safe->proc.apvts.state;
        if (r >= 100 && r - 100 < others.size())
        {
            auto sel = selectedNames;
            const auto& n = others[r - 100];
            if (sel.contains (n)) sel.removeString (n); else sel.add (n);
            safe->setCompareNames (sel);
        }
        else if (r == 2) safe->setCompareNames (others);
        else if (r == 3) safe->setCompareNames ({});
        else if (r == 4) st.setProperty (ana::collide, ana::get (st, ana::collide, 1) != 0 ? 0 : 1, nullptr);
        else if (r >= 10 && r <= 12) st.setProperty (ana::cmpSens, r - 10, nullptr);
        else if (r == 5)
        {
            auto* w = new AlertWindow ("Rename", "Name this Potato EQ so other tracks can recognise it (e.g. Kick, Bass, Lead vocal).",
                                       MessageBoxIconType::NoIcon, safe.getComponent());
            w->addTextEditor ("name", safe->proc.instanceName());
            w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
            w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
            w->enterModalState (true, ModalCallbackFunction::create ([safe, w] (int res)
            {
                if (res == 1 && safe != nullptr) safe->proc.setInstanceName (w->getTextEditorContents ("name"));
            }), true);
        }
    });
}

const EqDisplay::Spectrum* EqDisplay::grabSource() const
{
    const int mode = (int) proc.apvts.getRawParameterValue (params::id::analyzer)->load();
    if (mode == 1) return &pre;
    if (mode == 2 || mode == 3) return &post;
    return nullptr;
}

// Finds a clear spectral peak close to the mouse (for spectrum grab).
void EqDisplay::findPeakNear (Point<float> pt)
{
    hoverPeak = {};
    const auto* s = grabSource();
    if (s == nullptr || s->display.empty()) return;
    const auto a = plotArea();
    const int n = (int) s->display.size();
    const int centre = (int) ((pt.x - a.getX()) / kColStep);
    int best = -1; float bestDb = -1e9f;
    for (int c = jmax (3, centre - 8); c <= jmin (n - 4, centre + 8); ++c)
    {
        const float v = s->display[(size_t) c];
        bool isMax = true; float lo = v;
        for (int d = -3; d <= 3 && isMax; ++d) if (d != 0 && s->display[(size_t) (c + d)] > v) isMax = false;
        if (! isMax) continue;
        for (int d = -12; d <= 12; ++d) { const int j = c + d; if (j >= 0 && j < n) lo = jmin (lo, s->display[(size_t) j]); }
        if (v - lo < 5.0f || v < -110.0f) continue;   // needs some prominence to count as a peak
        if (v > bestDb) { bestDb = v; best = c; }
    }
    if (best < 0) return;
    float x = a.getX() + (float) best * kColStep + kColStep * 0.5f;
    // refine on the raw FFT bins: strongest bin near the column, then parabolic interpolation (in dB)
    if (s->bins.size() > 8)
    {
        const double approx = freqForX (x);
        const int k0 = (int) std::lround (approx / s->binHz);
        const int span = jmax (2, (int) std::ceil (approx * 0.06 / s->binHz));
        int k = -1; float kv = 0;
        for (int j = jmax (1, k0 - span); j <= jmin ((int) s->bins.size() - 2, k0 + span); ++j)
            if (s->bins[(size_t) j] > kv) { kv = s->bins[(size_t) j]; k = j; }
        if (k > 0)
        {
            const float l = Decibels::gainToDecibels (s->bins[(size_t) k - 1], -200.0f), c0 = Decibels::gainToDecibels (kv, -200.0f),
                        rr = Decibels::gainToDecibels (s->bins[(size_t) k + 1], -200.0f);
            const float den = l - 2 * c0 + rr;
            const float off = std::abs (den) > 1e-6f ? jlimit (-0.5f, 0.5f, 0.5f * (l - rr) / den) : 0.0f;
            const double f = ((double) k + off) * s->binHz;
            if (f > kLoHz && f < kHiHz) x = xForFreq (f);
        }
    }
    const float y = yForSpectrum (bestDb);
    if (std::abs (y - pt.y) > 45.0f) return;
    hoverPeak.valid = true;
    hoverPeak.freq = freqForX (x);
    hoverPeak.db = bestDb;
    hoverPeak.pt = { x, y };
}

Point<float> EqDisplay::nodePosition (const arc::BandSettings& b) const
{
    const double fs = proc.getFs();
    const double scale = proc.apvts.getRawParameterValue (params::id::gainScale)->load() / 100.0;
    double y;
    if (arc::typeIsTilt (b.type)) y = 0.0;
    else if (arc::typeHasGain (b.type)) y = b.gainDb * scale;
    else y = jlimit (-displayRange(), displayRange(), arc::designBand (b, 0, fs).magnitudeDb (b.freq, fs));
    return { xForFreq (b.freq), jlimit (plotArea().getY() + 4, plotArea().getBottom() - 4, yForGain (y)) };
}

static bool sameBand (const arc::BandSettings& a, const arc::BandSettings& b)
{
    return a.type == b.type && a.freq == b.freq && a.q == b.q && a.slope == b.slope;
}

const std::vector<float>& EqDisplay::bandCurve (int band, const arc::BandSettings& s, double eff, int cols)
{
    auto& c = curveCache[(size_t) band];
    const double fs = proc.getFs();
    const auto a = plotArea();
    if ((int) c.db.size() != cols || c.fs != fs || c.width != a.getWidth() || ! sameBand (c.key, s) || std::abs (c.eff - eff) > 1e-4)
    {
        c.db.resize ((size_t) cols);
        const auto set = arc::designBand (s, eff, fs);
        for (int i = 0; i < cols; ++i) c.db[(size_t) i] = (float) set.magnitudeDb (freqForX (a.getX() + (float) i * 3), fs);
        c.key = s; c.eff = eff; c.fs = fs; c.width = a.getWidth();
    }
    return c.db;
}

void EqDisplay::paint (Graphics& g)
{
    // dark screen inside the neon tube (the tube itself is part of the editor's glass artwork)
    const auto outer = getLocalBounds().toFloat();
    Path clip; clip.addRoundedRectangle (outer, neon::layout::windowRadius);
    g.reduceClipRegion (clip);
    g.setGradientFill (ColourGradient (neon::screenTop, 0, outer.getY(), neon::screenBot, 0, outer.getBottom(), false));
    g.fillRect (outer);
    const auto a = plotArea();
    const double fs = proc.getFs();
    const double range = displayRange();
    const double scale = proc.apvts.getRawParameterValue (params::id::gainScale)->load() / 100.0;

    // frequency strip along the bottom
    {
        auto strip = outer.withTop (a.getBottom());
        g.setColour (neon::violet.withAlpha (0.10f)); g.fillRect (strip);
        g.setColour (Colour (0xffbea0ff).withAlpha (0.22f)); g.drawHorizontalLine ((int) strip.getY(), strip.getX(), strip.getRight());
    }
    // exact log grid: a line at every 1-9 x decade; medium at the 2 and 5 steps, bold at 100, 1k and 10k
    for (double dec : { 10.0, 100.0, 1000.0, 10000.0 })
        for (int m = 1; m <= 9; ++m)
        {
            const double f = dec * m;
            if (f < kLoHz - 0.01 || f > kHiHz + 0.01) continue;
            const bool decade = m == 1 && f >= 100.0;
            const bool medium = m == 2 || m == 5;
            g.setColour (decade ? Colour (0xffd2b9ff).withAlpha (0.48f) : (medium ? Colour (0xffbea0ff).withAlpha (0.26f) : Colour (0xffbea0ff).withAlpha (0.13f)));
            g.drawVerticalLine ((int) std::round (xForFreq (f)), a.getY(), a.getBottom());
        }
    g.setFont (neon::font (11.0f, true));
    for (double f : { 20.0, 30.0, 50.0, 100.0, 200.0, 300.0, 500.0, 1000.0, 2000.0, 3000.0, 5000.0, 10000.0, 20000.0 })
    {
        const int fi = (int) f;
        const float x = xForFreq (f);
        // tick + label (the outermost labels stay inside the window)
        g.setColour (Colour (0xffd2b9ff).withAlpha (0.48f));
        g.drawVerticalLine ((int) std::round (x), a.getBottom(), a.getBottom() + 5.0f);
        auto lb = Rectangle<float> (x - 22, a.getBottom() + 7, 44, 14);
        if (lb.getX() < outer.getX() + 3) lb.setX (outer.getX() + 3);
        if (lb.getRight() > outer.getRight() - 3) lb.setX (outer.getRight() - 3 - lb.getWidth());
        g.setColour (Colour (0xffe4dcff));
        g.drawText (fi >= 1000 ? String (fi / 1000) + "k" : String (fi), lb,
                    fi == 20 ? Justification::centredLeft : (fi == 20000 ? Justification::centredRight : Justification::centred));
    }
    const double step = range <= 3 ? 1 : range <= 6 ? 2 : range <= 12 ? 3 : 6;
    g.setFont (neon::font (10.5f, true));
    for (int k = -(int) std::round (range / step); k <= (int) std::round (range / step); ++k)
    {
        const double d = k * step;
        const float y = yForGain (d);
        if (y < a.getY() + 1 || y > a.getBottom() - 1) continue;
        g.setColour (k == 0 ? Colours::white.withAlpha (0.42f) : Colour (0xffbea0ff).withAlpha (0.16f));
        g.drawHorizontalLine ((int) std::round (y), a.getX(), a.getRight());
        if (k != 0 && std::abs (k) % 2 == 1 && range > 6) continue;   // label every other line
        g.setColour (Colour (0xffcbbef2));
        g.drawText ((d > 0 ? "+" : "") + String ((int) d), Rectangle<float> (a.getRight() - 34, y - 13, 28, 12), Justification::centredRight);
    }

    // note grid: every C, labelled just above the frequency scale
    if (setting (ana::noteGrid, 1) != 0)
    {
        g.setFont (theme::font (9.5f));
        for (int oct = 0; oct <= 9; ++oct)
        {
            const double f = 16.351597831287414 * std::pow (2.0, oct);   // C0 * 2^oct
            if (f < kLoHz || f > kHiHz) continue;
            const float x = xForFreq (f);
            g.setColour (neon::core.withAlpha (0.08f));
            g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
            g.setColour (neon::core.withAlpha (0.5f));
            g.drawText ("C" + String (oct), Rectangle<float> (x + 2, a.getBottom() - 13, 24, 12), Justification::centredLeft);
        }
    }

    // spectrum
    const int mode = (int) proc.apvts.getRawParameterValue (params::id::analyzer)->load();
    const bool hold = setting (ana::peakHold, 0) != 0;
    auto specPath = [&] (const std::vector<float>& d, bool closed)
    {
        Path p;
        if (closed) p.startNewSubPath (a.getX(), a.getBottom());
        // quadratic curves through the midpoints between columns: smooth, no corners
        Point<float> prev;
        for (size_t i = 0; i < d.size(); ++i)
        {
            const Point<float> pt (a.getX() + (float) i * kColStep, yForSpectrum (d[i]));
            if (i == 0) { if (closed) p.lineTo (pt); else p.startNewSubPath (pt); }
            else p.quadraticTo (prev, (prev + pt) * 0.5f);
            prev = pt;
        }
        if (! d.empty()) p.lineTo (prev);
        if (closed) { p.lineTo (a.getRight(), a.getBottom()); p.closeSubPath(); }
        return p;
    };
    auto drawSpec = [&] (const Spectrum& s, Colour c, bool fill)
    {
        auto p = specPath (s.display, true);
        if (fill) { g.setGradientFill (ColourGradient (c.withAlpha (0.35f), 0, a.getY(), c.withAlpha (0.05f), 0, a.getBottom(), false)); g.fillPath (p); }
        g.setColour (c.withAlpha (fill ? 0.5f : 0.85f));
        g.strokePath (p, PathStrokeType (1.0f));
        if (hold)
        {
            g.setColour (c.brighter (0.6f).withAlpha (0.7f));
            g.strokePath (specPath (s.peak, false), PathStrokeType (1.0f));
        }
    };
    const auto pal = theme::Palette { Colour (0xff22075a), Colour (0xffa23cff), Colour (0xfff5e6ff) };
    const int view = setting (ana::view, 0), style = setting (ana::fill, 1);
    const Spectrum* main = (mode == 2 || mode == 3) ? &post : (mode == 1 ? &pre : nullptr);
    if (main != nullptr)
    {
        if (view == 1 && waterfall.isValid())
            g.drawImage (waterfall, a, RectanglePlacement::stretchToFit);
        else
        {
            if (mode == 3) { g.setColour (Colours::white.withAlpha (0.22f)); g.strokePath (specPath (pre.display, false), PathStrokeType (1.0f)); }
            if (style == 1 || style == 0)
            {   // neon gel: violet fill fading down, a soft glow and a thin light line on top
                auto filled = specPath (main->display, true);
                if (style == 1)
                {
                    ColourGradient gel (neon::violet.withAlpha (0.78f), 0, a.getY(), neon::violet.withAlpha (0.05f), 0, a.getBottom(), false);
                    gel.addColour (0.55, neon::violet.withAlpha (0.30f));
                    g.setGradientFill (gel); g.fillPath (filled);
                }
                auto line = specPath (main->display, false);
                g.setColour (neon::violet.withAlpha (0.35f)); g.strokePath (line, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
                g.setColour (neon::specLine); g.strokePath (line, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            else drawStyledSpectrum (g, *main, pal, style);
            if (hold) { g.setColour (neon::core.withAlpha (0.7f)); g.strokePath (specPath (main->peak, false), PathStrokeType (1.0f)); }
        }
    }
    (void) drawSpec;
    if (mode != 0 && proc.sidechainActive() && setting (ana::showSc, 1) != 0 && ! side.display.empty())
    {
        g.setColour (theme::scSpec.withAlpha (0.85f));
        g.strokePath (specPath (side.display, false), PathStrokeType (1.2f));
        // collisions: frequencies where this track and the sidechain track are both strong
        const auto* own = grabSource();
        if (own != nullptr && setting (ana::collide, 1) != 0 && own->display.size() == side.display.size())
        {
            const float topA = *std::max_element (own->display.begin(), own->display.end());
            const float topB = *std::max_element (side.display.begin(), side.display.end());
            for (size_t c = 0; c < side.display.size(); ++c)
            {
                const float ea = own->display[c] - (topA - 24.0f), eb = side.display[c] - (topB - 24.0f);
                if (ea <= 0 || eb <= 0) continue;
                const float k = jlimit (0.0f, 1.0f, jmin (ea, eb) / 12.0f);
                const float x = a.getX() + (float) c * kColStep;
                const float y = yForSpectrum (jmin (own->display[c], side.display[c]));
                g.setColour (theme::bad.withAlpha (0.12f + 0.3f * k));
                g.fillRect (Rectangle<float> (x, y, (float) kColStep, a.getBottom() - y));
            }
        }
        g.setColour (theme::scSpec); g.setFont (theme::font (11.0f));
        g.drawText ("sidechain", a.reduced (8, 4).withTrimmedTop (26).removeFromTop (14).withTrimmedRight (160), Justification::topRight);
    }

    // other Potato EQs and where they collide with this track
    if (mode != 0 && ! compared.empty())
    {
        namespace cl = arc::collide;
        const double tilt = ana::tiltValues[jlimit (0, 3, setting (ana::tilt, 2))];
        // shared levels are energy per band; the analyzer shows energy density, so take out the band width (3 dB/oct)
        auto yOf = [&] (int i, float db) { const double f = cl::bandFreq (i); return yForSpectrum (db - 10.0 * std::log10 (f / 1000.0) + tilt * std::log2 (f / 1000.0) + otherOffset); };
        if (me && setting (ana::collide, 1) != 0 && std::any_of (collShown.begin(), collShown.end(), [] (float v) { return v >= 0.05f; }))
        {   // red where the tracks clash: per pixel column, with smoothly varying strength; the top follows the
            // lower of the two (smoothed) spectra
            for (float x = a.getX(); x < a.getRight(); x += (float) kColStep)
            {
                const double fi = std::log (freqForX (x + kColStep * 0.5f) / 20.0) / std::log (1000.0) * (cl::kBands - 1);
                const int i0 = jlimit (0, cl::kBands - 1, (int) std::floor (fi)), i1 = jmin (cl::kBands - 1, i0 + 1);
                const float t = (float) jlimit (0.0, 1.0, fi - i0);
                const float k = collShown[(size_t) i0] * (1 - t) + collShown[(size_t) i1] * t;
                if (k < 0.05f) continue;
                const int w = collWho[(size_t) (t < 0.5f ? i0 : i1)];
                float yOther = a.getBottom();
                if (w >= 0 && w < (int) compared.size())
                {
                    const auto it = otherShown.find (compared[(size_t) w].id);
                    const auto& odb = it != otherShown.end() ? it->second : compared[(size_t) w].db;
                    yOther = yOf (i0, odb[(size_t) i0]) * (1 - t) + yOf (i1, odb[(size_t) i1]) * t;
                }
                const int col = (int) ((x - a.getX()) / kColStep);
                const float yOwn = (col >= 0 && col < (int) post.display.size()) ? yForSpectrum (post.display[(size_t) col]) : yOther;
                const float y = jlimit (a.getY(), a.getBottom(), jmax (yOther, yOwn));
                g.setColour (theme::bad.withAlpha (0.08f + 0.34f * k));
                g.fillRect (Rectangle<float> (x, y, (float) kColStep, a.getBottom() - y));
                g.setColour (theme::bad.withAlpha (0.3f + 0.65f * k));
                g.fillRect (Rectangle<float> (x, a.getBottom() - 5.0f, (float) kColStep, 5.0f));
            }
        }
        float ly = (float) compareBtn.getBottom() + 4.0f;
        for (auto& o : compared)
        {
            const auto it = otherShown.find (o.id);
            const auto& db = it != otherShown.end() ? it->second : o.db;
            // draw at the analyzer's column spacing, interpolating smoothly (cubic) between the 1/12-octave bands
            auto at = [&] (double fi)
            {
                const int i1 = jlimit (0, cl::kBands - 1, (int) std::floor (fi));
                const int i0 = jmax (0, i1 - 1), i2 = jmin (cl::kBands - 1, i1 + 1), i3 = jmin (cl::kBands - 1, i1 + 2);
                const float t = (float) jlimit (0.0, 1.0, fi - i1);
                const float y0 = yOf (i0, db[(size_t) i0]), y1 = yOf (i1, db[(size_t) i1]), y2 = yOf (i2, db[(size_t) i2]), y3 = yOf (i3, db[(size_t) i3]);
                // Catmull-Rom spline
                return 0.5f * ((2 * y1) + (-y0 + y2) * t + (2 * y0 - 5 * y1 + 4 * y2 - y3) * t * t + (-y0 + 3 * y1 - 3 * y2 + y3) * t * t * t);
            };
            Path p; bool started = false;
            for (float x = a.getX(); x <= a.getRight(); x += (float) kColStep)
            {
                const double fi = std::log (freqForX (x) / 20.0) / std::log (1000.0) * (cl::kBands - 1);
                const float y = jlimit (a.getY(), a.getBottom(), at (fi));
                if (! started) { p.startNewSubPath (x, y); started = true; } else p.lineTo (x, y);
            }
            g.setColour (o.colour.withAlpha (o.live() ? 0.85f : 0.3f));
            g.strokePath (p, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));
            const String t = o.name + (o.live() ? String() : String ("  (not playing)"));
            g.setFont (theme::font (11.0f));
            const auto row = Rectangle<float> ((float) compareBtn.getX(), ly, (float) compareBtn.getWidth(), 14.0f);
            g.setColour (o.colour.withAlpha (o.live() ? 1.0f : 0.5f)); g.fillEllipse (row.getX() + 2, row.getCentreY() - 3.5f, 7, 7);
            g.setColour (theme::text.withAlpha (o.live() ? 0.9f : 0.5f)); g.drawText (t, row.withTrimmedLeft (14), Justification::left);
            ly += 15.0f;
        }
    }

    // curves
    const int cols = (int) (a.getWidth() / 3) + 2;
    std::vector<double> total ((size_t) cols, 0.0);
    const auto snap = proc.autoSnapshot();
    const bool autoOn = proc.effectiveAutoMode() != params::autoOff && snap.result.curve.valid;
    const double amount = proc.apvts.getRawParameterValue (params::id::autoAmount)->load() / 100.0;
    const bool linear = (int) proc.apvts.getRawParameterValue (params::id::phaseMode)->load() == 1;

    for (int b = 0; b < arc::kNumBands; ++b)
    {
        const auto& s = bands[(size_t) b];
        if (! s.active()) continue;
        const double dyn = proc.dynamicDelta (b);
        const auto& curve = bandCurve (b, s, s.gainDb * scale + dyn, cols);
        for (int i = 0; i < cols; ++i) total[(size_t) i] += curve[(size_t) i];
        // calm display: only the band you're working on shows its own shape
        if (! (b == selected || b == hovered || b == dragging)) continue;
        Path p;
        const float zero = yForGain (0);
        p.startNewSubPath (a.getX(), zero);
        for (int i = 0; i < cols; ++i)
        {
            const float x = a.getX() + (float) i * 3;
            const double db = curve[(size_t) i];
            p.lineTo (x, jlimit (a.getY() - 2, a.getBottom() + 2, yForGain (db)));
        }
        p.lineTo (a.getRight(), zero);
        const auto c = neon::bandColour (b);
        g.setColour (c.withAlpha (b == dragging || b == hovered ? 0.20f : 0.13f));
        g.fillPath (p);
        g.setColour (c.withAlpha (0.85f));
        g.strokePath (p, PathStrokeType (1.0f));
    }
    if (autoOn)
    {
        std::array<double, arc::kAutoBells> key {};
        for (int k = 0; k < arc::kAutoBells; ++k) key[(size_t) k] = snap.result.curve.gainsDb[(size_t) k] * amount + snap.result.curve.hpfHz * 1e-3;
        if (key != autoKey || (int) autoCache.db.size() != cols || autoCache.width != a.getWidth() || autoCache.fs != fs)
        {
            autoKey = key; autoCache.db.resize ((size_t) cols); autoCache.width = a.getWidth(); autoCache.fs = fs;
            for (int i = 0; i < cols; ++i) autoCache.db[(size_t) i] = (float) arc::autoCurveDb (snap.result.curve, amount, freqForX (a.getX() + (float) i * 3), fs);
        }
        Path p;
        for (int i = 0; i < cols; ++i)
        {
            const float x = a.getX() + (float) i * 3;
            const double db = autoCache.db[(size_t) i];
            total[(size_t) i] += db;
            const float y = jlimit (a.getY() - 2, a.getBottom() + 2, yForGain (db));
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        Path dashed;
        const float dashes[] = { 6.0f, 4.0f };
        PathStrokeType (1.6f).createDashedStroke (dashed, p, dashes, 2);
        g.setColour (theme::autoCol.withAlpha (0.9f));
        g.fillPath (dashed);
    }
    {
        Path p;
        for (int i = 0; i < cols; ++i)
        {
            const float x = a.getX() + (float) i * 3;
            const float y = jlimit (a.getY() - 2, a.getBottom() + 2, yForGain (total[(size_t) i]));
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (Colours::black.withAlpha (0.55f));
        g.strokePath (p, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colours::white);
        g.strokePath (p, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));

        // spectral dynamics: the per-frequency gain change riding on top of the curve
        if ((int) specCol.size() == cols && std::any_of (specCol.begin(), specCol.end(), [] (float v) { return std::abs (v) > 0.05f; }))
        {
            Path live, area;
            for (int i = 0; i < cols; ++i)
            {
                const float x = a.getX() + (float) i * 3;
                const float y = jlimit (a.getY() - 2, a.getBottom() + 2, yForGain (total[(size_t) i] + specCol[(size_t) i]));
                if (i == 0) { live.startNewSubPath (x, y); area.startNewSubPath (x, y); } else { live.lineTo (x, y); area.lineTo (x, y); }
            }
            for (int i = cols - 1; i >= 0; --i)
                area.lineTo (a.getX() + (float) i * 3, jlimit (a.getY() - 2, a.getBottom() + 2, yForGain (total[(size_t) i])));
            area.closeSubPath();
            const auto sc = theme::specCol;
            g.setColour (sc.withAlpha (0.35f)); g.fillPath (area);
            g.setColour (sc.withAlpha (0.95f)); g.strokePath (live, PathStrokeType (1.4f, PathStrokeType::curved));
        }
    }

    totalCurve = total;

    // what a click would add here (dashed while a band is selected: then a click deselects first)
    if (const auto nb = newBandAt (mousePos); nb.valid && ! nb.onCurve && mouseInside && dragging < 0 && hovered < 0 && ! grabMode && proc.bandToFill() >= 0)
    {
        arc::BandSettings s;
        s.type = nb.type; s.freq = nb.freq; s.q = nb.q; s.slope = 24;
        const auto set = arc::designBand (s, nb.gain * scale, fs);
        Path p;
        for (int i = 0; i < cols; ++i)
        {
            const float x = a.getX() + (float) i * 3, y = jlimit (a.getY() - 2, a.getBottom() + 2, yForGain (set.magnitudeDb (freqForX (x), fs)));
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        const auto c = neon::bandColour (proc.bandToFill());
        g.setColour (c.withAlpha (0.6f));
        if (hasSelection())
        {
            Path dashed;
            const float dashes[] = { 5.0f, 5.0f };
            PathStrokeType (1.3f).createDashedStroke (dashed, p, dashes, 2);
            g.fillPath (dashed);
        }
        else
        {
            g.strokePath (p, PathStrokeType (1.3f));
            p.lineTo (a.getRight(), yForGain (0)); p.lineTo (a.getX(), yForGain (0)); p.closeSubPath();
            g.setColour (c.withAlpha (0.08f)); g.fillPath (p);
        }
    }

    // nodes: glass beads
    for (int b = 0; b < arc::kNumBands; ++b)
    {
        const auto& s = bands[(size_t) b];
        if (! s.used) continue;
        const auto pos = nodePosition (s);
        const auto c = neon::bandColour (b);
        if (s.dynamic && arc::typeSupportsDynamic (s.type))
        {   // line + ring show where the dynamic range can take the band
            g.setColour (c.withAlpha (0.35f));
            const float yr = yForGain (s.gainDb * scale + s.rangeDb);
            g.drawLine (pos.x, pos.y, pos.x, jlimit (a.getY(), a.getBottom(), yr), 1.5f);
            g.drawEllipse (Rectangle<float> (16, 16).withCentre ({ pos.x, yr }), 1.1f);
        }
        neon::drawNode (g, pos, b, b + 1, b == selected, b == hovered || b == dragging, s.bypass);
    }

    auto tag = [&] (Point<float> at, const String& t, Colour border, const String& t2 = {})
    {
        const auto f = neon::font (12.5f, true);
        const float w1 = (float) GlyphArrangement::getStringWidthInt (f, t), w2 = t2.isEmpty() ? 0.0f : (float) GlyphArrangement::getStringWidthInt (f, t2) + 8.0f;
        const float w = w1 + w2 + 20.0f;
        Rectangle<float> box (at.x - w * 0.5f, at.y - 44, w, 24);
        if (box.getRight() > a.getRight() - 4) box.setX (a.getRight() - 4 - w);
        if (box.getX() < a.getX() + 4) box.setX (a.getX() + 4);
        if (box.getY() < a.getY() + 2) box.setY (at.y + 18);
        g.setColour (Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (box.translated (0, 3), 9);
        g.setGradientFill (ColourGradient (Colour (0xdb221c32), 0, box.getY(), Colour (0xeb0e0c16), 0, box.getBottom(), false));
        g.fillRoundedRectangle (box, 9);
        g.setColour (border.withAlpha (0.4f)); g.drawRoundedRectangle (box, 9, 1);
        g.setColour (Colours::white.withAlpha (0.14f)); g.drawHorizontalLine ((int) box.getY() + 1, box.getX() + 8, box.getRight() - 8);
        g.setFont (f);
        auto inner = box.reduced (10, 0);
        g.setColour (Colours::white); g.drawText (t, inner.removeFromLeft (w1), Justification::centredLeft);
        if (t2.isNotEmpty()) { inner.removeFromLeft (8); g.setColour (border); g.drawText (t2, inner, Justification::centredLeft); }
    };

    // band readout
    const int show = dragging >= 0 ? dragging : (hovered >= 0 ? hovered : selected);
    const auto onCurve = newBandAt (mousePos);
    if (onCurve.onCurve && mouseInside && dragging < 0 && hovered < 0 && ! grabMode && proc.bandToFill() >= 0)
    {   // the curve itself can be pulled
        const auto c = neon::bandColour (proc.bandToFill());
        const Point<float> at (mousePos.x, yForGain (totalCurve[(size_t) ((mousePos.x - a.getX()) / 3)]));
        g.setColour (c); g.fillEllipse (Rectangle<float> (8, 8).withCentre (at));
        tag (at, theme::freqText (onCurve.freq), c, "drag: " + String (arc::bandTypeName (onCurve.type)));
    }
    else if (show >= 0 && bands[(size_t) show].used && ! hoverPeak.valid)
    {   // exact frequency and gain (or slope, for cuts) right on the node
        const auto& s = bands[(size_t) show];
        String t2;
        if (arc::typeHasGain (s.type)) t2 << (s.gainDb > 0.05 ? "+" : (s.gainDb < -0.05 ? String (CharPointer_UTF8 ("\xe2\x88\x92")) : String())) << String (std::abs (s.gainDb), 1) << " dB";
        else if (arc::typeHasSlope (s.type)) t2 << s.slope << " dB/oct";
        else t2 << "Q " << String (s.q, 2);
        tag (nodePosition (s), theme::freqText (s.freq), neon::bandColour (show), t2);
    }
    else if (hoverPeak.valid && mouseInside)
    {   // spectrum grab target
        g.setColour (neon::core);
        g.drawEllipse (Rectangle<float> (14, 14).withCentre (hoverPeak.pt), 1.6f);
        g.drawVerticalLine ((int) hoverPeak.pt.x, hoverPeak.pt.y + 7, a.getBottom());
        tag (hoverPeak.pt, theme::noteName (hoverPeak.freq) + "   " + theme::freqText (hoverPeak.freq), neon::core, "drag to EQ");
    }
    else if (mouseInside && a.contains (mousePos) && dragging < 0 && regionAt (mousePos.x) >= 0)
    {   // collision readout
        const auto& cr = collRegions[(size_t) regionAt (mousePos.x)];
        tag (mousePos, "Clashes with " + cr.with + " around " + theme::freqText (cr.region.centreHz()) + "   right-click to make room", theme::bad);
    }
    else if (mouseInside && a.contains (mousePos) && dragging < 0)
    {   // cursor readout along the bottom
        const double f = freqForX (mousePos.x);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawVerticalLine ((int) mousePos.x, a.getY(), a.getBottom());
        const String t = theme::freqText (f) + "   " + theme::noteName (f) + "   " + (gainForY (mousePos.y) >= 0 ? "+" : "") + String (gainForY (mousePos.y), 1) + " dB";
        g.setColour (neon::textDim); g.setFont (neon::font (11.0f));
        g.drawText (t, a.reduced (40, 6).removeFromBottom (14), Justification::bottomRight);
    }

    if (message.isNotEmpty() && Time::getMillisecondCounter() < messageUntil)
    {
        g.setFont (theme::font (13.0f));
        const float w = (float) GlyphArrangement::getStringWidthInt (theme::font (13.0f), message) + 28.0f;
        auto box = Rectangle<float> (w, 26).withCentre ({ a.getCentreX(), a.getY() + 30 });
        g.setColour (Colour (0xf0181424)); g.fillRoundedRectangle (box, 9);
        g.setColour (neon::violet.withAlpha (0.6f)); g.drawRoundedRectangle (box, 9, 1);
        g.setColour (neon::text); g.drawText (message, box, Justification::centred);
    }
    String status;
    if (linear) status << "Linear phase  (latency " << roundToInt (1000.0 * proc.getLatencySamples() / jmax (1.0, fs)) << " ms)    ";
    else if (proc.spectralActive())
        status << "Spectral  (latency " << roundToInt (1000.0 * proc.spectralDynamics().latency() / jmax (1.0, fs)) << " ms)    ";
    if (setting (ana::freeze, 0) != 0) status << "ANALYZER FROZEN";
    else if (grabMode) status << "SPECTRUM GRAB";
    if (status.isNotEmpty())
    {
        g.setColour (neon::textDim); g.setFont (neon::font (11.0f));
        g.drawText (status, a.withHeight (16).translated (172, 14).withTrimmedRight (180), Justification::left);
    }
}

// Spectrum fill styles. Colour always follows loudness: darkest = quiet, lightest = loud.
void EqDisplay::drawStyledSpectrum (Graphics& g, const Spectrum& s, const theme::Palette& pal, int style)
{
    if (s.display.empty()) return;
    const auto a = plotArea();
    // colour scale follows the loudest part of the current spectrum: top 36 dB spread from darkest to lightest
    const float top = *std::max_element (s.display.begin(), s.display.end());
    auto levelAt = [top] (float db) { return jlimit (0.0f, 1.0f, (db - (top - 36.0f)) / 36.0f); };

    Path area;
    area.startNewSubPath (a.getX(), a.getBottom());
    Point<float> prev;
    for (size_t i = 0; i < s.display.size(); ++i)
    {
        const Point<float> pt (a.getX() + (float) i * kColStep, yForSpectrum (s.display[i]));
        if (i == 0) area.lineTo (pt); else area.quadraticTo (prev, (prev + pt) * 0.5f);
        prev = pt;
    }
    area.lineTo (prev); area.lineTo (a.getRight(), a.getBottom()); area.closeSubPath();

    if (style == 3)
    {   // slices: Riemann-sum bars, each coloured by its own level
        const float w = 1.0f, gap = 0.0f;   // one-pixel lines side by side
        for (float x = std::round (a.getX()); x < a.getRight(); x += w + gap)   // pixel-aligned so lines stay crisp
        {
            const int c0 = (int) ((x - a.getX()) / kColStep), c1 = jmin ((int) s.display.size() - 1, (int) ((x + w - a.getX()) / kColStep));
            float db = -200.0f;
            for (int c = jmax (0, c0); c <= c1; ++c) db = jmax (db, s.display[(size_t) c]);
            const float y = yForSpectrum (db), t = levelAt (db);
            if (y >= a.getBottom() - 1) continue;
            const Rectangle<float> bar (x, y, w, a.getBottom() - y);
            g.setGradientFill (ColourGradient (pal.at (t).withAlpha (0.95f), 0, y, pal.at (t * 0.35f).withAlpha (0.35f), 0, a.getBottom(), false));
            g.fillRect (bar);
            g.setColour (pal.light.withAlpha (0.55f * t));   // bright tip
            g.fillRect (bar.withHeight (jmin (2.0f, bar.getHeight())));
        }
        return;
    }
    if (style == 1)
    {   // colour by level: hue follows each frequency's loudness, fading toward the floor
        ColourGradient grad (pal.at (levelAt (s.display.front())), a.getX(), 0, pal.at (levelAt (s.display.back())), a.getRight(), 0, false);
        for (size_t i = 0; i < s.display.size(); i += 4)
            grad.addColour (jlimit (0.0, 1.0, (double) i * kColStep / a.getWidth()), pal.at (levelAt (s.display[i])).withAlpha (0.92f));
        g.setGradientFill (grad);
        g.fillPath (area);
        g.setGradientFill (ColourGradient (theme::plotBg.withAlpha (0.0f), 0, a.getY(), theme::plotBg.withAlpha (0.85f), 0, a.getBottom(), false));
        g.fillPath (area);
    }
    else if (style == 2)
    {   // heat map: colour depends on height, so only loud peaks reach the lightest colour
        ColourGradient grad (pal.light, 0, a.getY(), pal.dark.withAlpha (0.25f), 0, a.getBottom(), false);
        grad.addColour (0.35, pal.at (0.7f));
        grad.addColour (0.65, pal.at (0.35f).withAlpha (0.8f));
        g.setGradientFill (grad);
        g.fillPath (area);
    }
    Path line;
    for (size_t i = 0; i < s.display.size(); ++i)
    {
        const Point<float> pt (a.getX() + (float) i * kColStep, yForSpectrum (s.display[i]));
        if (i == 0) line.startNewSubPath (pt); else line.lineTo (pt);
    }
    g.setColour (pal.light.withAlpha (style == 0 ? 0.9f : 0.55f));
    g.strokePath (line, PathStrokeType (style == 0 ? 1.4f : 1.0f));
}

// Spectrogram: one row per frame, scrolling down; brightness/colour = loudness.
void EqDisplay::updateWaterfall (const Spectrum& s)
{
    const auto a = plotArea();
    const int w = jmax (1, (int) s.display.size()), h = jmax (16, (int) a.getHeight() / 2);
    if (! waterfall.isValid() || waterfall.getWidth() != w || waterfall.getHeight() != h)
        waterfall = Image (Image::ARGB, w, h, true);
    waterfall.moveImageSection (0, 1, 0, 0, w, h - 1);
    const auto pal = theme::Palette { Colour (0xff22075a), Colour (0xffa23cff), Colour (0xfff5e6ff) };
    const float frameTop = *std::max_element (s.display.begin(), s.display.end());
    waterfallTop = jmax (frameTop, waterfallTop - 0.25f);   // slowly falling reference so quiet passages dim
    for (int x = 0; x < w; ++x)
    {
        const float t = jlimit (0.0f, 1.0f, (s.display[(size_t) x] - (waterfallTop - 48.0f)) / 48.0f);
        waterfall.setPixelAt (x, 0, pal.at (t).withAlpha (jlimit (0.0f, 1.0f, t * 1.4f)));
    }
}

int EqDisplay::hitNode (Point<float> pt) const
{
    int best = -1; float bestD = 12.0f;
    for (int b = 0; b < arc::kNumBands; ++b)
    {
        if (! bands[(size_t) b].used) continue;
        const float d = nodePosition (bands[(size_t) b]).getDistanceFrom (pt);
        if (d < bestD) { bestD = d; best = b; }
    }
    return best;
}

void EqDisplay::setSelected (int b)
{
    if (b == selected) return;
    selected = b;
    if (onSelectionChanged) onSelectionChanged (b);
    repaint();
}

void EqDisplay::setParamPlain (int band, const char* what, float v)
{
    if (auto* p = proc.apvts.getParameter (params::bandId (band, what))) p->setValueNotifyingHost (p->convertTo0to1 (v));
}

int EqDisplay::addBand (arc::BandType t, double f, double gainDb, double q)
{
    const int b = proc.bandToFill();
    if (b < 0) return -1;
    proc.setParam (params::bandId (b, "type"), (float) t);
    proc.setParam (params::bandId (b, "freq"), (float) f);
    proc.setParam (params::bandId (b, "gain"), (float) jlimit (-30.0, 30.0, gainDb));
    proc.setParam (params::bandId (b, "q"), (float) q);
    proc.setParam (params::bandId (b, "slope"), t == arc::BandType::Bell ? 1.0f : 3.0f);
    proc.setParam (params::bandId (b, "place"), 0.0f);
    proc.setParam (params::bandId (b, "dyn"), 0.0f);
    proc.setParam (params::bandId (b, "spec"), 0.0f);
    proc.setParam (params::bandId (b, "dynAuto"), 1.0f);   // a new band needs no threshold hunting once it's made dynamic
    proc.setParam (params::bandId (b, "dynAtk"), 3.0f);
    proc.setParam (params::bandId (b, "dynRel"), 120.0f);
    proc.setParam (params::bandId (b, "bypass"), 0.0f);
    proc.setParam (params::bandId (b, "used"), 1.0f);
    bands[(size_t) b] = proc.bandSettings (b);
    setSelected (b);
    return b;
}

void EqDisplay::deleteBand (int b)
{
    proc.setParam (params::bandId (b, "used"), 0.0f);
    proc.setParam (params::bandId (b, "gain"), 0.0f);
    proc.setParam (params::bandId (b, "dyn"), 0.0f);
    if (selected == b) setSelected (-1);
}

void EqDisplay::showBandMenu (int b)
{
    const auto s = proc.bandSettings (b);
    PopupMenu m, types, slopes, places;
    for (int i = 0; i < (int) arc::BandType::Count; ++i) types.addItem (100 + i, arc::bandTypeName ((arc::BandType) i), true, (int) s.type == i);
    for (int i = 0; i < (int) arc::kSlopes.size(); ++i) slopes.addItem (200 + i, String (arc::kSlopes[(size_t) i]) + " dB/oct", arc::typeHasSlope (s.type), s.slope == arc::kSlopes[(size_t) i]);
    for (int i = 0; i < (int) arc::Placement::Count; ++i) places.addItem (300 + i, arc::placementName ((arc::Placement) i), true, (int) s.place == i);
    m.addSectionHeader ("Band " + String (b + 1) + "  -  " + theme::noteName (s.freq));
    m.addSubMenu ("Shape", types);
    m.addSubMenu ("Slope", slopes, arc::typeHasSlope (s.type));
    m.addSubMenu ("Stereo", places);
    m.addItem (1, "Dynamic EQ", arc::typeSupportsDynamic (s.type), s.dynamic);
    m.addItem (5, s.isSpectral() ? "Make normal dynamic (not spectral)" : "Make spectral", arc::typeSupportsDynamic (s.type), s.isSpectral());
    m.addItem (2, "Bypass", true, s.bypass);
    m.addItem (4, "Snap to nearest note (" + theme::noteName (440.0 * std::pow (2.0, std::round (12.0 * std::log2 (s.freq / 440.0)) / 12.0)) + ")");
    m.addSeparator();
    m.addItem (3, "Delete");
    SafePointer<EqDisplay> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe, b, s] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& pr = safe->proc;
        if (r >= 100 && r < 200) pr.setParam (params::bandId (b, "type"), (float) (r - 100));
        else if (r >= 200 && r < 300) pr.setParam (params::bandId (b, "slope"), (float) (r - 200));
        else if (r >= 300 && r < 400) pr.setParam (params::bandId (b, "place"), (float) (r - 300));
        else if (r == 1) pr.setParam (params::bandId (b, "dyn"), s.dynamic ? 0.0f : 1.0f);
        else if (r == 5)
        {
            const bool on = ! s.isSpectral();
            pr.setParam (params::bandId (b, "spec"), on ? 1.0f : 0.0f);
            if (on)
            {
                pr.setParam (params::bandId (b, "dyn"), 1.0f);
                if (std::abs (s.rangeDb) < 0.5) pr.setParam (params::bandId (b, "range"), -6.0f);
            }
        }
        else if (r == 2) pr.setParam (params::bandId (b, "bypass"), s.bypass ? 0.0f : 1.0f);
        else if (r == 3) safe->deleteBand (b);
        else if (r == 4) pr.setParam (params::bandId (b, "freq"), (float) (440.0 * std::pow (2.0, std::round (12.0 * std::log2 (s.freq / 440.0)) / 12.0)));
    });
}

EqDisplay::NewBand EqDisplay::newBandAt (Point<float> pt) const
{
    NewBand n;
    const auto a = plotArea();
    if (! a.contains (pt)) return n;
    n.valid = true;
    n.freq = jlimit (kLoHz, kHiHz, freqForX (pt.x));
    const size_t col = (size_t) ((pt.x - a.getX()) / 3);
    if (col < totalCurve.size() && std::abs (jlimit (a.getY(), a.getBottom(), yForGain (totalCurve[col])) - pt.y) < 7.0f)
    {   // on the curve: pull a bell out of it, or a shelf at either end
        n.onCurve = true;
        if (n.freq < 40.0) n.type = arc::BandType::LowShelf;
        else if (n.freq > 10000.0) n.type = arc::BandType::HighShelf;
        if (n.type != arc::BandType::Bell) n.q = 0.7071;
        return n;
    }
    if (n.freq < 30.0)         { n.type = arc::BandType::LowCut;  n.q = 0.7071; }
    else if (n.freq > 14000.0) { n.type = arc::BandType::HighCut; n.q = 0.7071; }
    else if (pt.y > a.getBottom() - a.getHeight() * 0.08f) { n.type = arc::BandType::Notch; n.q = 4.0; }
    else
    {
        const double scale = jmax (0.01f, proc.apvts.getRawParameterValue (params::id::gainScale)->load() / 100.0f);
        n.gain = jlimit (-30.0, 30.0, gainForY (pt.y) / scale);
    }
    return n;
}

int EqDisplay::createBand (const NewBand& n, ModifierKeys mods)
{
    const int b = addBand (n.type, n.freq, n.gain, n.q);
    if (b < 0) { showMessage ("All 24 bands are in use"); return -1; }
    if (mods.isAltDown() && arc::typeSupportsDynamic (n.type))
    {
        proc.setParam (params::bandId (b, "dyn"), 1.0f);
        proc.setParam (params::bandId (b, "range"), -6.0f);
        if (mods.isShiftDown())
        {
            proc.setParam (params::bandId (b, "spec"), 1.0f);
            proc.setParam (params::bandId (b, "specAuto"), 1.0f);
            proc.setParam (params::bandId (b, "specTilt"), 1.0f);
            showMessage ("Spectral band: only the frequencies that stick out get turned down");
        }
        else showMessage ("Dynamic band: moves only when this area gets loud");
        bands[(size_t) b] = proc.bandSettings (b);
    }
    justCreated = b;
    placing = true;
    return b;
}

void EqDisplay::updateHover()
{
    hovered = hitNode (mousePos);
    if (grabMode)
    {
        findPeakNear (mousePos);
        if (! hoverPeak.valid) grabMode = false;   // moved away from the peaks
    }
    setMouseCursor (hovered >= 0 || hoverPeak.valid ? MouseCursor::DraggingHandCursor
                    : newBandAt (mousePos).onCurve ? MouseCursor::UpDownResizeCursor : MouseCursor::CrosshairCursor);
}

void EqDisplay::mouseMove (const MouseEvent& e)
{
    mousePos = e.position;
    if (! mouseInside || mousePos.getDistanceFrom (restPos) > 4.0f) { restPos = mousePos; restSince = Time::getMillisecondCounter(); }
    mouseInside = true;
    updateHover();
    repaint();
}
void EqDisplay::mouseExit (const MouseEvent&) { hovered = -1; mouseInside = false; hoverPeak = {}; grabMode = false; repaint(); }

void EqDisplay::mouseDown (const MouseEvent& e)
{
    int h = hitNode (e.position);
    restSince = Time::getMillisecondCounter();
    pull = {};
    if (e.getNumberOfClicks() < 2) justCreated = -1;
    if (h < 0 && e.mods.isPopupMenu() && regionAt (e.position.x) >= 0)
    {
        const int ri = regionAt (e.position.x);
        const auto cr = collRegions[(size_t) ri];
        const auto sug = arc::collide::suggestCut (cr.region);
        PopupMenu m;
        m.addSectionHeader ("Clash with " + cr.with + " around " + theme::freqText (cr.region.centreHz()));
        m.addItem (1, "Make room: cut " + String (-sug.gainDb, 1) + " dB at " + theme::freqText (sug.freq));
        m.addItem (2, "Make room only when this track pokes out (spectral band)");
        SafePointer<EqDisplay> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe, ri] (int r)
        {
            if (safe != nullptr && r > 0) safe->makeRoom (ri, r == 2);
        });
        return;
    }
    if (h < 0 && e.mods.isPopupMenu())
    {
        PopupMenu m;
        m.addItem (1, "Copy all bands", std::any_of (bands.begin(), bands.end(), [] (const arc::BandSettings& s) { return s.used; }));
        m.addItem (2, "Paste bands", PotatoEQProcessor::canPaste (SystemClipboard::getTextFromClipboard()));
        SafePointer<EqDisplay> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe] (int r)
        {
            if (safe == nullptr || r == 0) return;
            if (r == 1) { SystemClipboard::copyTextToClipboard (safe->proc.copyBands()); return; }
            safe->proc.undo.beginNewTransaction();
            const int n = safe->proc.pasteBands (SystemClipboard::getTextFromClipboard());
            safe->showMessage (n > 0 ? "Pasted " + String (n) + (n == 1 ? " band" : " bands") : String ("Nothing pasted: all 24 bands are in use"));
        });
        return;
    }
    if (h < 0)
    {
        if (! e.mods.isLeftButtonDown() || justCreated >= 0) return;   // second half of a double-click: the first one added the band
        auto n = newBandAt (e.position);
        if (grabMode && hoverPeak.valid)
        {   // spectrum grab: new narrow bell on the peak, drag up/down to set its gain
            n = {}; n.freq = hoverPeak.freq; n.q = 4.0;
            h = createBand (n, {});
            grabbing = h >= 0; grabMode = false;
        }
        else if (! n.valid) setSelected (-1);
        else if (hasSelection() && ! e.mods.isCommandDown())
        {   // with a band selected a click only deselects (the next one adds), but the curve can still be pulled
            if (n.onCurve) { pull = n; dragStart = e.position; } else setSelected (-1);
        }
        else h = createBand (n, e.mods);
        if (h >= 0) beginDrag (h, e.position);
        return;
    }
    setSelected (h);
    if (e.mods.isAltDown() || e.mods.isMiddleButtonDown()) { deleteBand (h); return; }
    if (e.mods.isPopupMenu()) { if (onBandMenu) onBandMenu (h, nodePosition (bands[(size_t) h])); else showBandMenu (h); return; }
    beginDrag (h, e.position);
}

void EqDisplay::beginDrag (int h, Point<float> from)
{
    dragging = h;
    hoverPeak = {};
    dragStart = from;
    dragStartFreq = bands[(size_t) h].freq;
    dragStartGain = bands[(size_t) h].gainDb;
    for (auto* w : { "freq", "gain" }) if (auto* p = proc.apvts.getParameter (params::bandId (h, w))) p->beginChangeGesture();
}

void EqDisplay::mouseDrag (const MouseEvent& e)
{
    mousePos = e.position;
    if (pull.valid && e.position.getDistanceFrom (dragStart) >= 3.0f)
    {
        const int b = createBand (pull, e.mods);
        pull = {};
        if (b >= 0) beginDrag (b, dragStart);
    }
    if (dragging < 0) return;
    const auto& s = bands[(size_t) dragging];
    const float fine = e.mods.isShiftDown() ? 0.15f : 1.0f;
    const auto delta = (e.position - dragStart) * fine;
    // relative moves: the node never jumps to the cursor
    const bool freqOnly = e.mods.isCommandDown() && ! placing;   // Ctrl also adds a band, which then moves freely
    if (! grabbing || std::abs (delta.x) > 6.0f)
        setParamPlain (dragging, "freq", (float) jlimit (10.0, 30000.0, freqForX (xForFreq (dragStartFreq) + delta.x)));
    if (arc::typeHasGain (s.type) && ! freqOnly)
    {
        const double scale = jmax (0.01f, proc.apvts.getRawParameterValue (params::id::gainScale)->load() / 100.0f);
        const double dbPerPx = displayRange() / (plotArea().getHeight() * 0.46);
        double g = dragStartGain - delta.y * dbPerPx / scale;
        if (arc::typeIsTilt (s.type)) g = dragStartGain - delta.y * 0.1;
        setParamPlain (dragging, "gain", (float) jlimit (-30.0, 30.0, g));
    }
    bands[(size_t) dragging] = proc.bandSettings (dragging);
    repaint();
}

void EqDisplay::mouseUp (const MouseEvent&)
{
    if (dragging >= 0)
        for (auto* w : { "freq", "gain" }) if (auto* p = proc.apvts.getParameter (params::bandId (dragging, w))) p->endChangeGesture();
    if (pull.valid) setSelected (-1);   // the curve was clicked, not pulled
    pull = {};
    dragging = -1;
    grabbing = placing = false;
    restSince = Time::getMillisecondCounter();
    updateHover();
}

void EqDisplay::mouseDoubleClick (const MouseEvent& e)
{
    const int h = hitNode (e.position);
    // on empty space the clicks themselves already added the band (see mouseDown)
    if (h >= 0 && justCreated < 0) proc.setParam (params::bandId (h, "bypass"), bands[(size_t) h].bypass ? 0.0f : 1.0f);
}

void EqDisplay::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    int b = hitNode (e.position);
    if (b < 0) b = selected;
    if (b < 0 || ! bands[(size_t) b].used) return;
    const float q = (float) jlimit (0.025, 40.0, bands[(size_t) b].q * std::exp (w.deltaY * (e.mods.isShiftDown() ? 0.4 : 1.5)));
    proc.setParam (params::bandId (b, "q"), q);
    bands[(size_t) b] = proc.bandSettings (b);
}
