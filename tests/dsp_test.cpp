// Combz DSP tests: the combs measured on the engine, then the Lab set's common tests on the real plugin.
// Build and run: python tools/run_tests.py
#include "../src/Combz.cpp"
#include "gc_stress.h"
#include "lab_test.h"

#include <chrono>

using cmb::Engine;

namespace {

struct Run
{
    Engine e;
    float v[Engine::kNum];
    std::vector<float> oL, oR;
    Run() { for (int i = 0; i < Engine::kNum; ++i) v[i] = Engine::kDesc[i].def; e.prepare(48000.0f); }
    template <class F> void go(int frames, F in)
    {
        float iL[lab::kChunk], iR[lab::kChunk], wL[lab::kChunk], wR[lab::kChunk];
        for (int pos = 0; pos < frames; pos += lab::kChunk)
        {
            const int n = std::min(lab::kChunk, frames - pos);
            for (int i = 0; i < n; ++i) iL[i] = iR[i] = in((int)oL.size() + i);
            e.process(v, iL, iR, wL, wR, n);
            oL.insert(oL.end(), wL, wL + n); oR.insert(oR.end(), wR, wR + n);
        }
    }
};

float impulse(int i) { return i == 0 ? 0.5f : 0.0f; }
float silence(int) { return 0.0f; }

// Level of one frequency in a Hann-windowed stretch (a single DFT bin).
double toneAt(const std::vector<float>& a, size_t from, size_t len, double hz)
{
    double re = 0.0, im = 0.0;
    for (size_t i = 0; i < len; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos(6.283185307179586 * (double)i / (double)len);
        const double ph = 6.283185307179586 * hz * (double)i / 48000.0;
        re += w * a[from + i] * std::cos(ph);
        im += w * a[from + i] * std::sin(ph);
    }
    return std::sqrt(re * re + im * im) / (double)len;
}

// The strongest frequency within +-60 cents of `ref`, in cents from it.
double centsFrom(const std::vector<float>& a, size_t from, size_t len, double ref)
{
    double best = 0.0, bestCents = 0.0;
    for (double c = -60.0; c <= 60.0; c += 0.25)
    {
        const double m = toneAt(a, from, len, ref * std::pow(2.0, c / 1200.0));
        if (m > best) { best = m; bestCents = c; }
    }
    return bestCents;
}

void oneComb(Run& r, float pitch, float resonance)
{
    r.v[Engine::kPadX] = pitch; r.v[cmb::kResonance] = resonance;
    r.v[cmb::kChord] = 0; r.v[cmb::kSpread] = 0; r.v[cmb::kStereo] = 0;
}

}  // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    using namespace cmb;
    // tuning: an impulse through Unison rings at the pitch within 3 cents, also inverted (an octave down)
    for (int invert = 0; invert < 2; ++invert)
        for (float hz : { 55.0f, 220.0f, 1000.0f, 3520.0f })
        {
            Run r;
            oneComb(r, hz, 85);
            r.v[kInvert] = (float)invert; r.v[kDamp] = 16000;
            r.go(48000, impulse);
            const double want = invert ? hz * 0.5 : hz;
            const double cents = centsFrom(r.oL, 2400, 19200, want);
            LAB_CHECK(std::fabs(cents) < 3.0, "tuning %.0f Hz%s: %+.2f cents", (double)hz, invert ? " inverted" : "", cents);
            std::printf("  tuning %5.0f Hz%s: %+.2f cents from %.1f Hz\n", (double)hz, invert ? " inverted" : "         ", cents, want);
            if (invert)
            {
                const double low = toneAt(r.oL, 2400, 19200, want), at = toneAt(r.oL, 2400, 19200, hz);
                LAB_CHECK(low > 10.0 * at, "Invert %.0f Hz: still rings at the pitch itself", (double)hz);
            }
        }
    // the chord: every comb of Major is where it should be
    {
        Run r;
        r.v[kPitch] = 220; r.v[kChord] = 3; r.v[kSpread] = 0; r.v[kResonance] = 85;
        r.go(48000, impulse);
        for (float st : { 0.0f, 4.0f, 7.0f, 12.0f, 16.0f })
        {
            const double want = 220.0 * std::pow(2.0, st / 12.0);
            const double cents = centsFrom(r.oL, 2400, 38400, want);
            LAB_CHECK(std::fabs(cents) < 3.0, "Major +%.0f st: %+.2f cents", (double)st, cents);
        }
    }
    // ring time: the fundamental's decay against the design
    for (float res : { 50.0f, 75.0f })
        for (float hz : { 220.0f, 1000.0f })
        {
            Run r;
            oneComb(r, hz, res);
            const double design = Engine::ringTime(res);
            r.go((int)(48000 * (design * 0.7 + 0.2)), impulse);
            const size_t len = (size_t)(48000 * std::min(0.2, design * 0.2));
            const size_t a = (size_t)(48000 * design * 0.1), b = (size_t)(48000 * design * 0.55);
            const double drop = 20.0 * std::log10(toneAt(r.oL, a, len, hz) / toneAt(r.oL, b, len, hz));
            const double t60 = 60.0 * (double)(b - a) / 48000.0 / drop;
            LAB_CHECK(std::fabs(t60 / design - 1.0) < 0.25, "ring time res %.0f, %.0f Hz: %.2f s, design %.2f s", (double)res, (double)hz, t60, design);
            std::printf("  ring time Resonance %.0f %%, %4.0f Hz: %.2f s (design %.2f s)\n", (double)res, (double)hz, t60, design);
        }
    // Hold: rings on after 30 s, stays put; without Hold the same chord has died
    for (int hold = 0; hold < 2; ++hold)
    {
        Run r;
        r.go(48000, [](int i) { return i < 24000 ? 0.5f * (float)std::sin(6.283185307 * 220.0 * i / 48000.0) : 0.0f; });
        r.v[kHold] = (float)hold;
        r.go(48000 * 30, [](int i) { return i < 96000 ? 0.0f : i % 100 < 50 ? 0.5f : -0.5f; });   // input shut while held
        Run q;
        q.go(48000, [](int i) { return i < 24000 ? 0.5f * (float)std::sin(6.283185307 * 220.0 * i / 48000.0) : 0.0f; });
        q.v[kHold] = (float)hold;
        q.go(48000 * 30, silence);
        const double tail = lab::test::rmsDb(q.oL, q.oL.size() - 48000);
        const float pk = std::max(lab::test::peakOf(q.oL), lab::test::peakOf(q.oR));
        LAB_CHECK(hold ? tail > -40.0 : tail < -90.0, "Hold %s: tail %.1f dB after 30 s", hold ? "on" : "off", tail);
        LAB_CHECK(!hold || pk < 1.5f, "Hold: peak %.2f", (double)pk);
        if (hold)
        {
            double worst = 0.0;
            for (size_t i = r.oL.size() - 48000; i < r.oL.size(); ++i) worst = std::max(worst, (double)std::fabs(r.oL[i] - q.oL[i]));
            LAB_CHECK(worst < 1e-4, "Hold: the input still gets in (%.4f)", worst);
        }
        std::printf("  Hold %s: after 30 s %.1f dB, peak %.2f\n", hold ? "on " : "off", tail, (double)pk);
    }
    // Hold keeps a high chord too
    {
        Run r;
        oneComb(r, 3520.0f, 70);
        r.go(4800, [](int i) { return i < 2400 ? 0.5f * (float)std::sin(6.283185307 * 3520.0 * i / 48000.0) : 0.0f; });
        r.v[kHold] = 1;
        r.go(48000 * 30, silence);
        const double early = lab::test::rmsDb(std::vector<float>(r.oL.begin() + 48000, r.oL.begin() + 96000), 0);
        const double late = lab::test::rmsDb(r.oL, r.oL.size() - 48000);
        LAB_CHECK(late > early - 6.0 && late < early + 3.0, "Hold at 3520 Hz: %.1f dB then %.1f dB", early, late);
        std::printf("  Hold 3520 Hz: %.1f dB after 1 s, %.1f dB after 30 s\n", early, late);
    }
    // worst case: full resonance, +12 dB, a full-scale square at the root for 20 s; then Hold on top
    for (int invert = 0; invert < 2; ++invert)
    {
        Run r;
        r.v[kResonance] = 100; r.v[kInput] = 12; r.v[kChord] = 0; r.v[kSpread] = 0; r.v[kInvert] = (float)invert;
        const int period = invert ? 436 : 218;
        auto square = [period](int i) { return (i % period) < period / 2 ? 1.0f : -1.0f; };
        r.go(48000 * 20, square);
        r.v[kHold] = 1;
        r.go(48000 * 5, square);
        const float pk = std::max(lab::test::peakOf(r.oL), lab::test::peakOf(r.oR));
        LAB_CHECK(std::isfinite(pk) && pk < 6.0f, "runaway%s: peak %.2f", invert ? " inverted" : "", (double)pk);
        std::printf("  full resonance, full-scale input%s: peak %.2f\n", invert ? ", inverted" : "", (double)pk);
    }
    {   // jumping controls, Slide 0: stays finite and bounded
        Run r;
        lab::Rng rng;
        for (int step = 0; step < 400; ++step)
        {
            for (int i = 0; i < Engine::kNum; ++i) r.v[i] = lab::toPlain(Engine::kDesc[i], rng.f());
            r.v[kSlide] = step % 2 ? 0.0f : r.v[kSlide];
            r.go(480, [](int i) { return 0.5f * (float)std::sin(0.05 * i); });
        }
        const float pk = std::max(lab::test::peakOf(r.oL), lab::test::peakOf(r.oR));
        LAB_CHECK(std::isfinite(pk) && pk < 6.0f, "random jumps: peak %.2f", (double)pk);
        std::printf("  400 random jumps of every control: peak %.2f\n", (double)pk);
    }
    {   // speed on this computer
        Run r;
        r.v[kResonance] = 100;
        const auto t0 = std::chrono::steady_clock::now();
        r.go(48000 * 20, [](int i) { return 0.5f * (float)std::sin(0.03 * i); });
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  engine: %.2f %% of one core on this computer\n", s / 20.0 * 100.0);
    }
    return lab::test::common<Engine>() ? 1 : 0;
}
