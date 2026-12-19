// DS1.h - the DS-1 distortion used by Acid Line's pedal section.
//
// Copied unchanged from Orange DS (src/OrangeDSDSP.h, MIT, veltrea). Each plugin keeps its
// own copy: no shared code.
//
// OrangeDSDSP.h - the sound engine of Orange DS, one channel.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 veltrea
//
// This header has no dependency on the MPC SDK, so it can be compiled into a
// small test program on a desktop (see tests/).
//
// It follows the circuit of the Boss DS-1 Distortion (the TA7136P version),
// stage by stage. The component values were read from the DS-1 schematic
// published by Hobby Hour ("Boss DS-1 Distortion Guitar Pedal Schematic
// Diagram"). No code was taken from anywhere; the equations below are derived
// here. Values marked (assumed) are not on that schematic; values marked
// (fitted) were fitted to NAM captures of real pedals. See README.md.
//
// Signal flow (voltages: 1.0 digital = 1 V):
//
//   x -> input buffer: C1 0.047u into R2 470k (high-pass, 7.2 Hz)
//     -> [4x oversampled from here]
//        -> transistor booster Q2 (2SC2240): common emitter, R8 10k collector,
//           R9 22 emitter, R7 470k with C4 250p from collector to base,
//           R6 100k base to ground, fed through C3 0.047u, out through
//           C5 0.47u into R10 100k. The transistor's equations (Ebers-Moll)
//           are solved together with the capacitors every sample. Played
//           hard, the base conducts on the upward half of each wave and
//           charges C3; that moves the bias point, so the collector stays
//           high longer than it stays low. This uneven wave is the strong
//           2nd harmonic of loud playing.
//        -> op-amp gain stage: non-inverting; the Dist pot VR1 100k (B =
//           linear) is a divider from the output to (-), its bottom end to
//           ground through R13 4.7k + C8 1u; C7 250p across the upper part.
//           Gain 1 to 22. The op-amp output stops at its limits (fitted)
//           inside the feedback loop, so C8 takes up the average of the
//           limited output, as in the circuit.
//        -> hard clipper: R14 2.2k and C9 0.47u in series to a node with
//           D4, D5 (1S2473) in anti-parallel and C10 0.01u to ground. The
//           tone circuit loads this node; a 4.7k resistor (assumed) stands
//           in for that load in the diode equation.
//        -> tone: R16 6.8k into C12 0.1u (low-pass) at one end of the Tone
//           pot VR3 20k, C11 0.022u + R15 2.2k into R17 6.8k (high-pass) at
//           the other; the wiper drives the Level pot (100k, fully up).
//        -> 4x down-sampling
//     -> output buffer: C13 0.047u into R19 || R20 (500k), 6.8 Hz.

#ifndef ORANGE_DS_DSP_H
#define ORANGE_DS_DSP_H

#include "PedalCommon.h"

namespace orangeds {

using pedal::real;
using pedal::kPi;

// ---------------------------------------------------------------------------
// Circuit values (Boss DS-1 schematic, TA7136P version)
// ---------------------------------------------------------------------------
namespace ds {
// input buffer
constexpr double C1 = 0.047e-6, R2 = 470e3;
// transistor booster (C3 fitted; schematic 0.047uF)
constexpr double C3 = 0.075e-6, R6 = 100e3, R7 = 470e3, C4 = 250e-12, R8 = 10e3, R9 = 22.0;
constexpr double C5 = 0.47e-6, R10 = 100e3;
constexpr double Vcc = 9.0, Vt = 0.025852;
// 2SC2240: saturation current, forward and reverse current gain (assumed;
// the "GR" rank is 200..400)
constexpr double QIs = 1.5e-14, beta = 300.0, betaR = 4.0;
// The op-amp output's limits, + and - (fitted): straight up to the knee, then
// a curve that stops RailSpan volts higher.
constexpr double RailPos = 3.0, RailNeg = 3.5, RailSpan = 1.0;
// op-amp gain stage
constexpr double Rdist = 100e3, R13 = 4.7e3, C8 = 0.65e-6, C7 = 250e-12; // C8 (fitted; schematic 1uF)
// clipper
constexpr double R14 = 2.2e3, C9 = 0.47e-6, C10 = 0.01e-6;
constexpr double Rload = 10e3; // stand-in for the tone circuit's load (fitted)
// 1S2473 diodes, modelled with the common 1N914 / 1N4148 SPICE values
constexpr double Is = 2.52e-9, nVt = 1.752 * 0.025852;
// tone
constexpr double R16 = 6.8e3, C12 = 0.1e-6, C11 = 0.022e-6, R15 = 2.2e3, R17 = 6.8e3;
constexpr double Rtone = 20e3, Rlevel = 100e3;
// output buffer
constexpr double C13 = 0.047e-6, Rout = 500e3;
}

// ---------------------------------------------------------------------------
// One channel of the pedal.
// ---------------------------------------------------------------------------
class Channel
{
public:
    // fs: the host sample rate. Inside, everything from the booster to the
    // tone circuit runs at 4 * fs.
    void prepare(double fs)
    {
        fs_ = fs;
        fs2_ = pedal::kOver * fs;
        h_ = 1.0 / fs2_;
        inHp_.set(1.0 / (2.0 * kPi * ds::R2 * ds::C1), fs_);
        outHp_.set(1.0 / (2.0 * kPi * ds::Rout * ds::C13), fs_);
        setBooster();
        rs_.prepare(fs_);
        setDist(dist_);
        setTone(tone_);
        reset();
    }

    void reset()
    {
        inHp_.reset();
        outHp_.reset();
        q_ = qRest_;
        vc8_ = vc7_ = 0;
        tone_f_.reset();
        rs_.reset();
        vc9_ = 0;
        vd_ = 0;
        u_ = uPrev_ = 0;
    }

    // dist: 0..1 (knob 0..10 / 10). The share of the Dist pot above the
    // wiper at knob 0, 1, ... 10 (fitted): the captured pedals' pots are not
    // the straight line the "B" marking promises.
    void setDist(double dist)
    {
        static const double tab[11] = {0.20, 0.22, 0.30, 0.33, 0.43, 0.61, 0.725, 0.815, 0.906, 0.995, 1.0};
        dist_ = pedal::clamp01(dist);
        const double xx = dist_ * 10.0;
        int ii = (int)xx;
        if (ii > 9) ii = 9;
        const double frac = tab[ii] + (tab[ii + 1] - tab[ii]) * (xx - ii);
        ru_ = ds::Rdist * frac + 1.0;
        rlow_ = ds::Rdist * (1.0 - frac) + ds::R13;
        setGainStage();
    }

    // tone: 0..1, 1 = brightest. Recomputes filter coefficients.
    void setTone(double tone)
    {
        tone_ = pedal::clamp01(tone);
        // ra: low-pass end to wiper, rb: high-pass end to wiper.
        double ra = tone_ * ds::Rtone, rb = (1.0 - tone_) * ds::Rtone;
        if (ra < 10.0) ra = 10.0;
        if (rb < 10.0) rb = 10.0;
        using namespace ds;
        const double RL = Rlevel;
        // Node equations of the tone circuit solved for the wiper voltage
        // (derived with sympy; see README.md).
        const double n0 = R17 * RL + RL * rb;
        const double n1 = C11 * R15 * R17 * RL + C11 * R15 * RL * rb + C11 * R16 * R17 * RL
                        + C11 * R17 * RL * ra + C11 * R17 * RL * rb;
        const double n2 = C11 * C12 * R16 * R17 * RL * ra;
        const double d0 = R16 * R17 + R16 * RL + R16 * rb + R17 * RL + R17 * ra + RL * ra + RL * rb + ra * rb;
        const double d1 = C11 * R15 * R16 * R17 + C11 * R15 * R16 * RL + C11 * R15 * R16 * rb
                        + C11 * R15 * R17 * RL + C11 * R15 * R17 * ra + C11 * R15 * RL * ra
                        + C11 * R15 * RL * rb + C11 * R15 * ra * rb + C11 * R16 * R17 * RL
                        + C11 * R16 * R17 * rb + C11 * R17 * RL * ra + C11 * R17 * RL * rb
                        + C11 * R17 * ra * rb + C12 * R16 * R17 * RL + C12 * R16 * R17 * ra
                        + C12 * R16 * RL * ra + C12 * R16 * RL * rb + C12 * R16 * ra * rb;
        const double d2 = C11 * C12 * R15 * R16 * R17 * RL + C11 * C12 * R15 * R16 * R17 * ra
                        + C11 * C12 * R15 * R16 * RL * ra + C11 * C12 * R15 * R16 * RL * rb
                        + C11 * C12 * R15 * R16 * ra * rb + C11 * C12 * R16 * R17 * RL * ra
                        + C11 * C12 * R16 * R17 * RL * rb + C11 * C12 * R16 * R17 * ra * rb;
        if (fs2_ > 0) tone_f_.setAnalog(n0, n1, n2, d0, d1, d2, fs2_);
    }

    // One sample at the host rate, in volts.
    real process(real x)
    {
        x = inHp_.process(x);
        real y = 0;
        for (int k = 0; k < pedal::kOver; ++k)
            y = rs_.lpDown(runFast(rs_.lpUp(k == 0 ? (real)pedal::kOver * x : (real)0)));
        return outHp_.process(y);
    }

private:
    // The state of the booster: its two junction voltages and the voltages of
    // its capacitors. Doubles: a few microvolts at the base are amplified more
    // than a thousand times on the way to the clipper.
    struct Booster
    {
        double be = 0.6, bc = -4.0;        // base-emitter, base-collector
        double bePrev = 0.6, bcPrev = -4.0; // one sample earlier
        double v3 = 0, v4 = 0, v5 = 0;     // across C3, C4 (base - collector), C5
    };

    // The booster's capacitors as conductances for a step of h seconds.
    void setBoosterStep(double h)
    {
        using namespace ds;
        g3_ = C3 / h;
        g4_ = C4 / h;
        g74_ = 1.0 / R7 + g4_;
        g5_ = 1.0 / (R10 + h / C5);
        k5_ = h / C5 * g5_;
    }

    // The resting point: estimated from the bias resistors, then one second
    // of silence in 1 ms steps, so that a reset makes no thump.
    void setBooster()
    {
        using namespace ds;
        constexpr double vbe = 0.62;
        const double i7 = (Vcc - vbe + R8 * beta * vbe / R6) / (R7 + R8 * (beta + 1.0));
        q_ = Booster();
        q_.be = q_.bePrev = vbe;
        q_.bc = q_.bcPrev = q_.v4 = -R7 * i7;
        q_.v3 = -vbe;
        q_.v5 = vbe + R7 * i7;
        setBoosterStep(1e-3);
        for (int i = 0; i < 1000; ++i) booster(0.0);
        qRest_ = q_;
        setBoosterStep(h_);
    }

    // One step of the booster (backward Euler). Unknowns: the two junction
    // voltages be and bc. With ie through R9:  vb = be + R9 ie,  vc = vb - bc.
    //   base:      C3 -> base = R6 + (R7 || C4 to the collector) + ib
    //   collector: R8 from Vcc + (R7 || C4) = C5 into R10 + ic
    // Solved by Newton's method for two unknowns.
    double booster(double vs)
    {
        using namespace ds;
        constexpr double aF = 1.0 + 1.0 / beta, aR = 1.0 + 1.0 / betaR;
        constexpr double iVt = 1.0 / Vt;
        // start from where the last two samples point to
        double be = 2 * q_.be - q_.bePrev, bc = 2 * q_.bc - q_.bcPrev, vb = 0, vc = 0;
        if (be > 0.5 && be > q_.be + 0.02) be = q_.be + 0.02;
        if (bc > 0.3 && bc > q_.bc + 0.02) bc = q_.bc;
        const double i4 = g4_ * q_.v4, gb = g3_ + 1.0 / R6, gc = 1.0 / R8 + g5_;
        const double sB = g3_ * (vs - q_.v3) + i4, sC = Vcc / R8 - i4 + g5_ * q_.v5;
        for (int it = 0; it < 30; ++it)
        {
            const double ef = QIs * pedal::fastExp(be * iVt), er = QIs * pedal::fastExp(bc * iVt);
            const double ic = ef - aR * er - QIs * (1 - aR), ib = ef / beta + er / betaR;
            const double ie = aF * ef - er;
            vb = be + R9 * ie;
            vc = vb - bc;
            const double f1 = sB - gb * vb - g74_ * bc - ib;
            const double f2 = sC - gc * vc + g74_ * bc - ic;
            const double dvbF = 1.0 + R9 * aF * ef * iVt, dvbR = -R9 * er * iVt;
            const double a = -gb * dvbF - ef * iVt / beta, b = -gb * dvbR - g74_ - er * iVt / betaR;
            const double c = -gc * dvbF - ef * iVt, d = -gc * (dvbR - 1.0) + g74_ + aR * er * iVt;
            const double idet = 1.0 / (a * d - b * c);
            double dbe = (b * f2 - d * f1) * idet, dbc = (c * f1 - a * f2) * idet;
            // a junction that conducts may not rise more than a few Vt at once
            if (dbe > 0.06 && be + dbe > 0.6) dbe = be < 0.54 ? 0.6 - be : 0.06;
            if (dbc > 0.06 && bc + dbc > 0.56) dbc = bc < 0.5 ? 0.56 - bc : 0.06;
            const bool bcOff = bc < 0.3 && bc + dbc < 0.3;
            be += dbe;
            bc += dbc;
            // The error left after a step is about step^2 / (2 Vt): 0.2 uV.
            // A base-collector junction that does not conduct is linear.
            if (std::fabs(dbe) < 1e-4 && (bcOff || std::fabs(dbc) < 1e-4))
            {
                vb += dvbF * dbe + dvbR * dbc;
                vc = vb - bc;
                break;
            }
        }
        q_.bePrev = q_.be;
        q_.bcPrev = q_.bc;
        q_.be = be;
        q_.bc = bc;
        q_.v3 = vs - vb;
        q_.v4 = bc;
        const double vl = vc - q_.v5;
        q_.v5 += k5_ * vl;
        return vl * g5_ * R10;
    }

    void setGainStage()
    {
        if (fs2_ <= 0) return;
        g7_ = (real)(ds::C7 / h_);
        gU_ = (real)(1.0 / ru_ + ds::C7 / h_);
        gL_ = (real)(1.0 / (rlow_ + h_ / ds::C8));
        h8_ = (real)(h_ / ds::C8);
    }

    // Op-amp stage (backward Euler): the output that brings (-) to the level
    // of (+), then the output's limits, then what the capacitors really get.
    real gainStage(real p)
    {
        const real want = p + ((p - vc8_) * gL_ + g7_ * vc7_) / gU_;
        const real op = pedal::softLimit(want, (real)ds::RailPos, (real)ds::RailSpan,
                                         (real)ds::RailNeg, (real)ds::RailSpan);
        const real n = (op * gU_ - g7_ * vc7_ + vc8_ * gL_) / (gU_ + gL_);
        vc7_ = op - n;
        vc8_ += h8_ * (n - vc8_) * gL_;
        return op;
    }

    real runFast(real vin)
    {
        return tone_f_.process(clip(gainStage((real)booster(vin))));
    }

    // The diode node, backward Euler:
    //   C9 in series with R14: i = (Vop - vC9 - Vd) / (R14 + h / C9)
    //   C10 (Vd - Vd_prev) / h = i - Vd / Rload - 2 Is sinh(Vd / nVt)
    // With u = Vd / nVt:  u + k sinh(u) = r, solved by Newton's method
    // inside a bracket.
    real clip(real vop)
    {
        using namespace ds;
        const real rth = (real)(R14 + h_ / C9);
        const real vth = vop - vc9_;
        const real c = (real)(C10 / h_) + 1 / rth + (real)(1.0 / Rload);
        const real rhs = (real)(C10 / h_) * vd_ + vth / rth;
        const real k = (real)(2.0 * Is / nVt) / c;
        const real r = rhs / (c * (real)nVt);

        real lo = 0, hi = r;
        if (lo > hi) { const real t = lo; lo = hi; hi = t; }
        real u = 2 * u_ - uPrev_;
        if (u < lo || u > hi) u = u_;
        if (u < lo || u > hi) u = (real)0.5 * (lo + hi);
        for (int it = 0; it < 24; ++it)
        {
            const real ex = pedal::fastExp(u);
            const real iex = 1 / ex;
            const real g = u + k * (real)0.5 * (ex - iex) - r;
            if (g > 0) hi = u; else lo = u;
            const real dg = 1 + k * (real)0.5 * (ex + iex);
            const real step = g / dg;
            if (std::fabs(step) < (real)2e-5) { u -= step; break; }
            real nu = u - step;
            if (nu <= lo || nu >= hi) nu = (real)0.5 * (lo + hi);
            u = nu;
        }
        uPrev_ = u_;
        u_ = u;
        vd_ = u * (real)nVt;
        const real i = (vth - vd_) / rth;
        vc9_ += (real)(h_ / C9) * i;
        return vd_;
    }

    double fs_ = 44100, fs2_ = 88200, h_ = 1.0 / 88200;
    double dist_ = 0.5, tone_ = 0.5;
    pedal::HighPass1 inHp_, outHp_;
    pedal::Biquad tone_f_;
    Booster q_, qRest_;
    double g3_ = 0, g4_ = 0, g74_ = 0, g5_ = 0, k5_ = 0;
    double ru_ = 1, rlow_ = 1;
    real g7_ = 0, gU_ = 1, gL_ = 0, h8_ = 0, vc7_ = 0, vc8_ = 0;
    pedal::Resampler rs_;
    real vc9_ = 0, vd_ = 0, u_ = 0, uPrev_ = 0;
};

} // namespace orangeds

#endif
