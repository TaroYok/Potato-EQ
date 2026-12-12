// End-to-end check of the full plugin: processing in both modes, auto-EQ learning,
// state save/restore, and a rendered screenshot of the editor.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

using namespace juce;
static int failures = 0;
static void check (bool ok, const String& what, double got, double want)
{
    std::printf ("%s  %-60s got %9.3f  want %9.3f\n", ok ? "PASS" : "FAIL", what.toRawUTF8(), got, want);
    if (! ok) ++failures;
}

static void setParamFast (PotatoEQProcessor& p, const String& id, float v)
{
    if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static void pump (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); }

// Feeds a stereo signal through the processor in 512-sample blocks.
template <typename Gen>
static void run (PotatoEQProcessor& p, double seconds, Gen&& gen, std::vector<float>* outL = nullptr)
{
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    const int total = (int) (seconds * 48000);
    for (int off = 0; off < total; off += 512)
    {
        for (int i = 0; i < 512; ++i) { const auto s = gen (off + i); buf.setSample (0, i, s.first); buf.setSample (1, i, s.second); }
        p.processBlock (buf, midi);
        if (outL) outL->insert (outL->end(), buf.getReadPointer (0), buf.getReadPointer (0) + 512);
        if ((off / 512) % 40 == 0) Thread::sleep (1);   // give the worker thread air, like a real host would
    }
}

static double sineGainDb (PotatoEQProcessor& p, double f, int latency)
{
    std::vector<float> out;
    const double a = 0.1;
    run (p, 1.0 + latency / 48000.0, [&] (int n) { const float v = (float) (a * std::sin (2 * MathConstants<double>::pi * f * n / 48000)); return std::make_pair (v, v); }, &out);
    double s = 0; int cnt = 0;
    for (size_t i = out.size() / 2; i < out.size(); ++i) { s += (double) out[i] * out[i]; ++cnt; }
    return 10 * std::log10 (s / cnt) - 20 * std::log10 (a / std::sqrt (2.0));
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const String shotPath = argc > 1 ? String (argv[1]) : String ("potato-eq.png");

    auto p = std::make_unique<PotatoEQProcessor>();
    p->setPlayConfigDetails (2, 2, 48000, 512);
    p->prepareToPlay (48000, 512);

    // a few bands
    auto band = [&] (int b, arc::BandType t, float f, float g, float q, int slopeIdx = 1)
    {
        p->setParam (params::bandId (b, "type"), (float) t); p->setParam (params::bandId (b, "freq"), f);
        p->setParam (params::bandId (b, "gain"), g); p->setParam (params::bandId (b, "q"), q);
        p->setParam (params::bandId (b, "slope"), (float) slopeIdx); p->setParam (params::bandId (b, "used"), 1.0f);
    };
    band (0, arc::BandType::LowCut, 30, 0, 0.7071f, 3);
    band (1, arc::BandType::Bell, 250, -3, 1.2f);
    band (2, arc::BandType::Bell, 3000, 4, 0.9f);
    band (3, arc::BandType::HighShelf, 10000, 2.5f, 0.7f);

    std::array<arc::BandSettings, arc::kNumBands> bs;
    for (int i = 0; i < arc::kNumBands; ++i) bs[(size_t) i] = p->bandSettings (i);
    auto expected = [&] (double f) { double d = 0; for (auto& b : bs) if (b.active()) d += arc::designBand (b, b.gainDb, 48000).magnitudeDb (f, 48000); return d; };

    std::puts ("-- zero latency --");
    for (double f : { 60.0, 250.0, 3000.0, 12000.0 })
        check (std::abs (sineGainDb (*p, f, 0) - expected (f)) < 0.15, "IIR " + String (f) + " Hz", sineGainDb (*p, f, 0), expected (f));

    std::puts ("-- linear phase --");
    p->setParam (params::id::phaseMode, 1.0f);
    run (*p, 0.05, [] (int) { return std::make_pair (0.0f, 0.0f); });
    for (int i = 0; i < 40; ++i) { Thread::sleep (25); run (*p, 0.02, [] (int) { return std::make_pair (0.0f, 0.0f); }); }
    check (p->getLatencySamples() == 8192 + 71, "reported latency (FIR + limiter look-ahead)", p->getLatencySamples(), 8192 + 71);
    for (double f : { 60.0, 250.0, 3000.0, 12000.0 })
    {
        const double g = sineGainDb (*p, f, p->getLatencySamples());
        check (std::abs (g - expected (f)) < 0.4, "FIR " + String (f) + " Hz", g, expected (f));
    }
    p->setParam (params::id::phaseMode, 0.0f);

    std::puts ("-- auto EQ learn --");
    p->setParam (params::id::experimental, 1.0f);
    p->setParam (params::id::autoProfile, 1.0f);   // hip-hop
    p->setParam (params::id::autoMode, (float) params::autoLearn);
    Random rng (42);
    double b0 = 0, b1 = 0, b2 = 0;
    auto pinkish = [&] (int) { // pink-ish noise with a honky 500 Hz-ish bump
        const float w = rng.nextFloat() * 2 - 1;
        b0 = 0.99765 * b0 + w * 0.0990460; b1 = 0.96300 * b1 + w * 0.2965164; b2 = 0.57000 * b2 + w * 1.0526913;
        const float v = (float) ((b0 + b1 + b2 + w * 0.1848) * 0.08);
        return std::make_pair (v, v);
    };
    run (*p, 14.0, pinkish);
    for (int i = 0; i < 40 && ! p->autoSnapshot().result.valid; ++i) { Thread::sleep (50); run (*p, 0.05, pinkish); }
    auto snap = p->autoSnapshot();
    check (snap.result.valid, "learned a curve after ~12 s", snap.result.valid, 1);
    double maxAbs = 0; for (auto g : snap.result.curve.gainsDb) maxAbs = std::max (maxAbs, std::abs (g));
    check (maxAbs > 0.5 && maxAbs <= 12.0, "auto bells within limits (max |dB|)", maxAbs, 6);
    const double lowCorr = arc::autoCurveDb (snap.result.curve, 1.0, 60, 48000);
    check (lowCorr > 0.5, "pink noise vs hip-hop target -> boosts the low end", lowCorr, 3);

    // ~22 s of noise whose spectrum follows a profile's target exactly
    auto makeShaped = [] (int prof, int seed)
    {
        const auto& P = arc::profiles()[(size_t) prof];
        const int order = 20, N = 1 << order;
        dsp::FFT big (order);
        std::vector<dsp::Complex<float>> spec ((size_t) N), sig ((size_t) N);
        Random r2 (seed);
        for (int k = 1; k < N / 2; ++k)
        {
            const double f = k * 48000.0 / N;
            // octave-band energy (pink = flat) -> power density per Hz ~ 10^(T/10) / f
            const double dens = f < 15 ? 0.0 : std::pow (10.0, arc::profileTargetDb (P, f) / 10.0) / f;
            const double ph = r2.nextDouble() * MathConstants<double>::twoPi, mag = std::sqrt (dens);
            spec[(size_t) k] = { (float) (mag * std::cos (ph)), (float) (mag * std::sin (ph)) };
            spec[(size_t) (N - k)] = std::conj (spec[(size_t) k]);
        }
        big.perform (spec.data(), sig.data(), true);
        std::vector<float> out ((size_t) N);
        double ms = 0; for (auto& v : sig) ms += (double) v.real() * v.real(); ms /= N;
        const float g = (float) (0.1 / std::sqrt (ms));   // -20 dBFS RMS
        for (int n = 0; n < N; ++n) out[(size_t) n] = sig[(size_t) n].real() * g;
        return out;
    };
    // runs a learn pass of `audio` through a fresh processor and returns the learned result
    auto learnWith = [&] (const std::vector<float>& audio, std::function<void (PotatoEQProcessor&)> setup)
    {
        auto pt = std::make_unique<PotatoEQProcessor>();
        pt->setPlayConfigDetails (2, 2, 48000, 512);
        pt->prepareToPlay (48000, 512);
        pt->setParam (params::id::experimental, 1.0f);
        setup (*pt);
        pt->setParam (params::id::autoMode, (float) params::autoLearn);
        Thread::sleep (150);
        int pos = 0;
        auto runSig = [&] (double secs) { run (*pt, secs, [&] (int) { const float v = audio[(size_t) (pos++ % (int) audio.size())]; return std::make_pair (v, v); }); };
        runSig (15.0);
        for (int i = 0; i < 80 && ! pt->autoSnapshot().result.valid; ++i) { Thread::sleep (50); runSig (0.05); }
        return pt->autoSnapshot().result;
    };
    auto worstDb = [] (const arc::AutoResult& res, double& worstF)
    {
        double worst = 0;
        for (int i = 0; i < arc::kSpecBins; ++i)
        {
            const double f = arc::specBinFreq (i), c = arc::autoCurveDb (res.curve, 1.0, f, 48000);
            if (f >= 30 && f <= 16000 && std::abs (c) > worst) { worst = std::abs (c); worstF = f; }
        }
        return worst;
    };

    std::puts ("-- auto EQ accuracy: audio that already matches the target should barely be touched --");
    for (int prof : { 1, 0, 2 })   // hip-hop, balanced, EDM
    {
        const auto res = learnWith (makeShaped (prof, 7 + prof), [prof] (PotatoEQProcessor& x) { x.setParam (params::id::autoProfile, (float) prof); });
        double wf = 0; const double worst = worstDb (res, wf);
        std::printf ("      %-22s EQ at 40 Hz %+.2f  60 Hz %+.2f  1 kHz %+.2f  10 kHz %+.2f dB  (worst %.2f dB at %.0f Hz)\n",
                     arc::profiles()[(size_t) prof].name.c_str(), arc::autoCurveDb (res.curve, 1, 40, 48000), arc::autoCurveDb (res.curve, 1, 60, 48000),
                     arc::autoCurveDb (res.curve, 1, 1000, 48000), arc::autoCurveDb (res.curve, 1, 10000, 48000), worst, wf);
        check (res.valid && worst < 1.0, String (arc::profiles()[(size_t) prof].name) + ": on-target audio left alone (worst dB)", worst, 1.0);
    }

    std::puts ("-- reference track matching --");
    {
        const auto hiphop = makeShaped (1, 101), balanced = makeShaped (0, 202);
        const File wav = File::getSpecialLocation (File::tempDirectory).getChildFile ("potato_reference_test.wav");
        wav.deleteFile();
        {
            std::unique_ptr<OutputStream> os (wav.createOutputStream());
            WavAudioFormat fmt;
            auto w = fmt.createWriterFor (os, AudioFormatWriterOptions{}.withSampleRate (48000).withNumChannels (2).withBitsPerSample (24));
            AudioBuffer<float> b (2, (int) hiphop.size());
            for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, hiphop.data(), (int) hiphop.size());
            w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        }
        const int refIndex = (int) arc::profiles().size();
        auto useRef = [&] (PotatoEQProcessor& x)
        {
            x.setParam (params::id::autoProfile, (float) refIndex);
            x.loadReference (wav);
            for (int i = 0; i < 200 && ! x.referenceReady(); ++i) Thread::sleep (50);
        };
        auto same = learnWith (hiphop, useRef);
        double wf = 0; const double w1 = worstDb (same, wf);
        check (same.valid && w1 < 1.0, "song matching its own reference is left alone (worst dB)", w1, 1.0);
        auto diff = learnWith (balanced, useRef);
        const double at60 = arc::autoCurveDb (diff.curve, 1, 60, 48000), at1k = arc::autoCurveDb (diff.curve, 1, 1000, 48000);
        std::printf ("      balanced mix vs hip-hop reference: %+.2f dB at 60 Hz, %+.2f dB at 1 kHz\n", at60, at1k);
        check (diff.valid && at60 > 1.5 && std::abs (at1k) < 1.0, "steers a lighter mix toward the reference's low end", at60, 3);
        wav.deleteFile();
    }

    std::puts ("-- experimental tools switch --");
    {
        auto pe = std::make_unique<PotatoEQProcessor>();
        pe->setPlayConfigDetails (2, 2, 48000, 512);
        pe->prepareToPlay (48000, 512);
        pe->setParam (params::id::autoMode, (float) params::autoLive);   // experimental tools are OFF by default
        const double g = sineGainDb (*pe, 1000, 0);
        check (pe->effectiveAutoMode() == params::autoOff && std::abs (g) < 0.01, "with Experimental tools off, Auto EQ does nothing", g, 0);
    }

    std::puts ("-- loudness --");
    p->resetMeter();
    run (*p, 0.02, pinkish);
    run (*p, 6.0, pinkish);
    auto r = p->meter.get();
    check (r.integratedValid && r.integrated > -60 && r.integrated < 0, "meter reads a sensible integrated value", r.integrated, -20);
    const float before = p->apvts.getRawParameterValue (params::id::outGain)->load();
    auto m = p->matchLoudnessToTarget();
    const float after = p->apvts.getRawParameterValue (params::id::outGain)->load();
    check (m.ok && std::abs ((after - before) - m.appliedDb) < 0.05, "match-to-target moves output gain", after - before, m.appliedDb);
    run (*p, 0.02, pinkish); run (*p, 6.0, pinkish);
    r = p->meter.get();
    check (r.truePeakDb <= -0.7f, "true peak kept at/below -1 dBTP after matching", r.truePeakDb, -1);

    std::puts ("-- auto level + limiter --");
    {   // start-up: a quiet intro must not make auto level blast the gain
        auto pq = std::make_unique<PotatoEQProcessor>();
        pq->setPlayConfigDetails (2, 2, 48000, 512);
        pq->prepareToPlay (48000, 512);
        pq->setParam (params::id::limiter, 1.0f);
        pq->setParam (params::id::autoLevel, 1.0f);
        AudioBuffer<float> buf (2, 512); MidiBuffer midi;
        float maxGainFirst3s = -100, maxRise = 0, prev = 0;
        Random rq (5);
        for (int k = 0; k < (int) (12.0 * 48000 / 512); ++k)
        {
            const double t = k * 512.0 / 48000;
            const float amp = t < 2.0 ? 0.003f : 0.1f;   // ~-50 dBFS intro, then the song
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) buf.setSample (c, i, (rq.nextFloat() * 2 - 1) * amp);
            pq->processBlock (buf, midi);
            const float gnow = pq->autoLevelDb();
            if (t < 3.0) maxGainFirst3s = jmax (maxGainFirst3s, gnow);
            maxRise = jmax (maxRise, (gnow - prev) / (float) (512.0 / 48000));
            prev = gnow;
        }
        check (maxGainFirst3s < 0.5f, "auto level does nothing in the first 3 s of a new project (max dB)", maxGainFirst3s, 0);
        check (maxRise <= 3.05f, "auto level never rises faster than 3 dB/s", maxRise, 3);
    }
    {
        auto pl = std::make_unique<PotatoEQProcessor>();
        pl->setPlayConfigDetails (2, 2, 48000, 512);
        pl->prepareToPlay (48000, 512);
        pl->setParam (params::id::lufsTarget, 7.0f);      // Custom
        pl->setParam (params::id::lufsCustom, -10.0f);
        pl->setParam (params::id::limiter, 1.0f);
        pl->setParam (params::id::ceiling, -1.0f);
        pl->setParam (params::id::autoLevel, 1.0f);
        auto quiet = [&] (int n) { auto v = pinkish (n); return std::make_pair (v.first * 0.3f, v.second * 0.3f); };
        std::vector<float> out;
        run (*pl, 25.0, quiet, &out);
        pl->resetMeter(); run (*pl, 0.02, quiet); run (*pl, 6.0, quiet, &out);
        const auto rr = pl->meter.get();
        check (std::abs (rr.shortTerm + 10.0f) < 1.5f, "auto level lands a quiet track on -10 LUFS", rr.shortTerm, -10);
        float pk = 0; for (size_t i = out.size() - 48000 * 5; i < out.size(); ++i) pk = jmax (pk, std::abs (out[i]));
        check (Decibels::gainToDecibels (pk) <= -0.99f, "limiter holds the -1 dB ceiling (sample peak)", Decibels::gainToDecibels (pk), -1);
        check (pl->autoLevelDb() > 3.0f, "auto level gain went up", pl->autoLevelDb(), 10);

        // learn, then lock (the default mode): after learning the gain is frozen
        check (pl->levelState().locked, "learn-then-lock: gain is locked after learning", pl->levelState().locked, 1);
        const float lockedAt = pl->autoLevelDb();
        auto louder = [&] (int n) { auto v = pinkish (n); return std::make_pair (v.first * 0.9f, v.second * 0.9f); };   // song gets ~10 dB louder
        run (*pl, 10.0, louder);
        check (std::abs (pl->autoLevelDb() - lockedAt) < 0.05f, "locked gain doesn't chase a louder section (dB change)", pl->autoLevelDb() - lockedAt, 0);
        MemoryBlock lockState; pl->getStateInformation (lockState);
        auto pr2 = std::make_unique<PotatoEQProcessor>();
        pr2->setPlayConfigDetails (2, 2, 48000, 512);
        pr2->setStateInformation (lockState.getData(), (int) lockState.getSize());
        pr2->prepareToPlay (48000, 512);
        check (pr2->levelState().locked && std::abs (pr2->autoLevelDb() - lockedAt) < 0.05f, "locked gain comes back with the project", pr2->autoLevelDb(), lockedAt);
        pl->relearnLevel();
        run (*pl, 0.1, louder);
        check (! pl->levelState().locked, "Re-learn unlocks and starts over", pl->levelState().locked, 0);
        // ride mode keeps following
        pl->setParam (params::id::levelMode, 0.0f);
        run (*pl, 20.0, louder);
        check (pl->autoLevelDb() < lockedAt - 6.0f, "ride mode follows the louder section down", pl->autoLevelDb() - lockedAt, -9.5);
    }

    std::puts ("-- CPU load + automation stress --");
    {
        auto pc = std::make_unique<PotatoEQProcessor>();
        pc->setPlayConfigDetails (2, 2, 48000, 512);
        pc->prepareToPlay (48000, 512);
        // worst case: all 24 bands, steepest cuts, 8 dynamic bands, M/S bands, live auto EQ, limiter
        for (int b = 0; b < arc::kNumBands; ++b)
        {
            const auto t = b % 6 == 0 ? arc::BandType::LowCut : b % 6 == 1 ? arc::BandType::HighCut : b % 6 == 2 ? arc::BandType::LowShelf : arc::BandType::Bell;
            pc->setParam (params::bandId (b, "type"), (float) t);
            pc->setParam (params::bandId (b, "freq"), (float) (30.0 * std::pow (600.0, b / 23.0)));
            pc->setParam (params::bandId (b, "gain"), (b % 2 ? 3.0f : -3.0f));
            pc->setParam (params::bandId (b, "q"), 1.0f);
            pc->setParam (params::bandId (b, "slope"), 7.0f);   // 96 dB/oct
            pc->setParam (params::bandId (b, "place"), (float) (b % 5));
            pc->setParam (params::bandId (b, "dyn"), b % 3 == 0 ? 1.0f : 0.0f);
            pc->setParam (params::bandId (b, "used"), 1.0f);
        }
        pc->setParam (params::id::experimental, 1.0f);
        pc->setParam (params::id::autoMode, (float) params::autoLive);
        pc->setParam (params::id::limiter, 1.0f);
        pc->setParam (params::id::autoLevel, 1.0f);
        const double secs = 20.0;
        auto t0 = Time::getMillisecondCounterHiRes();
        run (*pc, secs, pinkish);
        const double iirPct = 100.0 * (Time::getMillisecondCounterHiRes() - t0) / (secs * 1000.0);
        std::printf ("      zero latency, everything on: %.2f %% of one core in real time\n", iirPct);
        check (iirPct < 15.0, "zero-latency worst case CPU (% of one core)", iirPct, 15);

        // automation: sweep frequency, gain and Q of 8 bands every block, fast
        float maxOut = 0; bool finite = true; int block = 0;
        AudioBuffer<float> buf (2, 512); MidiBuffer midi;
        t0 = Time::getMillisecondCounterHiRes();
        for (int k = 0; k < (int) (secs * 48000 / 512); ++k, ++block)
        {
            const double ph = block * 512.0 / 48000.0;
            for (int b = 0; b < 8; ++b)
            {
                setParamFast (*pc, params::bandId (b, "freq"), (float) (20.0 * std::pow (1000.0, 0.5 + 0.5 * std::sin (ph * 6.0 + b))));
                setParamFast (*pc, params::bandId (b, "gain"), (float) (18.0 * std::sin (ph * 9.0 + b)));
                setParamFast (*pc, params::bandId (b, "q"), (float) (0.3 * std::pow (30.0, 0.5 + 0.5 * std::sin (ph * 4.0 + b))));
            }
            for (int i = 0; i < 512; ++i) { auto v = pinkish (i); buf.setSample (0, i, v.first); buf.setSample (1, i, v.second); }
            pc->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i)
            { const float x = buf.getSample (c, i); if (! std::isfinite (x)) finite = false; maxOut = jmax (maxOut, std::abs (x)); }
        }
        const double autoPct = 100.0 * (Time::getMillisecondCounterHiRes() - t0) / (secs * 1000.0);
        std::printf ("      zero latency with 24 parameters automated every block: %.2f %% of one core\n", autoPct);
        check (finite && maxOut <= 1.0f, "fast automation: stable, no blow-ups (limiter ceiling holds)", maxOut, 1);

        pc->setParam (params::id::phaseMode, 1.0f);
        run (*pc, 1.0, pinkish);
        t0 = Time::getMillisecondCounterHiRes();
        run (*pc, secs, pinkish);
        const double firPct = 100.0 * (Time::getMillisecondCounterHiRes() - t0) / (secs * 1000.0);
        std::printf ("      linear phase, everything on: %.2f %% of one core\n", firPct);
        check (firPct < 15.0, "linear-phase worst case CPU (% of one core)", firPct, 15);
    }

    std::puts ("-- spectral dynamics --");
    {
        auto ps = std::make_unique<PotatoEQProcessor>();
        ps->setPlayConfigDetails (2, 2, 48000, 512);
        ps->prepareToPlay (48000, 512);
        AudioBuffer<float> one (2, 512); one.clear(); MidiBuffer mm;
        ps->processBlock (one, mm);
        const int base = ps->getLatencySamples();
        ps->setParam (params::bandId (0, "type"), (float) arc::BandType::Bell);
        ps->setParam (params::bandId (0, "freq"), 3000.0f);
        ps->setParam (params::bandId (0, "q"), 0.7f);
        ps->setParam (params::bandId (0, "dyn"), 1.0f);
        ps->setParam (params::bandId (0, "range"), -12.0f);
        ps->setParam (params::bandId (0, "spec"), 1.0f);
        ps->setParam (params::bandId (0, "used"), 1.0f);
        ps->processBlock (one, mm);
        check (ps->getLatencySamples() == base + 2048, "spectral band adds its FFT size to the latency (Medium)", ps->getLatencySamples() - base, 2048);
        Random rr (5);
        auto ring = [&] (int n) { const float v = 0.02f * (rr.nextFloat() * 2 - 1) * 1.7f + (float) (0.1 * std::sin (2 * MathConstants<double>::pi * 3150 * n / 48000)); return std::make_pair (v, v); };
        std::vector<float> out;
        run (*ps, 4.0, ring, &out);
        double c = 0, sn = 0; const int st = 48000 * 2, len = 48000;
        for (int i = 0; i < len; ++i) { const double ph = 2 * MathConstants<double>::pi * 3150 * (st + i) / 48000; c += out[(size_t) (st + i)] * std::cos (ph); sn += out[(size_t) (st + i)] * std::sin (ph); }
        const double amp = 2 * std::sqrt (c * c + sn * sn) / len;
        const double cut = 20 * std::log10 (amp / 0.1);
        check (cut < -3.0, "auto spectral band tames a 3.15 kHz ring in the plugin (dB)", cut, -6);
        check (ps->spectralDynamics().activity (0) < -2.0f, "display sees the band working (dB)", ps->spectralDynamics().activity (0), -6);
        ps->setParam (params::id::specRes, 2.0f);
        ps->processBlock (one, mm);
        check (ps->getLatencySamples() == base + 4096, "High resolution: 4096 samples", ps->getLatencySamples() - base, 4096);
        // saved and restored with the project
        MemoryBlock mb; ps->getStateInformation (mb);
        auto pr = std::make_unique<PotatoEQProcessor>(); pr->setStateInformation (mb.getData(), (int) mb.getSize());
        check (pr->bandSettings (0).isSpectral() && (int) pr->apvts.getRawParameterValue (params::id::specRes)->load() == 2, "spectral settings come back with the project", 1, 1);
        {   // a broken (NaN / infinite) block from the host must not break the sound afterwards
            AudioBuffer<float> bad (2, 512); bad.clear();
            bad.setSample (0, 100, std::numeric_limits<float>::quiet_NaN()); bad.setSample (1, 200, std::numeric_limits<float>::infinity());
            ps->processBlock (bad, mm);
            std::vector<float> after;
            run (*ps, 1.0, ring, &after);
            const bool ok = std::all_of (after.begin(), after.end(), [] (float v) { return std::isfinite (v); })
                         && std::any_of (after.begin(), after.end(), [] (float v) { return std::abs (v) > 0.01f; });
            check (ok, "a NaN / infinite input sample doesn't break the plugin", ok, 1);
        }
        one.clear();
        ps->setParam (params::bandId (0, "spec"), 0.0f);
        ps->processBlock (one, mm);
        check (ps->getLatencySamples() == base, "latency drops back when no band is spectral", ps->getLatencySamples() - base, 0);

        // CPU: 8 spectral bands (High resolution) + 16 normal ones + the rest switched on
        for (int b = 0; b < arc::kNumBands; ++b)
        {
            ps->setParam (params::bandId (b, "type"), (float) (b % 3 == 0 ? arc::BandType::HighShelf : arc::BandType::Bell));
            ps->setParam (params::bandId (b, "freq"), (float) (40.0 * std::pow (400.0, b / 23.0)));
            ps->setParam (params::bandId (b, "q"), 1.0f);
            ps->setParam (params::bandId (b, "gain"), b % 2 ? 2.0f : -2.0f);
            ps->setParam (params::bandId (b, "dyn"), 1.0f);
            ps->setParam (params::bandId (b, "spec"), b % 3 == 0 ? 1.0f : 0.0f);
            ps->setParam (params::bandId (b, "specAuto"), b % 2 ? 1.0f : 0.0f);
            ps->setParam (params::bandId (b, "place"), (float) (b % 5));
            ps->setParam (params::bandId (b, "used"), 1.0f);
        }
        ps->setParam (params::id::limiter, 1.0f);
        const double secs = 10.0;
        auto t0 = Time::getMillisecondCounterHiRes();
        run (*ps, secs, pinkish);
        const double pct = 100.0 * (Time::getMillisecondCounterHiRes() - t0) / (secs * 1000.0);
        std::printf ("      8 spectral bands (High) + 16 dynamic bands + limiter: %.2f %% of one core\n", pct);
        check (pct < 20.0, "spectral worst case CPU (% of one core)", pct, 20);
        // automate the spectral bands' frequency and density every block
        float mx = 0; bool fin = true;
        AudioBuffer<float> buf (2, 512);
        for (int k = 0; k < 400; ++k)
        {
            const double ph = k * 512.0 / 48000.0;
            for (int b = 0; b < arc::kNumBands; b += 3)
            {
                setParamFast (*ps, params::bandId (b, "freq"), (float) (100.0 * std::pow (100.0, 0.5 + 0.5 * std::sin (ph * 5.0 + b))));
                setParamFast (*ps, params::bandId (b, "specDens"), (float) (50.0 + 50.0 * std::sin (ph * 3.0 + b)));
            }
            for (int i = 0; i < 512; ++i) { auto v = pinkish (i); buf.setSample (0, i, v.first); buf.setSample (1, i, v.second); }
            ps->processBlock (buf, mm);
            for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 512; ++i) { const float x = buf.getSample (ch, i); fin = fin && std::isfinite (x); mx = jmax (mx, std::abs (x)); }
        }
        check (fin && mx <= 1.0f, "spectral automation: stable output", mx, 1);
    }

    std::puts ("-- dynamics in linear phase, solo, copy and paste --");
    {
        const double twoPi = 2 * MathConstants<double>::pi;
        auto make = [] { auto x = std::make_unique<PotatoEQProcessor>(); x->setPlayConfigDetails (2, 2, 48000, 512); x->prepareToPlay (48000, 512); return x; };
        auto settle = [] (PotatoEQProcessor& x) { for (int i = 0; i < 40; ++i) { Thread::sleep (25); run (x, 0.02, [] (int) { return std::make_pair (0.0f, 0.0f); }); } };
        auto dynBand = [] (PotatoEQProcessor& x, float range)
        {
            x.setParam (params::bandId (0, "freq"), 1000.0f); x.setParam (params::bandId (0, "q"), 1.0f);
            x.setParam (params::bandId (0, "dyn"), 1.0f); x.setParam (params::bandId (0, "thr"), -50.0f);
            x.setParam (params::bandId (0, "range"), range); x.setParam (params::bandId (0, "used"), 1.0f);
        };
        auto pd = make();
        dynBand (*pd, -6.0f);
        const double zero = sineGainDb (*pd, 1000, 0);
        pd->setParam (params::id::phaseMode, 1.0f);
        settle (*pd);
        check (pd->getLatencySamples() == 8192 + 71 + 2048, "linear phase + dynamic band: reported latency", pd->getLatencySamples(), 8192 + 71 + 2048);
        const double lin = sineGainDb (*pd, 1000, pd->getLatencySamples());
        check (std::abs (lin - zero) < 0.3 && lin < -5.5, "a dynamic band moves the same in linear phase", lin, zero);
        check (std::abs (pd->dynamicDelta (0) + 6.0f) < 0.3f, "display sees it move", pd->dynamicDelta (0), -6);

        {   // sidechain in linear phase: the dip must land on the sidechain hit, not a FIR length before it
            auto x = std::make_unique<PotatoEQProcessor>();
            x->setRateAndBufferSizeDetails (48000, 512); x->prepareToPlay (48000, 512);
            check (x->getTotalNumInputChannels() == 4, "sidechain input is on by default", x->getTotalNumInputChannels(), 4);
            dynBand (*x, -12.0f); x->setParam (params::bandId (0, "sc"), 1.0f); x->setParam (params::id::phaseMode, 1.0f);
            AudioBuffer<float> b4 (4, 512); MidiBuffer mm; std::vector<float> out;
            const int hit = 48000 * 2, hitEnd = hit + 14400;   // 300 ms
            for (int off = 0; off < 48000 * 4; off += 512)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const int n = off + i; const float v = (float) (0.1 * std::sin (twoPi * 1000 * n / 48000));
                    for (int c = 0; c < 4; ++c) b4.setSample (c, i, c < 2 ? v : (n >= hit && n < hitEnd ? v * 5.0f : 0.0f));
                }
                x->processBlock (b4, mm); out.insert (out.end(), b4.getReadPointer (0), b4.getReadPointer (0) + 512);
                Thread::sleep (1);
            }
            auto levelAt = [&] (int n) { float pk = 0; for (int i = -240; i < 240; ++i) pk = jmax (pk, std::abs (out[(size_t) (n + x->getLatencySamples() + i)])); return Decibels::gainToDecibels (pk / 0.1f); };
            check (levelAt (hit - 2400) > -1.0f, "50 ms before the sidechain hit: untouched (dB)", levelAt (hit - 2400), 0);
            check (levelAt (hit + 7200) < -10.0f, "during the hit: ducked (dB)", levelAt (hit + 7200), -12);
        }

        // solo, in both phase modes
        for (int mode = 0; mode < 2; ++mode)
        {
            auto x = make();
            x->setParam (params::id::phaseMode, (float) mode);
            x->setParam (params::bandId (0, "type"), (float) arc::BandType::LowCut); x->setParam (params::bandId (0, "freq"), 500.0f);
            x->setParam (params::bandId (0, "q"), 0.7071f); x->setParam (params::bandId (0, "slope"), 5.0f); x->setParam (params::bandId (0, "used"), 1.0f);
            settle (*x);
            const double before = sineGainDb (*x, 100, x->getLatencySamples());
            x->setSolo (0); settle (*x);
            const double low = sineGainDb (*x, 100, x->getLatencySamples()), high = sineGainDb (*x, 4000, x->getLatencySamples());
            const String m = mode ? " (linear phase)" : " (zero latency)";
            check (before < -60 && std::abs (low) < 0.5 && high < -60, "solo a low cut: hear what it removes" + m, low, 0);
            x->setSolo (-1); settle (*x);
            const double after = sineGainDb (*x, 4000, x->getLatencySamples());
            check (std::abs (after) < 0.2, "letting go brings the full sound back" + m, after, 0);
        }

        // clipboard text
        auto from = make(), to = make();
        dynBand (*from, -7.5f); from->setParam (params::bandId (0, "dynAtk"), 42.0f);
        from->setParam (params::bandId (3, "type"), (float) arc::BandType::FlatTilt); from->setParam (params::bandId (3, "gain"), 4.0f); from->setParam (params::bandId (3, "used"), 1.0f);
        check (to->pasteBands (from->copyBands()) == 2 && std::abs (to->bandSettings (0).rangeDb + 7.5) < 0.06 && std::abs (to->bandSettings (0).dynAttackMs - 42) < 0.1
               && to->bandSettings (1).type == arc::BandType::FlatTilt, "bands pasted into another instance", to->bandSettings (0).rangeDb, -7.5);
        check (to->pasteBands (from->copyBands (0)) == 1 && to->bandSettings (2).freq > 1040, "a copy on top of its original moves a semitone", to->bandSettings (2).freq, 1059.5);
        check (to->pasteBands ("hello") == 0 && to->pasteBands ("<PotatoEQBands><BAND") == 0, "other clipboard text is ignored", 0, 0);
        to->pasteBands ("<PotatoEQBands><BAND freq=\"-5\" q=\"nan\" gain=\"1e30\" type=\"99\"/></PotatoEQBands>");
        const auto odd = to->bandSettings (3);
        check (odd.used && odd.freq >= 10 && std::isfinite (odd.q) && odd.gainDb <= 30 && odd.type < arc::BandType::Count, "out-of-range clipboard values are limited", odd.freq, 10);
        for (int i = 0; i < 30; ++i) to->pasteBands (from->copyBands (0));
        check (to->bandToFill() == -1 && to->pasteBands (from->copyBands (0)) == 0, "pasting stops at 24 bands", to->bandToFill(), -1);

        // projects and presets saved before dynAuto / dynAtk / dynRel existed
        auto old = from->apvts.copyState();
        for (int i = old.getNumChildren(); --i >= 0;)
            if (const auto id = old.getChild (i)["id"].toString(); id.contains ("_dynA") || id.contains ("_dynR")) old.removeChild (i, nullptr);
        for (int viaPreset = 0; viaPreset < 2; ++viaPreset)
        {
            auto x = make();
            x->setParam (params::bandId (0, "dynAuto"), 1.0f); x->setParam (params::bandId (0, "dynAtk"), 200.0f);
            if (viaPreset) x->loadParametersFrom (old);
            else { MemoryBlock mb; if (auto xml = old.createXml()) AudioProcessor::copyXmlToBinary (*xml, mb); x->setStateInformation (mb.getData(), (int) mb.getSize()); }
            const auto s = x->bandSettings (0);
            check (s.dynamic && ! s.dynAuto && std::abs (s.dynAttackMs - 3.0) < 0.05, viaPreset ? "old preset: dynamic band behaves as before" : "old project: dynamic band behaves as before", s.dynAttackMs, 3);
        }
    }

    std::puts ("-- state --");
    MemoryBlock state;
    p->getStateInformation (state);
    auto q = std::make_unique<PotatoEQProcessor>();
    q->setPlayConfigDetails (2, 2, 48000, 512);
    q->setStateInformation (state.getData(), (int) state.getSize());
    q->prepareToPlay (48000, 512);
    check (q->bandSettings (2).used && std::abs (q->bandSettings (2).gainDb - 4) < 0.01, "bands restored", q->bandSettings (2).gainDb, 4);
    for (int i = 0; i < 40 && ! q->autoSnapshot().result.valid; ++i) Thread::sleep (50);
    check (q->autoSnapshot().result.valid, "learned spectrum restored with the project", q->autoSnapshot().result.valid, 1);

    {   // a damaged / malicious project must not inject garbage into the learned spectrum
        auto xml = AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        if (auto* learned = xml->getChildByName ("Learned"))
        {
            String bad; for (int i = 0; i < arc::kSpecBins; ++i) bad << (i == 5 ? "nan " : "1e300 ");
            learned->setAttribute ("accum", bad.trim());
        }
        MemoryBlock badState; AudioProcessor::copyXmlToBinary (*xml, badState);
        auto z = std::make_unique<PotatoEQProcessor>();
        z->setPlayConfigDetails (2, 2, 48000, 512);
        z->setStateInformation (badState.getData(), (int) badState.getSize());
        z->prepareToPlay (48000, 512);
        Thread::sleep (300);
        check (! z->autoSnapshot().result.valid, "corrupt learned data in a project is rejected", z->autoSnapshot().result.valid, 0);
        check (z->bandSettings (2).used, "...while the rest of the project still loads", z->bandSettings (2).used, 1);
        z->setStateInformation ("garbage", 7);   // random bytes must not crash
        check (true, "random bytes as plugin state don't crash", 1, 1);
    }

    std::puts ("-- commit auto to bands --");
    const int placed = p->commitAutoToBands();
    check (placed >= 2 && placed <= 8, "auto curve turned into editable bands", placed, 6);
    check ((int) p->apvts.getRawParameterValue (params::id::autoMode)->load() == params::autoOff, "auto EQ switched off after commit", 0, 0);

    std::puts ("-- factory presets --");
    {
        auto pp = std::make_unique<PotatoEQProcessor>();
        pp->setPlayConfigDetails (2, 2, 48000, 512);
        pp->prepareToPlay (48000, 512);
        bool allOk = true;
        for (int i = 0; i < pp->getNumPrograms(); ++i)
        {
            pp->setCurrentProgram (i);
            int used = 0; for (int b = 0; b < arc::kNumBands; ++b) used += pp->bandSettings (b).used ? 1 : 0;
            const double g = sineGainDb (*pp, 1000, 0);
            if (used != (int) presets::all()[(size_t) i].bands.size() || ! std::isfinite (g)) allOk = false;
        }
        check (allOk, String (pp->getNumPrograms()) + " presets load the right bands and process cleanly", allOk, 1);
        int radio = -1; for (int i = 0; i < pp->getNumPrograms(); ++i) if (pp->getProgramName (i).endsWith ("Radio")) radio = i;
        pp->setCurrentProgram (radio);
        const double lo = sineGainDb (*pp, 100, 0), mid = sineGainDb (*pp, 1600, 0);
        check (lo < -15 && mid > 3, "Radio: lows cut hard, mids boosted (100 Hz dB)", lo, -20);
        pp->setCurrentProgram (0);
        int used = 0; for (int b = 0; b < arc::kNumBands; ++b) used += pp->bandSettings (b).used ? 1 : 0;
        check (used == 0, "Default clears all bands", used, 0);
    }

    std::puts ("-- note names --");
    check (theme::noteName (55.0) == "A1", "55 Hz is " + theme::noteName (55.0), 1, 1);
    check (theme::noteName (261.63) == "C4", "261.63 Hz is " + theme::noteName (261.63), 1, 1);
    check (theme::noteName (45.0) == "F#1 -47c", "45 Hz is " + theme::noteName (45.0), 1, 1);

    std::puts ("-- editor --");
    {
        p->apvts.state.setProperty (ana::peakHold, 1, nullptr);
        p->apvts.state.setProperty (ana::resolution, 3, nullptr);   // 16k FFT
        p->setParam (params::id::autoMode, (float) params::autoLearn);
        std::unique_ptr<AudioProcessorEditor> ed (p->createEditor());
        auto* pe = dynamic_cast<PotatoEQEditor*> (ed.get());
        auto findDisplay = [] (AudioProcessorEditor* e) -> EqDisplay* { auto* x = dynamic_cast<PotatoEQEditor*> (e); return x != nullptr ? &x->getDisplay() : nullptr; };
        for (int i = 0; i < 30; ++i) { run (*p, 0.05, pinkish); pump (30); }
        if (auto* d = findDisplay (ed.get())) d->setSelected (2);   // show a band in the dock
        pump (200);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        {
            const auto t0 = Time::getMillisecondCounterHiRes();
            for (int i = 0; i < 20; ++i) ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            const double ms = (Time::getMillisecondCounterHiRes() - t0) / 20.0;
            std::printf ("      full editor repaint: %.1f ms\n", ms);
            if (auto* d = findDisplay (ed.get()))
            {
                const auto t1 = Time::getMillisecondCounterHiRes();
                for (int i = 0; i < 20; ++i) d->createComponentSnapshot (d->getLocalBounds(), true, 1.0f);
                std::printf ("      EQ display repaint (30x per second): %.1f ms\n", (Time::getMillisecondCounterHiRes() - t1) / 20.0);
            }
        }
        File f (shotPath);
        f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (img, os);
        check (f.existsAsFile(), "editor rendered to " + f.getFileName(), 1, 1);
        auto shot = [&] (const String& suffix)
        {
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File sf = f.getSiblingFile (f.getFileNameWithoutExtension() + suffix + ".png");
            sf.deleteFile(); FileOutputStream so (sf); PNGImageFormat().writeImageToStream (im, so);
        };
        // the two themes, and the popovers
        if (pe != nullptr)
        {
            for (int t = 0; t < 2; ++t)
            {
                pe->setTheme (t);
                for (int i = 0; i < 25; ++i) { run (*p, 0.03, pinkish); pump (25); }
                shot ("-theme" + String (t));
            }
            pe->setTheme (0);
            pe->showSettings(); pump (60); shot ("-settings");
            pe->showSettings(); pump (30);   // toggles it closed
            pe->showPresets(); pump (60); shot ("-presets");
            pe->showPresets(); pump (30);
            {   // right-click popover on band 3, and a dropdown menu drawn inside the editor
                int b = 2;
                if (! p->bandSettings (b).used) for (b = 0; b < arc::kNumBands && ! p->bandSettings (b).used; ++b) {}
                if (b < arc::kNumBands)
                {
                    pe->showBandPopover (b, pe->getDisplay().bandNodePosition (b));
                    pump (60); shot ("-bandmenu");
                    p->setParam (params::bandId (b, "dyn"), 1.0f);
                    p->setParam (params::bandId (b, "sc"), 1.0f);
                    p->setParam (params::bandId (b, "range"), -6.0f);
                    pump (60); shot ("-bandmenu-dyn");
                    p->setParam (params::bandId (b, "sc"), 0.0f);
                    p->setParam (params::bandId (b, "dyn"), 0.0f);
                }
                pe->showSettings(); pump (20); pe->showSettings(); pump (20);   // closes the band popover
                if (b < arc::kNumBands)
                {   // a dynamic band in linear phase, with its More sheet open
                    const auto was = p->bandSettings (b);
                    for (auto* w : { "dyn", "dynAuto" }) p->setParam (params::bandId (b, w), 1.0f);
                    p->setParam (params::bandId (b, "range"), -6.0f);
                    p->setParam (params::id::phaseMode, 1.0f);
                    pe->getDisplay().setSelected (b);
                    for (int i = 0; i < 25; ++i) { run (*p, 0.03, pinkish); pump (25); }
                    shot ("-dock-dynamic");
                    std::function<bool (Component&)> clickMore = [&] (Component& c)
                    {
                        if (auto* btn = dynamic_cast<neon::IconButton*> (&c); btn != nullptr && btn->ic == neon::Icon::more) { btn->onClick(); return true; }
                        for (auto* ch : c.getChildren()) if (clickMore (*ch)) return true;
                        return false;
                    };
                    check (clickMore (*pe), "dynamics sheet opens", 1, 1);
                    p->setParam (params::bandId (b, "dynAuto"), 0.0f);
                    pump (250); shot ("-dynamics-sheet");
                    pe->showSettings(); pump (20); pe->showSettings(); pump (20);
                    p->setParam (params::id::phaseMode, 0.0f);
                    p->setParam (params::bandId (b, "dyn"), was.dynamic ? 1.0f : 0.0f);
                }
                {   // every menu really opened: it must sit inside the editor (so it scales) and wear our look, not JUCE's grey default
                    std::function<Component* (Component&)> findMenu = [&] (Component& c) -> Component*
                    {
                        for (auto* ch : c.getChildren()) { if (ch->getName() == "menu") return ch; if (auto* m = findMenu (*ch)) return m; }
                        return nullptr;
                    };
                    std::function<void (Component&, std::vector<Component*>&)> collect = [&] (Component& c, std::vector<Component*>& out)
                    {
                        for (auto* ch : c.getChildren()) { if (ch->isShowing() || ch->isVisible()) { if (dynamic_cast<ComboBox*> (ch) || dynamic_cast<Button*> (ch)) out.push_back (ch); collect (*ch, out); } }
                    };
                    auto tryMenu = [&] (const String& name, std::function<void()> open)
                    {
                        open();   // no pump: JUCE closes menus by itself when the process isn't in front, and this one never is
                        auto* m = findMenu (*pe);
                        check (m != nullptr && &m->getLookAndFeel() == &pe->getLookAndFeel() && pe->getLocalBounds().contains (pe->getLocalArea (m, m->getLocalBounds())),
                               "menu in our style, inside the plugin: " + name, m != nullptr, 1);
                        shot ("-menu-" + name);
                        PopupMenu::dismissAllActiveMenus(); pump (80);
                        check (findMenu (*pe) == nullptr, "and it closes", 0, 0);
                    };
                    auto openCombos = [&] (const String& name)
                    {
                        std::vector<Component*> all; collect (*pe, all); int n = 0;
                        for (auto* c : all) if (auto* cb = dynamic_cast<ComboBox*> (c)) { cb->setEnabled (true); tryMenu (name + String (++n), [cb] { cb->showPopup(); }); }
                        check (n > 0, "dropdowns found in " + name, n, 1);
                    };
                    if (b < arc::kNumBands)
                    {
                        pe->getDisplay().setSelected (b);
                        p->setParam (params::bandId (b, "type"), (float) arc::BandType::LowShelf); pump (150);
                        std::vector<Component*> all; collect (pe->getDock(), all); int n = 0;
                        for (auto* c : all) if (auto* mb = dynamic_cast<MenuButton*> (c)) tryMenu ("dock" + String (++n), [mb] { mb->onClick(); });
                        check (n == 3, "shape, slope and stereo menus", n, 3);
                        pe->setUiScaleIndex (0); pump (60);
                        tryMenu ("dock-75pc", [&] { for (auto* c : all) if (auto* mb = dynamic_cast<MenuButton*> (c)) { mb->onClick(); break; } });
                        pe->setUiScaleIndex (2); pump (60);
                        for (auto* c : all) if (auto* ib = dynamic_cast<neon::IconButton*> (c); ib != nullptr && ib->ic == neon::Icon::more) { p->setParam (params::bandId (b, "dyn"), 1.0f); ib->onClick(); break; }
                        pump (60); openCombos ("dynamics");
                        p->setParam (params::bandId (b, "dyn"), 0.0f);
                        pe->showSettings(); pump (20); pe->showSettings(); pump (20);
                        pe->showBandPopover (b, pe->getDisplay().bandNodePosition (b)); pump (60);
                        all.clear(); collect (*pe, all);
                        tryMenu ("node-more", [&] { for (auto* c : all) if (auto* ib = dynamic_cast<neon::IconButton*> (c); ib != nullptr && ib->ic == neon::Icon::more && ! pe->getDock().isParentOf (ib)) ib->onClick(); });
                        pe->showSettings(); pump (20); pe->showSettings(); pump (20);
                    }
                    tryMenu ("compare", [&] { pe->getDisplay().compareButton().onClick(); });
                    std::vector<Component*> all; collect (*pe, all);
                    for (auto* what : { "Target", "Auto EQ" })
                        for (auto* c : all)
                            if (auto* tb = dynamic_cast<TextButton*> (c); tb != nullptr && tb->getButtonText().startsWith (what))
                            {
                                tb->onClick(); pump (60); openCombos (String (what).removeCharacters (" ").toLowerCase());
                                pe->showSettings(); pump (20); pe->showSettings(); pump (20);
                                break;
                            }
                }
                {   // closing the plugin window while a menu is open
                    std::unique_ptr<AudioProcessorEditor> e2 (p->createEditor());
                    dynamic_cast<PotatoEQEditor*> (e2.get())->getDisplay().compareButton().onClick();
                    e2.reset(); pump (200);
                    check (true, "closing the window with a menu open is safe", 1, 1);
                }
            }
        }
        // meter units: LUFS and dB, with the limiter on so the GR meter shows
        p->setParam (params::id::limiter, 1.0f);
        for (int u = 0; u < 2; ++u)
        {
            p->apvts.state.setProperty (ana::units, u, nullptr);
            for (int i = 0; i < 40; ++i) { run (*p, 0.03, pinkish); pump (25); }
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File sf = f.getSiblingFile (f.getFileNameWithoutExtension() + (u == 0 ? "-units-lufs.png" : "-units-db.png"));
            sf.deleteFile(); FileOutputStream so (sf); PNGImageFormat().writeImageToStream (im, so);
        }
        p->apvts.state.setProperty (ana::units, 0, nullptr);
        p->setParam (params::id::limiter, 0.0f);
        struct Look { int view, fill, palette; const char* name; };
        const Look looks[] = { { 0, 1, 0, "level-ipodblue" }, { 0, 2, 3, "heat-sunset" }, { 0, 3, 0, "slices-ipodblue" },
                               { 1, 1, 4, "spectrogram-ember" } };
        for (auto& lk : looks)
        {
            p->apvts.state.setProperty (ana::view, lk.view, nullptr);
            p->apvts.state.setProperty (ana::fill, lk.fill, nullptr);
            p->apvts.state.setProperty (ana::palette, lk.palette, nullptr);
            for (int i = 0; i < 40; ++i) { run (*p, 0.03, pinkish); pump (25); }
            if (lk.fill == 3)
                if (auto* d = findDisplay (ed.get()))
                {
                    const auto t1 = Time::getMillisecondCounterHiRes();
                    for (int i = 0; i < 20; ++i) d->createComponentSnapshot (d->getLocalBounds(), true, 1.0f);
                    std::printf ("      slices repaint: %.1f ms\n", (Time::getMillisecondCounterHiRes() - t1) / 20.0);
                }
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File sf = f.getSiblingFile (f.getFileNameWithoutExtension() + "-" + lk.name + ".png");
            sf.deleteFile();
            FileOutputStream so (sf);
            PNGImageFormat().writeImageToStream (im, so);
        }
        p->apvts.state.setProperty (ana::view, 0, nullptr); p->apvts.state.setProperty (ana::fill, 1, nullptr); p->apvts.state.setProperty (ana::palette, 0, nullptr);
        // spectrum grab: a 440 Hz tone in the analyzer; clicking its peak and dragging up should create a band there
        EqDisplay* disp = findDisplay (ed.get());
        p->setParam (params::id::autoMode, (float) params::autoOff);
        for (int b = 0; b < arc::kNumBands; ++b) p->setParam (params::bandId (b, "used"), 0.0f);
        p->apvts.state.setProperty (ana::peakHold, 0, nullptr);
        pump (700); shot ("-lights-off");   // no bands: the tube and the dock are dark
        long toneN = 0;
        auto tone = [&] (int) { const long n = toneN++; const float v = (float) (0.25 * std::sin (2 * MathConstants<double>::pi * 440.0 * (double) n / 48000)) + pinkish (n).first * 0.05f; return std::make_pair (v, v); };
        for (int i = 0; i < 20; ++i) { run (*p, 0.05, tone); pump (30); }
        auto src = Desktop::getInstance().getMainMouseSource();
        auto ev = [&] (Point<float> pt, Point<float> down, bool dragged)
        {
            return MouseEvent (src, pt, ModifierKeys (ModifierKeys::leftButtonModifier), 1.0f, 0, 0, 0, 0, disp, disp,
                               Time::getCurrentTime(), down, Time::getCurrentTime(), 1, dragged);
        };
        int grabbed = -1;
        {   // rest on the peak until grab starts (the peak's height isn't known here, so try a few)
            const auto ar = disp->plotArea();
            const float x440 = ar.getX() + ar.getWidth() * (float) (std::log (440.0 / 20.0) / std::log (1000.0));
            for (float y = ar.getY() + 20; y < ar.getBottom() - 20 && ! disp->grabActive(); y += 40)
            {
                disp->mouseMove (ev ({ x440, y }, { x440, y }, false));
                if (y < ar.getY() + 30) { pump (300); check (! disp->grabActive(), "grab doesn't start while the mouse is just passing", 0, 0); }
                pump (2200);
                if (! disp->grabActive()) continue;
                disp->mouseDown (ev ({ x440, y }, { x440, y }, false));
                for (int b = 0; b < arc::kNumBands; ++b) if (p->bandSettings (b).used) grabbed = b;
                disp->mouseDrag (ev ({ x440, y - 60 }, { x440, y }, true));
                disp->mouseUp (ev ({ x440, y - 60 }, { x440, y }, true));
                break;
            }
        }
        check (grabbed >= 0, "spectrum grab created a band from the peak", grabbed >= 0, 1);
        if (grabbed >= 0)
        {
            const auto gb = p->bandSettings (grabbed);
            check (std::abs (12.0 * std::log2 (gb.freq / 440.0)) < 1.0, "grabbed band sits on the 440 Hz tone (" + theme::noteName (gb.freq) + ")", gb.freq, 440);
            check (gb.gainDb > 2.0, "dragging up boosted it", gb.gainDb, 6);
        }
        {   // adding bands: what you get depends on where you click, and on whether a band is selected
            const auto ar = disp->plotArea();
            auto xAt = [&] (double hz) { return ar.getX() + ar.getWidth() * (float) (std::log (hz / 20.0) / std::log (1000.0)); };
            const int left = ModifierKeys::leftButtonModifier;
            auto mev = [&] (Point<float> pt, int mods, int clicks, Point<float> down) { return MouseEvent (src, pt, ModifierKeys (mods), 1.0f, 0, 0, 0, 0, disp, disp, Time::getCurrentTime(), down, Time::getCurrentTime(), clicks, pt != down); };
            auto used = [&] { int n = 0; for (int b = 0; b < arc::kNumBands; ++b) n += p->bandSettings (b).used ? 1 : 0; return n; };
            auto clear = [&] { for (int b = 0; b < arc::kNumBands; ++b) p->setParam (params::bandId (b, "used"), 0.0f); disp->setSelected (-1); pump (120); ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); };
            auto click = [&] (Point<float> pt, int mods = 0, int clicks = 1)
            {
                disp->mouseMove (mev (pt, mods, 0, pt));
                disp->mouseDown (mev (pt, left | mods, clicks, pt)); disp->mouseUp (mev (pt, left | mods, clicks, pt));
                if (clicks == 2) disp->mouseDoubleClick (mev (pt, left | mods, 2, pt));
            };
            auto shape = [&] { return used() == 1 ? (int) p->bandSettings (0).type : -1; };
            const float high = ar.getCentreY() - ar.getHeight() * 0.23f;   // +half the display range
            clear(); click ({ xAt (1000), high });
            check (shape() == (int) arc::BandType::Bell && std::abs (p->bandSettings (0).freq - 1000) < 10 && std::abs (p->bandSettings (0).gainDb - 6) < 0.2 && disp->getSelected() == 0,
                   "one click adds and selects a bell right there", p->bandSettings (0).gainDb, 6);
            click ({ xAt (200), high });
            check (used() == 1 && disp->getSelected() == -1, "with a band selected, a click only deselects", used(), 1);
            disp->setSelected (0); click ({ xAt (200), high }); click ({ xAt (200), high }, 0, 2);
            check (used() == 2 && ! p->bandSettings (1).bypass, "with a band selected, a double-click adds one", used(), 2);
            click ({ xAt (5000), high }, ModifierKeys::commandModifier);
            check (used() == 3, "with a band selected, Ctrl-click adds one", used(), 3);
            for (double hz : { 1000.0, 24.0 })
            {
                clear(); click ({ xAt (hz), high }); click ({ xAt (hz), high }, 0, 2);
                check (used() == 1 && ! p->bandSettings (0).bypass, "double-click with nothing selected adds exactly one, switched on", used(), 1);
            }
            clear(); click ({ xAt (24), high });    check (shape() == (int) arc::BandType::LowCut, "far left: low cut", shape(), 3);
            clear(); click ({ xAt (17000), high }); check (shape() == (int) arc::BandType::HighCut, "far right: high cut", shape(), 4);
            clear(); click ({ xAt (1000), ar.getBottom() - 5 }); check (shape() == (int) arc::BandType::Notch, "along the bottom: notch", shape(), 5);
            clear(); click ({ xAt (1000), high }, ModifierKeys::altModifier);
            check (used() == 1 && p->bandSettings (0).isWholeBandDynamic(), "Alt-click: dynamic band", used(), 1);
            const std::pair<double, arc::BandType> pulls[] = { { 30, arc::BandType::LowShelf }, { 1000, arc::BandType::Bell }, { 14000, arc::BandType::HighShelf } };
            for (auto& [hz, want] : pulls)
            {
                clear();
                const Point<float> from (xAt (hz), ar.getCentreY()), to = from.translated (0, -ar.getHeight() * 0.23f);
                disp->mouseMove (mev (from, 0, 0, from)); disp->mouseDown (mev (from, left, 1, from)); disp->mouseDrag (mev (to, left, 1, from)); disp->mouseUp (mev (to, left, 1, from));
                check (shape() == (int) want && std::abs (p->bandSettings (0).gainDb - 6) < 0.3, "pull the curve at " + String (hz) + " Hz: " + arc::bandTypeName (want), p->bandSettings (0).gainDb, 6);
            }
            {   // the curve can be pulled while a band is selected; just clicking it deselects
                clear(); click ({ xAt (8000), high }); ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                const Point<float> from (xAt (60), ar.getCentreY()), to = from.translated (0, 50);
                disp->mouseDown (mev (from, left, 1, from)); disp->mouseDrag (mev (to, left, 1, from)); disp->mouseUp (mev (to, left, 1, from));
                check (used() == 2 && p->bandSettings (1).gainDb < -2, "curve pulled down with another band selected", p->bandSettings (1).gainDb, -4);
            }
            {   // dragging a node past the edges stops at the display, so it can always be grabbed again
                clear(); click ({ xAt (1000), high });
                for (float dir : { 1.0f, -1.0f })
                {
                    const Point<float> from = disp->bandNodePosition (0), to = from.translated (5000 * dir, -5000 * dir);
                    disp->mouseMove (mev (from, 0, 0, from)); disp->mouseDown (mev (from, left, 1, from)); disp->mouseDrag (mev (to, left, 1, from)); disp->mouseUp (mev (to, left, 1, from));
                    const auto b = p->bandSettings (0);
                    const auto at = disp->bandNodePosition (0);
                    check (b.freq >= 20.0 && b.freq <= 20000.0 && std::abs (b.gainDb) <= 12.01 && ar.reduced (2).contains (at) && std::abs (b.freq - (dir > 0 ? 20000.0 : 20.0)) < 1.0,
                           "node dragged past the edge stays on the display (Hz)", b.freq, dir > 0 ? 20000 : 20);
                    disp->mouseDown (mev (at, left, 1, at)); disp->mouseUp (mev (at, left, 1, at));
                    check (disp->getSelected() == 0, "and it can be grabbed again", disp->getSelected(), 0);
                }
                p->setParam (params::bandId (0, "freq"), 10.0f); pump (60);
                check (ar.reduced (2).contains (disp->bandNodePosition (0)), "a 10 Hz band set from outside the display is drawn at the edge", disp->bandNodePosition (0).x, ar.getX());
            }
            // previews
            clear(); click ({ xAt (200), high });
            disp->mouseMove (mev ({ xAt (3000), high }, 0, 0, { xAt (3000), high })); pump (60); shot ("-add-selected");
            disp->setSelected (-1); pump (60); shot ("-add-preview");
            disp->mouseMove (mev ({ xAt (3000), ar.getCentreY() }, 0, 0, { xAt (3000), ar.getCentreY() })); pump (60); shot ("-add-curve");
            clear();
        }
        {   // Alt+Shift+click makes a spectral band; screenshot it working on a ringing signal
            for (int b = 0; b < arc::kNumBands; ++b) p->setParam (params::bandId (b, "used"), 0.0f);
            auto evm = [&] (Point<float> pt, ModifierKeys mods)
            {
                return MouseEvent (src, pt, mods, 1.0f, 0, 0, 0, 0, disp, disp, Time::getCurrentTime(), pt, Time::getCurrentTime(), 1, false);
            };
            // log axis: 20 Hz .. 20 kHz over the plot width, same as the display
            const auto pa = disp->plotArea();
            const float x3k = pa.getX() + pa.getWidth() * (float) (std::log (3000.0 / 20.0) / std::log (20000.0 / 20.0));
            const Point<float> at (x3k, pa.getCentreY());
            disp->mouseDown (evm (at, ModifierKeys (ModifierKeys::leftButtonModifier | ModifierKeys::altModifier | ModifierKeys::shiftModifier)));
            disp->mouseUp (evm (at, ModifierKeys()));
            int sb = -1; for (int b = 0; b < arc::kNumBands; ++b) if (p->bandSettings (b).used) sb = b;
            check (sb >= 0 && p->bandSettings (sb).isSpectral() && std::abs (std::log2 (p->bandSettings (sb).freq / 3000.0)) < 0.1,
                   "Alt+Shift+click creates a spectral band where you click", sb >= 0 ? p->bandSettings (sb).freq : 0, 3000);
            if (sb >= 0)
            {
                p->setParam (params::bandId (sb, "q"), 0.6f);
                p->setParam (params::bandId (sb, "range"), -9.0f);
                long rn = 0; Random rr2 (3);
                auto ringing = [&] (int) { const long n = rn++; const float v = 0.06f * (rr2.nextFloat() * 2 - 1) + (float) (0.08 * std::sin (2 * MathConstants<double>::pi * 3400.0 * (double) n / 48000))
                                                                  + (float) (0.05 * std::sin (2 * MathConstants<double>::pi * 5200.0 * (double) n / 48000)); return std::make_pair (v, v); };
                for (int i = 0; i < 60; ++i) { run (*p, 0.05, ringing); pump (30); }
                disp->setSelected (sb);
                pump (200);
                auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                File sf = File (shotPath).getSiblingFile ("spectral.png");
                sf.deleteFile(); FileOutputStream so (sf); PNGImageFormat().writeImageToStream (im, so);
                check (sf.existsAsFile(), "spectral band screenshot", 1, 1);
            }
        }
        p->editorBeingDeleted (ed.get());
    }

    std::puts ("-- collisions between Potato EQs --");
    {
        auto pa = std::make_unique<PotatoEQProcessor>(), pb = std::make_unique<PotatoEQProcessor>();
        for (auto* q : { pa.get(), pb.get() }) { q->setPlayConfigDetails (2, 2, 48000, 512); q->prepareToPlay (48000, 512); }
        pa->setInstanceName ("Kick");
        AudioProcessor::TrackProperties tp; tp.name = String ("Bass track");
        pb->updateTrackProperties (tp);
        check (pb->instanceName() == "Bass track", "DAW track name is used: " + pb->instanceName(), 1, 1);
        pb->setInstanceName ("Bass");
        check (pb->instanceName() == "Bass", "your own name wins: " + pb->instanceName(), 1, 1);
        Random ra (1), rb (2);
        long na = 0, nb2 = 0;
        const double twoPi = 2 * MathConstants<double>::pi;
        auto kick = [&] (int) { const long n = na++; const float v = (float) (0.3 * std::sin (twoPi * 60 * n / 48000) + 0.12 * std::sin (twoPi * 4000 * n / 48000)) + 0.003f * (ra.nextFloat() - 0.5f); return std::make_pair (v, v); };
        auto bass = [&] (int) { const long n = nb2++; const float v = (float) (0.3 * std::sin (twoPi * 70 * n / 48000) + 0.12 * std::sin (twoPi * 700 * n / 48000)) + 0.003f * (rb.nextFloat() - 0.5f); return std::make_pair (v, v); };
        std::unique_ptr<AudioProcessorEditor> ed (pa->createEditor());
        EqDisplay* d = &dynamic_cast<PotatoEQEditor*> (ed.get())->getDisplay();
        d->setCompareNames ({ "Bass" });
        for (int i = 0; i < 80; ++i) { run (*pa, 0.03, kick); run (*pb, 0.03, bass); pump (25); }
        bool low = false, other = false;
        for (int i = 0; i < d->numCollisionRegions(); ++i)
        {
            const double c = d->collisionCentreHz (i);
            if (c > 40 && c < 110) low = true;
            if ((c > 2500 && c < 6000) || (c > 450 && c < 1100)) other = true;
        }
        check (low, "kick and bass (two plugin instances) clash in the low end", d->numCollisionRegions(), 1);
        check (! other, "no false clash at the click or the growl", other, 0);
        File sf = File (shotPath).getSiblingFile ("collisions.png");
        { auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); sf.deleteFile(); FileOutputStream so (sf); PNGImageFormat().writeImageToStream (im, so); }
        int before = 0; for (int b = 0; b < arc::kNumBands; ++b) before += pa->bandSettings (b).used ? 1 : 0;
        if (d->numCollisionRegions() > 0) d->makeRoom (0, false);
        int cut = -1; for (int b = 0; b < arc::kNumBands; ++b) if (pa->bandSettings (b).used) cut = b;
        check (before == 0 && cut >= 0 && pa->bandSettings (cut).gainDb < -1.5 && pa->bandSettings (cut).freq < 150,
               "make room adds a cut on this track at the clash", cut >= 0 ? pa->bandSettings (cut).freq : 0, 65);
        // a stopped track stops colliding
        for (int i = 0; i < 60; ++i) { run (*pa, 0.03, kick); pump (25); }
        int stale = d->numCollisionRegions();
        check (stale == 0, "when the other track stops, its clashes fade away", stale, 0);
        // the name list is saved with the project
        MemoryBlock mb; pa->getStateInformation (mb);
        auto pc = std::make_unique<PotatoEQProcessor>(); pc->setStateInformation (mb.getData(), (int) mb.getSize());
        check (pc->instanceName() == "Kick" && pc->apvts.state.getProperty (ana::cmpWith).toString() == "Bass", "name + compare list come back with the project", 1, 1);
        pa->editorBeingDeleted (ed.get());
    }

    std::printf ("\n%s (%d failure%s)\n", failures ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", failures, failures == 1 ? "" : "s");
    p->releaseResources();
    return failures ? 1 : 0;
}
