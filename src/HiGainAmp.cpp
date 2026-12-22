// Detonator - a high-gain guitar amp simulator for the MPC, by veltrea.
//
// Copyright (c) 2026 veltrea. MIT License (see LICENSE in the project folder).
//
// The MPC's own Amp Sim does not reach high-gain distortion. This plugin adds
// it, using classic (non-neural) amp modelling so it stays light enough for
// the MPC's ARM processors.
//
// Signal flow (mono up to the cabinet: the guitar is mono; L and R are averaged
// in. The delay and the reverb make the output stereo):
//
//   in -> Input gain -> Low Cut (high-pass) -> Noise gate
//      -> booster pedal (TS9 / DS-1 / Dist+ / RAT / Eb, when Boost is On; Eb at 2x the sample rate)
//      -> [2x oversampled]  tight high-pass -> tube stage 1 -> filter
//                            -> tube stage 2 -> filter -> (tube stage 3)
//      -> tone stack (JCM800 / Bassman / Baxandall)
//      -> power stage (soft clip with sag) -> Presence (high shelf)
//      -> cabinet (impulse response convolution, or a light EQ model)
//      -> graphic EQ (when on: EQ Low Cut, 7 bands as on a Boss GE-7)
//      -> High Cut (low-pass) -> digital delay (mono or stereo)
//      -> plate reverb (stereo) -> Volume
//      -> fixed -9 dB output headroom (kOutputTrimDb) -> out L/R
//
// Third-party DSP (see THIRD_PARTY_LICENSES.md):
//   * ToobAmp by Robin E. R. Davies (MIT): the tube transfer curve and gain
//     stage (GainStage, TubeStageApproximation), the tone stacks
//     (ToneStackFilter, BaxandallToneStack), the noise gate (NoiseGate) and
//     the oversampling filters (LowPassFilter, DownsamplingLowPassFilter).
//     Used unmodified; only the LV2 plugin code around them is not used.
//   * FFTConvolver by HiFi-LoFi (MIT): the cabinet convolution.
//   * Cabinet impulse responses by Kristoffer Ekstrand / Adventure Kid
//     (CC-BY-4.0), as shipped with ToobAmp, in Content/cab/.

#include "mpc_plugin.h"
#include "mpc_resources.h"
#include "mpc_cabinets.h"
#include "mpc_footswitch.h"
#include "dsp/biquad.h"
#include "dsp/wav.h"

#include "third_party/toobamp/GainStage.h"
#include "third_party/toobamp/NoiseGate.h"
#include "third_party/toobamp/LsNumerics/ToneStackFilter.h"
#include "third_party/toobamp/LsNumerics/BaxandallToneStack.hpp"
#include "third_party/toobamp/Filters/LowPassFilter.h"
#include "third_party/toobamp/Filters/DownsamplingLowPassFilter.h"
#include "third_party/fftconvolver/FFTConvolver.h"
#include "TubeScreamer.h"
#include "DS1.h"
#include "DistPlus.h"
#include "RatDSP.h"
#include "EpBoost.h"
#include "StereoDelay.h"
#include "dsp/delay_line.h"
#include "PlateReverb.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Parameters. The order is permanent once projects exist: append only.
// ---------------------------------------------------------------------------
enum ParamIndex
{
    kVolume = 0,  // output level, dB. Parameter 0 is nudged by the MPC on load: harmless.
    kGate,        // noise gate threshold, dB (minimum = off)
    kInput,       // input level into the amp, dB
    kGain,        // amount of distortion, 0..10 (drives all tube stages)
    kStages,      // number of tube stages: 2 or 3
    kBass,        // tone stack, 0..10
    kMid,         // tone stack, 0..10
    kTreble,      // tone stack, 0..10
    kStack,       // tone stack circuit: JCM800 / Bassman / Baxandall
    kPresence,    // high shelf after the power stage, 0..10
    kSag,         // power supply sag: compression when played hard, 0..10
    kCab,         // cabinet impulse response (or Off)
    kCabMode,     // cabinet model: IR (convolution) or EQ (light)
    kLowCut,      // high-pass on the input, Hz
    kCabFolder,   // folder of the cabinet list: choosing one moves Cab to its first file
    kCabStep,     // Prev / - / Next: moves Cab by one and goes back to "-"
    kNameSize,    // set by the plugin: the text size in which the cabinet name fits its window
    kFolderSize,  // set by the plugin: the text size in which the folder name fits its window
    // Pre-amp booster pedals (from Acid Line: TS9, DS-1, Dist+, RAT; MIT, veltrea).
    kBoost,       // Booster On/Off: Off / On (default Off: amp as before). Was Off / TS9 / DS-1 / Dist+ / RAT.
    kBoostDrive,  // pedal Drive / Distortion, 0..10
    kBoostTone,   // pedal Tone, 0..10 (10 = brightest; Dist+ has no tone control)
    kBoostLevel,  // pedal output level into the amp, dB (-12..+18)
    // Post-cab digital delay (from AMP Quad Stack, folder "Ebony Stack", src/Delay.h; MIT, veltrea).
    kDelayOn,     // Off / On
    kDelayTime,   // ms, 20..2000 (Stereo: the left delay)
    kDelayFb,     // feedback, 0..90 % (Stereo: the left delay)
    kDelayMix,    // repeat level, 0..100 %
    kDelayTone,   // brightness of the repeats, 0..10 (low-pass 1.5 kHz .. 12 kHz)
    // Post-cab stereo plate reverb (from Acid Line / Obsidian Stack; MIT, veltrea).
    kRevOn,       // Off / On
    kRevPre,      // pre-delay, ms, 0..500
    kRevDecay,    // decay time, s, 0.5..8
    kRevTone,     // tail damping, 0..10 (2 kHz .. 12 kHz)
    kRevMix,      // reverb level, 0..10
    // Stereo side of the digital delay (appended so the reverb keeps its indices).
    kDelayStereo, // Mono (one delay, repeats on both sides) / Stereo (two delays, left and right)
    kDelayTimeR,  // Stereo: the right delay's time, ms
    kDelayFbR,    // Stereo: the right delay's feedback, 0..90 %
    kDelayCross,  // Stereo: 0 % two separate delays .. 100 % ping-pong
    // High Cut after the cabinet (before Delay / Reverb): low-pass, 12 dB/oct. 20000 Hz = off.
    kHighCut,     // low-pass after the cabinet, Hz
    kBoostType,   // booster pedal while Boost is On: TS9 / DS-1 / Dist+ / RAT / Eb (kept when Boost is Off).
                  // Eb (added 2026-12-22) is the EP boost: Drive is its one knob, Tone its Bright switch made a knob.
    // Footswitch for the MPC's MIDI Learn (mpc_footswitch.h): a press flips Boost, then the
    // switch goes back to off. Appended after every other parameter.
    kSwBoost,     // Sw Boost: toggles Boost (suggested CC 108)
    // Added 2026-12-22: the graphic EQ after the cabinet (the same as Neural Capture's CAB EQ).
    // Appended after the footswitch so saved projects keep their indices.
    kGeqOn,       // Off / On. Off: not computed
    kGeqLowCut,   // Hz, 20 = off (24 dB per octave)
    kGeqBand0,    // 7 bands, kGeqBand0 .. kGeqBand0 + 6, dB
    kNumParams = kGeqBand0 + 7
};

constexpr float kGateOffDb = -80.0f;

const char* const kGeqNames[7] = {"100 Hz", "200 Hz", "400 Hz", "800 Hz", "1.6 kHz", "3.2 kHz", "6.4 kHz"};
constexpr float kGeqFreqs[7] = {100.0f, 200.0f, 400.0f, 800.0f, 1600.0f, 3200.0f, 6400.0f};

// Fixed output headroom, applied with Volume. With every 0..10 knob at 10, Input
// anywhere in its range, every stack and every cabinet, the loudest case (Baxandall, Sag 10,
// "Speaker 2") peaked at +7.8 dBFS before this trim, with the level test signal and with a
// recording of a distortion pedal from an MPC (measured 2026-12-09, all knobs at 0, 5 and 10).
// -9 dB keeps that case near -1 dBFS, so the default Volume of 0 dB never clips; users can
// still raise Volume on purpose.
constexpr float kOutputTrimDb = -9.0f;

// Signal into the power stage, and the make-up after it that keeps the default settings as loud
// as before kPowerIn was added (+2.8 dB, measured with a distortion pedal recording, Gain 7).
constexpr float kPowerIn     = 0.25f;
constexpr float kPowerMakeup = 1.38f;

// Built-in cabinet impulse responses in Content/cab/ (CC-BY-4.0, Adventure Kid).
// kBuiltinTrimDb: loudness matching. With peak normalisation alone the cabinets still differed by 14 dB
// in loudness (K-weighted, as LUFS), because their curves differ in shape, not only in height.
// Each value brings its cabinet to about -16 LUFS (before the -9 dB kOutputTrimDb) with plucked power
// chords at the default settings (measured with tests/cab_level_test.cpp, 2026-12-05).
// The user's own WAV files follow them in the list (framework/mpc_cabinets.h), as many as there are.
constexpr mpc::IrLibrary::Builtin kBuiltin[] = {
    {"Modern UK 2",  "Modern UK 002"},
    {"Modern US 2",  "Modern US 002"},
    {"Modern US 3",  "Modern US 003"},
    {"80s UK 2",     "80s UK 002"},
    {"80s US 2",     "80s US 002"},
    {"Vintage UK 2", "Vintage UK 002"},
    {"Vintage US 2", "Vintage US 002"},
    {"Speaker 2",    "Speaker 002"},
    {"Speaker 1",    "Speaker 001"},
    {"Modern UK 1",  "Modern UK 001"},
    {"Modern US 1",  "Modern US 001"},
    {"Modern US 4",  "Modern US 004"},
    {"80s UK 1",     "80s UK 001"},
    {"80s US 1",     "80s US 001"},
    {"Vintage UK 1", "Vintage UK 001"},
    {"Vintage US 1", "Vintage US 001"},
    {"Radio",        "Radio 001"},
};
constexpr float kBuiltinTrimDb[] = {
    +7.5f, +6.0f, +7.0f, +7.3f, +4.8f, +5.9f, +2.5f, +0.0f, +8.1f,
    +10.5f, +9.8f, +8.2f, +9.3f, +9.8f, +9.8f, +8.3f, -3.2f
};
constexpr int kNumBuiltin = (int)(sizeof(kBuiltin) / sizeof(kBuiltin[0]));
static_assert(sizeof(kBuiltinTrimDb) / sizeof(kBuiltinTrimDb[0]) == kNumBuiltin, "trim table mismatch");
constexpr int kIrMaxLen = 2048;       // IR samples kept (about 46 ms at 44.1 kHz): CPU budget on 32-bit MPCs
constexpr int kConvBlock = 128;       // convolver partition size
constexpr int kOversample = 2;        // preamp oversampling factor

// One-pole filters for the coupling capacitors between the tube stages.
struct OnePoleHp
{
    float a = 0.0f, x1 = 0.0f, y1 = 0.0f;
    void set(double sr, float hz) { a = (float)std::exp(-2.0 * 3.14159265358979 * hz / sr); }
    float process(float x) { float y = a * (y1 + x - x1); x1 = x; y1 = y; return y; }
    void reset() { x1 = y1 = 0.0f; }
};
struct OnePoleLp
{
    float a = 0.0f, y1 = 0.0f;
    void set(double sr, float hz) { a = (float)std::exp(-2.0 * 3.14159265358979 * hz / sr); }
    float process(float x) { y1 = x + a * (y1 - x); return y1; }
    void reset() { y1 = 0.0f; }
};

// Windowed-sinc resampling of an impulse response (used only in prepare()).
std::vector<float> resampleIr(const std::vector<float>& in, double fromRate, double toRate)
{
    if (in.empty() || std::fabs(fromRate - toRate) < 0.5) return in;
    const double ratio = toRate / fromRate;
    const size_t outLen = (size_t)std::ceil(in.size() * ratio);
    const double cutoff = std::min(1.0, ratio);   // anti-alias when downsampling
    const int half = 16;
    std::vector<float> out(outLen, 0.0f);
    for (size_t n = 0; n < outLen; ++n)
    {
        const double t = n / ratio;
        const long c = (long)std::floor(t);
        double acc = 0.0;
        for (long k = c - half + 1; k <= c + half; ++k)
        {
            if (k < 0 || k >= (long)in.size()) continue;
            const double x = t - (double)k;
            const double px = 3.14159265358979 * x * cutoff;
            const double sinc = (std::fabs(px) < 1e-9) ? 1.0 : std::sin(px) / px;
            const double w = 0.5 * (1.0 + std::cos(3.14159265358979 * x / half));   // Hann
            acc += in[(size_t)k] * sinc * w * cutoff;
        }
        out[n] = (float)acc;
    }
    return out;
}

float dbToGain(float dB) { return std::pow(10.0f, dB / 20.0f); }

// Output levels of the three cabinet paths, chosen so the amp (whose power stage
// swings to about +/-1) comes out with headroom, near -12 dBFS RMS at default settings.
constexpr float kCabPeakGain = 0.35f;   // IR: gain at the cabinet's loudest frequency
constexpr float kEqCabGain   = 0.122f;  // EQ cabinet (its curve peaks near +4 dB); about -16 LUFS like the IRs
constexpr float kNoCabGain   = 0.144f;  // Cab Off; about -16 LUFS like the IRs

// Largest magnitude of the IR's frequency response between 60 Hz and 8 kHz
// (direct DFT on 200 log-spaced frequencies; prepare() only).
float peakResponse(const std::vector<float>& ir, double sr)
{
    double best = 0.0;
    const int nf = 200;
    for (int k = 0; k < nf; ++k)
    {
        const double f = 60.0 * std::pow(8000.0 / 60.0, (double)k / (nf - 1));
        const double w = 2.0 * 3.14159265358979 * f / sr;
        double re = 0.0, im = 0.0;
        for (size_t n = 0; n < ir.size(); ++n) { re += ir[n] * std::cos(w * n); im -= ir[n] * std::sin(w * n); }
        best = std::max(best, std::sqrt(re * re + im * im));
    }
    return (float)best;
}

// Average magnitude of a user IR's response between 300 Hz and 3 kHz (loader thread / prepare() only).
// User IRs are scaled to kUserCabMidGain so they sit near the same loudness as the built-in cabinets.
constexpr float kUserCabMidGain = 0.214f;

float midLevel(const std::vector<float>& ir, double sr)
{
    double sum = 0.0;
    const int nf = 40;
    for (int k = 0; k < nf; ++k)
    {
        const double f = 300.0 * std::pow(10.0, (double)k / (nf - 1));
        const double w = 2.0 * 3.14159265358979 * f / sr;
        double re = 0.0, im = 0.0;
        for (size_t n = 0; n < ir.size(); ++n) { re += ir[n] * std::cos(w * n); im -= ir[n] * std::sin(w * n); }
        sum += std::sqrt(re * re + im * im);
    }
    return (float)(sum / nf);
}

// Reads an impulse response, resamples it to sr, trims and levels it.
std::unique_ptr<fftconvolver::FFTConvolver> loadCabinet(const std::string& path, double sr)
{
    ::dsp::WavData wav;
    if (!::dsp::loadWav(path, wav) || wav.channels.empty() || wav.numFrames() < 8)
    {
        mpc::log("AMP Detonator: cannot read IR %s", path.c_str());
        return nullptr;
    }
    std::vector<float>& raw = wav.channels[0];
    const double rate = wav.sampleRate > 0 ? wav.sampleRate : 44100.0;
    const size_t keep = (size_t)std::ceil(kIrMaxLen * rate / 44100.0) + 64;
    if (raw.size() > keep) raw.resize(keep);
    std::vector<float> ir = resampleIr(raw, rate, sr);
    if ((int)ir.size() > kIrMaxLen) ir.resize((size_t)kIrMaxLen);

    // Check if this is one of the 17 built-in IRs (which have calibrated peak + trimDb matching).
    int builtinIdx = -1;
    const std::string builtinDir = mpc::contentPath("cab");
    for (int i = 0; i < kNumBuiltin; ++i)
    {
        if (path == builtinDir + "/" + kBuiltin[i].file + ".wav") { builtinIdx = i; break; }
    }

    if (builtinIdx >= 0)
    {
        const size_t fade = std::min<size_t>(64, ir.size());
        for (size_t k = 0; k < fade; ++k) ir[ir.size() - 1 - k] *= (float)k / (float)fade;
        const float peak = peakResponse(ir, sr);
        const float norm = (peak > 1e-9f ? kCabPeakGain / peak : 1.0f) * dbToGain(kBuiltinTrimDb[builtinIdx]);
        for (float& v : ir) v *= norm;
    }
    else
    {
        const size_t fade = std::min<size_t>(256, ir.size());
        for (size_t k = 0; k < fade; ++k) ir[ir.size() - 1 - k] *= (float)k / (float)fade;
        const float lvl = midLevel(ir, sr);
        const float norm = lvl > 1e-9f ? kUserCabMidGain / lvl : kUserCabMidGain;
        for (float& v : ir) v *= norm;
    }

    auto conv = std::make_unique<fftconvolver::FFTConvolver>();
    if (!conv->init(kConvBlock, ir.data(), ir.size())) return nullptr;
    return conv;
}

} // namespace

class HiGainAmp : public mpc::Plugin
{
public:
    HiGainAmp() : mpc::Plugin(makeInfo())
    {
        cabs_.scan(mpc::contentPath("cab"), kBuiltin, kNumBuiltin, userFolders());

        addParam(mpc::floatParam ("volume",   "Output",   -40.0f, 6.0f,  0.0f, "dB", 1));
        addParam(mpc::floatParam ("gate",     "Gate",     kGateOffDb, -30.0f, -70.0f, "dB", 1));   // 1 decimal: with 0 the host sees 51 steps and treats it as a list
        addParam(mpc::floatParam ("input",    "Input Trim",    -12.0f, 12.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam ("gain",     "Gain",     0.0f, 10.0f, 6.0f, "", 1));
        addParam(mpc::choiceParam("stages",   "Stages",   {"2 Stages", "3 Stages"}, 1));
        addParam(mpc::floatParam ("bass",     "Bass",     0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::floatParam ("mid",      "Mid",      0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::floatParam ("treble",   "Treble",   0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::choiceParam("stack",    "Stack",    {"JCM800", "Bassman", "Baxandall"}, 0));
        addParam(mpc::floatParam ("presence", "Presence", 0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::floatParam ("sag",      "Sag",      0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::choiceParam("cab",      "Cab",      cabs_.labels(), 0));
        addParam(mpc::choiceParam("cabmode",  "Cab Mode", {"IR", "EQ"}, 0));
        addParam(mpc::logParam   ("lowcut",   "Low Cut",  20.0f, 200.0f, 80.0f, "Hz", 0));
        addParam(mpc::choiceParam("cabfolder", "Cab Folder", cabs_.folders(), 0));
        addParam(mpc::choiceParam("cabstep",   "Cab Step",   {"Prev", "-", "Next"}, 1));
        addParam(mpc::choiceParam("namesize",  "Name Size",  mpc::kTextSizes, 0));
        addParam(mpc::choiceParam("foldersize","Folder Size", mpc::kTextSizes, 0));
        addParam(mpc::choiceParam("boost",     "Boost",       {"Off", "On"}, 0));
        addParam(mpc::floatParam ("bdrive",    "Boost Drive", 0.0f, 10.0f, 2.0f, "", 1));
        addParam(mpc::floatParam ("btone",     "Boost Tone",  0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::floatParam ("blevel",    "Boost Level", -12.0f, 18.0f, 6.0f, "dB", 1));
        addParam(mpc::choiceParam("delay",     "Delay",       {"Off", "On"}, 0));
        addParam(mpc::logParam   ("dtime",     "Delay Time",  20.0f, 2000.0f, 380.0f, "ms", 0));
        addParam(mpc::floatParam ("dfb",       "Feedback",    0.0f, 90.0f, 30.0f, "%", 0));
        addParam(mpc::floatParam ("dmix",      "Delay Mix",   0.0f, 100.0f, 30.0f, "%", 0));
        addParam(mpc::floatParam ("dtone",     "Delay Tone",  0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::choiceParam("reverb",    "Reverb",      {"Off", "On"}, 1));
        addParam(mpc::floatParam ("rpre",      "Rev PreDelay", 0.0f, 500.0f, 30.0f, "ms", 0));
        addParam(mpc::logParam   ("rdecay",    "Rev Decay",   0.5f, 8.0f, 2.5f, "s", 1));
        addParam(mpc::floatParam ("rtone",     "Rev Tone",    0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::floatParam ("rmix",      "Rev Mix",     0.0f, 10.0f, 0.0f, "", 1));
        addParam(mpc::choiceParam("dstereo",   "Delay Mode",  {"Mono", "Stereo"}, 1));
        addParam(mpc::logParam   ("dtimer",    "Time R",      20.0f, 2000.0f, 285.0f, "ms", 0));
        addParam(mpc::floatParam ("dfbr",      "Feedback R",  0.0f, 90.0f, 30.0f, "%", 0));
        addParam(mpc::floatParam ("dcross",    "Cross",       0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::logParam   ("highcut",   "High Cut",    2000.0f, 20000.0f, 20000.0f, "Hz", 0));
        addParam(mpc::choiceParam("btype",     "Boost Type",  {"TS9", "DS-1", "Dist+", "RAT", "Eb"}, 0));
        addParam(mpc::boolParam  ("sw_boost",  "Sw Boost",    false));
        fsw_.addToggle(kSwBoost, kBoost);
        addParam(mpc::choiceParam("geq",       "EQ",          {"Off", "On"}, 0));
        addParam(mpc::logParam   ("geqlowcut", "EQ Low Cut",  20.0f, 300.0f, 20.0f, "Hz", 0));
        for (int b = 0; b < 7; ++b)
            addParam(mpc::floatParam(("band" + std::to_string(b)).c_str(), kGeqNames[b], -15.0f, 15.0f, 0.0f, "dB", 1));

        auto program = [this](const char* name, std::initializer_list<std::pair<int, float>> overrides)
        {
            std::vector<float> v((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) v[(size_t)i] = param(i).def;
            for (const auto& o : overrides) v[(size_t)o.first] = o.second;
            addProgram(name, std::move(v));
        };
        program("Lead",         {{kGain, 7.0f}, {kMid, 6.0f}, {kTreble, 6.0f}, {kPresence, 6.0f}});
        program("Rhythm",       {{kGate, -65.0f}, {kGain, 5.5f}, {kBass, 6.0f}, {kMid, 4.0f}, {kTreble, 6.0f}, {kSag, 2.0f}, {kCab, 1.0f}, {kLowCut, 90.0f}});
        program("Tight",        {{kGate, -60.0f}, {kInput, 3.0f}, {kGain, 6.0f}, {kBass, 4.0f}, {kMid, 6.0f}, {kTreble, 7.0f}, {kPresence, 6.0f}, {kSag, 1.0f}, {kCab, 2.0f}, {kLowCut, 140.0f}});
        program("Crunch",       {{kGate, -80.0f}, {kGain, 3.0f}, {kStages, 0.0f}, {kStack, 1.0f}, {kSag, 4.0f}, {kCab, 5.0f}, {kLowCut, 60.0f}});
        program("Light EQ Cab", {{kCabMode, 1.0f}});
        program("TS9 Boosted Lead", {
            {kGate, -65.0f}, {kGain, 6.5f}, {kBass, 4.5f}, {kMid, 6.0f}, {kTreble, 6.0f}, {kPresence, 6.0f},
            {kBoost, 1.0f}, {kBoostType, 0.0f}, {kBoostDrive, 1.5f}, {kBoostTone, 6.0f}, {kBoostLevel, 6.0f},
            {kRevOn, 1.0f}, {kRevPre, 30.0f}, {kRevDecay, 1.8f}, {kRevTone, 5.0f}, {kRevMix, 3.0f}
        });
        program("RAT Fuzz", {
            {kGate, -65.0f}, {kGain, 4.5f}, {kStages, 0.0f}, {kStack, 1.0f}, {kBass, 5.5f}, {kMid, 5.5f}, {kTreble, 5.5f}, {kSag, 4.0f}, {kCab, 5.0f},
            {kBoost, 1.0f}, {kBoostType, 3.0f}, {kBoostDrive, 6.5f}, {kBoostTone, 5.5f}, {kBoostLevel, 3.0f}
        });
        program("Ambient Lead", {
            {kGate, -68.0f}, {kGain, 7.0f}, {kMid, 6.0f}, {kTreble, 6.0f}, {kPresence, 6.0f},
            {kBoost, 1.0f}, {kBoostType, 0.0f}, {kBoostDrive, 2.0f}, {kBoostTone, 6.0f}, {kBoostLevel, 3.0f},
            {kDelayOn, 1.0f}, {kDelayTime, 380.0f}, {kDelayFb, 40.0f}, {kDelayMix, 35.0f},
            {kRevOn, 1.0f}, {kRevPre, 40.0f}, {kRevDecay, 3.2f}, {kRevTone, 5.5f}, {kRevMix, 4.5f}
        });

        player_.onTick = [this] { releaseCabStep(); };
        player_.start();
    }

    ~HiGainAmp() override { player_.stop(); }

    // The cabinet is saved by name: adding or removing files moves the positions in the list.
    void saveExtraState(std::vector<uint8_t>& out) override
    {
        const std::string text = "cab=" + (missing_.load() ? missingKey_ : cabs_.item(getInt(kCab)).key);
        out.assign(text.begin(), text.end());
    }

    // A saved preset or a project was loaded. The framework sets the values but does not
    // tell the MPC, so its screen kept the old values until the plugin was opened again
    // (seen in Neural Capture 2026-12-21). Tell it about every parameter once everything is loaded.
    void loadExtraState(const uint8_t* data, size_t size) override
    {
        readExtraState(data, size);
        for (int k = 0; k < numParams(); ++k) notifyHostParameterChanged(k);
    }

    void stateLoadedWithoutExtra() override
    {
        for (int k = 0; k < numParams(); ++k) notifyHostParameterChanged(k);
    }

    void readExtraState(const uint8_t* data, size_t size)
    {
        const std::string text(reinterpret_cast<const char*>(data), size);
        if (text.compare(0, 4, "cab=") != 0) return;
        const std::string key = text.substr(4, text.find('\n') == std::string::npos ? std::string::npos : text.find('\n') - 4);
        const int i = cabs_.find(key);
        if (i >= 0) { chooseCabinet(i); return; }
        mpc::log("AMP Detonator: the project's cabinet is not there: %s", key.c_str());
        chooseCabinet(0);
        missingKey_ = key;      // kept until another cabinet is chosen, so saving does not lose it
        missing_.store(true);
    }

    // Cab Folder and Cab move each other: the program's Cab is the one that counts.
    void programLoaded(int i) override
    {
        const auto& v = programs_[(size_t)i].plainValues;
        chooseCabinet((size_t)kCab < v.size() ? (int)std::lround(v[kCab]) : 0);
    }

    bool formatValue(int index, float plainValue, std::string& out) override
    {
        if (index == kGate && plainValue <= kGateOffDb + 0.5f) { out = "Off"; return true; }
        return false;
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        sampleRate_ = sampleRate;
        maxBlock_ = std::max(1, maxBlockSize);
        mono_.assign((size_t)maxBlock_, 0.0f);
        cabOut_.assign((size_t)maxBlock_, 0.0f);

        const double os = sampleRate * kOversample;
        upFilter_.SetSampleRate((float)os);
        upFilter_.SetCutoffFrequency(16000.0f);
        downFilter_.SetSampleRate((float)os);
        for (auto& s : stages_) { s.SetSampleRate(sampleRate); s.SetShape(toob::GainStage::EShape::TUBE); }
        tightHp_.set(os, 120.0f);
        inter1Hp_.set(os, 60.0f);
        inter1Lp_.set(os, 9000.0f);
        inter2Hp_.set(os, 40.0f);
        inter2Lp_.set(os, 7000.0f);

        gate_.SetSampleRate(sampleRate);
        toneStack_.SetSampleRate((float)sampleRate);
        baxandall_.SetSampleRate(sampleRate);

        // EQ cabinet (light alternative to the IR): a closed-back 4x12-ish curve.
        eqCab_[0].setCoeffs(mpc::dsp::BiquadCoeffs::highpass(sampleRate, 75.0f, 0.8f));
        eqCab_[1].setCoeffs(mpc::dsp::BiquadCoeffs::peak(sampleRate, 110.0f, 1.0f, 3.0f));
        eqCab_[2].setCoeffs(mpc::dsp::BiquadCoeffs::peak(sampleRate, 2300.0f, 1.4f, 4.0f));
        eqCab_[3].setCoeffs(mpc::dsp::BiquadCoeffs::lowpass(sampleRate, 5000.0f, 0.7f));
        eqCab_[4].setCoeffs(mpc::dsp::BiquadCoeffs::lowpass(sampleRate, 5500.0f, 0.9f));

        ts_.prepare(sampleRate);
        ts_.setModel(true);       // TS9
        ds_.prepare(sampleRate);
        dp_.prepare(sampleRate);
        rat_.prepare(sampleRate);
        ep_.prepare(2.0 * sampleRate);
        delay_.prepare(sampleRate);
        stereoDelay_.prepare(sampleRate);
        reverb_.prepare(sampleRate);
        fxSmooth_ = 1.0f - std::exp(-1.0f / (0.010f * (float)sampleRate));
        boostDrive_ = boostTone_ = -1.0f;

        lastStack_ = -1;          // force tone stack and gain updates on the first block
        lastGain_ = -1.0f;
        lastStages_ = -1;
        lastGate_ = 1.0f;
        lastPresence_ = -1.0f;
        lastLowCut_ = -1.0f;
        lastHighCut_ = -1.0f;
        lastGeq_.fill(-1000.0f);  // force the graphic EQ's filters on the first block
        prepared_ = true;
        fitNames(false);
        player_.request(cabs_.clampIndex(getInt(kCab)));
        player_.prepare(sampleRate_, maxBlock_, 1.0f, kNoCabGain);
        reset();
    }

    void reset() override
    {
        upFilter_.Reset();
        downFilter_.Reset();
        for (auto& s : stages_) s.Reset();
        tightHp_.reset(); inter1Hp_.reset(); inter1Lp_.reset(); inter2Hp_.reset(); inter2Lp_.reset();
        gate_.Reset();
        toneStack_.Reset();
        baxandall_.Reset();
        lowCut_.reset();
        highCut_.reset();
        presence_.reset();
        for (auto& b : eqCab_) b.reset();
        for (auto& b : geq_) b.reset();
        player_.reset();
        ts_.reset(); ds_.reset(); dp_.reset(); rat_.reset(); ep_.reset(); osEp_.reset();
        delay_.reset();
        stereoDelay_.reset();
        reverb_.reset();
        delayMix_ = 0.0f;
        boostLevel_ = dbToGain(mpc::clamp(get(kBoostLevel), -12.0f, 18.0f));
        revMix_     = 0.0f;
        sagEnv_ = 0.0f;
        volume_ = dbToGain(get(kVolume) + kOutputTrimDb);
        input_  = dbToGain(get(kInput));
    }

    void process(mpc::ProcessContext& ctx) override
    {
        fsw_.process(*this);   // footswitches pressed since the last block act now and go back to off
        const int n = std::min(ctx.numFrames, maxBlock_);
        updateControls();
        const float boostLevelTarget = updateBoost();
        const float revMixTarget     = updateDelayReverb();

        const float targetVol = dbToGain(get(kVolume) + kOutputTrimDb);
        const float targetIn  = dbToGain(get(kInput));
        const bool  threeStages = getInt(kStages) == 1;
        const int   stack = getInt(kStack);
        const float sag = get(kSag) * 0.1f;
        const float powerDrive = 2.5f;
        const float sagRelease = (float)std::exp(-1.0 / (0.15 * sampleRate_));
        const float sagAttack  = (float)std::exp(-1.0 / (0.01 * sampleRate_));
        const float smooth = 0.002f;

        // ---- amp, sample by sample, into mono_ -----------------------------
        for (int i = 0; i < n; ++i)
        {
            float x = 0.0f;
            int ins = 0;
            for (int ch = 0; ch < ctx.numInputs && ch < 2; ++ch)
                if (ctx.inputs && ctx.inputs[ch]) { x += ctx.inputs[ch][i]; ++ins; }
            if (ins > 1) x *= 0.5f;

            input_ += smooth * (targetIn - input_);
            x = lowCut_.process(x * input_);
            x = gate_.Tick(x);

            if (boost_ != 0)
            {
                const float dry = x;
                boostLevel_ += fxSmooth_ * (boostLevelTarget - boostLevel_);
                if (boostType_ == 0)
                    x = (float)ts_.process((greennine::real)(dry * kTsVoltsIn)) * kTsUnitsOut * boostLevel_ * kTsMakeup;
                else if (boostType_ == 1)
                    x = (float)ds_.process((orangeds::real)(dry * kDsVoltsIn)) * boostLevel_ * kDsMakeup;
                else if (boostType_ == 2)
                    x = (float)dp_.process((mustarddist::real)(dry * kDpIn)) * boostLevel_ * kDpMakeup;
                else if (boostType_ == 3)
                    x = (float)rat_.process((ratdist::real)(dry * kRatVoltsIn)) * boostLevel_ * kRatMakeup;
                else
                {
                    float u[2];
                    osEp_.up(dry * kEpVoltsIn, u);
                    u[0] = ep_.process(u[0]);
                    u[1] = ep_.process(u[1]);
                    x = osEp_.down(u) * boostLevel_ * kEpMakeup;
                }
            }

            // Preamp at 2x the sample rate to keep aliasing down (ToobAmp's GainStage uses 4x;
            // 2x halves the cost on the MPC). The 6th-order elliptic decimator then cuts near 8.8 kHz.
            double y = 0.0;
            for (int k = 0; k < kOversample; ++k)
            {
                float s = (float)upFilter_.Tick(x);
                s = tightHp_.process(s);
                s = (float)stages_[0].GainFn(s);
                s = inter1Lp_.process(inter1Hp_.process(s));
                s = (float)stages_[1].GainFn(s);
                if (threeStages)
                {
                    s = inter2Lp_.process(inter2Hp_.process(s));
                    s = (float)stages_[2].GainFn(s);
                }
                y = downFilter_.Tick(s);
            }
            float v = (float)y;

            // Tone stack (passive stacks lose level; made up here).
            v = (stack == 2) ? (float)baxandall_.Tick(v) : (float)toneStack_.Tick(v) * 4.0f;

            // Power stage: soft clip whose drive drops as the "supply" sags.
            // kPowerIn scales the preamp + tone stack signal (about 1.1 RMS at the default Gain) down
            // before the clip. Without it the power stage clipped so hard that it flattened the tone
            // stack: Stack and Bass/Mid/Treble changed the sound by 1-3 dB only (measured 2026-12-09).
            v *= kPowerIn;
            const float a = std::fabs(v);
            sagEnv_ = (a > sagEnv_) ? a + sagAttack * (sagEnv_ - a) : a + sagRelease * (sagEnv_ - a);
            const float drive = powerDrive * (1.0f - 0.6f * sag * std::min(1.0f, sagEnv_));
            v = std::tanh(v * drive) / std::tanh(drive) * kPowerMakeup;
            v = presence_.process(v);

            mono_[(size_t)i] = v;
        }

        // ---- cabinet ---------------------------------------------------------
        const int cab = cabs_.clampIndex(getInt(kCab));
        const bool eqMode = getInt(kCabMode) == 1;
        if (cab != cabs_.off() && eqMode)
        {
            for (int i = 0; i < n; ++i)
            {
                float v = mono_[(size_t)i];
                for (auto& b : eqCab_) v = b.process(v);
                cabOut_[(size_t)i] = v * kEqCabGain;
            }
        }
        else
        {
            player_.process(mono_.data(), cabOut_.data(), n);
        }

        // Graphic EQ (Neural Capture's CAB EQ): EQ Low Cut and 7 bands. Not computed when Off.
        if (getInt(kGeqOn) == 1)
            for (int i = 0; i < n; ++i)
            {
                float v = cabOut_[(size_t)i];
                for (auto& b : geq_) v = b.process(v);
                cabOut_[(size_t)i] = v;
            }

        // High Cut: 12 dB/oct low-pass after the cabinet, before Delay / Reverb. At 20 kHz it is off.
        if (highCutOn_)
            for (int i = 0; i < n; ++i) cabOut_[(size_t)i] = highCut_.process(cabOut_[(size_t)i]);

        // ---- post-cab FX (digital delay -> stereo plate reverb) + output ------
        // As AMP Quad Stack's stereo pedalboard: the cabinet (mono) feeds the delay, whose repeats
        // go to L and R; the reverb takes that stereo pair. Mix levels glide over ~10 ms.
        const float dMixT = delayOn_ ? delayMixTarget_ : 0.0f;
        const float rMixT = revOn_ ? revMixTarget : 0.0f;
        // Reverb is On by default with Rev Mix 0 (dry): it only runs once Rev Mix is turned up, and stops
        // again once Rev Mix is back at 0 and faded out. Switching Reverb Off mutes it at once.
        if (revOn_ && !revRun_ && revMixTarget > 1.0e-6f) { reverb_.reset(); revMix_ = 0.0f; revRun_ = true; }
        for (int i = 0; i < n; ++i)
        {
            const float x = cabOut_[(size_t)i];
            float l = x, r = x;
            if (delayRun_)
            {
                delayMix_ += fxSmooth_ * (dMixT - delayMix_);
                float dl, dr;
                if (delayStereo_) { stereoDelay_.process(x, dl, dr); }
                else              { dl = dr = delay_.process(x); }
                l += delayMix_ * dl;
                r += delayMix_ * dr;
            }
            if (revRun_)
            {
                revMix_ += fxSmooth_ * (rMixT - revMix_);
                float wl, wr;
                reverb_.processStereo(l, r, wl, wr);
                l += wl * revMix_;
                r += wr * revMix_;
            }
            volume_ += smooth * (targetVol - volume_);
            l *= volume_;
            r *= volume_;
            if (delayRun_ || revRun_)
            {
                if (std::fabs(l) < 1e-20f) l = 0.0f;
                if (std::fabs(r) < 1e-20f) r = 0.0f;
            }
            if (ctx.numOutputs > 0) ctx.outputs[0][i] = l;
            if (ctx.numOutputs > 1) ctx.outputs[1][i] = r;
            for (int ch = 2; ch < ctx.numOutputs; ++ch) ctx.outputs[ch][i] = 0.5f * (l + r);
        }
        for (int ch = 0; ch < ctx.numOutputs; ++ch)
            for (int i = n; i < ctx.numFrames; ++i) ctx.outputs[ch][i] = 0.0f;
        // Switched off and faded out: stop running the delay and clear it for the next switch-on.
        if (delayRun_ && !delayOn_ && delayMix_ < 1.0e-4f) { delayRun_ = false; delay_.reset(); stereoDelay_.reset(); }
        if (revRun_ && (!revOn_ || (revMixTarget <= 1.0e-6f && revMix_ <= 1.0e-4f))) { revRun_ = false; reverb_.reset(); revMix_ = 0.0f; }
    }

    void parameterChanged(int index, float plainValue) override
    {
        if (fsw_.parameterChanged(*this, index, plainValue)) return;
        if (index == kCabStep)
        {
            const int d = (int)std::lround(plainValue) - 1;
            if (d == 0) return;
            // A push button: it springs back at once, so it is never saved as pressed, and the MPC is
            // told a moment later, outside its own call. Before prepare() it stays where it is put:
            // the build tool reads the names of its positions that way.
            if (!prepared_) return;
            set(kCabStep, 1.0f);
            stepTicks_.store(2);
            moveCabinet(cabs_.clampIndex(getInt(kCab) + d));
            return;
        }
        if (syncing_) return;
        if (index == kNameSize || index == kFolderSize) { if (prepared_) fitNames(true); return; }
        if (index == kCab) { missing_.store(false); showCabinet(); return; }
        if (index == kCabFolder)
        {
            const int f = (int)std::lround(plainValue);
            if (f != cabs_.item(getInt(kCab)).folder) moveCabinet(cabs_.firstInFolder(f));
        }
    }

private:
    mpc::Footswitches fsw_;

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "AMP Detonator";
        info.vendor       = "veltrea";
        info.uniqueId     = MPC_FOURCC(kUid[0], kUid[1], kUid[2], kUid[3]);
        info.version      = 901;
        info.isInstrument = false;
        info.numInputs    = 2;
        info.numOutputs   = 2;
        info.tailSamples  = kIrMaxLen;
        return info;
    }

    static constexpr char kUid[5] = "Vyj0";

    // Plays the Cab choice's file and shows its folder on Cab Folder.
    void showCabinet()
    {
        const int i = getInt(kCab);
        player_.request(i);
        fitNames(true);
        const int f = cabs_.item(i).folder;
        if (getInt(kCabFolder) == f) return;
        syncing_ = true;
        set(kCabFolder, (float)f);
        syncing_ = false;
        notifyHostParameterChanged(kCabFolder);
    }

    void moveCabinet(int i)      // Cab Folder or Cab Step was used
    {
        if (i == getInt(kCab)) return;
        set(kCab, (float)i);
        notifyHostParameterChanged(kCab);
    }

    void chooseCabinet(int i)    // a program or a project was loaded
    {
        missing_.store(false);
        syncing_ = true;
        if (getInt(kCab) != i) set(kCab, (float)i);
        const int f = cabs_.item(i).folder;
        if (getInt(kCabFolder) != f) set(kCabFolder, (float)f);
        if (getInt(kCabStep) != 1) set(kCabStep, 1.0f);
        syncing_ = false;
        fitNames(false);
        player_.request(getInt(kCab));
    }

    // Long names are shown in smaller text (ui.json "textFit").
    void fitNames(bool tellHost)
    {
        const mpc::IrLibrary::Item& it = cabs_.item(getInt(kCab));
        const int want[2] = {mpc::textSize(it.label), mpc::textSize(cabs_.folders()[(size_t)it.folder])};
        const int index[2] = {kNameSize, kFolderSize};
        for (int k = 0; k < 2; ++k)
        {
            if (getInt(index[k]) == want[k]) continue;
            syncing_ = true;
            set(index[k], (float)want[k]);
            syncing_ = false;
            if (tellHost) notifyHostParameterChanged(index[k]);
        }
    }

    void releaseCabStep()        // the cabinet loader's thread, every 20 ms
    {
        if (stepTicks_.load() <= 0 || stepTicks_.fetch_sub(1) != 1) return;
        notifyHostParameterChanged(kCabStep);
    }

    // "VST2 Plugins/Cab IRs" is shared with Plexi Stack and the other veltrea amp plugins.
    std::vector<std::string> userFolders() const
    {
        std::vector<std::string> f;
        f.push_back(mpc::contentPath("IR/User"));
        const std::string p = userPresetFolder();
        if (!p.empty()) f.push_back(p + "/IR");
        const std::string plugin = mpc::pluginFolder();
        if (!plugin.empty())
        {
            const std::string parent = mpc::detail::parentOf(plugin);
            f.push_back((parent == "/" ? std::string() : parent) + "/Cab IRs");
        }
        return f;
    }

    // Recomputes coefficients when a control moved. Called at the start of each block.
    void updateControls()
    {
        const float gain = get(kGain) * 0.1f;
        const int stages = getInt(kStages);
        if (gain != lastGain_ || stages != lastStages_)
        {
            // Each stage is normalised to +/-1 by GainStage; the input gain into each grows with Gain.
            stages_[0].SetGain(0.35f + 0.55f * gain);
            stages_[1].SetGain(0.30f + 0.60f * gain);
            stages_[2].SetGain(0.25f + 0.55f * gain);
            lastGain_ = gain;
            lastStages_ = stages;
        }

        const int stack = getInt(kStack);
        const float b = get(kBass) * 0.1f, m = get(kMid) * 0.1f, t = get(kTreble) * 0.1f;
        if (stack != lastStack_ || b != lastBass_ || m != lastMid_ || t != lastTreble_)
        {
            if (stack == 2) baxandall_.Design(b, m, t);
            else toneStack_.UpdateFilter(stack == 0 ? LsNumerics::ToneStackFilter::AmpModel::JCM800
                                                    : LsNumerics::ToneStackFilter::AmpModel::Bassman, b, m, t);
            if (stack != lastStack_) { toneStack_.Reset(); baxandall_.Reset(); }
            lastStack_ = stack; lastBass_ = b; lastMid_ = m; lastTreble_ = t;
        }

        const float gate = get(kGate);
        if (gate != lastGate_)
        {
            const bool on = gate > kGateOffDb + 0.5f;
            const bool wasOn = lastGate_ > kGateOffDb + 0.5f;
            if (on) gate_.SetGateThreshold(gate);
            if (on != wasOn || lastGate_ > 0.0f) gate_.SetEnabled(on);
            lastGate_ = gate;
        }

        const float presence = get(kPresence);
        if (presence != lastPresence_)
        {
            presence_.setCoeffs(mpc::dsp::BiquadCoeffs::highShelf(sampleRate_, 3000.0f, 0.7f, (presence - 5.0f) * 1.6f));
            lastPresence_ = presence;
        }

        const float lowCut = get(kLowCut);
        if (lowCut != lastLowCut_)
        {
            lowCut_.setCoeffs(mpc::dsp::BiquadCoeffs::highpass(sampleRate_, mpc::clamp(lowCut, 20.0f, 200.0f), 0.7071f));
            lastLowCut_ = lowCut;
        }

        const float highCut = get(kHighCut);
        if (highCut != lastHighCut_)
        {
            highCutOn_ = highCut < 19500.0f;
            highCut_.setCoeffs(mpc::dsp::BiquadCoeffs::lowpass(sampleRate_, mpc::clamp(highCut, 2000.0f, 20000.0f), 0.7071f));
            lastHighCut_ = highCut;
        }

        // Graphic EQ: new filters when EQ Low Cut or a band changed. Low Cut is two high-passes
        // (Butterworth Q 0.541 and 1.307: 24 dB per octave); 20 Hz is off.
        bool geqChanged = false;
        for (int k = 0; k < 8; ++k) geqChanged |= get(kGeqLowCut + k) != lastGeq_[(size_t)k];
        if (geqChanged)
        {
            using C = mpc::dsp::BiquadCoeffs;
            const float lc = get(kGeqLowCut);
            geq_[0].setCoeffs(lc > 20.5f ? C::highpass(sampleRate_, lc, 0.541f) : C::identity());
            geq_[1].setCoeffs(lc > 20.5f ? C::highpass(sampleRate_, lc, 1.307f) : C::identity());
            for (int b = 0; b < 7; ++b)
                geq_[(size_t)(2 + b)].setCoeffs(C::peak(sampleRate_, kGeqFreqs[b], 1.4f, get(kGeqBand0 + b)));
            for (int k = 0; k < 8; ++k) lastGeq_[(size_t)k] = get(kGeqLowCut + k);
        }
    }

    // Guitar-level calibration for the four pedals (1.0 digital = 1.0 V).
    // Makeup gains match all four to ~+1.5..+2.2 dB over dry at amp=0.2, Drive=5, Level=0 dB.
    static constexpr float  kTsVoltsIn  = 1.0f;
    static constexpr float  kTsUnitsOut = 0.5f;
    static constexpr float  kTsMakeup   = 1.0f;
    static constexpr float  kDsVoltsIn  = 1.0f;
    static constexpr float  kDsMakeup   = 0.9f;
    static constexpr double kDpIn       = 1.0 / mustarddist::c::InScale;
    static constexpr float  kDpMakeup   = 1.0f;
    static constexpr float  kRatVoltsIn = 1.0f;
    static constexpr float  kRatMakeup  = 0.30f;
    static constexpr float  kEpVoltsIn  = 1.0f;
    static constexpr float  kEpMakeup   = 1.0f;

    float updateBoost()
    {
        // boost_: 0 = booster Off (bypassed, no pedal runs), 1 = On. boostType_: 0 TS9, 1 DS-1, 2 Dist+, 3 RAT, 4 Eb.
        const int b = mpc::clamp(getInt(kBoost), 0, 1);
        const int t = mpc::clamp(getInt(kBoostType), 0, 4);
        if (b != boost_ || t != boostType_)
        {
            ts_.reset(); ds_.reset(); dp_.reset(); rat_.reset(); ep_.reset(); osEp_.reset();
        }
        boost_ = b;
        boostType_ = t;
        const float drive = mpc::clamp(get(kBoostDrive), 0.0f, 10.0f) * 0.1f;
        const float tone  = mpc::clamp(get(kBoostTone),  0.0f, 10.0f) * 0.1f;
        if (drive != boostDrive_)
        {
            boostDrive_ = drive;
            ts_.setDrive(drive); ds_.setDist(drive); dp_.setGain(drive); rat_.setDist(drive);
        }
        if (tone != boostTone_)
        {
            boostTone_ = tone;
            ts_.setTone(tone); ds_.setTone(tone); rat_.setTone(tone);
        }
        ep_.set(drive, tone);   // cheap: two pow() a block; the pedal follows the knobs smoothly
        const float level = dbToGain(mpc::clamp(get(kBoostLevel), -12.0f, 18.0f));
        ts_.setVolume((double)(kTsUnitsOut * level));
        return level;
    }

    float updateDelayReverb()
    {
        const bool dOn = mpc::clamp(getInt(kDelayOn), 0, 1) == 1;
        const bool st  = mpc::clamp(getInt(kDelayStereo), 0, 1) == 1;
        if (dOn && (!delayOn_ || st != delayStereo_))
        {
            if (!delayRun_) { delay_.reset(); stereoDelay_.reset(); delayMix_ = 0.0f; }
            delay_.snap(); stereoDelay_.snap();
        }
        delayOn_ = dOn;
        delayStereo_ = st;
        if (dOn) delayRun_ = true;
        delay_.set(get(kDelayTime), get(kDelayFb) * 0.01f, get(kDelayTone));
        stereoDelay_.set(get(kDelayTime), get(kDelayFb) * 0.01f, get(kDelayTimeR), get(kDelayFbR) * 0.01f,
                         get(kDelayCross) * 0.01f, get(kDelayTone));
        delayMixTarget_ = mpc::clamp(get(kDelayMix), 0.0f, 100.0f) * 0.01f;

        const bool rOn = mpc::clamp(getInt(kRevOn), 0, 1) == 1;
        if (rOn && !revOn_) { reverb_.reset(); revMix_ = 0.0f; }
        revOn_ = rOn;
        if (revOn_)
        {
            const float tone = mpc::clamp(get(kRevTone), 0.0f, 10.0f) * 0.1f;
            reverb_.setParams(get(kRevPre), mpc::clamp(get(kRevDecay), 0.5f, 8.0f),
                              2000.0f * std::pow(6.0f, tone));
        }
        const float m = mpc::clamp(get(kRevMix), 0.0f, 10.0f) * 0.1f;
        return std::pow(m, 2.5f);
    }

    greennine::Channel   ts_;
    orangeds::Channel    ds_;
    mustarddist::Channel dp_;
    ratdist::Channel     rat_;
    detonator::EpBoost   ep_;
    detonator::EpOversampler2x osEp_;
    ebony::DigitalDelay  delay_;
    ebony::StereoDelay   stereoDelay_;
    platereverb::Reverb  reverb_;
    int   boost_ = 0, boostType_ = 0;
    bool  delayOn_ = false, revOn_ = false;
    bool  delayRun_ = false, delayStereo_ = true;
    bool  revRun_ = false;
    float delayMix_ = 0.0f, delayMixTarget_ = 0.3f;
    float boostDrive_ = -1.0f, boostTone_ = -1.0f;
    float boostLevel_ = 1.0f;
    float revMix_ = 0.0f;
    float fxSmooth_ = 0.002f;

    double sampleRate_ = 44100.0;
    int    maxBlock_ = 512;

    toob::LowPassFilter              upFilter_;
    toob::DownsamplingLowPassFilter  downFilter_;
    std::array<toob::GainStage, 3>   stages_;
    OnePoleHp tightHp_, inter1Hp_, inter2Hp_;
    OnePoleLp inter1Lp_, inter2Lp_;
    toob::NoiseGate                  gate_;
    LsNumerics::ToneStackFilter      toneStack_;
    LsNumerics::BaxandallToneStack   baxandall_;
    mpc::dsp::Biquad lowCut_, presence_, highCut_;
    bool highCutOn_ = false;
    float lastHighCut_ = -1.0f;
    std::array<mpc::dsp::Biquad, 5>  eqCab_;
    std::array<mpc::dsp::Biquad, 9>  geq_;      // the graphic EQ: 2 for EQ Low Cut, 7 bands
    std::array<float, 8> lastGeq_{};            // EQ Low Cut and the 7 bands, as last designed

    mpc::IrLibrary cabs_;
    mpc::IrPlayer<fftconvolver::FFTConvolver> player_{cabs_, loadCabinet};
    std::string missingKey_;
    std::atomic<bool> missing_{false};
    std::atomic<int> stepTicks_{0};
    bool syncing_ = false;
    bool prepared_ = false;

    std::vector<float> mono_, cabOut_;
    float sagEnv_ = 0.0f;
    float volume_ = 1.0f, input_ = 1.0f;

    float lastGain_ = -1.0f, lastBass_ = -1.0f, lastMid_ = -1.0f, lastTreble_ = -1.0f;
    float lastGate_ = 1.0f, lastPresence_ = -1.0f, lastLowCut_ = -1.0f;
    int   lastStack_ = -1, lastStages_ = -1;
};

MPC_PLUGIN_ENTRY(HiGainAmp)
