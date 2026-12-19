// cab_level_test.cpp - measures how loud HiGain Amp is with each cabinet.
//
// Plays plucked-string chords (a stand-in for a guitar) through the amp at the default
// settings and prints, for each cabinet, the RMS level and the loudness (ITU-R BS.1770
// K-weighting, the filter behind LUFS: it weighs the high mids the way the ear does).
//
// Build and run from the SDK root:
//   c++ -std=c++17 -O2 -Iframework -I"plugins/HiGain Amp/src" "plugins/HiGain Amp/tests/cab_level_test.cpp" \
//       "plugins/HiGain Amp/src/"tp_*.cpp -o /tmp/higain_cabtest
//   MPC_PLUGIN_FOLDER="plugins/HiGain Amp" /tmp/higain_cabtest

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

// Plucked strings (Karplus-Strong): power chords on E2, A2, D3, G2, a note every 0.5 s.
std::vector<float> guitar(double seconds)
{
    std::vector<float> v((size_t)(SR * seconds), 0.0f);
    const double roots[] = {82.41, 110.0, 146.83, 98.0};
    uint32_t seed = 1;
    const size_t step = (size_t)(SR * 0.5);
    for (size_t k = 0; k * step < v.size(); ++k)
    {
        const double root = roots[k % 4];
        for (double ratio : {1.0, 1.4983, 2.0})
        {
            const int period = (int)std::lround(SR / (root * ratio));
            std::vector<float> buf((size_t)period);
            for (float& b : buf) { seed = seed * 1664525u + 1013904223u; b = (float)(((seed >> 9) / 4194304.0) - 1.0) * 0.12f; }
            for (size_t i = 0; i < (size_t)(SR * 0.5) && k * step + i < v.size(); ++i)
            {
                const size_t a = i % (size_t)period, b2 = (i + 1) % (size_t)period;
                const float s = buf[a];
                buf[a] = 0.4993f * (buf[a] + buf[b2]);
                v[k * step + i] += s;
            }
        }
    }
    return v;
}

double rmsDb(const std::vector<float>& x)
{
    double s = 0.0;
    const size_t from = x.size() / 4;
    for (size_t i = from; i < x.size(); ++i) s += (double)x[i] * x[i];
    return 10.0 * std::log10(s / (double)(x.size() - from) + 1e-30);
}

// K-weighting (BS.1770 at 44.1 kHz: high shelf +4 dB near 1.7 kHz, high-pass near 38 Hz), then RMS.
double loudness(const std::vector<float>& x)
{
    mpc::dsp::Biquad shelf, hp;
    shelf.setCoeffs(mpc::dsp::BiquadCoeffs::highShelf(SR, 1681.97f, 0.7071f, 4.0f));
    hp.setCoeffs(mpc::dsp::BiquadCoeffs::highpass(SR, 38.13f, 0.5003f));
    std::vector<float> y(x.size());
    for (size_t i = 0; i < x.size(); ++i) y[i] = hp.process(shelf.process(x[i]));
    return rmsDb(y) - 0.691;
}

} // namespace

int main()
{
    const auto in = guitar(8.0);
    std::printf("%-14s %8s %8s %8s\n", "cabinet", "RMS dB", "LUFS", "peak dB");
    const int numChoices = kNumCabs + 1;
    for (int mode = 0; mode < 2; ++mode)
    {
        for (int c = 0; c < numChoices; ++c)
        {
            if (mode == 1 && c > 0) break;     // EQ cabinet: one line is enough
            HiGainAmp fx;
            fx.set(kCab, (float)c);
            fx.set(kCabMode, (float)mode);
            fx.prepare(SR, BLOCK);
            const auto y = run(fx, in);
            const char* name = mode == 1 ? "EQ cab" : (c < kNumCabs ? kCabs[c].label : "Off");
            float pk = 0; for (float v : y) pk = std::max(pk, std::fabs(v)); std::printf("%-14s %8.1f %8.1f %8.1f\n", name, rmsDb(y), loudness(y), 20 * std::log10(pk));
        }
    }
    return 0;
}
