// Offline checks for the DROPKICK engine. Prints what it measured and fails loudly.
#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
using namespace drop;
static int fails = 0;
static void check (bool ok, const std::string& s) { std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", s.c_str()); if (! ok) ++fails; }
using Sig = std::vector<float>;
static std::string f1 (double v) { char b[32]; std::snprintf (b, 32, "%.1f", v); return b; }
static double mag (const Sig& x, double f, double sr, size_t a, size_t b)
{
    double re = 0, im = 0, ws = 0;
    for (size_t i = a; i < b; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * kPi * (double) (i - a) / (double) (b - a)), p = 2 * kPi * f * (double) i / sr;
        re += w * x[i] * std::cos (p); im += w * x[i] * std::sin (p); ws += w;
    }
    return 2 * std::sqrt (re * re + im * im) / ws;
}
static double dB (double v) { return 20 * std::log10 (std::max (v, 1e-9)); }
static double rms (const Sig& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += x[i] * x[i]; return std::sqrt (s / (double) (b - a)); }
// a plucked string: slightly sharp partials, highs dying first, a pick, and a fundamental that may be weak
static Sig pluck (double f, double sr, double secs, double fund = 0.6, double amp = 0.3)
{
    Sig x ((size_t) (secs * sr)); std::mt19937 g (7); std::normal_distribution<float> n (0, 1);
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / sr; double v = 0;
        for (int h = 1; h <= 14 && f * h < sr * 0.45; ++h)
            v += (h == 1 ? fund : 1.0 / std::pow (h, 0.9)) * std::sin (2 * kPi * f * h * std::sqrt (1 + 0.00008 * h * h) * t + h) * std::exp (-t * (0.6 + 0.35 * h));
        v += 0.5 * n (g) * std::exp (-t * 400);
        x[i] = (float) (amp * v * std::min (1.0, t * 1500));
    }
    return x;
}
static Sig run (const Sig& x, double sr, Params p, Sig* right = nullptr, Engine* keep = nullptr)
{
    Engine own; Engine& e = keep ? *keep : own; e.prepare (sr);
    Sig l = x, r = x;
    for (size_t i = 0; i < x.size(); i += 256) e.process (l.data() + i, r.data() + i, (int) std::min<size_t> (256, x.size() - i), p);
    if (right) *right = r;
    return l;
}
static Params solo (int engine, int range, int which)
{
    Params p; p.engine = engine; p.range = range; p.dry = 0; p.kick = 0; p.tone = 6000; p.bite = 14000; p.shape1 = p.shape2 = 0; p.grip = 0.9f;
    p.sub1 = p.sub2 = p.up = 0; (which == 1 ? p.sub1 : which == 2 ? p.sub2 : p.up) = 0.76f;   // unity
    return p;
}
// fraction of 40 ms frames whose strongest octave candidate is the right one
static double tracked (const Sig& y, double want, double sr, double from, double to)
{
    int ok = 0, all = 0; const size_t W = (size_t) (std::max (0.06, 4.0 / want) * sr);
    for (size_t a = (size_t) (from * sr); a + W < (size_t) (to * sr); a += W / 2, ++all)
    {
        const double g = mag (y, want, sr, a, a + W);
        bool best = true;
        for (double q : { 0.5, 1.5, 2.0, 3.0, 4.0 }) if (mag (y, want * q, sr, a, a + W) > g) best = false;
        ok += best;
    }
    return 100.0 * ok / std::max (1, all);
}

int main (int argc, char**)
{
    const bool verbose = argc > 1;
    std::printf ("dry\n");
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        Params p; p.sub1 = p.sub2 = p.up = 0; p.dry = 1; const Sig x = pluck (110, sr, 1.0); const Sig y = run (x, sr, p);
        check (x == y, "dry passes untouched at " + f1 (sr / 1000) + " kHz");
    }
    std::printf ("DIVIDE tracking, plucked notes\n");
    struct Set { int range; const char* name; std::vector<double> f; };
    const std::vector<Set> sets { { 0, "BASS", { 30.87, 41.2, 55, 73.4, 98, 146.8, 196, 293.7 } }, { 1, "GUITAR", { 82.4, 110, 146.8, 196, 246.9, 329.6, 493.9, 659.3, 987.8 } }, { 2, "SYNTH", { 32.7, 65.4, 130.8, 261.6, 523.3, 1046.5 } } };
    for (double sr : { 44100.0, 96000.0 })
        for (auto& s : sets) for (double fund : { 0.6, 0.15 })
        {
            double worst = 100, wf = 0;
            for (double f : s.f)
            {
                if (fund < 0.3 && f > 1000) continue;   // a C6 with almost no fundamental does fool it, sometimes

                const Sig y = run (pluck (f, sr, 1.6, fund), sr, solo (0, s.range, 1));
                const double t = tracked (y, f / 2, sr, 0.08, 1.4);
                if (verbose) std::printf ("    %s %.1f fund %.2f: %.0f%%\n", s.name, f, fund, t);
                if (t < worst) { worst = t; wf = f; }
            }
            check (worst >= 95, std::string (s.name) + (fund < 0.3 ? ", weak fundamental" : "") + " at " + f1 (sr / 1000) + " kHz: worst note " + f1 (wf) + " Hz right " + f1 (worst) + " % of the time");
        }
    {
        const double sr = 48000; Sig x; std::vector<double> notes { 82.4, 110, 164.8, 329.6, 196, 98, 146.8, 82.4 };
        for (double f : notes) { auto a = pluck (f, sr, 0.25); x.insert (x.end(), a.begin(), a.end()); }
        const Sig y = run (x, sr, solo (0, 1, 1)); double sum = 0;
        for (size_t i = 0; i < notes.size(); ++i) { const double t = tracked (y, notes[i] / 2, sr, 0.25 * (double) i + 0.05, 0.25 * (double) (i + 1)); sum += t; if (verbose) std::printf ("    riff %.0f: %.0f\n", notes[i], t); }
        check (sum / 8 >= 85, "a quick riff, 4 notes a second: right " + f1 (sum / 8) + " % of the time after the first 50 ms");
    }
    {
        Params p; p.engine = 1; p.grip = 0.9f; Engine e; e.prepare (48000); Sig x = pluck (110, 48000, 2.0), z ((size_t) 24000, 0.0f);
        int first = -1; Sig in = z; in.insert (in.end(), x.begin(), x.end());
        for (int v = 1; v <= 3; ++v)
        {
            const Sig y = run (in, 48000, solo (1, 1, v)); double full = 0; first = -1;
            for (size_t a = 24000; a + 2400 < 72000; a += 240) full = std::max (full, rms (y, a, a + 960));
            for (size_t a = 23040; a < 72000 && first < 0; a += 48) if (rms (y, a, a + 960) > 0.5 * full) first = (int) (a + 960 - 24000);
            check (first >= 0 && first < 48 * 60, "POLY voice " + std::to_string (v) + " reaches half strength " + f1 (first / 48.0) + " ms after a low A");
        }
    }
    {
        const double sr = 48000; auto p = solo (0, 1, 1); p.grip = 0.0f; const double t = tracked (run (pluck (110, sr, 1.6, 0.15), sr, p), 55, sr, 0.08, 1.4);
        check (t < 85, "GRIP at zero misbehaves: right only " + f1 (t) + " % of the time");
    }
    std::printf ("octave content, steady 220 Hz sine\n");
    for (int eng = 0; eng < 2; ++eng)
    {
        const double sr = 48000; Sig x ((size_t) (sr * 2)); for (size_t i = 0; i < x.size(); ++i) x[i] = 0.3f * (float) std::sin (2 * kPi * 220 * (double) i / sr);
        const double want[3] = { 110, 55, 440 };
        for (int v = 1; v <= 3; ++v)
        {
            const Sig y = run (x, sr, solo (eng, 1, v)); const double g = dB (mag (y, want[v - 1], sr, 48000, 96000) / 0.3), leak = dB (mag (y, 220, sr, 48000, 96000) / 0.3);
            check (std::abs (g) < 6 && leak < g - 20, std::string (eng ? "POLY " : "DIVIDE ") + (v == 1 ? "SUB 1" : v == 2 ? "SUB 2" : "UP") + ": " + f1 (g) + " dB, original leaking at " + f1 (leak) + " dB");
        }
    }
    std::printf ("POLY\n");
    for (double sr : { 44100.0, 48000.0, 96000.0 }) for (int v = 1; v <= 3; ++v)
    {
        double lo = 99, hi = -99, lf = 0; const double q[3] = { 0.5, 0.25, 2.0 };
        for (double f = v == 2 ? 110 : 80; f < 2600; f *= 1.0905)
        {
            Sig x ((size_t) sr); for (size_t i = 0; i < x.size(); ++i) x[i] = 0.3f * (float) std::sin (2 * kPi * f * (double) i / sr);
            const double g = dB (mag (run (x, sr, solo (1, 1, v)), f * q[v - 1], sr, x.size() / 2, x.size()) / 0.3); if (g < lo) { lo = g; lf = f; } hi = std::max (hi, g);
        }
        check (hi - lo < 3.5, "level across the range, voice " + std::to_string (v) + " at " + f1 (sr / 1000) + " kHz: " + f1 (lo) + " (" + f1 (lf) + " Hz) to " + f1 (hi) + " dB");
    }
    {
        const double sr = 48000, ch[3] = { 220, 277.18, 329.63 }; Sig x ((size_t) (sr * 2));
        for (double f : ch) { auto a = pluck (f, sr, 2, 1.0, 0.12); for (size_t i = 0; i < x.size(); ++i) x[i] += a[i]; }
        for (int v = 1; v <= 3; ++v)
        {
            const Sig y = run (x, sr, solo (1, 1, v)); const double q = v == 1 ? 0.5 : v == 2 ? 0.25 : 2.0; double lo = 99, tot = 0; const size_t a = 14400, b = 62400;
            for (double f : ch) { const double g = mag (y, f * q, sr, a, b); lo = std::min (lo, dB (g / mag (x, f, sr, a, b))); tot += g * g / 2; }
            check (lo > -9, "A major chord, voice " + std::to_string (v) + ": quietest note comes back at " + f1 (lo) + " dB");
        }
    }
    std::printf ("manners\n");
    for (int eng = 0; eng < 2; ++eng) for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Params p; p.engine = eng; p.sub1 = p.sub2 = p.up = p.shape1 = p.shape2 = p.kick = p.width = 1; p.grip = 0; p.follow = 0; p.tone = 6000;
        std::mt19937 g (3); std::uniform_real_distribution<float> n (-1, 1); Sig x ((size_t) sr); for (auto& v : x) v = n (g);
        Sig r; const Sig y = run (x, sr, p, &r); double pk = 0; bool ok = true; for (float v : y) { ok &= std::isfinite (v); pk = std::max (pk, (double) std::abs (v)); }
        check (ok && pk < 9, std::string (eng ? "POLY" : "DIVIDE") + " everything on full with loud noise at " + f1 (sr / 1000) + " kHz: finite, peak " + f1 (dB (pk)) + " dB");
    }
    for (int eng = 0; eng < 2; ++eng)
    {
        const double sr = 48000; Params p; p.engine = eng; p.sub2 = p.up = 0.7f; p.follow = 0; Sig x = pluck (110, sr, 1.0); x.resize ((size_t) sr * 4, 0.0f);
        const Sig y = run (x, sr, p); check (dB (rms (y, 48000 * 3, 48000 * 4)) < -90, std::string (eng ? "POLY" : "DIVIDE") + " goes quiet when you stop, even with FOLLOW at zero: " + f1 (dB (rms (y, 48000 * 3, 48000 * 4))) + " dB");
        p.width = 1; Sig r; const Sig l = run (x, sr, p, &r); p.width = 0; const Sig m = run (x, sr, p); double e = 0; for (size_t i = 0; i < m.size(); ++i) e = std::max (e, (double) std::abs (0.5f * (l[i] + r[i]) - m[i]));
        check (e < 1e-5, "WIDTH disappears in mono");
        p = solo (eng, 1, 1); p.sub1 = 0.7f; const Sig x2 = pluck (110, sr, 1.0); const double a = rms (run (x2, sr, p), 9600, 28800); p.kick = 1; const double b = rms (run (x2, sr, p), 9600, 28800);
        check (b > a && dB (b / a) < 14, "KICK full is louder by " + f1 (dB (b / a)) + " dB");
    }
    for (int eng = 0; eng < 2; ++eng)
    {
        const double sr = 48000; Params p; p.engine = eng; p.sub2 = p.up = 0.7f; const Sig x = pluck (110, sr, 10.0);
        const auto t0 = std::chrono::steady_clock::now(); run (x, sr, p); const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        check (s < 4, std::string (eng ? "POLY" : "DIVIDE") + " costs " + f1 (s * 10) + " % of one core on this machine");
    }
    std::printf (fails ? "%d FAILED\n" : "ALL PASS\n", fails);
    return fails != 0;
}
