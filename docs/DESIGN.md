# Combz: design notes

## Where the idea comes from

A Discord member asked (2026-12-21) for a set of classic tape-studio sound-design tools.
Combz is our take on one idea: a bank of five tuned, very resonant combs.
The code, numbers, programs and drawings are our own.

## Ours

- Five feedback combs with **fractional** delays (4-point Hermite). The delay is shortened by what the loop's low-pass,
  DC blocker and interpolator add at the lowest resonance, so that resonance is in tune (measured in
  `tests/dsp_test.cpp`: within 3 cents, 55 Hz to 3520 Hz, normal and inverted).
- Instead of five sets of per-comb controls: one root and a Chord list. Added: Spread, Stereo, Tilt, Invert, Tune,
  Slide, Hold.

## Numbers of our own choice

- Pitch 45 Hz .. 5 kHz; a comb above 12 kHz drops by octaves.
- Ring time (to -60 dB) = 0.05 s x 400^Resonance, so 0.05 .. 20 s; loop gain 10^(-3 / (f T60)).
- Chords in semitones: Unison 0 0 0 0 0; Octaves 0 12 24 36 48; Fifths 0 7 12 19 24; Major 0 4 7 12 16;
  Minor 0 3 7 12 15; Sus4 0 5 7 12 17; Seventh 0 4 7 10 12; Harmonics x1 2 3 4 5; Odd x1 3 5 7 9; Cluster 0 1 2 3 4;
  Wide 0 7 16 26 36.
- Spread shares per comb: 0, +1, -1, +0.7, -0.7. Stereo positions at 100 %: 0, -0.6, +0.6, +0.35, -0.35; each comb
  listens to the input from where it stands. Tilt weight exp(0.8 t (k - 2)), constant in total power.
- Damp: one-pole low-pass in each loop. Its loss (and the blocker's and interpolator's) at the lowest resonance is made
  up, so Damp shortens the harmonics and leaves the ring time of the note; the make-up is capped at a loop gain of 1.04.
- DC blocker in each loop at 1/50 of the pitch (a comb with positive feedback also rings at 0 Hz); a 20 Hz high-pass
  on the wet.
- Input into each comb is scaled by sqrt(1 - g^2) (level stays put for noise as Resonance rises); Unison is turned
  down to 0.55 because five equal pitches add in step; output gain 0.9.
- Loop write through the soft limiter of lab_kit.h.
- **Level governor** on the wet: input and wet power over 0.4 s (only while the input plays), a 60 ms wet detector for
  swells (allowed 1.25 x), ceiling 0.85 x input power, 20 ms down, 0.4 s up, never above unity; frozen under Hold.
  Then a soft peak ceiling: straight below 0.6, never above 0.85.
- Hold: input ramped shut, low-pass out of the loop, loop gain 1 (plus the make-up for blocker and interpolator).
- Smoothing: pitches glide in octaves with a time constant of Slide / 3 (at least 5 ms); gains and the low-pass 12 ms;
  delays and gains are ramped across each block.

## The Lab shell (shared by the eight tools)

`src/lab_shell.h`: Level, the tool's twelve controls, Mix, Glide, Wander. Glide is a timed morph between presets, Wander a random drift of the pad's two controls only.

## Threads

None of our own. `prepare()` / `reset()` raise flags; `process()` does the work. The only host call from the audio
thread is the short report after a preset pick (`gc_preset_report.h`).

## The panel (0.2.0)

The owner asked for Strataz's white panel and its knobs, with colour coding (2026-12-22). `tools/lab_geom.py` places
everything, `lab_paint.py` prints the panel, `lab_plates.py` renders it in Blender (`tools/chassis/`), `lab_skin.py` adds
what moves. Columns A, B and C each have a colour: title tab, read-outs and lit key; column D is neutral on every tool.
A switch is a key cap that lights in its column's colour, with a lamp beside the word. The pad's picture is a drawing of
what the two pad controls do, not a meter; only the puck moves. The pad is 332 x 508 pixels (640 x 500 in 0.1.0).
