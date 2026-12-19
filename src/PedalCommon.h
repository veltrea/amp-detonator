// Copied unchanged from Orange DS (src/PedalCommon.h, MIT, veltrea), for src/DS1.h.
//
// PedalCommon.h - small building blocks shared by the sound engine:
// a fast exp for the diode equations, biquad and first-order filters.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 veltrea

#ifndef ORANGE_PEDAL_COMMON_H
#define ORANGE_PEDAL_COMMON_H

#include <cmath>
#include <cstdint>

namespace pedal {

// The audio path runs in 32-bit floats. Build with -DPEDAL_DOUBLE to run it in
// double precision (Green Nine measured about 0.5 % of one MPC One core in
// float against 1.5 % in double, with the same match to a circuit simulation).
#ifdef PEDAL_DOUBLE
typedef double real;
#else
typedef float real;
#endif

constexpr double kPi = 3.14159265358979323846;

// ---------------------------------------------------------------------------
// Fast exp for the diode equation: 2^(x*log2(e)); the integer part goes into
// the exponent bits, the fraction through a polynomial. |x| is clamped to 80.
// ---------------------------------------------------------------------------
inline float fastExp(float x)
{
    if (x > 80.0f) x = 80.0f;
    if (x < -80.0f) x = -80.0f;
    const float t = x * 1.44269504f;
    int i = (int)t;
    if (t < (float)i) --i;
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

// Transposed direct form II biquad (used for the resampling filters).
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

    // RBJ cookbook low-pass.
    void setLowpass(double hz, double q, double fs)
    {
        const double w = 2.0 * kPi * hz / fs;
        const double c = std::cos(w), alpha = std::sin(w) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = (real)((1.0 - c) * 0.5 / a0);
        b1 = (real)((1.0 - c) / a0);
        b2 = b0;
        a1 = (real)(-2.0 * c / a0);
        a2 = (real)((1.0 - alpha) / a0);
    }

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
};

// First-order filters from the bilinear transform (no pre-warping, like the
// analog circuit seen through the bilinear transform).
struct HighPass1
{
    real b0 = 1, a1 = 0, x1 = 0, y1 = 0;
    void set(double hz, double fs)
    {
        const double wc = 2.0 * kPi * hz, k = 2.0 * fs;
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

struct LowPass1
{
    real b0 = 1, a1 = 0, x1 = 0, y1 = 0;
    void set(double hz, double fs)
    {
        const double wc = 2.0 * kPi * hz, k = 2.0 * fs;
        b0 = (real)(wc / (k + wc));
        a1 = (real)((wc - k) / (k + wc));
    }
    real process(real x)
    {
        const real y = b0 * (x + x1) - a1 * y1;
        x1 = x;
        y1 = y;
        return y;
    }
    void reset() { x1 = y1 = 0; }
};


inline double clamp01(double v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// A smooth limit for an op-amp or transistor output that cannot swing past
// its supply: straight up to 'knee' volts, then a soft curve that never
// passes knee + span. pos and neg sides can differ.
inline real softLimit(real v, real kneePos, real spanPos, real kneeNeg, real spanNeg)
{
    const bool neg = v < 0;
    const real a = neg ? -v : v;
    const real knee = neg ? kneeNeg : kneePos, span = neg ? spanNeg : spanPos;
    if (a <= knee) return v;
    real x = (a - knee) / span;
    if (x > 3) x = 3;
    const real x2 = x * x;
    const real t = x * (27 + x2) / (27 + 9 * x2); // Pade tanh, reaches 1 at x = 3
    const real r = knee + span * t;
    return neg ? -r : r;
}

constexpr int kOver = 4;

// 8th-order Butterworth low-pass at 0.40 fs, used around the 4x oversampled
// part, so the harmonics just above half the host rate do not fold back loudly.
struct Resampler
{
    static constexpr int kSec = 4;
    Biquad up[kSec], down[kSec];
    void prepare(double fs)
    {
        static const double q[kSec] = {0.50979558, 0.60134489, 0.89997622, 2.56291545};
        for (int i = 0; i < kSec; ++i)
        {
            up[i].setLowpass(0.40 * fs, q[i], kOver * fs);
            down[i].setLowpass(0.40 * fs, q[i], kOver * fs);
        }
    }
    void reset() { for (int i = 0; i < kSec; ++i) { up[i].reset(); down[i].reset(); } }
    real lpUp(real x) { for (int i = 0; i < kSec; ++i) x = up[i].process(x); return x; }
    real lpDown(real x) { for (int i = 0; i < kSec; ++i) x = down[i].process(x); return x; }
};

} // namespace pedal

#endif
