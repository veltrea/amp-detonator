// PlateReverb.h - the reverb of Acid Line's reverb section: a plate with a long pre-delay.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 veltrea
//
// Copied from Obsidian Stack (src/Reverb.h, MIT, veltrea): its Plate type, the class Fdn with the
// kPlate lengths. The network is the same: a high-pass and a low-pass on the send, four allpass
// filters that spread the sound, then four delay lines that feed each other (a Householder
// matrix) with a low-pass in each loop so the high end dies first. Left and right are two
// networks of slightly different lengths, so the tail is wide. Mono in, stereo out
// (processStereo(): stereo in, stereo out).
//
// Changed for Acid Line, so that the player can set it:
//   * the pre-delay is not fixed (0.5 ms in Obsidian Stack) but 0 .. 500 ms. A long pre-delay
//     leaves the bass line dry and clear, and the reverb comes in after it;
//   * the decay time (0.5 .. 8 s) and the loop low-pass (Tone) are set while playing;
//   * the SDK's delay line is written out here, so this header needs only <cmath> and <vector>.
// Each plugin keeps its own copy: no shared code.
//
// prepare() allocates; process() does not.

#ifndef ACIDLINE_PLATE_REVERB_H
#define ACIDLINE_PLATE_REVERB_H

#include <algorithm>
#include <cmath>
#include <vector>

namespace platereverb {

constexpr double kPi = 3.14159265358979;
constexpr float  kMaxPreMs = 500.0f;

// Obsidian Stack's kPlate: lengths in ms (prime-ish so the echoes do not line up).
constexpr double kApMs[4]   = {3.1, 2.3, 8.9, 6.7};
constexpr double kLoopMs[4] = {23.1, 29.3, 33.7, 37.9};
constexpr double kHpHz = 250.0, kLpHz = 9500.0;
constexpr float  kApG = 0.72f;
// Obsidian Stack's level for the plate (about 3 dB below the dry sound at full level).
constexpr float  kGain = 0.41f;

struct Line
{
    std::vector<float> buf;
    int mask = 0, pos = 0;
    void prepare(int maxLen)
    {
        int size = 16;
        while (size < maxLen + 2) size <<= 1;
        buf.assign((size_t)size, 0.0f);
        mask = size - 1;
        pos = 0;
    }
    void reset() { for (float& v : buf) v = 0.0f; pos = 0; }
    void write(float x) { buf[(size_t)pos] = x; pos = (pos + 1) & mask; }
    float read(int d) const { return buf[(size_t)((pos - d) & mask)]; }
};

class Fdn
{
public:
    void prepare(double sr, double spread)
    {
        sr_ = sr;
        const double scale = sr / 1000.0 * spread;
        for (int i = 0; i < 4; ++i)
        {
            apLen_[i] = std::max(1, (int)(kApMs[i] * scale));
            ap_[i].prepare(apLen_[i] + 1);
            loopLen_[i] = std::max(1, (int)(kLoopMs[i] * scale));
            loop_[i].prepare(loopLen_[i] + 1);
        }
        hpA_ = (float)std::exp(-2.0 * kPi * kHpHz / sr);
        lpA_ = (float)std::exp(-2.0 * kPi * kLpHz / sr);
        setDecay(2.0);
        setDamp(9000.0);
        reset();
    }

    void reset()
    {
        for (int i = 0; i < 4; ++i) { ap_[i].reset(); loop_[i].reset(); damp_[i] = 0.0f; }
        hpX_ = hpY_ = lp_ = 0.0f;
    }

    // Seconds to fall 60 dB. Uses pow(): call it only when the value changed.
    void setDecay(double seconds)
    {
        for (int i = 0; i < 4; ++i)
            loopGain_[i] = (float)std::pow(10.0, -3.0 * (double)loopLen_[i] / (seconds * sr_));
    }
    void setDamp(double hz) { dampA_ = (float)std::exp(-2.0 * kPi * hz / sr_); }

    // The send filters only (the pre-delay sits between these and the network).
    float send(float x)
    {
        const float hp = hpA_ * (hpY_ + x - hpX_);
        hpX_ = x; hpY_ = hp;
        lp_ = hp + lpA_ * (lp_ - hp);
        return lp_;
    }

    float network(float s)
    {
        for (int i = 0; i < 4; ++i)
        {
            const float d = ap_[i].read(apLen_[i]);
            const float v = s + kApG * d;
            ap_[i].write(v);
            s = d - kApG * v;
        }
        float o[4], sum = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            const float d = loop_[i].read(loopLen_[i]);
            damp_[i] = d + dampA_ * (damp_[i] - d);
            if (std::fabs(damp_[i]) < 1.0e-15f) damp_[i] = 0.0f;   // no denormals in the tail
            o[i] = damp_[i] * loopGain_[i];
            sum += o[i];
        }
        const float h = 0.5f * sum;
        for (int i = 0; i < 4; ++i) loop_[i].write(o[i] - h + s);
        return 0.5f * (o[0] - o[1] + o[2] - o[3]);
    }

private:
    Line ap_[4], loop_[4];
    int apLen_[4] = {}, loopLen_[4] = {};
    float loopGain_[4] = {}, damp_[4] = {};
    float hpA_ = 0.0f, lpA_ = 0.0f, dampA_ = 0.0f;
    float hpX_ = 0.0f, hpY_ = 0.0f, lp_ = 0.0f;
    double sr_ = 44100.0;
};

class Reverb
{
public:
    void prepare(double sr)
    {
        sr_ = sr;
        fdn_[0].prepare(sr, 1.0);
        fdn_[1].prepare(sr, 1.071);
        pre_.prepare((int)std::ceil(kMaxPreMs * 0.001 * sr) + 4);
        preR_.prepare((int)std::ceil(kMaxPreMs * 0.001 * sr) + 4);
        decay_ = damp_ = -1.0f;
        reset();
    }

    void reset()
    {
        fdn_[0].reset(); fdn_[1].reset(); pre_.reset(); preR_.reset();
    }

    // Once per block. preMs 0..500, decay in s, dampHz: the loop low-pass.
    void setParams(float preMs, float decay, float dampHz)
    {
        if (preMs < 0.0f) preMs = 0.0f;
        if (preMs > kMaxPreMs) preMs = kMaxPreMs;
        preLen_ = std::max(1, (int)(preMs * 0.001f * (float)sr_));
        if (decay != decay_) { decay_ = decay; fdn_[0].setDecay(decay); fdn_[1].setDecay(decay); }
        if (dampHz != damp_) { damp_ = dampHz; fdn_[0].setDamp(dampHz); fdn_[1].setDamp(dampHz); }
    }

    // Wet signal only.
    void process(float x, float& l, float& r)
    {
        // Both networks share one send filter and one pre-delay (the send is mono).
        pre_.write(fdn_[0].send(x));
        const float s = pre_.read(preLen_);
        l = kGain * fdn_[0].network(s);
        r = kGain * fdn_[1].network(s);
    }

    // Stereo in, stereo out (added for Detonator, as AMP Quad Stack's StereoReverb): each side
    // goes through its own send filter and pre-delay, then each network is fed mostly by its
    // own side and a little by the other, so a stereo delay in front keeps its width.
    // With inL == inR this is the same as process(). Wet signal only.
    void processStereo(float inL, float inR, float& l, float& r)
    {
        pre_.write(fdn_[0].send(inL));
        preR_.write(fdn_[1].send(inR));
        const float sl = pre_.read(preLen_);
        const float sr = preR_.read(preLen_);
        l = kGain * fdn_[0].network(0.75f * sl + 0.25f * sr);
        r = kGain * fdn_[1].network(0.75f * sr + 0.25f * sl);
    }

private:
    Fdn fdn_[2];
    Line pre_, preR_;
    int preLen_ = 1;
    float decay_ = -1.0f, damp_ = -1.0f;
    double sr_ = 44100.0;
};

} // namespace platereverb

#endif
