// cmb_engine.h - Combz: the sound, the parameter table and the factory programs.
//
// Five tuned comb filters side by side. A comb is a short delay that feeds itself: whatever goes in comes back once
// per period, so it rings at one pitch and that pitch's harmonics. Five of them tuned to a chord make anything ring
// that chord.
//
// Signal flow (stereo):
//
//   in --> Input gain --> 5 x [ (+) --> delay (one period) --+--> pan, tilt, sum / sqrt(5) --> 20 Hz high-pass --> wet ]
//                              ^                            |
//                              +-- soft limit <- gain <- DC blocker <- low-pass (Damp)
//
//   then a level governor on the wet: turned down (never up) when the ringing would be louder than what was played
//
// Controls (the order is permanent once released: append only):
//   Pitch      root of the chord, 45 Hz .. 5 kHz                          (pad, left / right)
//   Resonance  ring time, 0.05 .. 20 s                                    (pad, up / down)
//   Damp       low-pass inside every loop: the lower, the faster the highs die
//   Chord      the five tunings above the root
//   Spread     detunes the combs against each other, up and down, in cents
//   Stereo     how far the five combs stand apart from left to right
//   Tilt       favours the low combs (left) or the high ones (right)
//   Invert     negative feedback: hollow, an octave down, odd harmonics only
//   Input      how hard the combs are fed
//   Slide      glide time of the comb pitches
//   Tune       fine tune of all five, +-100 cents
//   Hold       input shut, loop gain 1: the chord rings on
//
// Our reading of the classic "comb filter bank" idea; no code, numbers or artwork were taken from anywhere
// (docs/DESIGN.md).
// CPU: five cubic reads per sample; all transcendental functions run once per block of up to 32 samples.
//
// SPDX-License-Identifier: MIT
#ifndef CMB_ENGINE_H
#define CMB_ENGINE_H

#include "lab_kit.h"

#include <cstdio>

namespace cmb {

using namespace lab;

enum P { kPitch, kResonance, kDamp, kChord, kSpread, kStereo, kTilt, kInvert, kInput, kSlide, kTune, kHold, kNum };

static constexpr const char* const kChords[] = { "Unison", "Octaves", "Fifths", "Major", "Minor", "Sus4", "Seventh",
                                                 "Harmonics", "Odd", "Cluster", "Wide" };
static constexpr int kNumChords = 11, kCombs = 5;

class Engine
{
public:
    static constexpr int kNum = cmb::kNum;
    static constexpr int kPadX = kPitch, kPadY = kResonance;
    static constexpr Desc kDesc[kNum] = {
        { "pitch",     "Pitch",      45.0f, 5000.0f,  220.0f,  kLog,    uHz,    true,  nullptr },
        { "resonance", "Resonance",  0.0f,  100.0f,   70.0f,   kLin,    uPct,   true,  nullptr },
        { "damp",      "Damp",       200.0f, 20000.0f, 8000.0f, kLog,   uHz,    true,  nullptr },
        { "chord",     "Chord",      0.0f,  10.0f,    2.0f,    kChoice, uNone,  false, kChords },
        { "spread",    "Spread",     0.0f,  50.0f,    6.0f,    kLin,    uCents, true,  nullptr },
        { "stereo",    "Stereo",     0.0f,  100.0f,   70.0f,   kLin,    uPct,   true,  nullptr },
        { "tilt",      "Tilt",      -100.0f, 100.0f,  0.0f,    kLin,    uPct,   true,  nullptr },
        { "invert",    "Invert",     0.0f,  1.0f,     0.0f,    kSwitch, uNone,  false, nullptr },
        { "input",     "Input",     -24.0f, 12.0f,    0.0f,    kLin,    uDb,    true,  nullptr },
        { "slide",     "Slide",      0.0f,  2000.0f,  40.0f,   kSkew,   uMs,    true,  nullptr },
        { "tune",      "Tune",      -100.0f, 100.0f,  0.0f,    kLin,    uCents, true,  nullptr },
        { "hold",      "Hold",       0.0f,  1.0f,     0.0f,    kSwitch, uNone,  false, nullptr },
    };

    static bool format(int i, float v, char* out, size_t n)
    {
        if (i != kSpread) return false;                                   // Spread is a width, not a signed offset
        std::snprintf(out, n, "%d ct", (int)std::lround(v));
        return true;
    }

    // Resonance 0 .. 100 % as a ring time (to -60 dB), 0.05 .. 20 s.
    static float ringTime(float resonance) { return 0.05f * std::pow(400.0f, clampf(resonance, 0.0f, 100.0f) * 0.01f); }

    struct Prog { const char* name; float v[kNum]; float mix, glide, wander; };
    // chords: 0 Unison 1 Octaves 2 Fifths 3 Major 4 Minor 5 Sus4 6 Seventh 7 Harmonics 8 Odd 9 Cluster 10 Wide
    //                      pitch res  damp   chd spr ster tilt inv input slide tune hold   mix  glide wander
    static constexpr Prog kProgs[] = {
        { "Open Fifths",        {  220,  70,  8000,  2,   6,  70,   0, 0,   0,  40, 0, 0 },  100, 2.0f, 0 },
        { "Metal Pipe",         {  220,  60, 12000,  8,   3,  40,  10, 0,   5,  20, 0, 0 },  100, 1.0f, 0 },
        { "Major Glass",        {  440,  70, 14000,  3,   8,  90,  15, 0,   8,  60, 0, 0 },  80,  2.0f, 0 },
        { "Minor Haze",         {  165,  76,  3500,  4,  12,  80, -10, 0,   9, 200, 0, 0 },  85,  3.0f, 10 },
        { "Hollow Tube",        {  440,  38,  6000,  0,   4,  30,   0, 1,   0,  40, 0, 0 },  100, 1.0f, 0 },
        { "Tuned Drums",        {  110,  48,  5000,  5,   5,  60, -20, 0,  -4,  10, 0, 0 },  100, 0.5f, 0 },
        { "Sympathetic",        {  147,  82,  7000,  6,   7, 100,   0, 0,   6, 120, 0, 0 },  60,  4.0f, 0 },
        { "Low Strings",        {  110,  76,  2500,  1,   9,  75, -30, 0,   8, 300, 0, 0 },  90,  4.0f, 0 },
        { "Bell Cluster",       {  440,  70, 16000,  9,  15, 100,  20, 0,  12,  30, 0, 0 },  80,  1.5f, 0 },
        { "Wide Choir",         {  220,  74,  4500, 10,  18, 100,   0, 0,  12, 600, 0, 0 },  75,  5.0f, 25 },
        { "Drifting Partials",  {  110,  74,  9000,  7,  10,  90,   0, 0,   8, 900, 0, 0 },  100, 6.0f, 45 },
        { "Endless Room",       {  220,  82,  6000,  2,   8, 100, -15, 0,  12, 800, 0, 0 },  70,  6.0f, 15 },
    };
    static constexpr int kNumProgs = (int)(sizeof(kProgs) / sizeof(kProgs[0]));

    void prepare(float fs)
    {
        fs_ = fs;
        for (Ring& r : line_) r.alloc((int)(fs / kMinHz) + 16);
        reset();
    }

    void reset()
    {
        for (Ring& r : line_) r.clear();
        for (Comb& c : comb_) c = Comb();
        hpL_ = hpR_ = 0.0f;
        pIn_ = pWet_ = pFast_ = wIn_ = wFast_ = 0.0f;
        gov_ = 1.0f;
        first_ = true;
    }

    // n <= lab::kChunk; in and out never overlap. Writes the wet signal only.
    void process(const float* v, const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        if (n < 1) return;
        const bool hold = v[kHold] >= 0.5f, invert = v[kInvert] >= 0.5f;
        const float pitch = clampf(v[kPitch], 45.0f, 5000.0f);
        const float res = clampf(v[kResonance], 0.0f, 100.0f);
        const float damp = std::min(clampf(v[kDamp], 200.0f, 20000.0f), 0.45f * fs_);
        const int chord = (int)clampf(v[kChord] + 0.5f, 0.0f, (float)(kNumChords - 1));
        const float spread = clampf(v[kSpread], 0.0f, 50.0f);
        const float stereo = clampf(v[kStereo], 0.0f, 100.0f) * 0.01f;
        const float tilt = clampf(v[kTilt], -100.0f, 100.0f) * 0.01f;
        const float input = hold ? 0.0f : dbToGain(clampf(v[kInput], -24.0f, 12.0f));
        const float tune = clampf(v[kTune], -100.0f, 100.0f);
        const float slide = clampf(v[kSlide], 0.0f, 2000.0f) * 0.001f;

        const float rate = fs_ / (float)n;
        const float aSlide = first_ ? 1.0f : OnePole::coef(std::max(0.005f, slide * 0.33f), rate);
        const float aFast = first_ ? 1.0f : OnePole::coef(0.012f, rate);
        const float t60 = ringTime(res);
        // Hold takes the low-pass out of the loop (a = 1), or the chord could not ring on
        const float dampA = hold ? 1.0f : 1.0f - std::exp(-kTwoPi * damp / fs_);

        float tiltW[kCombs], sumW = 0.0f;
        for (int k = 0; k < kCombs; ++k)
        {
            tiltW[k] = std::exp(tilt * 0.8f * (float)(k - 2));
            sumW += tiltW[k] * tiltW[k];
        }
        // five equal pitches add in step, a chord does not: Unison is turned down to match
        const float norm = kTrim * std::sqrt(2.0f / sumW) * (chord == 0 ? 0.55f : 1.0f);

        float wetL[kChunk] = {}, wetR[kChunk] = {};
        for (int k = 0; k < kCombs; ++k)
        {
            Comb& c = comb_[k];
            float hz = pitch * chordRatio(chord, k) * std::pow(2.0f, (tune + spread * kFan[k]) * (1.0f / 1200.0f));
            while (hz > kMaxHz) hz *= 0.5f;
            const float want = std::log2(std::max(hz, kMinHz * 1.5f));
            if (first_) c.oct = want;
            c.oct += aSlide * (want - c.oct);
            const float f0 = std::pow(2.0f, c.oct);
            c.a += aFast * (dampA - c.a);

            // where the loop resonates lowest: an inverted comb sounds an octave down
            const float w = kTwoPi * f0 * (invert ? 0.5f : 1.0f) / fs_;
            const float sw = std::sin(w), sh = std::sin(0.5f * w), vc = 2.0f * sh * sh;   // vc = 1 - cos w, exact
            // what the low-pass does there: delay (samples) and gain
            const float b = 1.0f - c.a;
            const float lpDelay = std::atan2(b * sw, c.a + b * vc) / w;
            const float lpGain = c.a / std::sqrt(c.a * c.a + 2.0f * b * vc);
            // a comb with positive feedback also rings at 0 Hz: a blocker far below the pitch stops that in the loop
            const float p = w * (1.0f / 50.0f), q = 1.0f - p;
            const float dcDelay = -(std::atan2(sw, vc) - std::atan2(q * sw, p + q * vc)) / w;
            const float dcGain = q * 2.0f * sh / std::sqrt(p * p + 2.0f * q * vc);

            // loop = 1 sample (read before write) + interpolated read + low-pass + blocker: together one period
            const float wantRead = std::max(2.0f, fs_ / f0 - 1.0f - lpDelay - dcDelay);
            float d = wantRead, interpGain = 1.0f;
            for (int it = 0; it < 2; ++it)
            {
                const float got = interpDelay(d, w, interpGain);
                d = std::max(1.0f, d + (wantRead - got));
            }

            // loop gain from the ring time, made up for what the filters and the interpolation take off the lowest
            // resonance. Every higher one loses more than that, so it stays below the design gain; the cap keeps the
            // loop stable near the blocker.
            float g = hold ? 1.0f : std::pow(10.0f, -3.0f / (f0 * t60));
            const float inScale = std::sqrt(std::max(0.0f, 1.0f - std::pow(10.0f, -6.0f / (f0 * t60))));
            g = std::min(g / std::max(0.5f, lpGain * dcGain * interpGain), kMaxGain);
            if (invert) g = -g;

            const float pan = stereo * kPan[k];
            float pl, pr;
            panGains(pan, pl, pr);
            const float gl = pl * tiltW[k] * norm, gr = pr * tiltW[k] * norm;
            const float inG = input * inScale;
            const float inPanL = 0.5f - 0.5f * pan;   // each comb listens where it stands

            if (first_) { c.dcA = p; c.d = d; c.g = g; c.in = inG; c.gl = gl; c.gr = gr; c.pl = inPanL; }
            const float inv = 1.0f / (float)n;
            c.dcA += aFast * (p - c.dcA);
            const float g1 = c.g + aFast * (g - c.g), in1 = c.in + aFast * (inG - c.in);
            const float gl1 = c.gl + aFast * (gl - c.gl), gr1 = c.gr + aFast * (gr - c.gr);
            const float pl1 = c.pl + aFast * (inPanL - c.pl);
            const float dd = (d - c.d) * inv, dg = (g1 - c.g) * inv, di = (in1 - c.in) * inv;
            const float dgl = (gl1 - c.gl) * inv, dgr = (gr1 - c.gr) * inv, dpl = (pl1 - c.pl) * inv;
            for (int i = 0; i < n; ++i)
            {
                c.d += dd; c.g += dg; c.in += di; c.gl += dgl; c.gr += dgr; c.pl += dpl;
                const float y = line_[k].tapCubic(c.d);
                c.lp += c.a * (y - c.lp);
                const float x = inL[i] * c.pl + inR[i] * (1.0f - c.pl);
                c.dc += c.dcA * (c.lp - c.dc);
                line_[k].write(softLimit(x * c.in + c.g * (c.lp - c.dc)));
                wetL[i] += y * c.gl;
                wetR[i] += y * c.gr;
            }
            c.d = d; c.g = g1; c.in = in1; c.gl = gl1; c.gr = gr1; c.pl = pl1;
        }

        // and nothing below the audio band leaves the plugin
        const float aHp = 1.0f - std::exp(-kTwoPi * 20.0f / fs_);
        float inPow = 0.0f, wetPow = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            hpL_ += aHp * (wetL[i] - hpL_);
            hpR_ += aHp * (wetR[i] - hpR_);
            outL[i] = wetL[i] - hpL_;
            outR[i] = wetR[i] - hpR_;
            inPow += inL[i] * inL[i] + inR[i] * inR[i];
            wetPow += outL[i] * outL[i] + outR[i] * outR[i];
        }
        govern(inPow / (float)(2 * n), wetPow / (float)(2 * n), hold, outL, outR, n);
        first_ = false;
    }

private:
    static constexpr float kMinHz = 18.0f, kMaxHz = 12000.0f, kMaxGain = 1.04f;
    static constexpr float kTrim = 0.9f, kCeil = 0.85f, kSwell = 1.25f;   // output gain of the bank; the governor's limit (power)
    static constexpr float kFan[kCombs] = { 0.0f, 1.0f, -1.0f, 0.7f, -0.7f };   // Spread: share of the cents, per comb
    static constexpr float kPan[kCombs] = { 0.0f, -0.6f, 0.6f, 0.35f, -0.35f };

    struct Comb { float oct = 0, a = 1, lp = 0, dc = 0, dcA = 0, d = 2, g = 0, in = 0, gl = 0, gr = 0, pl = 0.5f; };

    static float chordRatio(int chord, int k)
    {
        static constexpr float kSemis[kNumChords][kCombs] = {
            { 0, 0, 0, 0, 0 },     { 0, 12, 24, 36, 48 }, { 0, 7, 12, 19, 24 }, { 0, 4, 7, 12, 16 },
            { 0, 3, 7, 12, 15 },   { 0, 5, 7, 12, 17 },   { 0, 4, 7, 10, 12 },  { 0, 0, 0, 0, 0 },
            { 0, 0, 0, 0, 0 },     { 0, 1, 2, 3, 4 },     { 0, 7, 16, 26, 36 },
        };
        if (chord == 7) return (float)(k + 1);            // Harmonics 1 2 3 4 5
        if (chord == 8) return (float)(2 * k + 1);        // Odd 1 3 5 7 9
        return semiToRatio(kSemis[chord][k]);
    }

    // The level governor: a ringing comb can be far louder than what rings it (a note on the comb's pitch), so the
    // wet is turned down, never up, until it is no louder than the input over the last ~0.4 s. It only listens while
    // something is being played (not in the gaps, not under Hold): tails die away untouched.
    void govern(float in, float wet, bool hold, float* outL, float* outR, int n)
    {
        const float rate = fs_ / (float)n;
        float next = gov_;
        if (!hold)
        {
            // slow levels (input and wet, only while something plays) and a fast one of the wet, so that a sudden
            // swell is caught too; wIn_ / wFast_ make up for the windows still filling after a reset
            if (in > std::max(1e-7f, 0.02f * pIn_))
            {
                const float a = OnePole::coef(0.4f, rate);
                pIn_ += a * (in - pIn_);
                pWet_ += a * (wet - pWet_);
                wIn_ += a * (1.0f - wIn_);
            }
            const float af = OnePole::coef(0.06f, rate);
            pFast_ += af * (wet - pFast_);
            wFast_ += af * (1.0f - wFast_);
            float want = 1.0f;
            if (wIn_ > 0.0f)
            {
                const float ref = kCeil * pIn_ / wIn_, slow = pWet_ / wIn_, fast = pFast_ / wFast_ * (1.0f / kSwell);
                const float over = std::max(slow, fast);
                if (over > ref) want = std::sqrt(ref / over);
            }
            next += OnePole::coef(want < gov_ ? 0.02f : 0.4f, rate) * (want - gov_);
        }
        const float step = (next - gov_) / (float)n;
        for (int i = 0; i < n; ++i)
        {
            gov_ += step;
            outL[i] = ceiling(outL[i] * gov_);
            outR[i] = ceiling(outR[i] * gov_);
        }
        gov_ = next;
    }

    // Resonant peaks: straight below 0.6, never beyond +-0.85 (slope 1 at the knee).
    static float ceiling(float x)
    {
        const float a = std::fabs(x);
        if (a <= 0.6f) return x;
        const float t = std::min((a - 0.6f) * 2.0f, 1.0f);
        const float y = 0.6f + 0.25f * (2.0f * t - t * t);
        return x < 0.0f ? -y : y;
    }

    // What Ring::tapCubic really does at the angular frequency w: its delay in samples, and (gain) its level.
    static float interpDelay(float d, float w, float& gain)
    {
        const int i = (int)d;
        const float f = d - (float)i, f2 = f * f, f3 = f2 * f;
        const float hm = -0.5f * f3 + f2 - 0.5f * f, h0 = 1.5f * f3 - 2.5f * f2 + 1.0f;
        const float h1 = -1.5f * f3 + 2.0f * f2 + 0.5f * f, h2 = 0.5f * f3 - 0.5f * f2;
        const float c1 = std::cos(w), s1 = std::sin(w);
        const float c2 = 2.0f * c1 * c1 - 1.0f, s2 = 2.0f * s1 * c1;
        const float re = hm * c1 + h0 + h1 * c1 + h2 * c2;
        const float im = hm * s1 - h1 * s1 - h2 * s2;
        gain = std::sqrt(re * re + im * im);
        return (float)i - std::atan2(im, re) / w;
    }

    float fs_ = 44100.0f;
    Ring line_[kCombs];
    Comb comb_[kCombs];
    float hpL_ = 0.0f, hpR_ = 0.0f;
    float pIn_ = 0.0f, pWet_ = 0.0f, pFast_ = 0.0f, wIn_ = 0.0f, wFast_ = 0.0f, gov_ = 1.0f;
    bool first_ = true;
};

}  // namespace cmb

#endif  // CMB_ENGINE_H
