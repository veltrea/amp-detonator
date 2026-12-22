// geq_check.cpp - checks the graphic EQ after the cabinet (added 2026-12-22).
//
//   1. EQ On with every band at 0 dB and EQ Low Cut off sounds the same as EQ Off.
//   2. Each band at +12 dB raises the sound at its frequency by 12 dB (11 to 13 dB passes).
//   3. Low Cut at 300 Hz (24 dB per octave) lowers the sound at 100 Hz by more than 30 dB.
//   4. High Cut is part of the EQ (2026-12-22): at 3 kHz with EQ Off nothing changes,
//      with EQ On the sound at 6.4 kHz falls by more than 10 dB.
//   5. The old input Low Cut (retired 2026-12-22) does nothing, even at 200 Hz.
//
// The cabinet is the EQ cabinet (Cab Mode EQ) so nothing is loaded from files.
//
// Build and run from the SDK root:
//   c++ -std=c++17 -O2 -w -Iframework -I"plugins/HiGain Amp/src" "plugins/HiGain Amp/tests/geq_check.cpp" \
//       "plugins/HiGain Amp/src/"tp_*.cpp -o /tmp/detonator_geq_check
//   MPC_PLUGIN_FOLDER="plugins/HiGain Amp" /tmp/detonator_geq_check

#include "../src/HiGainAmp.cpp"

#include <cstdio>

namespace {

constexpr double SR = 44100.0;
constexpr int BLOCK = 128;

std::vector<float> run(HiGainAmp& fx, const std::vector<float>& in)
{
    std::vector<float> out(in.size());
    std::vector<float> l(BLOCK), r(BLOCK), ol(BLOCK), orr(BLOCK);
    for (size_t start = 0; start < in.size(); start += BLOCK)
    {
        const int n = (int)std::min<size_t>(BLOCK, in.size() - start);
        for (int i = 0; i < n; ++i) l[(size_t)i] = r[(size_t)i] = in[start + (size_t)i];
        const float* ins[2] = {l.data(), r.data()};
        float* outs[2] = {ol.data(), orr.data()};
        mpc::ProcessContext ctx{};
        ctx.inputs = ins; ctx.outputs = outs; ctx.numInputs = 2; ctx.numOutputs = 2; ctx.numFrames = n;
        fx.process(ctx);
        for (int i = 0; i < n; ++i) out[start + (size_t)i] = ol[(size_t)i];
    }
    return out;
}

// Noise, gently low-passed: a dense sound with energy at every band.
std::vector<float> input(double seconds)
{
    std::vector<float> v((size_t)(SR * seconds));
    uint32_t seed = 7;
    float lp = 0.0f;
    for (float& x : v)
    {
        seed = seed * 1664525u + 1013904223u;
        const float w = (float)((seed >> 9) / 4194304.0 - 1.0);
        lp += 0.3f * (w - lp);
        x = 0.3f * lp;
    }
    return v;
}

// Power (dB) near one frequency: single-frequency DFTs (Goertzel) at 11 frequencies from 2 % below
// to 2 % above, summed, over the last three quarters. The EQ comes after the amp and the cabinet,
// which do the same thing in every render, so the ratio of two renders here is the EQ's own gain.
double bandDb(const std::vector<float>& x, float f)
{
    const size_t from = x.size() / 4;
    double total = 0.0;
    for (int k = -5; k <= 5; ++k)
    {
        const double w = 2.0 * M_PI * f * (1.0 + 0.004 * k) / SR, c = 2.0 * std::cos(w);
        double s1 = 0.0, s2 = 0.0;
        for (size_t i = from; i < x.size(); ++i) { const double s0 = x[i] + c * s1 - s2; s2 = s1; s1 = s0; }
        total += s1 * s1 + s2 * s2 - c * s1 * s2;
    }
    return 10.0 * std::log10(total + 1e-30);
}

std::vector<float> render(const std::vector<float>& in, bool on, float lowCut, int band, float db,
                          float highCut = 20000.0f, float oldLowCut = 20.0f)
{
    HiGainAmp fx;
    fx.set(kCab, 1.0f);
    fx.set(kCabMode, 1.0f);                 // EQ cabinet
    fx.set(kGain, 2.0f);                    // little distortion, so the EQ's change is easy to read
    fx.set(kRevOn, 0.0f);
    fx.set(kGeqOn, on ? 1.0f : 0.0f);
    fx.set(kGeqLowCut, lowCut);
    if (band >= 0) fx.set(kGeqBand0 + band, db);
    fx.set(kHighCut, highCut);
    fx.set(kLowCut, oldLowCut);
    fx.prepare(SR, BLOCK);
    return run(fx, in);
}

} // namespace

int main()
{
    const auto in = input(3.0);
    int fails = 0;

    const auto off = render(in, false, 20.0f, -1, 0.0f);
    const auto flat = render(in, true, 20.0f, -1, 0.0f);
    float diff = 0.0f, peak = 0.0f;
    for (size_t i = 0; i < off.size(); ++i) { diff = std::max(diff, std::fabs(off[i] - flat[i])); peak = std::max(peak, std::fabs(off[i])); }
    const double diffDb = 20.0 * std::log10(diff / (peak + 1e-30) + 1e-30);
    const bool ok1 = diffDb < -80.0;
    fails += !ok1;
    std::printf("EQ On flat vs EQ Off: largest difference %.1f dB below the peak  %s\n", -diffDb, ok1 ? "PASS" : "FAIL");

    for (int b = 0; b < 7; ++b)
    {
        const auto up = render(in, true, 20.0f, b, 12.0f);
        const double rise = bandDb(up, kGeqFreqs[b]) - bandDb(off, kGeqFreqs[b]);
        const bool ok = rise > 11.0 && rise < 13.0;
        fails += !ok;
        std::printf("%-8s +12 dB: the sound near %.0f Hz rose %.1f dB  %s\n", kGeqNames[b], kGeqFreqs[b], rise, ok ? "PASS" : "FAIL");
    }

    const auto cut = render(in, true, 300.0f, -1, 0.0f);
    const double drop = bandDb(off, 100.0f) - bandDb(cut, 100.0f);
    const bool ok3 = drop > 30.0;
    fails += !ok3;
    std::printf("Low Cut 300 Hz: the sound near 100 Hz fell %.1f dB  %s\n", drop, ok3 ? "PASS" : "FAIL");

    auto same = [&](const std::vector<float>& a) {
        float d = 0.0f;
        for (size_t i = 0; i < off.size(); ++i) d = std::max(d, std::fabs(off[i] - a[i]));
        return d == 0.0f;
    };
    const bool ok4 = same(render(in, false, 20.0f, -1, 0.0f, 3000.0f));
    fails += !ok4;
    std::printf("High Cut 3 kHz with EQ Off: output unchanged  %s\n", ok4 ? "PASS" : "FAIL");

    const auto hc = render(in, true, 20.0f, -1, 0.0f, 3000.0f);
    const double hdrop = bandDb(off, 6400.0f) - bandDb(hc, 6400.0f);
    const bool ok5 = hdrop > 10.0;
    fails += !ok5;
    std::printf("High Cut 3 kHz with EQ On: the sound near 6.4 kHz fell %.1f dB  %s\n", hdrop, ok5 ? "PASS" : "FAIL");

    const bool ok6 = same(render(in, false, 20.0f, -1, 0.0f, 20000.0f, 200.0f));
    fails += !ok6;
    std::printf("Old input Low Cut at 200 Hz: output unchanged  %s\n", ok6 ? "PASS" : "FAIL");

    std::printf("%s\n", fails ? "Result: FAIL" : "Result: PASS");
    return fails ? 1 : 0;
}
