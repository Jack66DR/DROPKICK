#pragma once

// DROPKICK's engine. No JUCE in here, so it can be tested on its own.
//
//   DIVIDE  hears one note. A filter that follows the note feeds a pair of peak-relative comparators, and
//           every cycle they count moves a divider that runs the two subs. Octave up is a rectifier.
//   POLY    hears chords. The input is split into narrow complex bands, and each band has its phase
//           doubled, halved and quartered, so every partial moves by octaves and nothing is chopped up.
//
// The dry signal is never filtered, delayed or clipped.

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace drop
{
inline constexpr double kPi = 3.14159265358979323846;

struct Params
{
    int engine = 0;          // 0 DIVIDE, 1 POLY
    int range = 1;           // 0 BASS, 1 GUITAR, 2 SYNTH
    float grip = 0.85f, follow = 1.0f;
    float sub1 = 0.7f, shape1 = 0.25f, sub2 = 0.0f, shape2 = 0.15f, up = 0.0f;
    float tone = 900.0f, bite = 6000.0f;
    float kick = 0.3f, width = 0.0f, dry = 1.0f;
    float inDb = 0.0f, outDb = 0.0f;
    bool boot = false;
};

struct Range { float lo, hi, idle; };
inline Range rangeOf (int r)
{
    if (r == 0) return { 28.0f, 420.0f, 140.0f };
    if (r == 1) return { 70.0f, 1250.0f, 420.0f };
    return { 28.0f, 1500.0f, 420.0f };
}

//==============================================================================
struct Svf   // two-pole, safe to sweep
{
    float g = 0.1f, k = 1.4142f, a1 = 0, a2 = 0, a3 = 0, s1 = 0, s2 = 0;
    void set (float hz, float sr, float q = 0.7071f)
    {
        g = std::tan ((float) kPi * std::min (hz, sr * 0.45f) / sr);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float lp (float x) { float bp; return run (x, bp); }
    float hp (float x) { float bp; const float l = run (x, bp); return x - k * bp - l; }
    void reset() { s1 = s2 = 0; }
private:
    float run (float x, float& bp)
    {
        const float v3 = x - s2;
        bp = a1 * s1 + a2 * v3;
        const float l = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * bp - s1; s2 = 2.0f * l - s2;
        return l;
    }
};

// Rectifier and saturator, both antiderivative anti-aliased.
struct Rectifier
{
    double x1 = 0;
    float operator() (float xf)
    {
        const double x = xf, d = x - x1;
        const double y = std::abs (d) < 1.0e-6 ? std::abs (0.5 * (x + x1)) : 0.5 * (x * std::abs (x) - x1 * std::abs (x1)) / d;
        x1 = x;
        return (float) y;
    }
};
struct Saturator
{
    double x1 = 0, f1 = 0;
    static double F (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531; }
    float operator() (float xf)
    {
        const double x = xf, f = F (x), d = x - x1;
        const double y = std::abs (d) < 1.0e-5 ? std::tanh (0.5 * (x + x1)) : (f - f1) / d;
        x1 = x; f1 = f;
        return (float) y;
    }
};

struct Smooth
{
    float v = 0, t = 0, c = 0.01f;
    void prepare (float sr, float ms) { c = 1.0f - std::exp (-1.0f / (sr * ms * 0.001f)); }
    float next() { v += c * (t - v); if (std::abs (t - v) < 1.0e-6f) v = t; return v; }
    void snap (float x) { v = t = x; }
};

//==============================================================================
// Finds the note. Its window is as short as each candidate allows, so high notes are found quickly.
class PitchFinder
{
public:
    void prepare (double sampleRate)
    {
        D = std::max (1, (int) std::lround (sampleRate / 12000.0));
        fs = (float) (sampleRate / D);
        for (auto& f : aa) f.set (std::min (3600.0f, fs * 0.33f), (float) sampleRate);
        const int need = (int) (fs / 27.0f) * 3 + 64;
        size = 1; while (size < need) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        nd.assign ((size_t) (fs / 27.0f) + 8, 1.0f);
        lin.assign ((size_t) size, 0.0f);
        reset();
    }
    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        w = 0; n = 0; hop = 0; hz = 0; conf = 0; cand = 0; candCount = 0; misses = 0;
        for (auto& f : aa) f.reset();
    }
    void push (float x, Range r)
    {
        x = aa[1].lp (aa[0].lp (x));
        if (++n < D) return;
        n = 0;
        buf[(size_t) w] = x; w = (w + 1) & (size - 1);
        if (++hop >= 48) { hop = 0; analyse (r); }
    }
    float hz = 0;      // 0 when there is no note
    float conf = 0;    // 0..1

private:
    void analyse (Range r)
    {
        const int lagLo = std::max (3, (int) (fs / r.hi) - 1), lagHi = std::min ((int) nd.size() - 2, (int) (fs / r.lo) + 1);
        for (int i = 0; i < size; ++i) lin[(size_t) i] = buf[(size_t) ((w - 1 - i) & (size - 1))];   // newest first
        const float* p = lin.data();
        int found = -1;
        float best = 1.0f; int bestLag = -1;
        const int minW = (int) (fs * 0.011f);
        for (int lag = lagLo; lag <= lagHi; ++lag)
        {
            const int W = std::min (std::max (minW, (int) (1.4f * (float) lag)), size - lag - 1);
            float d = 0, e = 1.0e-9f;
            for (int i = 0; i < W; ++i)
            {
                const float a = p[i], b = p[i + lag], q = a - b;
                d += q * q; e += a * a + b * b;
            }
            nd[(size_t) lag] = e < 1.0e-6f * (float) W ? 1.0f : d / e;
            if (nd[(size_t) lag] < best) { best = nd[(size_t) lag]; bestLag = lag; }
            // the first good dip wins, once we are past the bottom of it
            if (lag > lagLo + 1 && nd[(size_t) lag - 1] < 0.06f && nd[(size_t) lag] > nd[(size_t) lag - 1]
                && nd[(size_t) lag - 2] >= nd[(size_t) lag - 1]) { found = lag - 1; break; }
            // up high the bottom of the dip falls between two lags, so work out where it would have been
            if (lag > lagLo + 1 && lag < 30)
            {
                const float u = nd[(size_t) lag - 2], v = nd[(size_t) lag - 1], z = nd[(size_t) lag], den = u - 2.0f * v + z;
                if (v < 0.22f && u >= v && z > v && den > 1.0e-6f && v - (u - z) * (u - z) / (8.0f * den) < 0.05f) { found = lag - 1; break; }
            }
        }
        if (found < 0 && best < 0.16f && bestLag > lagLo && bestLag < lagHi) found = bestLag;
        if (found < 0)
        {
            if (++misses > 6) { hz = 0; conf = 0; }
            else conf *= 0.8f;
            return;
        }
        misses = 0;
        const float a = nd[(size_t) found - 1], b = nd[(size_t) found], c = nd[(size_t) found + 1 > (size_t) lagHi ? (size_t) found : (size_t) found + 1];
        const float den = a - 2.0f * b + c;
        const float lag = (float) found + (std::abs (den) > 1.0e-9f ? std::clamp (0.5f * (a - c) / den, -0.5f, 0.5f) : 0.0f);
        const float f = fs / lag;
        // a new note has to say so twice; a bend is followed at once
        if (hz > 0 && std::abs (f / hz - 1.0f) < 0.06f) { hz += 0.6f * (f - hz); candCount = 0; }
        else if (cand > 0 && std::abs (f / cand - 1.0f) < 0.04f) { if (++candCount >= 1) { hz = f; candCount = 0; } }
        else { cand = f; candCount = 0; }
        conf = std::clamp (1.0f - b * 5.0f, 0.0f, 1.0f);
    }
    int D = 4, size = 0, w = 0, n = 0, hop = 0, candCount = 0, misses = 0;
    float fs = 12000, cand = 0;
    std::vector<float> buf, nd, lin;
    std::array<Svf, 2> aa;
};

//==============================================================================
// The note, as a phase that runs 0..4 cycles. Sub 1 reads half of it, sub 2 a quarter.
class Tracker
{
public:
    void prepare (double sampleRate) { sr = (float) sampleRate; finder.prepare (sampleRate); hpf.set (22.0f, sr); reset(); }
    void reset()
    {
        finder.reset(); hpf.reset(); for (auto& f : lpf) f.reset();
        pos = neg = 0; high = false; since = 0; phase = 0; count = 0; inc = 0; ctl = 0; fc = 200; prev = 0;
    }
    // grip: 1 holds on to the note, 0 believes every wiggle
    void run (float x, const Range& r, float grip, bool open)
    {
        finder.push (x, r);
        const bool sure = finder.hz > 0.0f;
        if (--ctl <= 0)
        {
            ctl = 16;
            const float loose = std::min (r.hi * 1.6f, 5000.0f);
            const float tight = sure ? finder.hz * 1.15f : r.idle;
            const float want = tight * std::pow (loose / tight, (1.0f - grip) * (1.0f - grip));
            fc += 0.12f * (want - fc);
            const float q = 0.7f + 1.3f * (1.0f - grip);
            for (auto& f : lpf) f.set (std::max (30.0f, fc), sr, q);
            decay = std::exp (-1.0f / (sr * (sure ? std::clamp (3.0f / finder.hz, 0.004f, 0.08f) : 0.03f)));
        }
        const float y = lpf[1].lp (lpf[0].lp (hpf.hp (x)));
        pos = std::max (y, pos * decay); neg = std::max (-y, neg * decay);
        const float hyst = 0.08f + 0.42f * grip;
        ++since;

        if (inc > 0) { phase += inc; if (phase >= 4.0f) phase -= 4.0f; }
        if (sure && grip > 0.35f) inc += 0.01f * (finder.hz / sr - inc);

        if (! open) { high = false; prev = y; return; }
        if (high) { if (y < -hyst * neg && neg > 1.0e-5f) high = false; }
        else if (y > hyst * pos && pos > 1.0e-5f)
        {
            // GRIP refuses to count again before most of a cycle has gone by
            const float guard = sure ? grip * 0.72f * sr / finder.hz : sr / (r.hi * 1.5f);
            if ((float) since >= guard) { high = true; edge (sure, grip, r); }
        }
        prev = y;
    }
    float phase = 0, inc = 0;
    PitchFinder finder;

private:
    void edge (bool sure, float grip, const Range& r)
    {
        const float measured = 1.0f / (float) std::max (1, since);
        const bool plausible = (float) since < sr / (r.lo * 0.7f);
        since = 0;
        if (grip <= 0.35f)
        {
            // a plain flip-flop: every count is taken at its word
            count = (count + 1) & 3;
            if (plausible) inc = measured;
            float err = (float) count - phase;
            err -= 4.0f * std::round (err * 0.25f);
            phase += err;
        }
        else
        {
            if (! sure && plausible) inc = inc <= 0 ? measured : inc + 0.5f * (measured - inc);
            const float err = std::round (phase) - phase;      // nudge to the nearest whole cycle
            phase += err * (sure ? 0.45f - 0.35f * grip : 0.6f);
            count = (int) std::lround (phase) & 3;
        }
        if (phase < 0) phase += 4.0f;
        if (phase >= 4.0f) phase -= 4.0f;
    }
    float sr = 48000, pos = 0, neg = 0, decay = 0.999f, fc = 200, prev = 0;
    bool high = false;
    int since = 0, count = 0, ctl = 0;
    Svf hpf; std::array<Svf, 2> lpf;
};

//==============================================================================
// Windowed-sinc decimator, for the filterbank.
class Resampler
{
public:
    void prepare (int factor)
    {
        D = factor;
        taps = 28 * D + 1;
        h.resize ((size_t) taps);
        double sum = 0;
        for (int i = 0; i < taps; ++i)
        {
            const double t = i - (taps - 1) * 0.5, fc = 0.46 / D;
            const double s = std::abs (t) < 1e-9 ? 2 * fc : std::sin (2 * kPi * fc * t) / (kPi * t);
            const double a = 2 * kPi * i / (taps - 1);
            const double win = 0.42 - 0.5 * std::cos (a) + 0.08 * std::cos (2 * a);
            h[(size_t) i] = (float) (s * win); sum += s * win;
        }
        for (auto& v : h) v /= (float) sum;
        z.assign ((size_t) taps * 2, 0.0f); w = 0;
    }
    void reset() { std::fill (z.begin(), z.end(), 0.0f); w = 0; }
    void push (float x) { w = (w == 0 ? taps : w) - 1; z[(size_t) w] = z[(size_t) (w + taps)] = x; }
    float down() const { float s = 0; for (int i = 0; i < taps; ++i) s += h[(size_t) i] * z[(size_t) (w + i)]; return s; }
private:
    int D = 2, taps = 0, w = 0;
    std::vector<float> h, z;
};

class PolyBank
{
public:
    static constexpr int N = 96;
    void prepare (double sampleRate)
    {
        D = std::max (1, (int) std::lround (sampleRate / 24000.0));
        fs = sampleRate / D;
        in.prepare (D); outSub1.prepare (D); outSub2.prepare (D); outUp.prepare (D);
        const double lo = 30.0, hi = 5000.0;
        double theta = 0, prevW = 0, prevB = 0;
        for (int k = 0; k < N; ++k)
        {
            const double f = lo * std::pow (hi / lo, (double) k / (N - 1));
            const double om = 2 * kPi * f / fs, B = 2 * kPi * (6.0 + 0.045 * f) / fs, r = std::exp (-B);
            // Bands are lined up at the crest of their responses. Without this, neighbours that share a
            // partial arrive with phases that cancel once they are doubled.
            if (k > 0) theta -= (om - prevW) * 2.0 * 2.0 / (B + prevB);
            prevW = om; prevB = B;
            ar[k] = (float) (r * std::cos (om)); ai[k] = (float) (r * std::sin (om));
            const double g = 2.0 * (1 - r) * (1 - r);
            br[k] = (float) (g * std::cos (theta)); bi[k] = (float) (g * std::sin (theta));
            freq[k] = f; dbl[k] = B; th[k] = theta; rad[k] = r;
        }
        for (int k = 0; k < N; ++k)
        {
            wUp[k] = weight (k, 2.0); w1[k] = weight (k, 0.5); w2[k] = weight (k, 0.25);
        }
        reset();
    }
    void reset()
    {
        in.reset(); outSub1.reset(); outSub2.reset(); outUp.reset();
        for (int k = 0; k < N; ++k) { y1r[k]=y1i[k]=y2r[k]=y2i[k]=0; ps[k]=0; turn[k]=0; fade[k]=1; todo[k]=0; cr[k]=1; ci[k]=0; }
        age = 0; tick = 0; seed = 1;
    }
    void run (float x, float grip, float& s1, float& s2, float& u)
    {
        in.push (x);
        if (++age >= D) { age = 0; step (in.down(), grip); }
        s1 = outSub1.up (age); s2 = outSub2.up (age); u = outUp.up (age);
    }

private:
    void response (int k, double w, double& re, double& im) const
    {
        const double dr = 1 - rad[k] * std::cos (2 * kPi * freq[k] / fs - w), di = -rad[k] * std::sin (2 * kPi * freq[k] / fs - w);
        const double m = 1.0 / (dr * dr + di * di), hr = dr * m, hi = -di * m;
        const double qr = hr * hr - hi * hi, qi = 2 * hr * hi, g = (1 - rad[k]) * (1 - rad[k]);
        re = g * (qr * std::cos (th[k]) - qi * std::sin (th[k]));
        im = g * (qr * std::sin (th[k]) + qi * std::cos (th[k]));
    }
    // how loud a tone on band k comes back when the phase is multiplied by p
    float weight (int k, double p) const
    {
        const double w = 2 * kPi * freq[k] / fs;
        double cR, cI; response (k, w, cR, cI);
        const double a0 = std::atan2 (cI, cR);
        double sr = 0, si = 0;
        for (int j = std::max (0, k - 24); j < std::min (N, k + 25); ++j)
        {
            double r, i; response (j, w, r, i);
            double a = std::atan2 (i, r) - a0;
            a -= 2 * kPi * std::round (a / (2 * kPi));
            const double m = std::sqrt (r * r + i * i);
            sr += m * std::cos (a * p); si += m * std::sin (a * p);
        }
        return (float) (1.0 / std::max (0.2, std::sqrt (sr * sr + si * si)));
    }

    void step (float x, float grip)
    {
        x += 1.0e-15f;
        for (int k = 0; k < N; ++k)
        {
            const float ar1 = ar[k] * y1r[k] - ai[k] * y1i[k] + br[k] * x, ai1 = ar[k] * y1i[k] + ai[k] * y1r[k] + bi[k] * x;
            const float ar2 = ar[k] * y2r[k] - ai[k] * y2i[k] + ar1, ai2 = ar[k] * y2i[k] + ai[k] * y2r[k] + ai1;
            y1r[k] = ar1; y1i[k] = ai1; y2r[k] = ar2; y2i[k] = ai2;
            m[k] = std::sqrt (ar2 * ar2 + ai2 * ai2) + 1.0e-20f;
            c[k] = ar2 / m[k]; s[k] = ai2 / m[k];
        }
        // count turns, so that halving the phase stays continuous
        // (a loose grip drops one now and then, up to 15 a second in every band)
        const float loose = std::max (0.0f, (0.8f - grip) / 0.8f), slip = 15.0f * loose * loose;
        for (int k = 0; k < N; ++k)
        {
            if (c[k] < 0.0f && ps[k] * s[k] < 0.0f)
                if (! (slip > 0.0f && rnd() * (float) freq[k] < slip))
                    turn[k] = (turn[k] + (s[k] < 0.0f ? 1 : 3)) & 3;
            ps[k] = s[k];
        }
        float o1 = 0, o2 = 0, ou = 0;
        for (int k = 0; k < N; ++k)
        {
            const float hc = std::sqrt (std::max (0.0f, 0.5f + 0.5f * c[k]));                          // half phase, 0..1
            const float qc = std::sqrt (0.5f + 0.5f * hc);
            const float qs = std::copysign (std::sqrt (std::max (0.0f, 0.5f - 0.5f * hc)), s[k]);
            static constexpr float tc[4] = { 1, 0, -1, 0 }, ts[4] = { 0, 1, 0, -1 };
            const int t = turn[k];
            const float a = m[k] * fade[k];
            q4c[k] = qc * tc[t] - qs * ts[t]; q4s[k] = qc * ts[t] + qs * tc[t];
            o1 += w1[k] * a * ((t & 1) ? -hc : hc);
            o2 += w2[k] * a * q4c[k];
            ou += wUp[k] * m[k] * (c[k] * c[k] - s[k] * s[k]);
        }
        if (++tick >= 8) { tick = 0; agree(); }
        outSub1.push (o1); outSub2.push (o2); outUp.push (ou);
    }

    // Halving a phase leaves a choice of answers. Bands that share a partial must pick the same one,
    // so each band climbs to the peak it is sitting on and follows that. Peaks answer to nobody, which
    // is what keeps the notes of a chord apart.
    void agree()
    {
        for (int k = 0; k < N; ++k)
        {
            int d = k;
            for (int step = 0; step < 6; ++step)
            {
                const float up = d < N - 1 ? m[d + 1] : 0.0f, dn = d > 0 ? m[d - 1] : 0.0f;
                if (up <= m[d] && dn <= m[d]) break;
                d += up > dn ? 1 : -1;
            }
            if (todo[k] != 0)
            {
                fade[k] -= 0.12f;
                if (fade[k] <= 0) { fade[k] = 0; turn[k] = (turn[k] + todo[k]) & 3; todo[k] = 0; cr[k] = 1; ci[k] = 0; }
                continue;
            }
            fade[k] = std::min (1.0f, fade[k] + 0.12f);
            if (d == k) { cr[k] = 1; ci[k] = 0; continue; }
            const float re = q4c[d] * q4c[k] + q4s[d] * q4s[k], im = q4s[d] * q4c[k] - q4c[d] * q4s[k];
            cr[k] += 0.05f * (re - cr[k]); ci[k] += 0.05f * (im - ci[k]);
            if (cr[k] < 0.55f)
            {
                int n = 0;
                if (std::abs (ci[k]) > std::abs (cr[k]) && std::abs (ci[k]) > 0.6f) n = ci[k] > 0 ? 1 : 3;
                else if (cr[k] < -0.6f) n = 2;
                todo[k] = n;
            }
        }
    }
    float rnd() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.0f; }

    int D = 2, age = 0, tick = 0;
    double fs = 24000;
    uint32_t seed = 1;
    struct Feed   // one stored sample per tick, read between ticks
    {
        void prepare (int factor)
        {
            D = factor; per = 28; taps = per * D + 1;
            h.resize ((size_t) taps);
            double sum = 0;
            for (int i = 0; i < taps; ++i)
            {
                const double t = i - (taps - 1) * 0.5, fc = 0.46 / D;
                const double sn = std::abs (t) < 1e-9 ? 2 * fc : std::sin (2 * kPi * fc * t) / (kPi * t);
                const double a = 2 * kPi * i / (taps - 1);
                h[(size_t) i] = (float) (sn * (0.42 - 0.5 * std::cos (a) + 0.08 * std::cos (2 * a))); sum += h[(size_t) i];
            }
            for (auto& v : h) v *= (float) (D / sum);
            z.assign ((size_t) (per + 1) * 2, 0.0f); w = 0;
        }
        void reset() { std::fill (z.begin(), z.end(), 0.0f); w = 0; }
        void push (float x) { const int n = per + 1; w = (w == 0 ? n : w) - 1; z[(size_t) w] = z[(size_t) (w + n)] = x; }
        float up (int offset) const
        {
            float s = 0;
            for (int i = offset, j = 0; i < taps; i += D, ++j) s += h[(size_t) i] * z[(size_t) (w + j)];
            return s;
        }
        int D = 2, per = 28, taps = 0, w = 0;
        std::vector<float> h, z;
    };
    Resampler in;
    Feed outSub1, outSub2, outUp;
    float ar[N], ai[N], br[N], bi[N], y1r[N], y1i[N], y2r[N], y2i[N], m[N] {}, c[N] {}, s[N] {}, ps[N];
    float q4c[N] {}, q4s[N] {}, w1[N], w2[N], wUp[N], fade[N], cr[N], ci[N];
    int turn[N], todo[N];
    double freq[N], dbl[N], th[N], rad[N];
};

//==============================================================================
struct Scope   // four cycles of the note and what was made from it, handed over whole
{
    static constexpr int kPoints = 256;
    std::array<std::array<float, kPoints>, 4> wave {};   // note, sub 1, sub 2, up
    std::atomic<bool> ready { false };
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        tracker.prepare (sampleRate); poly.prepare (sampleRate);
        for (Smooth* s : { &gIn, &gOut, &gDry, &g1, &g2, &gu, &sh1, &sh2, &kick, &width, &engineMix, &follow, &grip }) s->prepare (sr, 15.0f);
        boot.prepare (sr, 8.0f);
        for (auto& f : subLow) f.set (18.0f, sr);
        upLow.set (90.0f, sr);
        sideHp.set (300.0f, sr);
        dcC = std::exp (-2.0f * (float) kPi * 15.0f / sr);
        envA = 1.0f - std::exp (-1.0f / (sr * 0.0015f)); envR = std::exp (-1.0f / (sr * 0.11f)); envS = 1.0f - std::exp (-1.0f / (sr * 0.003f));
        compA = 1.0f - std::exp (-1.0f / (sr * 0.012f)); compR = 1.0f - std::exp (-1.0f / (sr * 0.13f));
        gateUp = 1.0f - std::exp (-1.0f / (sr * 0.002f)); gateDown = 1.0f - std::exp (-1.0f / (sr * 0.025f));
        side.assign ((size_t) (sr * 0.013f) + 4, 0.0f);
        ringStep = std::max (1, (int) std::lround (sampleRate / 48000.0));
        for (auto& r : ring) r.assign (kRing, 0.0f);
        reset();
    }
    void reset()
    {
        tracker.reset(); poly.reset(); polyLive = false;
        for (auto& f : subLow) f.reset();
        for (auto& f : subTone) f.reset();
        upLow.reset(); upTone.reset(); upPre.reset(); sideHp.reset(); rect = {}; satSub = {}; satUp = {}; shapeA = {}; shapeB = {};
        env = envSm = gate = comp = 0; open = false; dcx = dcy = 0; ctl = 0; first = true; sideW = 0;
        std::fill (side.begin(), side.end(), 0.0f);
        lastPhase = 0; ringW = 0; sinceShot = 0; ringN = 0;
    }
    void process (float* l, float* r, int n, const Params& p)
    {
        targets (p);
        const Range rg = rangeOf (p.range);
        for (int i = 0; i < n; ++i) one (l[i], r[i], p, rg);
        uiHz.store (tracker.finder.hz); uiConf.store (tracker.finder.conf); uiOpen.store (open);
        uiEnv.store (envSm); uiSquash.store (squash);
    }

    Scope scope;
    std::atomic<float> uiHz { 0 }, uiConf { 0 }, uiEnv { 0 }, uiSquash { 0 };
    std::atomic<bool> uiOpen { false };

private:
    static float db (float d) { return std::pow (10.0f, d * 0.05f); }
    static float level (float v) { return 1.5f * std::pow (v, 1.5f); }
    static float blep (float t, float dt)
    {
        if (dt <= 0) return 0;
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0;
    }
    // round to rude
    static float voice (float ph, float dt, float shape)
    {
        ph -= std::floor (ph);
        const float sine = std::sin (2.0f * (float) kPi * ph);
        float h = ph + 0.5f; h -= std::floor (h);
        const float sq = (ph < 0.5f ? 1.0f : -1.0f) + blep (ph, dt) - blep (h, dt);
        return sine + shape * (0.8f * sq - sine);
    }
    void targets (const Params& p)
    {
        gIn.t = db (p.inDb); gOut.t = db (p.outDb); gDry.t = p.dry;
        g1.t = level (p.sub1); g2.t = level (p.sub2); gu.t = level (p.up);
        sh1.t = p.shape1; sh2.t = p.shape2; kick.t = p.kick; width.t = p.width;
        follow.t = p.follow; grip.t = p.grip; engineMix.t = p.engine == 1 ? 1.0f : 0.0f;
        boot.t = p.boot ? 1.0f : 0.0f;
        if (first)
        {
            for (Smooth* s : { &gIn, &gOut, &gDry, &g1, &g2, &gu, &sh1, &sh2, &kick, &width, &engineMix, &follow, &grip, &boot }) s->snap (s->t);
            first = false; toneNow = p.tone; biteNow = p.bite;
        }
    }

    void one (float& l, float& r, const Params& p, const Range& rg)
    {
        const float gi = gIn.next(), b = boot.next();
        const float inL = l * gi, inR = r * gi, x = 0.5f * (inL + inR);
        const float gp = grip.next();

        // how hard are you playing, and are you playing at all
        const float ax = std::abs (x);
        env = ax > env ? env + envA * (ax - env) : env * envR;
        envSm += envS * (env - envSm);
        if (open) { if (envSm < 0.0009f) open = false; } else if (env > 0.0022f) open = true;
        gate += (open ? gateUp : gateDown) * ((open ? 1.0f : 0.0f) - gate);

        tracker.run (x, rg, gp, open);

        if (--ctl <= 0)
        {
            ctl = 16;
            toneNow += 0.05f * (p.tone - toneNow); biteNow += 0.05f * (p.bite - biteNow);
            const float t = toneNow * std::pow (3000.0f / toneNow, b * (toneNow < 3000.0f ? 0.6f : 0.0f));
            for (auto& f : subTone) f.set (t, sr);
            upTone.set (biteNow, sr);
            const float hz = tracker.finder.hz > 0 ? tracker.finder.hz : rg.idle;
            const float tight = hz * 1.6f;
            upPre.set (tight * std::pow (std::max (1.0f, 9000.0f / tight), 1.0f - gp), sr);
        }

        // FOLLOW: the octaves swell and fade with you, or sit at one level until you stop
        const float fo = follow.next(), e = std::max (envSm, 1.0e-4f);
        const float lift = std::pow (0.35f / e, 1.0f - fo);
        const float s1 = sh1.next(), s2 = sh2.next(), em = engineMix.next();

        float d1 = 0, d2 = 0, du = 0;
        if (em < 1.0f)
        {
            const float amp = e * lift;
            const float ph = tracker.phase, dt = tracker.inc;
            d1 = amp * voice (ph * 0.5f, dt * 0.5f, s1);
            d2 = amp * voice (ph * 0.25f, dt * 0.25f, s2);
            if (dt <= 0) d1 = d2 = 0;
            du = 2.2f * lift * upLow.hp (rect (upPre.lp (x)));
            const float k = 1.0f - em; d1 *= k; d2 *= k; du *= k;
        }
        if (em > 0.0f)
        {
            if (! polyLive) { poly.reset(); polyLive = true; }
            float a, c, u;
            poly.run (x, gp, a, c, u);
            a = bruise (shapeA, a * lift, s1, e * lift); c = bruise (shapeB, c * lift, s2, e * lift);
            d1 += em * a; d2 += em * c; du += em * u * lift;
        }
        else polyLive = false;

        // BOOT: dry gone, both subs in, everything kicked
        const float a1 = g1.next(), a2 = g2.next();
        d1 *= gate * (a1 + b * (std::max (a1, 1.2f) - a1));
        d2 *= gate * (a2 + b * (std::max (a2, 1.0f) - a2));
        du *= gate * gu.next();
        const float kc = kick.next(), k = kc + b * (std::max (kc, 0.85f) - kc);

        float sub = subTone[1].lp (subTone[0].lp (subLow[0].hp (d1 + d2)));
        float up = upTone.lp (du);

        // KICK: drive, then a squeeze slow enough to let the front of the note through. Lows and highs
        // are driven apart, so the sub does not chew up the octave above.
        if (k > 0.0005f)
        {
            const float g = 1.0f + 17.0f * k * k, norm = 0.4f / std::tanh (0.4f * g), wet = std::min (1.0f, k * 6.0f);
            const float bias = 0.22f * k;
            const float rest = std::tanh (bias);
            float ds = norm * (satSub (g * sub + bias) - rest), dq = norm * (satUp (g * up + bias) - rest);
            if (sub == 0.0f) ds = 0.0f;      // silence in, silence out, to the last bit
            if (up == 0.0f) dq = 0.0f;
            sub += wet * (ds - sub); up += wet * (dq - up);
            const float lvl = std::max (std::abs (sub), std::abs (up));
            comp += (lvl > comp ? compA : compR) * (lvl - comp);
            const float over = std::max (0.0f, 20.0f * std::log10 (std::max (comp, 1.0e-5f) / 0.12f));
            squash = -over * 0.75f * k;
            const float c = db (squash + 7.0f * k);
            sub *= c; up *= c;
        }
        else squash = 0;
        const float dcIn = sub; dcy = dcIn - dcx + dcC * dcy; dcx = dcIn; sub = dcy;

        // WIDTH moves only the octave up, as pure side signal: it vanishes in mono and the lows stay put
        float sd = 0;
        {
            const int len = (int) side.size();
            side[(size_t) sideW] = up; sideW = (sideW + 1) % len;
            sd = width.next() * sideHp.hp (side[(size_t) sideW]);
        }
        const float dry = gDry.next() * (1.0f - b), go = gOut.next();
        l = go * (inL * dry + sub + up + sd);
        r = go * (inR * dry + sub + up - sd);

        shot (x, d1, d2, up);
    }

    // SHAPE in POLY: the same round to rude, by leaning on the wave
    static float bruise (Saturator& s, float x, float shape, float ref)
    {
        const float g = 1.0f + 9.0f * shape, rr = std::max (ref, 0.004f);
        const float y = s (g * x / rr) * rr;
        return x + std::min (1.0f, shape * 4.0f) * (y * (1.0f - 0.2f * shape) - x);
    }

    void shot (float x, float a, float c, float u)
    {
        if (++ringN >= ringStep)
        {
            ringN = 0;
            ring[0][(size_t) ringW] = x; ring[1][(size_t) ringW] = a; ring[2][(size_t) ringW] = c; ring[3][(size_t) ringW] = u;
            ringW = (ringW + 1) & (kRing - 1);
            ++sinceShot;
        }
        const bool wrapped = tracker.phase < lastPhase - 2.0f;
        lastPhase = tracker.phase;
        const bool sure = tracker.finder.hz > 0;
        if (! scope.ready.load (std::memory_order_acquire) && ((wrapped && sure && sinceShot > 1200) || sinceShot > 8000))
        {
            const float len = sure ? std::min ((float) kRing - 8.0f, 4.0f * sr / (float) ringStep / tracker.finder.hz) : 2400.0f;
            for (size_t w = 0; w < 4; ++w)
                for (int i = 0; i < Scope::kPoints; ++i)
                {
                    const float back = len * (1.0f - (float) i / (float) (Scope::kPoints - 1)) + 1.0f;
                    scope.wave[w][(size_t) i] = ring[w][(size_t) ((ringW - 1 - (int) back) & (kRing - 1))];
                }
            sinceShot = 0;
            scope.ready.store (true, std::memory_order_release);
        }
    }

    static constexpr int kRing = 8192;
    float sr = 48000;
    Tracker tracker; PolyBank poly;
    Smooth gIn, gOut, gDry, g1, g2, gu, sh1, sh2, kick, width, engineMix, follow, grip, boot;
    std::array<Svf, 1> subLow; std::array<Svf, 2> subTone;
    Svf upLow, upTone, upPre, sideHp;
    Rectifier rect; Saturator satSub, satUp, shapeA, shapeB;
    std::vector<float> side; int sideW = 0;
    std::array<std::vector<float>, 4> ring; int ringW = 0, ringN = 0, ringStep = 1, sinceShot = 0;
    float env = 0, envSm = 0, gate = 0, comp = 0, squash = 0, dcx = 0, dcy = 0, dcC = 0.999f;
    float envA = 0, envR = 0, envS = 0, compA = 0, compR = 0, gateUp = 0, gateDown = 0, toneNow = 900, biteNow = 6000, lastPhase = 0;
    int ctl = 0; bool open = false, first = true, polyLive = false;
};
}
