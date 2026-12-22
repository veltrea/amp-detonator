// EpBoost.h - the Eb booster of Detonator: the EP boost of AMP Brown Hot Rod (from Obsidian Stack, made
// lighter there on 2026-12-17), copied here on 2026-12-22. Copyright (c) 2026 veltrea. MIT License.
//
// A circuit model of the Xotic EP Booster, the one-knob pedal made after the preamp of the
// Echoplex EP-3 tape delay. Component values: three published traces that agree (see Obsidian Stack's
// research/SOURCES.md). The same circuit is in its spice/ep-boost.cir; the two were compared with
// ngspice (its README.md). "Xotic" and "Echoplex" are names of their owners; not connected with them.
//
//   in -> 47n -> 33k / 1M -> JFET (2N5457) gate; drain 8k2 to +8.4 V; source 4k7, bypassed by
//   10 uF in series with the GAIN pot (10k reverse log) -> 10 uF, 1k + 15k (Bright shorts the
//   15k), 3n3 to ground: the treble cut -> emitter follower (10k) -> 10 uF -> out
//
// What bends the sound: the JFET's square law (mostly 2nd harmonic), the JFET running into its
// triode region, and the follower cutting off at the bottom of its swing. Assumed: the transistor
// models (typical 2N5457 and BC849C values) and the pot taper.
//
// Runs at twice the sample rate (process one sample at that rate). Volts in, volts out. The JFET
// current is solved with Newton steps (about two a sample); capacitors use the trapezoidal rule.
// The parts of the networks that change only with the knobs are worked out when a knob moves, not on
// every sample (2026-12-17: 15-20 % less time; the output differs from before by 90 dB below its peak,
// rounding only).

#ifndef DETONATOR_EP_BOOST_H
#define DETONATOR_EP_BOOST_H

#include <algorithm>
#include <array>
#include <cmath>

namespace detonator {

class EpBoost
{
public:
    void prepare(double rate)   // the oversampled rate
    {
        t_ = (float)(1.0 / rate);
        // Follower: emitter voltage for each base voltage. The 10k goes to ground and the output
        // capacitor (charged to the resting voltage) feeds the 47k || 1M load.
        for (int i = 0; i < kN; ++i)
        {
            const double vb = kLo + (kHi - kLo) * i / (kN - 1);
            double lo = -0.5, hi = kVa;
            for (int k = 0; k < 50; ++k)
            {
                const double ve = 0.5 * (lo + hi);
                const double out = ve / 10000.0 + (ve - kVe0) / 45000.0;
                const double in = 1.8e-14 * std::exp(std::min((vb - ve) / 0.02585, 60.0));
                (in > out ? lo : hi) = ve;
            }
            follower_[(size_t)i] = (float)(0.5 * (lo + hi) - kVe0);
        }
        rc3_ = 0.5f * t_ / 47e-9f;
        inv3_ = 1.0f / (rc3_ + 33000.0f + 1e6f);
        inv3b_ = 1.0f / (rc3_ + 33000.0f);
        rc6_ = 0.5f * t_ / 10e-6f;
        g5_ = 2.0f * 3.3e-9f / t_;
        invGb_ = 1.0f / (g5_ + 1.0f / 1e6f);
        set(gain_, bright_ ? 1.0f : 0.0f);
        rg_ = tRg_; rt_ = tRt_;
        networks();
        smooth_ = (float)(1.0 - std::exp(-1.0 / (0.02 * rate)));
        reset();
    }

    void reset()   // at its resting voltages
    {
        vIn_ = 0.0f; iIn_ = 0.0f;
        id_ = kId0; vs6_ = kVs0; i6_ = 0.0f;
        v4_ = kVd0 - kVb0; i4_ = 0.0f;
        vb_ = kVb0; i5_ = 0.0f; vsNow_ = kVs0;
    }

    // gain01: the one knob (0..1). bright01: Detonator's Tone knob in place of the Bright switch:
    // 0 = Bright off (1k + 15k into the 3n3), 1 = Bright on (the 15k shorted, 1k), and in between the
    // resistance moves evenly on a log scale (a pot in place of the switch; not on the real pedal).
    void set(float gain01, float bright01)   // per block
    {
        gain_ = gain01; bright_ = bright01 >= 0.5f;
        tRg_ = 10000.0f * (std::pow(81.0f, 1.0f - gain01) - 1.0f) / 80.0f + 1.0f;
        const float b = std::min(std::max(bright01, 0.0f), 1.0f);
        tRt_ = 16000.0f * std::pow(1000.0f / 16000.0f, b);
    }

    float process(float x)
    {
        if (rg_ != tRg_ || rt_ != tRt_)       // a knob is moving: follow it, and work out the networks again
        {
            rg_ += smooth_ * (tRg_ - rg_);
            rt_ += smooth_ * (tRt_ - rt_);
            if (std::fabs(tRg_ - rg_) < 1e-4f * tRg_) rg_ = tRg_;
            if (std::fabs(tRt_ - rt_) < 1e-4f * tRt_) rt_ = tRt_;
            networks();
        }

        // Gate: 47n coupling, 33k into 1M. Capacitor voltage vIn_.
        const float rc3 = rc3_;
        const float iin = (x - vIn_ - rc3 * iIn_) * inv3_;
        const float vgOpen = 1e6f * iin;
        // The gate conducts above about 0.55 V over the source: the 33k then holds it there.
        const float vsLast = vsNow_;
        const float lim = vsLast + 0.55f;
        const float vg = vgOpen > lim ? lim + (vgOpen - lim) * 0.02f : vgOpen;
        const float iin2 = vgOpen > lim ? (x - vIn_ - rc3 * iIn_ - vg) * inv3b_ : iin;
        vIn_ += rc3 * (iin2 + iIn_);
        iIn_ = iin2;

        // Source network: 4k7 || (10 uF + GAIN). Seen from the source: es + id * rs.
        const float rc6 = rc6_;
        const float e6 = vs6_ + rc6 * i6_;
        const float g6 = g6_, rs = rs_;
        const float es = rsG6_ * e6;

        // Drain network: 8k2 to the supply, and 10 uF + 1k (+ 15k) into 3n3 || 1M (to the bias).
        const float rc4 = rc6;
        const float e4 = v4_ + rc4 * i4_;
        const float g5 = g5_;                            // 3n3 companion
        const float i5h = g5 * vb_ + i5_;
        const float eb = (i5h + kVb0 / 1e6f) * invGb_;   // base node, unloaded
        const float g4 = g4_, rd = rd_;
        const float ed = edK_ + rdG4_ * (e4 + eb);

        // JFET: id = f(vg - vs, vd - vs), vs = es + id rs, vd = ed - id rd.
        float id = id_;
        for (int k = 0; k < 4; ++k)
        {
            const float vs = es + id * rs;
            const float vov = vg - vs - kVto;
            const float vds = ed - id * rd - vs;
            float f, dg, dd;
            if (vov <= 0.0f || vds <= 0.0f) { f = 0.0f; dg = 1e-6f; dd = 1e-6f; if (vds <= 0.0f && vov > 0.0f) { dd = 2.0f * kBeta * vov; f = dd * vds; dg = 0.0f; } }
            else if (vds >= vov) { const float l = 1.0f + kLambda * vds; f = kBeta * vov * vov * l; dg = 2.0f * kBeta * vov * l; dd = kBeta * vov * vov * kLambda; }
            else { const float l = 1.0f + kLambda * vds; f = kBeta * vds * (2.0f * vov - vds) * l; dg = 2.0f * kBeta * vds * l; dd = 2.0f * kBeta * (vov - vds) * l; }
            const float step = (id - f) / (1.0f + dg * rs + dd * (rd + rs));
            id -= step;
            if (std::fabs(step) < 1e-8f) break;
        }
        id = std::min(std::max(id, 0.0f), 0.01f);
        id_ = id;
        const float vs = es + id * rs, vd = ed - id * rd;
        vsNow_ = vs;

        const float i6 = (vs - e6) * g6;
        vs6_ += rc6 * (i6 + i6_); i6_ = i6;
        const float i4 = (vd - e4 - eb) * g4;
        v4_ += rc4 * (i4 + i4_); i4_ = i4;
        const float vb = eb + i4 * invGb_;
        i5_ = g5 * vb - i5h; vb_ = vb;

        // Follower.
        const float p = std::min(std::max((vb - (float)kLo) * ((kN - 1) / (float)(kHi - kLo)), 0.0f), (float)kN - 1.001f);
        const int i = (int)p;
        return follower_[(size_t)i] + (p - (float)i) * (follower_[(size_t)i + 1] - follower_[(size_t)i]);
    }

private:
    // The parts of the networks that change only with the knobs (and the rate).
    void networks()
    {
        const float g8 = 1.0f / 4700.0f;
        g6_ = 1.0f / (rc6_ + rg_);
        rs_ = 1.0f / (g8 + g6_);
        rsG6_ = rs_ * g6_;
        g4_ = 1.0f / (rc6_ + rt_ + invGb_);
        const float g2 = 1.0f / 8200.0f;
        rd_ = 1.0f / (g2 + g4_);
        edK_ = rd_ * g2 * (float)kVa;
        rdG4_ = rd_ * g4_;
    }

    // Resting voltages (ngspice operating point of spice/ep-boost.cir).
    static constexpr double kVa = 8.3686, kVe0 = 3.0344, kLo = -4.0, kHi = 9.0;
    static constexpr float kVd0 = 6.7102f, kVs0 = 0.95058f, kVb0 = 3.6417f, kId0 = 2.0225e-4f;
    static constexpr float kVto = -1.372f, kBeta = 1.125e-3f, kLambda = 2.3e-3f;   // 2N5457, typical
    static constexpr int kN = 1025;

    std::array<float, kN> follower_{};
    float t_ = 1.0f / 96000.0f, gain_ = 0.5f, rg_ = 1.0f, tRg_ = 1.0f, rt_ = 16000.0f, tRt_ = 16000.0f;
    float smooth_ = 0.001f;
    float rc3_ = 0, inv3_ = 0, inv3b_ = 0, rc6_ = 0, g5_ = 0, invGb_ = 0;
    float g6_ = 0, rs_ = 0, rsG6_ = 0, g4_ = 0, rd_ = 0, edK_ = 0, rdG4_ = 0;
    bool bright_ = false;
    float vIn_ = 0, iIn_ = 0, id_ = 0, vs6_ = 0, i6_ = 0, v4_ = 0, i4_ = 0, vb_ = 0, i5_ = 0, vsNow_ = kVs0;
};

// 2x oversampling for the Eb booster, with one halfband FIR (Blackman-windowed sinc, 31 taps).
// Copied from Neural Capture (which copied it from Obsidian Stack).
struct EpOversampler2x
{
    static constexpr int kTaps = 31;
    std::array<float, kTaps> h{};
    std::array<float, kTaps> upHist{}, downHist{};
    int upPos = 0, downPos = 0;
    EpOversampler2x()
    {
        const double pi = 3.14159265358979323846;
        const int mid = kTaps / 2;
        double sum = 0.0;
        for (int i = 0; i < kTaps; ++i)
        {
            const int n = i - mid;
            const double sinc = n == 0 ? 0.5 : std::sin(pi * n * 0.5) / (pi * n);
            const double w = 0.42 - 0.5 * std::cos(2 * pi * i / (kTaps - 1)) + 0.08 * std::cos(4 * pi * i / (kTaps - 1));
            h[(size_t)i] = (float)(sinc * w);
            sum += sinc * w;
        }
        for (float& v : h) v = (float)(v / sum);
    }
    static float run(const std::array<float, kTaps>& h, std::array<float, kTaps>& hist, int& pos, float x)
    {
        hist[(size_t)pos] = x;
        float acc = 0.0f;
        int idx = pos;
        for (int i = 0; i < kTaps; ++i) { acc += h[(size_t)i] * hist[(size_t)idx]; idx = idx == 0 ? kTaps - 1 : idx - 1; }
        pos = pos + 1 == kTaps ? 0 : pos + 1;
        return acc;
    }
    void up(float x, float out[2]) { out[0] = 2.0f * run(h, upHist, upPos, x); out[1] = 2.0f * run(h, upHist, upPos, 0.0f); }
    float down(const float in[2]) { run(h, downHist, downPos, in[0]); return run(h, downHist, downPos, in[1]); }
    void reset() { upHist.fill(0); downHist.fill(0); upPos = downPos = 0; }
};

} // namespace detonator

#endif
