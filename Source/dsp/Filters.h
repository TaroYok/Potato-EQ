#pragma once
// Filter design + response math. Plain C++ (no JUCE) so it can be unit-tested.
//
// Every section is a topology-preserving-transform (TPT) state-variable filter
// (Andrew Simper / Cytomic form). It is the bilinear transform of an analog
// prototype, so its exact digital response is the analog response evaluated
// at the pre-warped frequency  s = j * tan(pi f / fs) / g.
// SVFs also stay clean while their coefficients are being modulated, which the
// dynamic EQ and parameter smoothing rely on.

#include <array>
#include <cmath>
#include <complex>
#include <algorithm>

namespace arc
{
constexpr double kPi = 3.14159265358979323846;

enum class BandType { Bell, LowShelf, HighShelf, LowCut, HighCut, Notch, BandPass, TiltShelf, FlatTilt, AllPass, Count };   // saved by index: only append
enum class Placement { Stereo, Left, Right, Mid, Side, Count };

inline const char* bandTypeName (BandType t)
{
    static const char* n[] = { "Bell", "Low Shelf", "High Shelf", "Low Cut", "High Cut", "Notch", "Band Pass", "Tilt Shelf", "Flat Tilt", "All Pass" };
    return n[(int) t];
}
inline const char* placementName (Placement p)
{
    static const char* n[] = { "Stereo", "Left", "Right", "Mid", "Side" };
    return n[(int) p];
}

// Slopes offered for cut filters (dB/oct). Shelves use 6 or 12.
constexpr std::array<int, 8> kSlopes { 6, 12, 18, 24, 36, 48, 72, 96 };

inline bool typeIsTilt (BandType t) { return t == BandType::TiltShelf || t == BandType::FlatTilt; }
inline bool typeHasGain (BandType t)
{
    return t == BandType::Bell || t == BandType::LowShelf || t == BandType::HighShelf || typeIsTilt (t);
}
inline bool typeHasSlope (BandType t)
{
    return t == BandType::LowCut || t == BandType::HighCut || t == BandType::LowShelf || t == BandType::HighShelf;
}
inline bool typeSupportsDynamic (BandType t)
{
    return t == BandType::Bell || t == BandType::LowShelf || t == BandType::HighShelf;
}

struct BandSettings
{
    bool used = false, bypass = false;
    BandType type = BandType::Bell;
    double freq = 1000.0, gainDb = 0.0, q = 0.707;
    int slope = 12;
    Placement place = Placement::Stereo;
    bool dynamic = false;
    double thresholdDb = -24.0, rangeDb = -6.0;
    bool sidechain = false;   // dynamic detection listens to the external sidechain input
    bool dynAuto = false;     // threshold, attack and release follow the audio (normal dynamic bands)
    double dynAttackMs = 3.0, dynReleaseMs = 120.0;
    // spectral dynamics: the dynamic part acts only on the frequencies inside the band that exceed the threshold
    bool spectral = false, specAuto = true, specTilt = true;
    double specAttackMs = 10.0, specReleaseMs = 120.0, specDensity = 0.5;

    bool active() const { return used && ! bypass; }
    bool isSpectral() const { return active() && dynamic && spectral && typeSupportsDynamic (type); }
    bool isWholeBandDynamic() const { return active() && dynamic && ! spectral && typeSupportsDynamic (type); }
    bool autoThreshold() const { return spectral ? specAuto : dynAuto; }
};

struct Section
{
    bool firstOrder = false;
    double g = 0, k = 0, m0 = 1, m1 = 0, m2 = 0, outGain = 1.0;
    double a1 = 0, a2 = 0, a3 = 0;   // derived processing coefficients

    void finalise()
    {
        if (firstOrder) { a1 = g / (1.0 + g); return; }
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    std::complex<double> response (double f, double fs) const
    {
        const double w = std::tan (kPi * std::min (f, fs * 0.4999) / fs) / g;
        const std::complex<double> s (0.0, w);
        if (firstOrder)
            return outGain * (m0 * s + m2) / (s + 1.0);
        return outGain * (m0 + (m1 * s + m2) / (s * s + k * s + 1.0));
    }
};

struct SectionState
{
    double ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }

    inline double process (const Section& c, double x)
    {
        if (c.firstOrder)
        {
            const double v = (x - ic1) * c.a1;
            const double lp = v + ic1;
            ic1 = lp + v;
            return c.outGain * (c.m0 * (x - lp) + c.m2 * lp);
        }
        const double v3 = x - ic2;
        const double v1 = c.a1 * ic1 + c.a2 * v3;
        const double v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        return c.outGain * (c.m0 * x + c.m1 * v1 + c.m2 * v2);
    }
};

constexpr int kMaxSections = 9;

struct SectionSet
{
    std::array<Section, kMaxSections> s;
    int n = 0;

    Section& add() { return s[(size_t) n++]; }

    std::complex<double> response (double f, double fs) const
    {
        std::complex<double> h (1.0, 0.0);
        for (int i = 0; i < n; ++i) h *= s[(size_t) i].response (f, fs);
        return h;
    }
    double magnitudeDb (double f, double fs) const
    {
        return 20.0 * std::log10 (std::max (1e-12, std::abs (response (f, fs))));
    }
};

inline double prewarp (double f, double fs)
{
    return std::tan (kPi * std::clamp (f, 1.0, fs * 0.49) / fs);
}

// Builds the sections for one band. gainDb is passed separately so the dynamic
// EQ can feed in its moving gain.
inline SectionSet designBand (const BandSettings& b, double gainDb, double fs)
{
    SectionSet set;
    const double q = std::clamp (b.q, 0.025, 40.0);
    const double g = prewarp (b.freq, fs);
    const double A = std::pow (10.0, gainDb / 40.0);   // sqrt of linear gain

    auto second = [&] (double gg, double kk, double m0, double m1, double m2)
    {
        auto& s = set.add();
        s.g = gg; s.k = kk; s.m0 = m0; s.m1 = m1; s.m2 = m2;
        s.finalise();
    };
    auto first = [&] (double gg, double hpMix, double lpMix, double out = 1.0)
    {
        auto& s = set.add();
        s.firstOrder = true; s.g = gg; s.m0 = hpMix; s.m2 = lpMix; s.outGain = out;
        s.finalise();
    };

    switch (b.type)
    {
        case BandType::Bell:
        {
            const double k = 1.0 / (q * A);
            second (g, k, 1.0, k * (A * A - 1.0), 0.0);
            break;
        }
        case BandType::LowShelf:
            if (b.slope <= 6) first (g / A, 1.0, A * A);    // zero/pole centred on freq
            else second (g / std::sqrt (A), 1.0 / q, 1.0, (1.0 / q) * (A - 1.0), A * A - 1.0);
            break;
        case BandType::HighShelf:
            if (b.slope <= 6) first (g * A, A * A, 1.0);
            else second (g * std::sqrt (A), 1.0 / q, A * A, (1.0 / q) * (1.0 - A) * A, 1.0 - A * A);
            break;
        case BandType::TiltShelf:
        {
            // low end at -gain/2, high end at +gain/2, pivot at freq
            const double G = std::pow (10.0, -gainDb / 20.0);       // low-shelf linear gain
            first (g / std::sqrt (G), 1.0, G, std::pow (10.0, gainDb / 40.0));
            break;
        }
        case BandType::FlatTilt:
        {
            // a straight line: gentle shelves 1.25 octaves apart add up to gainDb from 20 Hz to 20 kHz, 0 dB at freq
            constexpr int n = 8;
            const double G = std::pow (10.0, -gainDb / n / 20.0);
            for (int i = 0; i < n; ++i) first (prewarp (20.0 * std::pow (2.0, 1.25 * (i + 0.5)), fs) / std::sqrt (G), 1.0, G);
            set.s[0].outGain = 1.0 / std::abs (set.response (b.freq, fs));
            break;
        }
        case BandType::AllPass:
        {
            const double k = 1.0 / q;
            second (g, k, 1.0, -2.0 * k, 0.0);
            break;
        }
        case BandType::LowCut:
        case BandType::HighCut:
        {
            const bool hp = b.type == BandType::LowCut;
            const int order = std::clamp (b.slope / 6, 1, 16);
            const int pairs = order / 2;
            for (int i = 1; i <= pairs; ++i)
            {
                // Butterworth pole Qs; the user's Q scales the resonance of the sharpest pair
                double secQ = 1.0 / (2.0 * std::sin ((2.0 * i - 1.0) * kPi / (2.0 * order)));
                if (i == 1) secQ *= q / 0.7071;
                const double k = 1.0 / secQ;
                if (hp) second (g, k, 1.0, -k, -1.0);
                else    second (g, k, 0.0, 0.0, 1.0);
            }
            if (order % 2 == 1)
            {
                if (hp) first (g, 1.0, 0.0);
                else    first (g, 0.0, 1.0);
            }
            break;
        }
        case BandType::Notch:
        {
            const double k = 1.0 / q;
            second (g, k, 1.0, -k, 0.0);
            break;
        }
        case BandType::BandPass:
        {
            const double k = 1.0 / q;
            second (g, k, 0.0, k, 0.0);
            break;
        }
        default: break;
    }
    return set;
}

// Section used by the dynamic EQ to listen to the part of the spectrum a band works on.
inline Section detectorSection (const BandSettings& b, double fs)
{
    Section s;
    const double g = prewarp (b.freq, fs);
    s.g = g;
    if (b.type == BandType::LowShelf)       { s.k = 1.414; s.m0 = 0; s.m1 = 0; s.m2 = 1; }
    else if (b.type == BandType::HighShelf) { s.k = 1.414; s.m0 = 1; s.m1 = -1.414; s.m2 = -1; }
    else { s.k = 1.0 / std::clamp (b.q, 0.3, 20.0); s.m0 = 0; s.m1 = s.k; s.m2 = 0; }
    s.finalise();
    return s;
}

// What "solo" lets through: the part of the spectrum a band works on (for cuts: the part it removes).
inline SectionSet soloSections (const BandSettings& b, double fs)
{
    BandSettings f;
    f.freq = b.freq; f.q = 0.7071; f.slope = 24;
    switch (b.type)
    {
        case BandType::LowShelf:  f.type = BandType::HighCut; return designBand (f, 0.0, fs);
        case BandType::HighShelf: f.type = BandType::LowCut;  return designBand (f, 0.0, fs);
        case BandType::LowCut:    f.type = BandType::HighCut; f.slope = b.slope; return designBand (f, 0.0, fs);
        case BandType::HighCut:   f.type = BandType::LowCut;  f.slope = b.slope; return designBand (f, 0.0, fs);
        default: break;
    }
    f.type = BandType::BandPass; f.q = std::clamp (b.q, 0.5, 20.0);
    auto set = designBand (f, 0.0, fs);
    set.add() = set.s[0];   // twice, so neighbours are clearly quieter
    return set;
}

// Gain change produced by the dynamic EQ for a detector level.
// Behaves like a 2:1 compressor/expander on the band with a 6 dB soft knee, limited to +/- range.
inline double dynamicDelta (double levelDb, double thresholdDb, double rangeDb)
{
    constexpr double knee = 6.0;
    const double over = levelDb - thresholdDb, in = over + knee / 2;
    if (in <= 0.0) return 0.0;
    const double d = std::min (std::abs (rangeDb), over >= knee / 2 ? over * 0.5 : in * in / (4.0 * knee));
    return rangeDb < 0 ? -d : d;
}

// Listens to a normal dynamic band's region and says how far the band should move (dB).
// Shared by the zero-latency engine and the linear-phase path, so both react the same way.
struct BandDetector
{
    std::array<SectionState, 2> st;
    double env = 0, typicalDb = 0, heard = 0;

    void reset() { for (auto& s : st) s.reset(); env = typicalDb = heard = 0; }

    // a, c: the channels the band works on (either may be null); call with short blocks
    double process (const BandSettings& b, const double* a, const double* c, int n, double fs)
    {
        const auto sec = detectorSection (b, fs);
        // auto: low bands get slower times, so the gain doesn't follow single bass cycles (distortion)
        const double atkMs = b.dynAuto ? std::clamp (1500.0 / b.freq, 1.0, 20.0) : b.dynAttackMs;
        const double relMs = b.dynAuto ? std::clamp (80.0 + 6000.0 / b.freq, 80.0, 250.0) : b.dynReleaseMs;
        const double att = std::exp (-1000.0 / (fs * std::max (0.1, atkMs))), rel = std::exp (-1000.0 / (fs * std::max (0.1, relMs)));
        for (int i = 0; i < n; ++i)
        {
            double x = 0.0;
            if (a) x = std::max (x, std::abs (st[0].process (sec, a[i])));
            if (c) x = std::max (x, std::abs (st[1].process (sec, c[i])));
            const double k = x > env ? att : rel;
            env = k * env + (1 - k) * x;
        }
        const double level = 20.0 * std::log10 (env + 1e-9);
        if (! b.dynAuto) { heard = 0; return dynamicDelta (level, b.thresholdDb, b.rangeDb); }
        if (level < -70.0) return 0.0;   // silence: keep the learned level for when the sound comes back
        heard = std::min (1.5, heard + n / fs);
        typicalDb += (level - typicalDb) * (1.0 - std::exp (-n / (fs * heard)));   // settles fast at first, then ~1.5 s memory
        return dynamicDelta (level, typicalDb + 3.0, b.rangeDb);   // +3 dB = half the knee, so steady sound isn't touched
    }
};

// Log-spaced helpers
inline double freqFromNorm (double x, double lo = 10.0, double hi = 30000.0)
{
    return lo * std::pow (hi / lo, x);
}
inline double normFromFreq (double f, double lo = 10.0, double hi = 30000.0)
{
    return std::log (f / lo) / std::log (hi / lo);
}
} // namespace arc
