// DistPlus.h - the Distortion+ type of Acid Line's pedal section.
//
// Copied unchanged from Mustard Dist (src/MustardDSP.h, version 1.2.0, MIT, veltrea). Each
// plugin keeps its own copy: no shared code.
//
// MustardDSP.h - the sound engine of Mustard Dist, one channel.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 veltrea
//
// No dependency on the MPC SDK. The engine is the same as Neo Classical Drive's
// (a DOD 250 type pedal), with the component values of the MXR Distortion+,
// read from the schematic published by R. de Haggart ("Understanding And
// Designing Guitar Effects Pedals", mxrDistortionPlus.html). The equations
// are derived here; no code was taken from anywhere. Voltages are AC,
// around the 4.5 V bias: 1.0 digital = 3.76 V at the input (fitted), 1 V
// at the output.
//
//   x -> input high-pass: C2 0.01uF, R5 10k into R4 1M (16 Hz)
//     -> [4x oversampled from here]
//        -> op-amp stage (741): non-inverting, feedback R8 1M,
//           to ground R6 4.7k + Distortion R7 (1M, reverse log) + C4
//           (0.047uF in the schematic, 0.027uF fitted). No capacitor across
//           R8 (the original has none). The op-amp is a single-pole amplifier
//           (A0 200000, 207 kHz fitted) whose output stops at +2.4 V / -4.2 V.
//        -> C6 1uF (16 Hz high-pass), R9 10k into two germanium diodes
//           (1N270, unmatched) to ground, C7 0.001uF and the 10k Output pot.
//        -> 4x down-sampling
//
// The 1N270 values (IS 1 uA, N 1.5: about 0.27 V at 1 mA) are assumed:
// typical germanium figures, not measured. Values marked (fitted) were
// fitted to NAM captures of real pedals (see README). The 1 nF C3 at the input and
// the diodes' series resistance are left out.

#ifndef MUSTARD_DSP_H
#define MUSTARD_DSP_H

#include <cmath>
#include <cstdint>

namespace mustarddist {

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
constexpr double C2 = 0.01e-6, R5 = 10e3, R4 = 1e6;
constexpr double R6 = 4.7e3, R7 = 1e6, C4 = 0.027e-6,   // C4 (fitted; schematic 0.047uF)
                  R8 = 1e6, C5 = 0.0;
constexpr double A0 = 2e5, Ft = 2.07e5;   // Ft (fitted; a 741 is 1 MHz)
// The op-amp's output stops sooner on the positive side than on the negative
// side (the bias is not centred in the 741's swing). (fitted)
constexpr double RailPos = 2.4, RailNeg = 4.2;
// The two diodes are not matched: one passes more current than the other at
// the same voltage (germanium diodes vary widely). (fitted)
constexpr double DiodeA = 1.2, DiodeB = 0.85;
// Volts per digital unit at the input: 1.0 digital = InScale volts. (fitted)
// The output stays 1 V = 1.0 digital: the diodes hold it below about 0.4 V.
constexpr double InScale = 3.76;
constexpr double C6 = 1e-6, R9 = 10e3, C7 = 0.001e-6, R10 = 10e3;
constexpr double Is = 1e-6, nVt = 1.5 * 0.025852;   // 1N270 germanium (assumed)
}

// Audio-taper pot: 15 % of the resistance at the middle of the travel.
inline double audioTaper(double t)
{
    constexpr double b = 32.11;
    return (std::pow(b, t) - 1.0) / (b - 1.0);
}

// R7 for the Gain knob 0..1 (fitted): the resistance in circuit at knob
// 0, 1, ... 10, found from the NAM captures' small-signal gain. The real
// pot's curve is steeper in the first half than a plain reverse-log curve.
inline double gainResistor(double t)
{
    static const double k[11] = {1000e3, 899e3, 591e3, 318e3, 102e3, 76.9e3,
                                 60.2e3, 43.6e3, 22.8e3, 8.1e3, 3.9e3};
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    const double x = t * 10.0;
    int i = (int)x;
    if (i > 9) i = 9;
    const double f = x - i;
    return std::exp(std::log(k[i]) * (1.0 - f) + std::log(k[i + 1]) * f);
}

class Channel
{
public:
    void prepare(double fs)
    {
        fs_ = fs;
        const double fo = kOver * fs;
        h_ = 1.0 / fo;
        // v+ / vin = s C2 R4 / (1 + s C2 (R4 + R5))
        inHp_.setAnalog(0.0, c::C2 * c::R4, 1.0, c::C2 * (c::R4 + c::R5), fs);
        // C6 into R9 and what follows: about 10k while the diodes are off
        c6Hp_.setAnalog(0.0, c::C6 * c::R9, 1.0, c::C6 * c::R9, fo);
        // The next device's input capacitor (5 Hz): removes the small DC the
        // unmatched diodes leave at the output.
        outHp_.setAnalog(0.0, 0.0318, 1.0, 0.0318, fs);
        // 8th-order Butterworth around the oversampled part, so the harmonics
        // just above half the host rate do not fold back loudly.
        const double fc = 0.40 * fs;
        static const double q[kSec] = {0.50979558, 0.60134489, 0.89997622, 2.56291545};
        for (int i = 0; i < kSec; ++i)
        {
            up_[i].setLowpass(fc, q[i], fo);
            down_[i].setLowpass(fc, q[i], fo);
        }
        // diode stage: (C7/h + 1/R9 + 1/R10) vb + 2 Is sinh(vb/nVt) = C7/h vb' + va/R9
        const double cs = c::C7 / h_ + 1.0 / c::R9 + 1.0 / c::R10;
        dk_ = 2.0 * c::Is / (cs * c::nVt);
        dPrev_ = (c::C7 / h_) / (cs * c::nVt);
        dIn_ = (1.0 / c::R9) / (cs * c::nVt);
        setGain(gain_);
        reset();
    }

    void reset()
    {
        inHp_.reset();
        c6Hp_.reset();
        outHp_.reset();
        for (int i = 0; i < kSec; ++i) { up_[i].reset(); down_[i].reset(); }
        vo_ = vn_ = vm_ = 0;
        i4_ = i5_ = 0;
        u_ = uPrev_ = 0;
    }

    // gain: 0..1 (knob 0..10 / 10). Uses pow(): call it once per block.
    void setGain(double gain)
    {
        gain_ = gain < 0 ? 0 : (gain > 1 ? 1 : gain);
        const double gg = 1.0 / (c::R6 + gainResistor(gain_));
        const double g8 = 1.0 / c::R8;
        G4_ = 2.0 * c::C4 / h_;
        G5_ = 2.0 * c::C5 / h_;
        const double wa = 2.0 * kPi * c::Ft / c::A0;
        const double p = h_ * wa;          // h * wa
        hA_ = p * c::A0;                   // h * 2 pi Ft
        // Unknowns x = (vo, vn, vm):
        //  r1  (g8+G5) vo - (g8+G5+G4) vn + G4 vm = J5 - J4
        //  r2  G4 vn - (G4+gg) vm               = J4
        //  r3  (1+p) vo + hA vn                 = vo' + hA vp
        const double m[3][3] = {
            {g8 + G5_, -(g8 + G5_ + G4_), G4_},
            {0.0, G4_, -(G4_ + gg)},
            {1.0 + p, hA_, 0.0}};
        invert3(m, inv_);
        // With vo held: rows r1, r2 in (vn, vm), vo moved to the right side.
        const double a = -(g8 + G5_ + G4_), b = G4_, cc = G4_, d = -(G4_ + gg);
        const double det = a * d - b * cc;
        hold_[0][0] = d / det;  hold_[0][1] = -b / det;
        hold_[1][0] = -cc / det; hold_[1][1] = a / det;
        holdVo_ = g8 + G5_;
    }

    // One sample at the host rate, in volts.
    real process(real x)
    {
        const real vp = inHp_.process(x * c::InScale);
        real y = 0;
        for (int k = 0; k < kOver; ++k)
        {
            real s = k == 0 ? (real)kOver * vp : 0.0;
            for (int i = 0; i < kSec; ++i) s = up_[i].process(s);
            real v = runFast(s);
            for (int i = 0; i < kSec; ++i) v = down_[i].process(v);
            y = v;
        }
        return outHp_.process(y);
    }

    // Output of the op-amp alone (for tests).
    real lastOpAmp() const { return vo_; }

private:
    static void invert3(const double m[3][3], double r[3][3])
    {
        const double a = m[0][0], b = m[0][1], cc = m[0][2];
        const double d = m[1][0], e = m[1][1], f = m[1][2];
        const double g = m[2][0], hh = m[2][1], i = m[2][2];
        const double A = e * i - f * hh, B = -(d * i - f * g), C = d * hh - e * g;
        const double det = a * A + b * B + cc * C;
        r[0][0] = A / det;  r[0][1] = -(b * i - cc * hh) / det; r[0][2] = (b * f - cc * e) / det;
        r[1][0] = B / det;  r[1][1] = (a * i - cc * g) / det;   r[1][2] = -(a * f - cc * d) / det;
        r[2][0] = C / det;  r[2][1] = -(a * hh - b * g) / det;  r[2][2] = (a * e - b * d) / det;
    }

    real runFast(real vp)
    {
        // trapezoidal companions: i = G v - J
        const real J4 = G4_ * (vn_ - vm_) + i4_;
        const real J5 = G5_ * (vo_ - vn_) + i5_;
        const real r1 = J5 - J4, r2 = J4, r3 = vo_ + hA_ * vp;
        real vo = inv_[0][0] * r1 + inv_[0][1] * r2 + inv_[0][2] * r3;
        real vn, vm;
        if (vo > c::RailPos || vo < -c::RailNeg)
        {
            vo = vo > 0 ? c::RailPos : -c::RailNeg;
            const real q1 = r1 - holdVo_ * vo;
            vn = hold_[0][0] * q1 + hold_[0][1] * r2;
            vm = hold_[1][0] * q1 + hold_[1][1] * r2;
        }
        else
        {
            vn = inv_[1][0] * r1 + inv_[1][1] * r2 + inv_[1][2] * r3;
            vm = inv_[2][0] * r1 + inv_[2][1] * r2 + inv_[2][2] * r3;
        }
        i4_ = flush(G4_ * (vn - vm) - J4);
        i5_ = flush(G5_ * (vo - vn) - J5);
        vo_ = vo; vn_ = vn; vm_ = vm;
        return diode(c6Hp_.process(vo));
    }

    // u + k (A e^u - B e^-u) / 2 = r, u = vb / nVt (see Green Nine).
    // With w = u + d, d = ln(A/B) / 2, this is w + k' sinh(w) = r + d,
    // k' = k sqrt(A B): solved for w in [0, r + d].
    real diode(real va)
    {
        static const real d = 0.5 * std::log(c::DiodeA / c::DiodeB);
        static const real ks = std::sqrt(c::DiodeA * c::DiodeB);
        const real r = dPrev_ * u_ * c::nVt + dIn_ * va + d;
        const real k = dk_ * ks;
        real lo = 0, hi = r;
        if (lo > hi) { const real t = lo; lo = hi; hi = t; }
        real w = 2 * u_ - uPrev_ + d;
        if (w < lo || w > hi) w = u_ + d;
        if (w < lo || w > hi) w = 0.5 * (lo + hi);
        for (int it = 0; it < 30; ++it)
        {
            const real ex = fastExp(w), iex = 1 / ex;
            const real g = w + k * 0.5 * (ex - iex) - r;
            if (g > 0) hi = w; else lo = w;
            const real step = g / (1 + k * 0.5 * (ex + iex));
            if (std::fabs(step) < 1e-6) { w -= step; break; }
            real nw = w - step;
            if (nw <= lo || nw >= hi) nw = 0.5 * (lo + hi);
            w = nw;
        }
        uPrev_ = u_;
        u_ = w - d;
        return u_ * c::nVt;
    }

    double fs_ = 44100, h_ = 1.0 / 176400, gain_ = 0.5;
    FirstOrder inHp_, c6Hp_, outHp_;
    Biquad up_[kSec], down_[kSec];
    double inv_[3][3] = {}, hold_[2][2] = {}, holdVo_ = 0;
    real G4_ = 0, G5_ = 0, hA_ = 0;
    real vo_ = 0, vn_ = 0, vm_ = 0, i4_ = 0, i5_ = 0;
    real dk_ = 0, dPrev_ = 0, dIn_ = 0, u_ = 0, uPrev_ = 0;
};

} // namespace mustarddist

#endif
