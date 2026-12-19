// TubeScreamer.h - the TS9 overdrive used by Acid Line's TS section.
//
// Copied unchanged from Green Nine (src/GreenNineDSP.h, plugin version 1.2.0, MIT, veltrea),
// whose circuit model is checked against ngspice. Each plugin keeps its own copy (no shared code).
//
// GreenNineDSP.h - the sound engine of Green Nine, one channel.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 veltrea
//
// This header has no dependency on the MPC SDK, so it can be compiled into a
// small test program on a desktop (see tests/) and compared with an ngspice
// simulation of the same circuit.
//
// It follows the circuit of the TS808 / TS9 overdrive pedal, stage by stage.
// Component values are from public circuit analyses:
//   ElectroSmash, "Tube Screamer Analysis";
//   D. Yeh, J. Abel, J. Smith, "Simplified, physically-informed models of
//   distortion and overdrive guitar effects pedals", DAFx-07 (Figs. 14, 15).
// No code was taken from either; the equations below are derived here.
//
// Signal flow (voltages: 1.0 digital = 1 V):
//
//   x -> input coupling high-pass (C1 0.02uF into ~446k, 17.8 Hz)
//     -> coupling into the clip stage (C2 1uF into R5 10k, 15.9 Hz)
//     -> [2x oversampled from here]
//        -> clip stage: non-inverting op-amp, R1 4.7k + Cz 0.047uF to ground,
//           feedback R2 = 51k + Drive (500k audio taper), Cc 51pF and two
//           1N914 diodes in anti-parallel across the feedback.
//           Vout = Vin + V, where V is the voltage across the feedback.
//        -> tone stage: Rs 1k / Cs 0.22uF low-pass into an op-amp whose
//           20k Tone pot runs from its (+) to its (-) input, the wiper going
//           to ground through Rz 220 + Cz 0.22uF; Rf 1k feedback, Ri 10k bias.
//        -> output coupling high-pass (C7 1uF into ~101k, 1.6 Hz)
//        -> Volume pot (the plugin's Level, see setVolume)
//        -> output buffer: 2SC1815 emitter follower, Re 10k, then Rs, a 10 uF
//           capacitor and Rsh to ground, into the amp's 1M input
//        -> 2x down-sampling
//
// The TS9 and TS808 differ in Rs and Rsh: 470 ohm / 100k on the TS9,
// 100 ohm / 10k on the TS808 (R.G. Keen, "The Technology of the Tube
// Screamer"). The TS808's 10k loads the emitter, so its transistor runs out
// of current on the negative swing earlier: from about 1.5 V peak it starts
// to clip the bottom of the wave, which adds even harmonics. The TS9 holds
// out to about 3.5 V. This was checked with ngspice (tests/output_stage_spice.py).

#ifndef GREEN_NINE_DSP_H
#define GREEN_NINE_DSP_H

#include <cmath>
#include <cstdint>

namespace greennine {

// The audio path runs in double precision. Build with -DGREEN_NINE_FLOAT to
// run it in 32-bit floats instead (measured on an MPC One on 2026-12-03:
// about 0.5 % of one core in float against about 1.5 % in double, with the
// same match to the circuit simulation).
#ifdef GREEN_NINE_FLOAT
typedef float real;
#else
typedef double real;
#endif

// ---------------------------------------------------------------------------
// Fast exp for the diode equation: 2^(x*log2(e)); the integer part goes into
// the exponent bits, the fraction through a polynomial. Relative error about
// 1e-7 in float, far below what the Newton solver needs. |x| is clamped to 80.
// ---------------------------------------------------------------------------
inline float fastExp(float x)
{
    if (x > 80.0f) x = 80.0f;
    if (x < -80.0f) x = -80.0f;
    const float t = x * 1.44269504f;           // log2(e)
    int i = (int)t;
    if (t < (float)i) --i;                     // floor without a library call
    const float l = 0.69314718f * (t - (float)i);
    const float p = 1.0f + l * (1.0f + l * (0.5f + l * (1.0f / 6.0f + l * (1.0f / 24.0f
                    + l * (1.0f / 120.0f + l * (1.0f / 720.0f))))));
    union { float f; int32_t n; } u;
    u.n = (i + 127) << 23;
    return p * u.f;
}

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

// An upper bound for ln(x), x >= 1, at most 0.06 above it: log2(x) read from the
// float's exponent and mantissa bits. Bounds the answer in the diode solver.
inline float lnAbove(float x)
{
    union { float f; int32_t n; } u;
    u.f = x;
    return 0.69314718f * ((float)(u.n - (127 << 23)) * (1.0f / 8388608.0f) + 0.0862f);
}

#ifdef GREEN_NINE_STATS
struct Stats { long long solves = 0, iterations = 0; };
inline Stats& stats() { static Stats s; return s; }
#endif

// Transposed direct form II biquad.
struct Biquad
{
    real b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    real z1 = 0, z2 = 0;

    real process(real x)
    {
        const real y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }

    // Analog (n0 + n1 s + n2 s^2) / (d0 + d1 s + d2 s^2) through the bilinear
    // transform at sample rate fs (no pre-warping).
    void setAnalog(double n0, double n1, double n2, double d0, double d1, double d2, double fs)
    {
        const double k = 2.0 * fs, k2 = k * k;
        const double a0 = d0 + d1 * k + d2 * k2;
        b0 = (real)((n0 + n1 * k + n2 * k2) / a0);
        b1 = (real)((2.0 * n0 - 2.0 * n2 * k2) / a0);
        b2 = (real)((n0 - n1 * k + n2 * k2) / a0);
        a1 = (real)((2.0 * d0 - 2.0 * d2 * k2) / a0);
        a2 = (real)((d0 - d1 * k + d2 * k2) / a0);
    }

    // RBJ cookbook low-pass.
    void setLowpass(double hz, double q, double fs)
    {
        const double w = 2.0 * 3.14159265358979323846 * hz / fs;
        const double c = std::cos(w), alpha = std::sin(w) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = (real)((1.0 - c) * 0.5 / a0);
        b1 = (real)((1.0 - c) / a0);
        b2 = b0;
        a1 = (real)(-2.0 * c / a0);
        a2 = (real)((1.0 - alpha) / a0);
    }
};

// First-order high-pass from the bilinear transform of s / (s + wc).
struct HighPass1
{
    real b0 = 1, a1 = 0, x1 = 0, y1 = 0;
    void set(double hz, double fs)
    {
        const double wc = 2.0 * 3.14159265358979323846 * hz, k = 2.0 * fs;
        b0 = (real)(k / (k + wc));
        a1 = (real)((wc - k) / (k + wc));
    }
    real process(real x)
    {
        const real y = b0 * (x - x1) - a1 * y1;
        x1 = x;
        y1 = y;
        return y;
    }
    void reset() { x1 = y1 = 0; }
};

// ---------------------------------------------------------------------------
// Circuit values
// ---------------------------------------------------------------------------
namespace ts {
// clip stage
constexpr double R1 = 4.7e3, Cz = 0.047e-6, R2fixed = 51e3, Rdrive = 500e3, Cc = 51e-12;
// 1N914 / 1N4148 (common SPICE model: IS=2.52n N=1.752), thermal voltage at 27 C
constexpr double Is = 2.52e-9, nVt = 1.752 * 0.025852;
// The two diodes are not a matched pair: the one conducting on positive
// swings is taken as passing (1 + kMismatch) times the current of the other.
// This uneven clipping makes the even harmonics the pedals show. 0.3 is
// fitted to NAM captures of TS808 and TS9 pedals (2026-12-05, see README).
#ifndef GREEN_NINE_MISMATCH
#define GREEN_NINE_MISMATCH 0.3
#endif
constexpr double kMismatch = GREEN_NINE_MISMATCH;
// tone stage
constexpr double Rs = 1e3, Cs = 0.22e-6, Ri = 10e3, Rf = 1e3, Rz = 220.0, Czt = 0.22e-6, Rtone = 20e3;
}

// Output buffer values. Iq: the transistor's quiescent current, (4.5 V - Vbe
// 0.67 V) / 10k. Load: a 1M amp input.
namespace outbuf {
constexpr double Re = 10e3, Co = 10e-6, Iq = 0.383e-3, Vt = 0.025852, Rload = 1e6;
constexpr double Rs808 = 100.0, Rsh808 = 10e3, Rs9 = 470.0, Rsh9 = 100e3;
}

// Audio-taper pot: 15 % of the resistance at the middle of the travel.
inline double audioTaper(double t)
{
    constexpr double b = 32.11; // (sqrt(b) + 1) = 1 / 0.15
    return (std::pow(b, t) - 1.0) / (b - 1.0);
}

// ---------------------------------------------------------------------------
// The output buffer: emitter follower into Rs + Co + (Rsh || load).
// With x the emitter voltage and vc the voltage on Co (both relative to their
// resting values), the transistor current is
//   I = Iq + x / Re + (x - vc) / Rt,   Rt = Rs + (Rsh || load),
// and it must also satisfy  x = v - Vt ln(I / Iq)  (the base-emitter diode),
// where v is the base voltage. With y = ln(I / Iq) this is one equation in y,
//   (Iq (e^y - 1) + vc / Rt) / G - v + Vt y = 0,   G = 1 / Re + 1 / Rt,
// solved by Newton's method. Near I = 0 (cut-off) the emitter stops
// following the base: that is the clipping.
// ---------------------------------------------------------------------------
class OutputBuffer
{
public:
    void prepare(double fs) { h_ = 1.0 / fs; reset(); }
    void reset() { vc_ = 0; y_ = 0; }

    // tsNine: true for the TS9 resistors, false for the TS808 ones.
    void setModel(bool tsNine)
    {
        const double rs = tsNine ? outbuf::Rs9 : outbuf::Rs808;
        const double rsh = tsNine ? outbuf::Rsh9 : outbuf::Rsh808;
        const double rp = rsh * outbuf::Rload / (rsh + outbuf::Rload);
        const double rt = rs + rp;
        const double g = 1.0 / outbuf::Re + 1.0 / rt;
        invRt_ = (real)(1.0 / rt);
        iqG_ = (real)(outbuf::Iq / g);
        invG_ = (real)(1.0 / g);
        rp_ = (real)rp;
        hOverCo_ = (real)(h_ / outbuf::Co);
    }

    // v: base voltage (AC part), volts. Returns the voltage at the output jack.
    real process(real v)
    {
        const real vt = (real)outbuf::Vt;
        const real c = vc_ * invRt_ * invG_ - iqG_ - v; // g(y) = iqG e^y + Vt y + c
        real y = y_;
        for (int it = 0; it < 20; ++it)
        {
            const real e = fastExp(y);
            const real g = iqG_ * e + vt * y + c;
            const real dg = iqG_ * e + vt;
            real step = g / dg;
            if (step > 4) step = 4;          // e^y grows fast: limit the climb
            y -= step;
            if (std::fabs(step) < (real)2e-5) break; // about 0.5 uV
        }
        if (y < -60) y = -60;
        y_ = y;
        const real x = v - vt * y;
        const real i2 = (x - vc_) * invRt_;
        vc_ += hOverCo_ * i2;
        return rp_ * i2;
    }

private:
    double h_ = 1.0 / 88200;
    real invRt_ = 0, iqG_ = 0, invG_ = 0, rp_ = 0, hOverCo_ = 0;
    real vc_ = 0, y_ = 0;
};

// ---------------------------------------------------------------------------
// One channel of the pedal.
// ---------------------------------------------------------------------------
class Channel
{
public:
    // fs: the host sample rate. Inside, the clip and tone stages run at 2 * fs.
    void prepare(double fs)
    {
        fs_ = fs;
        fs2_ = 2.0 * fs;
        h_ = 1.0 / fs2_;
        inHp1_.set(1.0 / (2.0 * 3.14159265358979323846 * 446e3 * 0.02e-6), fs_);
        inHp2_.set(1.0 / (2.0 * 3.14159265358979323846 * 10e3 * 1e-6), fs_);
        outHp_.set(1.0 / (2.0 * 3.14159265358979323846 * 101e3 * 1e-6), fs2_);
        buf_.prepare(fs2_);
        buf_.setModel(tsNine_);

        // Current through R1 + Cz: I = Vin * (1/R1) * s / (s + wz).
        // Kept here already multiplied by h / Cc (see clip()).
        const double wz = 1.0 / (ts::R1 * ts::Cz), k = 2.0 * fs2_;
        inB0_ = (real)((1.0 / ts::R1) * k / (k + wz) * (h_ / ts::Cc));
        inA1_ = (real)((wz - k) / (k + wz));

        // Anti-imaging / anti-aliasing: 4th-order Butterworth low-pass at 0.42 fs.
        const double fc = 0.42 * fs_;
        for (int i = 0; i < 2; ++i)
        {
            const double q = (i == 0) ? 0.54119610 : 1.30656296;
            up_[i].setLowpass(fc, q, fs2_);
            down_[i].setLowpass(fc, q, fs2_);
        }
        setDrive(drive_);
        setTone(tone_);
        reset();
    }

    void reset()
    {
        inHp1_.reset();
        inHp2_.reset();
        outHp_.reset();
        for (int i = 0; i < 2; ++i) { up_[i].reset(); down_[i].reset(); }
        tone_f_.reset();
        buf_.reset();
        inX1_ = inY1_ = 0;
        u_ = uPrev_ = 0;
    }

    // drive: 0..1 (knob 0..10 / 10). Uses pow(): call it once per block.
    void setDrive(double drive)
    {
        drive_ = drive < 0 ? 0 : (drive > 1 ? 1 : drive);
        const double r2 = ts::R2fixed + ts::Rdrive * audioTaper(drive_);
        // Backward Euler on  Cc dV/dt = In - V / R2 - 2 Is sinh(V / nVt)  gives
        //   c1 V + c2 sinh(V / nVt) = Vprev + (h / Cc) In,
        // with c1 = 1 + h / (Cc R2), c2 = 2 h Is / Cc. With u = V / nVt:
        //   u + k sinh(u) = r,  k = c2 / (c1 nVt),  r = rhs / (c1 nVt).
        const double a = h_ / ts::Cc;
        const double c1 = 1.0 + a / r2;
        const double c2 = 2.0 * a * ts::Is;
        k_ = (real)(c2 / (c1 * ts::nVt));
        invK_ = 1 / k_;
        // Diode currents Is (1 + m) e^u and Is e^-u, normalised so that the
        // average of the two stays Is.
        kp_ = (real)(1.0 + ts::kMismatch / (2.0 + ts::kMismatch));
        kn_ = (real)(2.0 - kp_);
        rScale_ = (real)(1.0 / (c1 * ts::nVt));
    }

    // TS9 (true) or TS808 (false) output resistors.
    void setModel(bool tsNine) { tsNine_ = tsNine; buf_.setModel(tsNine); }

    // How far the Volume pot is turned, as the fraction of the tone stage's
    // output that reaches the buffer (0..1). process() divides it out again,
    // so it changes only where the buffer starts to clip, not the level.
    void setVolume(double vol)
    {
        vol_ = (real)(vol < 1e-3 ? 1e-3 : (vol > 1 ? 1 : vol));
        invVol_ = 1 / vol_;
    }

    // tone: 0..1, 1 = brightest. Recomputes filter coefficients.
    void setTone(double tone)
    {
        tone_ = tone < 0 ? 0 : (tone > 1 ? 1 : tone);
        // Wiper toward the (-) input (small Rb) boosts treble.
        double ra = tone_ * ts::Rtone, rb = (1.0 - tone_) * ts::Rtone;
        if (ra < 10.0) ra = 10.0;
        if (rb < 10.0) rb = 10.0;
        const double G = 1.0 / ra + 1.0 / rb;
        const double g0 = 1.0 / ts::Rs + 1.0 / ts::Ri;
        const double e = ts::Czt * (G * ts::Rz + 1.0);
        const double n0 = G;
        const double n1 = e + ts::Czt * ts::Rf / rb;
        const double d0 = ts::Rs * g0 * G;
        const double d1 = ts::Rs * (g0 * e + ts::Cs * G + ts::Czt / ra);
        const double d2 = ts::Rs * ts::Cs * e;
        if (fs2_ > 0) tone_f_.setAnalog(n0, n1, 0.0, d0, d1, d2, fs2_);
    }

    // One sample at the host rate, in volts.
    real process(real x)
    {
        x = inHp2_.process(inHp1_.process(x));

        // Zero-stuffing up-sampler (gain 2 to keep the level).
        const real y0 = runFast(lpUp((real)2 * x));
        (void)down(y0);
        const real y1 = runFast(lpUp((real)0));
        return down(y1);
    }

private:
    real lpUp(real x) { return up_[1].process(up_[0].process(x)); }
    real down(real x) { return down_[1].process(down_[0].process(x)); }

    // The op-amps run from a 9 V battery biased at 4.5 V: their outputs cannot
    // swing much past +-4 V. A smooth limit at the tone stage output stands in
    // for that; normal guitar levels never reach it.
    static real rail(real v)
    {
        // Straight up to 3 V, then a soft knee that never passes 4 V.
        const real kKnee = 3, kSpan = 1;
        const real a = std::fabs(v);
        if (a <= kKnee) return v;
        real x = (a - kKnee) / kSpan;
        if (x > 3) x = 3;
        const real x2 = x * x;
        const real t = x * (27 + x2) / (27 + 9 * x2); // Pade tanh
        const real r = kKnee + kSpan * t;
        return v < 0 ? -r : r;
    }

    real runFast(real vin)
    {
        const real t = outHp_.process(rail(tone_f_.process(clip(vin))));
        return buf_.process(t * vol_) * invVol_;
    }

    // Solve the clip stage for one oversampled step (see setDrive for the
    // equation): Newton's method on u + k sinh(u) = r, kept inside a bracket.
    // Backward Euler is used because the trapezoidal rule rings without
    // damping on this stiff equation and can run away on loud high-frequency
    // input; backward Euler cannot.
    real clip(real vin)
    {
        // (h / Cc) * current through R1 + Cz.
        const real in = inB0_ * (vin - inX1_) - inA1_ * inY1_;
        inX1_ = vin;
        inY1_ = in;

        const real r = (u_ * (real)ts::nVt + in) * rScale_;
        const real k = k_;

        // The root lies between 0 and r, and the diodes alone must not pass more
        // than r: (k / 2) e^|u| <= |r| + k / 2, so |u| <= ln(1 + 2 |r| / k). (Both
        // widened by 1 for uneven diodes.) The second bound matters: above the
        // root each Newton round lowers u by only about 1, so from a guess near r
        // (some hundreds on a sharp attack) 24 rounds are not enough.
        const real a = std::fabs(r);
        real top = (real)lnAbove((float)(1 + 2 * a * invK_));
        top = (a < top ? a : top) + 1;
        real lo = r < 0 ? -top : (real)-1, hi = r < 0 ? (real)1 : top;
        // Start from a straight-line prediction from the last two answers, or
        // from the bound, which is close to the root when the diodes conduct.
        real u = 2 * u_ - uPrev_;
        if (u < lo || u > hi) u = u_;
        if (u < lo || u > hi) u = r < 0 ? lo : hi;
        bool loSeen = false, hiSeen = false; // the equation was tried at this end
        for (int it = 0; it < 24; ++it)
        {
#ifdef GREEN_NINE_STATS
            ++stats().iterations;
#endif
            const real ex = fastExp(u);
            const real iex = 1 / ex;
            const real g = u + k * (real)0.5 * (kp_ * ex - kn_ * iex) - r;
            if (g > 0) { hi = u; hiSeen = true; } else { lo = u; loSeen = true; }
            const real dg = 1 + k * (real)0.5 * (kp_ * ex + kn_ * iex);
            const real step = g / dg;
            // Close enough (about 1 uV): take the step and stop. This test
            // comes before the bracket test, which float rounding can trip
            // right next to the root.
            if (std::fabs(step) < (real)2e-5) { u -= step; break; }
            real nu = u - step;
            // A step that passes the bound goes to the bound.
            if (nu < lo && !loSeen) nu = lo;
            else if (nu > hi && !hiSeen) nu = hi;
            else if (nu <= lo || nu >= hi) nu = (real)0.5 * (lo + hi);
            u = nu;
        }
#ifdef GREEN_NINE_STATS
        ++stats().solves;
#endif
        uPrev_ = u_;
        u_ = u;
        return vin + u * (real)ts::nVt;
    }

    double fs_ = 44100, fs2_ = 88200, h_ = 1.0 / 88200;
    double drive_ = 0.5, tone_ = 0.5;
    bool tsNine_ = true;
    real vol_ = (real)0.5, invVol_ = 2;
    OutputBuffer buf_;
    real k_ = 0, invK_ = 0, rScale_ = 0, kp_ = 1, kn_ = 1;
    HighPass1 inHp1_, inHp2_, outHp_;
    Biquad up_[2], down_[2], tone_f_;
    real inB0_ = 0, inA1_ = 0, inX1_ = 0, inY1_ = 0;
    real u_ = 0, uPrev_ = 0;
};

} // namespace greennine

#endif
