// RatDSP.h - the RAT type of Acid Line's pedal section, one channel.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 veltrea
//
// Computed from the circuit of the ProCo RAT (the original; the gain stage, the clipping and
// the filter are the same in the RAT2). The component values are the ones on which all six
// schematics agree (ElectroSmash, GGG Rodent, PedalPCB Muroidea, Aion Helios, Tonepad La Rata,
// Meiser): see 調査-RATの回路.md. No code was taken from anywhere. The helpers (fastExp, the
// filters, the oversampling and the diode solver) are copied from Mustard Dist's MustardDSP.h;
// the gain stage is written here for the RAT's feedback network.
//
// Voltages: AC around the 4.5 V bias, in volts.
//
//   x -> input: 22nF into the 1M bias resistor (7.2 Hz high-pass). The 1k and 1nF in front
//        (160 kHz) are left out.
//     -> [4x oversampled from here]
//        -> LM308 non-inverting stage. Feedback from the output to (-): the Distortion pot
//           (100k, audio taper) with 100pF across it. From (-) to ground: 47 ohm + 2.2uF and
//           560 ohm + 4.7uF. Gain up to about 2300 (67 dB) above a few hundred hertz.
//           The op-amp is an integrator with a 1 MHz gain-bandwidth (30 pF compensation), its
//           output can change by at most 0.3 V/us (the LM308's slow slew rate, which rounds
//           the edges of loud high notes), and it stops at +-3.5 V (assumed).
//        -> 4.7uF and 1k into two 1N914 diodes to ground (hard clipping). The filter loads this
//           node: 1.5k + the Filter pot (100k, audio taper) into 3.3nF to ground.
//           Turning the RAT's Filter up darkens the sound; here Tone 10 is the brightest
//           (pot at 0) and Tone 0 the darkest (pot at 100k), like the other pedals.
//        -> 4x down-sampling
//     -> the JFET output buffer (unity) and the output capacitors: a 5 Hz high-pass.
//
// Assumed (not on the schematics): the output limits (+-3.5 V), the 1N914 model (IS 2.52 nA,
// N 1.752, the usual SPICE values), and that the op-amp is a plain integrator (no second pole).
// Solved with the backward Euler rule at 4x the host rate.

#ifndef ACIDLINE_RAT_DSP_H
#define ACIDLINE_RAT_DSP_H

#include <cmath>
#include <cstdint>

namespace ratdist {

typedef double real;

constexpr double kPi = 3.14159265358979323846;
constexpr int kOver = 4;
constexpr int kSec = 4;   // biquad sections in each resampling filter

inline double fastExp(double x)
{
    if (x > 80.0) x = 80.0;
    if (x < -80.0) x = -80.0;
    const double t = x * 1.4426950408889634;
    const double fi = std::floor(t);
    const double l = 0.6931471805599453 * (t - fi);
    const double p = 1.0 + l * (1.0 + l * (0.5 + l * (1.0 / 6.0 + l * (1.0 / 24.0
                     + l * (1.0 / 120.0 + l * (1.0 / 720.0 + l * (1.0 / 5040.0)))))));
    union { double d; int64_t n; } u;
    u.n = (int64_t)((int)fi + 1023) << 52;
    return p * u.d;
}

inline real flush(real v) { return std::fabs(v) < 1e-20 ? 0.0 : v; }

struct Biquad
{
    real b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    real process(real x)
    {
        const real y = b0 * x + z1;
        z1 = flush(b1 * x - a1 * y + z2);
        z2 = flush(b2 * x - a2 * y);
        return y;
    }
    void reset() { z1 = z2 = 0; }
    void setLowpass(double hz, double q, double fs)
    {
        const double w = 2.0 * kPi * hz / fs;
        const double c = std::cos(w), alpha = std::sin(w) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = (1.0 - c) * 0.5 / a0;
        b1 = (1.0 - c) / a0;
        b2 = b0;
        a1 = -2.0 * c / a0;
        a2 = (1.0 - alpha) / a0;
    }
};

// First order: (n0 + n1 s) / (d0 + d1 s), bilinear transform.
struct FirstOrder
{
    real b0 = 1, b1 = 0, a1 = 0, x1 = 0, y1 = 0;
    void setAnalog(double n0, double n1, double d0, double d1, double fs)
    {
        const double k = 2.0 * fs, a0 = d0 + d1 * k;
        b0 = (n0 + n1 * k) / a0;
        b1 = (n0 - n1 * k) / a0;
        a1 = (d0 - d1 * k) / a0;
    }
    real process(real x)
    {
        const real y = flush(b0 * x + b1 * x1 - a1 * y1);
        x1 = x;
        y1 = y;
        return y;
    }
    void reset() { x1 = y1 = 0; }
};

namespace c {
// input
constexpr double Cin = 22e-9, Rbias = 1e6;
// gain stage
constexpr double Rdist = 100e3, Cf = 100e-12;
constexpr double R1 = 47.0, C1 = 2.2e-6, R2 = 560.0, C2 = 4.7e-6;
constexpr double Gbw = 1e6;          // Hz, LM308 with 30 pF compensation
constexpr double Slew = 0.3e6;       // V/s (0.3 V/us)
constexpr double Rail = 3.5;         // V, either side of the bias (assumed)
// clipper and filter
constexpr double Cc = 4.7e-6, Rc = 1e3;
constexpr double Rfil = 1.5e3, Pfil = 100e3, Cfil = 3.3e-9;
constexpr double Is = 2.52e-9, nVt = 1.752 * 0.025852;   // 1N914 (assumed SPICE model)
}

// Audio-taper pot: 15 % of the resistance at the middle of the travel.
inline double audioTaper(double t)
{
    constexpr double b = 32.11;
    return (std::pow(b, t) - 1.0) / (b - 1.0);
}

class Channel
{
public:
    void prepare(double fs)
    {
        fs_ = fs;
        const double fo = kOver * fs;
        h_ = 1.0 / fo;
        inHp_.setAnalog(0.0, c::Cin * c::Rbias, 1.0, c::Cin * c::Rbias, fs);
        // 4.7uF into the 1k (and the diodes): 34 Hz while the diodes are off
        ccHp_.setAnalog(0.0, c::Cc * c::Rc, 1.0, c::Cc * c::Rc, fo);
        outHp_.setAnalog(0.0, 0.0318, 1.0, 0.0318, fs);
        const double fc = 0.40 * fs;
        static const double q[kSec] = {0.50979558, 0.60134489, 0.89997622, 2.56291545};
        for (int i = 0; i < kSec; ++i)
        {
            up_[i].setLowpass(fc, q[i], fo);
            down_[i].setLowpass(fc, q[i], fo);
        }
        a1_ = h_ / (c::R1 * c::C1);
        a2_ = h_ / (c::R2 * c::C2);
        g1_ = 1.0 / (c::R1 * (1.0 + a1_));
        g2_ = 1.0 / (c::R2 * (1.0 + a2_));
        gc_ = c::Cf / h_;
        w_ = h_ * 2.0 * kPi * c::Gbw;
        setDist(dist_);
        setTone(tone_);
        reset();
    }

    void reset()
    {
        inHp_.reset(); ccHp_.reset(); outHp_.reset();
        for (int i = 0; i < kSec; ++i) { up_[i].reset(); down_[i].reset(); }
        vo_ = vc1_ = vc2_ = vf_ = vcap_ = 0;
        u_ = uPrev_ = 0;
    }

    // Distortion knob 0..1: the 100k audio-taper pot in the feedback.
    void setDist(double t)
    {
        dist_ = t < 0 ? 0 : (t > 1 ? 1 : t);
        const double rf = c::Rdist * audioTaper(dist_) + 50.0;   // 50 ohm: the pot's end
        gf_ = 1.0 / rf;
    }

    // Tone 0..1, 1 = brightest (the RAT's Filter pot at 0).
    void setTone(double t)
    {
        tone_ = t < 0 ? 0 : (t > 1 ? 1 : t);
        const double r = c::Rfil + c::Pfil * audioTaper(1.0 - tone_);
        b_ = h_ / (r * c::Cfil);
        gl_ = 1.0 / (r * (1.0 + b_));
        // diode node: (1/Rc + gl) vd + 2 Is sinh(vd/nVt) = va/Rc + gl vcap
        const double cs = 1.0 / c::Rc + gl_;
        dk_ = 2.0 * c::Is / (cs * c::nVt);
        dIn_ = (1.0 / c::Rc) / (cs * c::nVt);
        dCap_ = gl_ / (cs * c::nVt);
    }

    // One sample at the host rate, in volts.
    real process(real x)
    {
        const real vp = inHp_.process(x);
        real y = 0;
        for (int k = 0; k < kOver; ++k)
        {
            real s = k == 0 ? (real)kOver * vp : 0.0;
            for (int i = 0; i < kSec; ++i) s = up_[i].process(s);
            real v = step(s);
            for (int i = 0; i < kSec; ++i) v = down_[i].process(v);
            y = v;
        }
        return outHp_.process(y);
    }

private:
    real step(real vp)
    {
        // Gain stage, backward Euler. KCL at (-):
        //   G vo - T vn = R,  G = gf + gc,  T = G + g1 + g2,
        //   R = gc vf' - g1 vc1 - g2 vc2   (vf' = last vo - vn across the 100pF)
        // and the op-amp: vo = vo' + W (vp - vn).
        const real G = gf_ + gc_, T = G + g1_ + g2_;
        const real R = gc_ * vf_ - g1_ * vc1_ - g2_ * vc2_;
        real vo = (R + T * vp + T * vo_ / w_) / (G + T / w_);
        const real maxStep = c::Slew * h_;
        if (vo - vo_ > maxStep) vo = vo_ + maxStep;
        else if (vo - vo_ < -maxStep) vo = vo_ - maxStep;
        if (vo > c::Rail) vo = c::Rail;
        else if (vo < -c::Rail) vo = -c::Rail;
        const real vn = (G * vo - R) / T;
        vc1_ = flush((vc1_ + a1_ * vn) / (1.0 + a1_));
        vc2_ = flush((vc2_ + a2_ * vn) / (1.0 + a2_));
        vf_ = vo - vn;
        vo_ = vo;

        // Clipper and filter.
        const real vd = diode(ccHp_.process(vo));
        vcap_ = flush((vcap_ + b_ * vd) / (1.0 + b_));
        return vcap_;
    }

    // u + k sinh(u) = r, u = vd / nVt (the diodes are a matched pair).
    real diode(real va)
    {
        const real r = dIn_ * va + dCap_ * vcap_;
        real lo = r < 0 ? r : 0, hi = r < 0 ? 0 : r;
        real w = 2 * u_ - uPrev_;
        if (w < lo || w > hi) w = u_;
        if (w < lo || w > hi) w = 0.5 * (lo + hi);
        for (int it = 0; it < 30; ++it)
        {
            const real ex = fastExp(w), iex = 1 / ex;
            const real g = w + dk_ * 0.5 * (ex - iex) - r;
            if (g > 0) hi = w; else lo = w;
            const real st = g / (1 + dk_ * 0.5 * (ex + iex));
            if (std::fabs(st) < 1e-6) { w -= st; break; }
            real nw = w - st;
            if (nw <= lo || nw >= hi) nw = 0.5 * (lo + hi);
            w = nw;
        }
        uPrev_ = u_;
        u_ = w;
        return u_ * c::nVt;
    }

    double fs_ = 44100, h_ = 1.0 / 176400, dist_ = 0.5, tone_ = 0.5;
    FirstOrder inHp_, ccHp_, outHp_;
    Biquad up_[kSec], down_[kSec];
    real a1_ = 0, a2_ = 0, g1_ = 0, g2_ = 0, gc_ = 0, gf_ = 0, w_ = 1;
    real b_ = 0, gl_ = 0, dk_ = 0, dIn_ = 0, dCap_ = 0;
    real vo_ = 0, vc1_ = 0, vc2_ = 0, vf_ = 0, vcap_ = 0, u_ = 0, uPrev_ = 0;
};

} // namespace ratdist

#endif
