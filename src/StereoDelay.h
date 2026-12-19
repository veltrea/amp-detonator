// StereoDelay.h - the stereo digital delay in Detonator's FX section.
//
// Copied unchanged from AMP Quad Stack (folder "Ebony Stack", src/Delay.h, MIT, veltrea). Copyright (c) 2026 veltrea. MIT License.
//
// A plain digital delay of our own: one delay line, feedback through a low-pass (Tone) and a
// gentle high-pass so the repeats do not build up bass. It returns only the repeats; the loop's
// Mix control adds them to the dry sound, as the amp's parallel loop does. A stereo version
// (two delays, left and right, with ping-pong) is below.
//
// Runs at the plugin's sample rate. prepare() allocates; process() does not.

#ifndef EBONY_DELAY_H
#define EBONY_DELAY_H

#include "dsp/delay_line.h"

#include <algorithm>
#include <cmath>

namespace ebony {

class DigitalDelay
{
public:
    static constexpr double kMaxSeconds = 2.0;

    void prepare(double sr)
    {
        sr_ = sr;
        line_.prepare((int)(sr * kMaxSeconds) + 4);
        hpA_ = (float)std::exp(-2.0 * 3.14159265358979 * 120.0 / sr);
        smoothA_ = (float)(1.0 - std::exp(-1.0 / (0.08 * sr)));   // delay time glides over ~80 ms
        reset();
    }

    void reset()
    {
        line_.reset();
        lp_ = hpX_ = hpY_ = 0.0f;
        time_ = target_;
    }

    // ms: delay time; feedback 0..0.9; tone 0..10 (repeats' low-pass 1.5 kHz .. 12 kHz).
    void set(float ms, float feedback, float tone)
    {
        target_ = std::clamp(ms * 0.001f * (float)sr_, 1.0f, (float)(sr_ * kMaxSeconds));
        fb_ = std::clamp(feedback, 0.0f, 0.9f);
        const double hz = 1500.0 * std::pow(8.0, std::clamp(tone, 0.0f, 10.0f) / 10.0);
        lpA_ = (float)std::exp(-2.0 * 3.14159265358979 * hz / sr_);
    }

    void snap() { time_ = target_; }

    float process(float x)
    {
        time_ += smoothA_ * (target_ - time_);
        const float d = line_.readLinear(std::max(1.0f, time_));
        lp_ = d + lpA_ * (lp_ - d);
        const float hp = hpA_ * (hpY_ + lp_ - hpX_);
        hpX_ = lp_; hpY_ = hp;
        line_.write(x + fb_ * hp);
        return hp;
    }

private:
    double sr_ = 48000.0;
    mpc::dsp::DelayLine line_;
    float target_ = 1.0f, time_ = 1.0f, fb_ = 0.0f;
    float lpA_ = 0.0f, hpA_ = 0.0f, smoothA_ = 0.001f;
    float lp_ = 0.0f, hpX_ = 0.0f, hpY_ = 0.0f;
};

// Stereo: two delay lines, left and right, each with its own time and feedback, like two
// delays side by side. Cross moves the repeats between them: at 0 the two are separate (the
// input goes into both); at 1 it is a ping-pong delay (the input goes into the left only and
// every repeat crosses to the other side, so repeats alternate left, right, left ...). Each pass
// is filtered (Tone and a 120 Hz high-pass) as in DigitalDelay.
class StereoDelay
{
public:
    void prepare(double sr)
    {
        sr_ = sr;
        for (auto& l : line_) l.prepare((int)(sr * DigitalDelay::kMaxSeconds) + 4);
        hpA_ = (float)std::exp(-2.0 * 3.14159265358979 * 120.0 / sr);
        smoothA_ = (float)(1.0 - std::exp(-1.0 / (0.08 * sr)));
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c) { line_[c].reset(); lp_[c] = hpX_[c] = hpY_[c] = 0.0f; time_[c] = target_[c]; }
    }

    void set(float msL, float fbL, float msR, float fbR, float cross, float tone)
    {
        const float ms[2] = {msL, msR}, fb[2] = {fbL, fbR};
        for (int c = 0; c < 2; ++c)
        {
            target_[c] = std::clamp(ms[c] * 0.001f * (float)sr_, 1.0f, (float)(sr_ * DigitalDelay::kMaxSeconds));
            fb_[c] = std::clamp(fb[c], 0.0f, 0.9f);
        }
        cross_ = std::clamp(cross, 0.0f, 1.0f);
        const double hz = 1500.0 * std::pow(8.0, std::clamp(tone, 0.0f, 10.0f) / 10.0);
        lpA_ = (float)std::exp(-2.0 * 3.14159265358979 * hz / sr_);
    }

    void snap() { for (int c = 0; c < 2; ++c) time_[c] = target_[c]; }

    // x: mono in. outL / outR: the repeats only.
    void process(float x, float& outL, float& outR)
    {
        float y[2];
        for (int c = 0; c < 2; ++c)
        {
            time_[c] += smoothA_ * (target_[c] - time_[c]);
            const float d = line_[c].readLinear(std::max(1.0f, time_[c]));
            lp_[c] = d + lpA_ * (lp_[c] - d);
            const float hp = hpA_ * (hpY_[c] + lp_[c] - hpX_[c]);
            hpX_[c] = lp_[c]; hpY_[c] = hp;
            y[c] = hp;
        }
        const float keep = 1.0f - cross_;
        line_[0].write(x + fb_[0] * (keep * y[0] + cross_ * y[1]));
        line_[1].write(keep * x + fb_[1] * (keep * y[1] + cross_ * y[0]));
        outL = y[0];
        outR = y[1];
    }

private:
    double sr_ = 48000.0;
    mpc::dsp::DelayLine line_[2];
    float target_[2] = {1.0f, 1.0f}, time_[2] = {1.0f, 1.0f}, fb_[2] = {};
    float cross_ = 1.0f, lpA_ = 0.0f, hpA_ = 0.0f, smoothA_ = 0.001f;
    float lp_[2] = {}, hpX_[2] = {}, hpY_[2] = {};
};

} // namespace ebony

#endif
