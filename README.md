# Potato EQ

A 24-band parametric EQ (VST3 / AU / standalone) with a built-in LUFS meter and an
**Auto EQ** (under the **Experimental tools** switch, top right. While that's off, the Auto EQ is hidden and does nothing) that listens to your audio and steers its tonal balance toward a
genre or instrument target curve.

![Potato EQ](docs/screenshot.png)

## Download

Go to **[Releases](../../releases/latest)** and download **`PotatoEQ-Windows.zip`** (or `PotatoEQ-macOS.zip`).
Unzip it and copy the **`Potato EQ.vst3`** folder into `C:\Program Files\Common Files\VST3`
(Mac: `~/Library/Audio/Plug-Ins/VST3`), then rescan plugins in your DAW. The installers are attached there too.

Note: the green **Code → Download ZIP** button gives you the *source code*, not the plugin.

Every push to `main` also builds the plugin; those builds are under **Actions → Build plugin → Artifacts**.

## Features

**EQ**
- 24 bands: Bell, Low/High Shelf, Low/High Cut, Notch, Band Pass, Tilt Shelf, Flat Tilt (a straight line), All Pass (phase only)
- Cut slopes 6 – 96 dB/oct; shelves 6 or 12 dB/oct; resonant Q on cuts
- Per-band stereo placement: Stereo, Left, Right, Mid, Side
- **Dynamic EQ** per band (bell and shelves): threshold + range, ~2:1 action with a soft knee. **Auto** (under More, on for new bands)
  makes threshold, attack and release follow the audio; switch it off to set them yourself. Works in both phase modes
- **Solo**: hold the headphones button to hear only what a band works on (for cuts: what it removes); drag sideways to sweep
- **Copy / paste bands**, also between Potato EQs: right-click the display, or a node's More menu
- **Zero Latency** (smooth, modulation-safe SVF filters) or **Linear Phase** (FIR, ~170 ms latency at 48 kHz; dynamic bands add the spectral
  resolution's 21 / 43 / 85 ms)
- Gain scale (shrink/exaggerate every band at once), output gain, auto-gain
- **Sidechain**: any dynamic band can listen to the plugin's sidechain input instead of its own track
  (duck the bass at 60 Hz when the kick hits, carve 2–4 kHz out of the beat only while the vocal sings)
- **Adding bands**: hover to see a faint preview, click to add exactly that band (keep holding to place it). Where you click picks the
  shape: far left = low cut, far right = high cut, along the bottom = notch, anywhere else = bell. Or **pull the white curve** up or
  down: a bell, or a shelf at either end. Alt = dynamic band, Alt+Shift = spectral band.
  While a band is selected the preview is dashed and a click only deselects; double-click, Ctrl/Cmd-click or pull the curve to add
- Drag nodes to move, scroll for Q, double-click a node to bypass, right-click for options, Alt-click to delete.
  Shift = fine adjust, Ctrl/Cmd = frequency only.

**Spectral dynamics** (like Pro-Q 4's Spectral mode)
- Turn **Spectral** on for a dynamic bell or shelf (band panel, right-click "Make spectral", or **Alt+Shift** while adding a band):
  instead of moving the whole band, only the frequencies *inside* it that poke above the threshold are pulled down
  (or pushed up with a positive range). Tames a harsh vocal or a ringing guitar without dulling everything around it
- **Auto** (default): threshold, attack and release follow the audio; the band reacts to frequencies that stick out
  about 5 dB above its own typical level. Switch Auto off to set threshold, attack and release yourself
- **Density**: low = wide areas react together (smooth), high = only narrow, specific frequencies react
- **Tilt** (on by default): +3 dB/oct before detection, so the top end triggers a little more easily, which suits full mixes
- **Resolution** Low / Medium / High (21 / 43 / 85 ms latency at 48 kHz, only while a band is spectral)
- Works with the **sidechain** switch and with Stereo / Left / Right / Mid / Side placement
- The live per-frequency reduction rides on the EQ curve in aqua
- Presets: Vocal: Tame Harshness, Guitar: Tame Resonances, Master: Smooth Harsh Highs

**Collision detection between tracks** (no routing needed)
- Every Potato EQ in your project shares its spectrum with the others. Click **Compare** (top right of the display) and pick
  the tracks to compare with: their spectra are drawn over yours, and **red** marks where both tracks are strong at
  the same frequencies (they're fighting for the same space)
- Hover a red area to see which track it clashes with; **right-click** it to make room: a gentle cut, or a spectral band
  that only cuts when this track pokes out there
- Tracks use their DAW track name when the DAW provides it; **Rename** in the Compare menu to name them yourself
  (saved with the project). Collision sensitivity Low / Normal / High
- Works when the instances run in the same DAW process (FL Studio's default; a "bridged" plugin can't see the others)

**Analyzer**
- Pre/post spectrum, resolution (2k–16k FFT), speed, tilt (0 / 3 / 4.5 / 6 dB/oct), 60–120 dB range
- **Spectrum grab**: rest the mouse on a peak for 2 seconds (the analyzer freezes), then drag it up or down to create a band right on it
- Freeze and peak hold
- Sidechain spectrum overlay with **collision highlighting**: red shows where this track and the sidechained track are both strong
- Note names everywhere (hover readout, band readouts, "snap band to nearest note"), handy for tuning 808s and kicks

**Factory presets** (Presets button, or your DAW's preset list)
- Character: Radio, Telephone, Lo-fi / Old Vinyl, Muffled (next room), Megaphone
- Drums: Kick Punch, Kick Sub Thump, Snare Crack, Hi-hats Smooth (dynamic), Drum Bus Glue
- Bass: 808 Weight, Bass Tighten
- Vocals: Clarity (with de-esser band), De-mud, De-ess, Backing Vocals Tuck
- Instruments: Acoustic Guitar, Piano Bright, Synth Pad Make Room
- Mix / Master: Polish, Air, Mono Bass (M/S), Wider Top (M/S)
- Sweeps: Low-Pass, High-Pass, Band-Pass, Resonant Peak, Notch. Automate Band 1's frequency in your DAW

**Meters: LUFS / dB switch**
- One switch (loudness panel header, or Display → Meter units: LUFS / dB / Both) flips every meter
- **dB mode**: RMS (300 ms and 3 s, dBFS), peak with 3 s hold then 20 dB/s fall, true peak, crest factor, headroom, clip light
- **In / Out bar meters** beside the display (plus limiter gain reduction when the limiter is on);
  in LUFS mode they show momentary + short-term loudness with the target line. Click them to reset peaks / clip lights

**Loudness (ITU-R BS.1770-4 / EBU R128)**
- Momentary, short-term, gated integrated LUFS, loudness range (LRA), 4×-oversampled true peak
- Targets: Spotify/YouTube −14, Apple −16, club −9, loud −8, hip-hop/EDM −11, broadcast −23, podcast −16
- Custom target (−30 to −5 LUFS)
- **Auto level to target**, two modes:
  - **Learn, then lock** (default): listens to ~15 s of music, settles on one boost/cut and locks it (saved with the project; **Re-learn** to redo)
  - **Ride continuously**: keeps adjusting through the song
  - It waits for 3 s of real (non-silent) audio before acting and never raises the gain faster than 3 dB/s, so a new project can't blast
- **Limiter**: brickwall look-ahead limiter (1.5 ms) with adjustable ceiling, so loud targets don't clip
- **Match target** is the one-shot version. Without the limiter it never pushes the true peak above −1 dBTP

**Auto EQ**
- Profiles for full mixes (Balanced, Hip-Hop/Trap, EDM, Dubstep/DnB, Pop, R&B, Rock, Lo-fi, Acoustic/Jazz)
  and sources (lead/backing vocals, kick, snare, drum bus, bass/808, guitars, keys, synth lead/pad)
- **Match a reference track**: load a finished song (WAV/AIFF/FLAC/OGG/MP3) and steer toward *its* tonal balance
  instead of a generic curve. The reference's spectrum is saved with your project
- **Learn**: listens to ~12 s of non-silent audio, then holds the correction (saved with your project)
- **Live**: keeps listening (about a 6 s memory) and glides the EQ as the song changes
- Compares your long-term spectrum with the profile's target, smooths the difference to 1/3 octave,
  limits it (default +3 / −4 dB, adjustable), never boosts empty regions,
  and adds the profile's high-pass for sources
- **Amount** 0–150 %, and **Turn into bands** converts the result into ordinary editable bands
- Tweaks: **Brightness** (tilts the target ±3 dB/oct), **Low end** (±6 dB below ~120 Hz),
  **Max boost / Max cut**, and **Detail** (Broad = overall balance only, Fine = narrower corrections)

The target curves are smooth tonal-balance references, based on the typical long-term
spectra of commercial releases. They are starting points to steer toward, not rules;
trust your ears and your reference tracks.

## Performance

Measured by the test harness on a 2.1 GHz server CPU (one core):

| Scenario | CPU |
|---|---|
| Zero latency, all 24 bands (96 dB/oct cuts, 8 dynamic, M/S), live auto EQ, auto level, limiter | ~4 % |
| Same, with 24 parameters automated every block | ~4.5 % |
| Linear phase, everything on | ~2.5 % |
| 8 spectral bands (High resolution) + 16 dynamic bands + limiter | ~7 % |

Parameter changes are smoothed every 32 samples (frequency in log space), and the state-variable
filters stay stable under fast modulation, so automation sweeps are click-free. In linear-phase mode the FIR
is rebuilt in the background and cross-faded, so fast automation is smoother in zero-latency mode.

## Building yourself

Needs CMake 3.22+ and a C++20 compiler (Visual Studio 2022, Xcode 15+, or GCC 11+/Clang 14+).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release        # DSP accuracy tests
```

JUCE 9.0.5 is downloaded automatically. Pass `-DJUCE_DIR=/path/to/JUCE` to use a local copy.

## Layout

```
Source/dsp/Filters.h      filter design + exact response math (TPT state-variable filters)
Source/dsp/EqEngine.h     zero-latency engine: 24 bands, M/S, dynamic EQ, auto layer
Source/dsp/Loudness.*     BS.1770 meter (K-weighting, gating, LRA, true peak)
Source/dsp/AutoEq.*       target profiles, spectrum → correction fit, curve → bands
Source/dsp/Spectral.h     spectral dynamics (STFT, per-frequency dynamic gain)
Source/dsp/Collision.h    collision detection maths (which frequencies two tracks share)
Source/SpectrumShare.h    process-wide registry the Potato EQ instances share spectra through
Source/PluginProcessor.*  parameters, linear-phase FIR builder, learning, state
Source/ui/*               display, band/loudness/auto panels, look and feel
tests/DspTests.cpp        filter, engine, EBU loudness and auto-EQ tests
tests/PluginHarness.cpp   end-to-end plugin check + editor screenshot
```

## Licence

Potato EQ is free software under the **GNU Affero General Public License v3.0** (see [LICENSE](LICENSE)).
You can use, study, change and share it, including commercially, as long as anything you distribute
that's based on it is shared under the same licence, with its source code.

Made with [JUCE](https://juce.com), used here under its AGPLv3 option. The bundled fonts
(`Resources/Fonts`) keep their own SIL Open Font License; their licence texts sit beside them.
