# Combz

![Combz](docs/screenshots/combz.png)

A **five-comb filter bank** for Akai MPC standalones, by GreasyCratez. Five tuned combs side by side: whatever you feed
them rings at a chord. Drums turn into tuned percussion, noise into strings and pipes, and Hold keeps the chord going.

One of the eight tools of the **Lab set** (Bandz, Combz, Swarmz, Orbitz, Frostz, Spiralz, Resonz, Shufflez): our own
takes on classic tape-studio sound-design techniques, asked for by a member of our Discord. The ideas are
classic; the code, numbers and drawings are our own (see [docs/DESIGN.md](docs/DESIGN.md)).

## Controls

Everything is on **one page**: sixteen controls in four Q-Link columns, and an XY pad.

| Column | Controls |
|---|---|
| **1. The chord** | Pitch, Resonance, Damp, Chord |
| **2. The colour** | Spread, Stereo, Tilt, Invert |
| **3. Playing it** | Input, Slide, Tune, Hold |
| **4. The same on every Lab tool** | Wander, Glide, Mix, Level |

- **The XY pad** moves Pitch (left / right) and Resonance (up / down). The two knobs and the pad always agree.
- **Pitch** is the root of the chord (45 Hz to 5 kHz). **Tune** moves all five by up to 100 cents.
- **Resonance** is how long the combs ring, from 0.05 s to 20 s. **Damp** makes the high harmonics die sooner.
- **Chord** picks the tuning: Unison, Octaves, Fifths, Major, Minor, Sus4, Seventh, Harmonics, Odd, Cluster, Wide.
  A comb that would land above 12 kHz drops by octaves.
- **Spread** detunes the combs against each other (0 to 50 cents). **Stereo** stands them apart from left to right.
  **Tilt** favours the low combs (left) or the high ones (right).
- **Invert** turns the feedback negative: hollow, an octave down, odd harmonics only.
- **Input** is how hard the combs are fed (-24 to +12 dB).
- **Slide** is the glide time of the comb pitches.
- **Hold** shuts the input and keeps the chord ringing.
- **The level governor:** a note on a comb's own pitch can ring far louder than it went in, so the wet is turned down
  (never up) when that happens. Turning Input up therefore does not keep making the wet louder.
- **Glide** (0 to 30 s): pick another preset and every control morphs to it in the new preset's Glide time.
- **Wander** lets the pad's two controls drift slowly at random.
- **Mix** at 0 % gives back the input untouched. **Level** is the plugin's output.

## Programs

12: Open Fifths, Metal Pipe, Major Glass, Minor Haze, Hollow Tube, Tuned Drums, Sympathetic, Low Strings,
Bell Cluster, Wide Choir, Drifting Partials, Endless Room.

**MPC Sample (Knob FX)**: Pitch / Resonance / Mix, SHIFT: Chord / Damp / Spread.

## Install

Copy the folder `GreasyCratez - VST - Combz` into a `VST2 Plugins` folder on a drive of the MPC. Needs **MPC OS
3.10.1 or later** with **Preferences -> Enhancements (Beta) -> Enable Enhancements and External Plugin Support** on. It
is an effect, so it also runs on the **MPC Sample** as Knob FX (firmware 1.4.0 or later; MIDI Config -> Dev
Enhancements (Beta) -> Custom Plug-In Support), installed through the microSD card in SD Card Access mode.

## Status

0.2.1 is the first public release, tested on an MPC Key 61 (MPC OS 3.11). It has not been tried on an MPC Sample or a
64-bit MPC. Passed on the PC: DSP tests (tuning and
ring time measured, Invert, Hold, full resonance bounded, every program rendered), stress test, host simulator, 32-bit
and 64-bit MPC builds validated, `preset_report_check`, `level_check` (programs -4.8 .. +0.3 dB), `wet_check` (0 FAIL),
`knobfx_check`, `preview_ui`.
`wet_check` warns about Metal Pipe, Minor Haze, Hollow Tube and Wide Choir: short swells or mix positions a little
above the usual margin, inherent in a ringing filter, within the failing limit.
CPU: about 0.5 % of one PC core; the cost on an MPC has not been measured.

Not implemented: playing the pitch from MIDI notes (an MPC effect gets none), a separate frequency, ring time and
low-pass for each of the five combs (the Chord list sets the ratios), tempo sync, a BENT page.

Build: `python tools/build_all.py`. Tests: `python tools/run_tests.py`.

## Changes

- **0.2.1**: first public release.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez).

## Licence

MIT, (c) 2026 GreasyCratez. Fonts in `tools/fonts/` are under their own free licences, files beside them.
