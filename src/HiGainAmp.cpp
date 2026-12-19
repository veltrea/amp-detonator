// Detonator - a high-gain guitar amp simulator for the MPC, by veltrea.
//
// Copyright (c) 2026 veltrea. MIT License (see LICENSE in the project folder).
//
// The MPC's own Amp Sim does not reach high-gain distortion. This plugin adds
// it, using classic (non-neural) amp modelling so it stays light enough for
// the MPC's ARM processors.
//
// Signal flow (mono inside: the guitar is mono; L and R are averaged in and
// the result goes to both outputs):
//
//   in -> Input gain -> Low Cut (high-pass) -> Noise gate
//      -> [2x oversampled]  tight high-pass -> tube stage 1 -> filter
//                            -> tube stage 2 -> filter -> (tube stage 3)
//      -> tone stack (JCM800 / Bassman / Baxandall)
//      -> power stage (soft clip with sag) -> Presence (high shelf)
//      -> cabinet (impulse response convolution, or a light EQ model)
//      -> Cab Level (fine trim; every cabinet is loudness-matched already) -> Volume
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
#include "dsp/biquad.h"
#include "dsp/wav.h"

#include "third_party/toobamp/GainStage.h"
#include "third_party/toobamp/NoiseGate.h"
#include "third_party/toobamp/LsNumerics/ToneStackFilter.h"
#include "third_party/toobamp/LsNumerics/BaxandallToneStack.hpp"
#include "third_party/toobamp/Filters/LowPassFilter.h"
#include "third_party/toobamp/Filters/DownsamplingLowPassFilter.h"
#include "third_party/fftconvolver/FFTConvolver.h"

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
    kCabLevel,    // level after the cabinet, dB (each cabinet is already matched; this is a fine trim)
    kCabFolder,   // folder of the cabinet list: choosing one moves Cab to its first file
    kCabStep,     // Prev / - / Next: moves Cab by one and goes back to "-"
    kNameSize,    // set by the plugin: the text size in which the cabinet name fits its window
    kFolderSize,  // set by the plugin: the text size in which the folder name fits its window
    kNumParams
};

constexpr float kGateOffDb = -80.0f;

// Fixed output headroom, applied with Volume and Cab Level. With every 0..10 knob at 10, Input
// anywhere in its range, every stack and every cabinet, the loudest case (Baxandall, Sag 10,
// "Speaker 2") peaked at +7.8 dBFS before this trim, with the level test signal and with a
// recording of a distortion pedal from an MPC (measured 2026-12-09, all knobs at 0, 5 and 10).
// -9 dB keeps that case near -1 dBFS, so the default Volume of 0 dB never clips; users can
// still raise Volume or Cab Level on purpose.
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
        addParam(mpc::floatParam ("cablevel", "Cab Level", -12.0f, 12.0f, 0.0f, "dB", 1));
        addParam(mpc::choiceParam("cabfolder", "Cab Folder", cabs_.folders(), 0));
        addParam(mpc::choiceParam("cabstep",   "Cab Step",   {"Prev", "-", "Next"}, 1));
        addParam(mpc::choiceParam("namesize",  "Name Size",  mpc::kTextSizes, 0));
        addParam(mpc::choiceParam("foldersize","Folder Size", mpc::kTextSizes, 0));

        //                     Vol   Gate  In   Gain Stg  Bass Mid  Treb Stack Pres Sag  Cab  Mode LowCut CabLvl Fld  Step NSz  FSz
        addProgram("Lead",     {0.0f, -70.f, 0.0f, 7.0f, 1.f, 5.0f, 6.0f, 6.0f, 0.f, 6.0f, 3.0f, 0.f, 0.f, 80.0f, 0.0f, 0.f, 1.f, 0.f, 0.f});
        addProgram("Rhythm",   {0.0f, -65.f, 0.0f, 5.5f, 1.f, 6.0f, 4.0f, 6.0f, 0.f, 5.0f, 2.0f, 1.f, 0.f, 90.0f, 0.0f, 0.f, 1.f, 0.f, 0.f});
        addProgram("Tight",    {0.0f, -60.f, 3.0f, 6.0f, 1.f, 4.0f, 6.0f, 7.0f, 0.f, 6.0f, 1.0f, 2.f, 0.f, 140.0f, 0.0f, 0.f, 1.f, 0.f, 0.f});
        addProgram("Crunch",   {0.0f, -80.f, 0.0f, 3.0f, 0.f, 5.0f, 5.0f, 5.0f, 1.f, 5.0f, 4.0f, 5.f, 0.f, 60.0f, 0.0f, 0.f, 1.f, 0.f, 0.f});
        addProgram("Light EQ Cab", {0.0f, -70.f, 0.0f, 6.0f, 1.f, 5.0f, 5.0f, 5.0f, 0.f, 5.0f, 3.0f, 0.f, 1.f, 80.0f, 0.0f, 0.f, 1.f, 0.f, 0.f});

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

    void loadExtraState(const uint8_t* data, size_t size) override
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

        lastStack_ = -1;          // force tone stack and gain updates on the first block
        lastGain_ = -1.0f;
        lastStages_ = -1;
        lastGate_ = 1.0f;
        lastPresence_ = -1.0f;
        lastLowCut_ = -1.0f;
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
        presence_.reset();
        for (auto& b : eqCab_) b.reset();
        player_.reset();
        sagEnv_ = 0.0f;
        volume_ = dbToGain(get(kVolume) + get(kCabLevel) + kOutputTrimDb);
        input_  = dbToGain(get(kInput));
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int n = std::min(ctx.numFrames, maxBlock_);
        updateControls();

        const float targetVol = dbToGain(get(kVolume) + get(kCabLevel) + kOutputTrimDb);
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

        // ---- output ----------------------------------------------------------
        for (int i = 0; i < n; ++i)
        {
            volume_ += smooth * (targetVol - volume_);
            const float out = cabOut_[(size_t)i] * volume_;
            for (int ch = 0; ch < ctx.numOutputs; ++ch) ctx.outputs[ch][i] = out;
        }
        for (int ch = 0; ch < ctx.numOutputs; ++ch)
            for (int i = n; i < ctx.numFrames; ++i) ctx.outputs[ch][i] = 0.0f;
    }

    void parameterChanged(int index, float plainValue) override
    {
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
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "AMP Detonator";
        info.vendor       = "veltrea";
        info.uniqueId     = MPC_FOURCC(kUid[0], kUid[1], kUid[2], kUid[3]);
        info.version      = 900;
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
    }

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
    mpc::dsp::Biquad lowCut_, presence_;
    std::array<mpc::dsp::Biquad, 5>  eqCab_;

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
