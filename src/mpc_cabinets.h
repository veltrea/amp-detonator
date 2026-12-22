// mpc_cabinets.h - a list of cabinet impulse responses with no fixed size, and a player that keeps
// only the chosen one in memory.
//
// SPDX-License-Identifier: MIT
//
//   mpc::IrLibrary            scans folders for .wav files, sub-folders included (constructor only)
//   mpc::IrPlayer<Convolver>  loads the chosen file on its own thread and crossfades to it
//
// The order of the list: the built-in cabinets, the files lying directly in the given folders (in the
// order of the folders), the files in sub-folders, "Off". A list position is only good while the
// plugin is loaded: save IrLibrary::key() with the project and look it up with find().
//
// The convolver is the plugin's own (a third-party class): it needs process(const float*, float*,
// size_t) and clearState(). How a file is read, cut and levelled is the plugin's business too: it
// gives IrPlayer a function that returns a ready convolver, or nullptr.

#ifndef MPC_CABINETS_H
#define MPC_CABINETS_H

#include "mpc_resources.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace mpc {

// The size in which a name fits its window: 0 (large) to 4 (small). For ui.json "textFit", which draws
// the name in that size: save the result in a choice parameter with kTextSizes as its choices.
// The limits are the same as TEXT_FIT_EMS in tools/gen_ui.py.
inline const std::vector<std::string> kTextSizes = {"Large", "Medium", "Small", "Smaller", "Smallest"};

inline int textSize(const std::string& name)
{
    // Character widths of the MPC's font, Titillium Web Regular, in 1/100 of its size, from space to "~".
    static const unsigned char kWidth[95] = {
        22, 25, 37, 56, 56, 56, 69, 21, 26, 26, 42, 56, 22, 44, 22, 41, 56, 56, 56, 56,
        56, 56, 56, 56, 56, 56, 22, 25, 56, 56, 56, 45, 98, 60, 62, 54, 64, 55, 53, 62,
        68, 25, 29, 57, 48, 84, 68, 66, 59, 66, 62, 54, 53, 64, 58, 89, 56, 54, 54, 33,
        44, 33, 56, 63, 24, 50, 53, 44, 53, 50, 33, 51, 54, 22, 22, 48, 23, 84, 54, 53,
        53, 53, 35, 46, 35, 53, 48, 76, 45, 48, 46, 35, 23, 35, 56};
    int width = 0;
    for (unsigned char c : name)
    {
        if (c >= 32 && c < 127) width += kWidth[c - 32];
        else if (c >= 0xC0) width += 100;     // first byte of any other character: as wide as it is high
    }
    static const int kLimit[4] = {2000, 2400, 2900, 3500};
    int size = 0;
    while (size < 4 && width > kLimit[size]) ++size;
    return size;
}

class IrLibrary
{
public:
    struct Item
    {
        std::string label;   // shown on the screen, unique in the list
        std::string key;     // what a project remembers
        std::string path;    // full path; empty for Off
        int folder = 0;      // index into folders()
    };
    struct Builtin { const char* label; const char* file; };   // file: without ".wav", in builtinFolder

    void scan(const std::string& builtinFolder, const Builtin* builtin, int numBuiltin,
              const std::vector<std::string>& userFolders)
    {
        items_.clear(); folders_.clear(); first_.clear();
        addFolder("Built-in");
        for (int i = 0; i < numBuiltin; ++i)
            add(builtin[i].label, std::string("builtin:") + builtin[i].file, builtinFolder + "/" + builtin[i].file + ".wav");
        numBuiltin_ = numBuiltin;

        // Files directly in the user folders; a name met twice counts once (the first folder wins).
        std::unordered_set<std::string> seen;
        for (const std::string& root : userFolders)
            for (const std::string& f : listFiles(root, ".wav"))
            {
                if (!seen.insert(f).second) continue;
                if ((int)folders_.size() == 1) addFolder("My IRs");
                add(stem(f), "ir:" + f, root + "/" + f);
            }
        numRoot_ = (int)items_.size() - numBuiltin_;
        for (const std::string& root : userFolders) scanBelow(root, "", 0, seen);
        addFolder("Off");
        add("Off", "off", "");
        makeLabelsUnique();
        for (size_t i = 0; i < items_.size(); ++i) byKey_.emplace(items_[i].key, (int)i);
    }

    int size() const { return (int)items_.size(); }
    int off() const { return size() - 1; }
    int numBuiltin() const { return numBuiltin_; }
    int numRootFiles() const { return numRoot_; }          // files directly in the user folders
    const Item& item(int i) const { return items_[(size_t)clampIndex(i)]; }
    int clampIndex(int i) const { return std::max(0, std::min(i, size() - 1)); }
    const std::vector<std::string>& folders() const { return folders_; }
    int firstInFolder(int folder) const { return first_[(size_t)std::max(0, std::min(folder, (int)first_.size() - 1))]; }

    std::vector<std::string> labels() const
    {
        std::vector<std::string> v;
        for (const Item& i : items_) v.push_back(i.label);
        return v;
    }

    // The position of a saved key, or -1. A file that was moved to another folder is found by its name.
    int find(const std::string& key) const
    {
        const auto it = byKey_.find(key);
        if (it != byKey_.end()) return it->second;
        if (key.compare(0, 3, "ir:") != 0) return -1;
        const std::string name = detail::baseNameOf(key.substr(3));
        for (int i = numBuiltin_; i < off(); ++i)
            if (detail::baseNameOf(items_[(size_t)i].path) == name) return i;
        return -1;
    }

private:
    static constexpr int kMaxDepth = 8;   // sub-folder levels (stops at a link that points back up)

    // The file name without ".wav".
    static std::string stem(const std::string& f) { return shorten(f.size() > 4 ? f.substr(0, f.size() - 4) : f); }

    // A very long name loses its middle: the host gets at most 63 bytes (mpc_plugin.h), and names of one
    // series usually differ at the end.
    static std::string shorten(const std::string& s)
    {
        if (s.size() <= 56) return s;
        size_t a = 30, b = s.size() - 23;
        while (a > 0 && ((unsigned char)s[a] & 0xC0) == 0x80) --a;             // do not cut inside a UTF-8 character
        while (b < s.size() && ((unsigned char)s[b] & 0xC0) == 0x80) ++b;
        return s.substr(0, a) + "..." + s.substr(b);
    }
    void addFolder(const std::string& name) { folders_.push_back(name); first_.push_back((int)items_.size()); }
    void add(const std::string& label, const std::string& key, const std::string& path)
    {
        Item i;
        i.label = label; i.key = key; i.path = path; i.folder = (int)folders_.size() - 1;
        items_.push_back(std::move(i));
    }

    void scanBelow(const std::string& root, const std::string& rel, int depth, std::unordered_set<std::string>& seen)
    {
        if (depth >= kMaxDepth) return;
        for (const std::string& d : listFolders(rel.empty() ? root : root + "/" + rel))
        {
            const std::string sub = rel.empty() ? d : rel + "/" + d;
            bool opened = false;
            for (const std::string& f : listFiles(root + "/" + sub, ".wav"))
            {
                if (!seen.insert(sub + "/" + f).second) continue;
                if (!opened) { addFolder(shorten(sub)); opened = true; }
                add(stem(f), "ir:" + sub + "/" + f, root + "/" + sub + "/" + f);
            }
            scanBelow(root, sub, depth + 1, seen);
        }
    }

    // Two files with the same name in different folders: the later one also shows its folder.
    void makeLabelsUnique()
    {
        std::unordered_set<std::string> used;
        used.insert("Off");
        for (size_t i = 0; i + 1 < items_.size(); ++i)
        {
            Item& it = items_[i];
            if (used.insert(it.label).second) continue;
            const std::string base = shorten(it.label + " (" + detail::baseNameOf(folders_[(size_t)it.folder]) + ")");
            it.label = base;
            for (int n = 2; !used.insert(it.label).second; ++n) it.label = base + " " + std::to_string(n);
        }
    }

    std::vector<Item> items_;
    std::vector<std::string> folders_;
    std::vector<int> first_;
    std::unordered_map<std::string, int> byKey_;
    int numBuiltin_ = 0, numRoot_ = 0;
};

template <class Convolver>
class IrPlayer
{
public:
    // Reads the file at `path` for the given sample rate. Runs on the player's thread or in prepare().
    using Loader = std::function<std::unique_ptr<Convolver>(const std::string& path, double sampleRate)>;

    IrPlayer(const IrLibrary& library, Loader loader) : library_(library), load_(std::move(loader)) {}
    ~IrPlayer() { stop(); }
    IrPlayer(const IrPlayer&) = delete;
    IrPlayer& operator=(const IrPlayer&) = delete;

    // Called from the plugin's thread about every 20 ms, for small jobs that must not run on the
    // audio thread. Set before start().
    std::function<void()> onTick;

    void start() { if (!thread_.joinable()) thread_ = std::thread([this] { loop(); }); }
    // Call first in the plugin's destructor: onTick uses the plugin.
    void stop()
    {
        { std::lock_guard<std::mutex> lk(mutex_); stop_ = true; }
        cv_.notify_all();
        if (thread_.joinable()) thread_.join();
        delete ready_.exchange(nullptr); delete trash_.exchange(nullptr);
        cur_.reset(); next_.reset();
    }

    // Which item to play. Any thread; loading starts once the choice has rested for about 20 ms.
    void request(int index) { wanted_.store(index, std::memory_order_relaxed); }

    // Any thread. Reads the chosen item again (for example, after the plugin changed how it reads
    // a file). The player's thread loads it within about 20 ms and fades over to it.
    void reload() { std::lock_guard<std::mutex> lk(build_); built_ = -1; }

    // Not while process() runs. Loads the wanted cabinet before it returns.
    // irGain: after a cabinet. dryGain: after Off, or a file that cannot be read.
    void prepare(double sampleRate, int maxBlock, float irGain, float dryGain)
    {
        std::lock_guard<std::mutex> lk(build_);
        sampleRate_ = sampleRate; irGain_ = irGain; dryGain_ = dryGain;
        old_.assign((size_t)std::max(1, maxBlock), 0.0f);
        fadeLen_ = std::max(64, (int)(0.015 * sampleRate));
        delete ready_.exchange(nullptr); delete trash_.exchange(nullptr);
        next_.reset();
        const int want = wanted_.load();
        cur_.reset(build(want));
        built_ = want;
    }

    void reset()   // audio thread, or while stopped
    {
        if (next_) { if (trash_.load() == nullptr) trash_.store(cur_.release()); else return; cur_ = std::move(next_); }
        if (cur_ && cur_->conv) cur_->conv->clearState();
    }

    // Realtime. in and out must be different buffers; n is at most maxBlock.
    void process(const float* in, float* out, int n)
    {
        if (!next_ && trash_.load(std::memory_order_acquire) == nullptr)
            if (Engine* e = ready_.exchange(nullptr, std::memory_order_acq_rel)) { next_.reset(e); pos_ = 0; }
        run(cur_.get(), in, out, n);
        if (!next_) return;
        std::copy(out, out + n, old_.begin());
        run(next_.get(), in, out, n);
        for (int i = 0; i < n; ++i)
        {
            const float t = std::min(1.0f, (float)(pos_ + i + 1) / (float)fadeLen_);
            out[i] = old_[(size_t)i] + t * (out[i] - old_[(size_t)i]);
        }
        pos_ += n;
        if (pos_ < fadeLen_) return;
        trash_.store(cur_.release(), std::memory_order_release);   // deleted by the player's thread
        cur_ = std::move(next_);
    }

private:
    struct Engine { std::unique_ptr<Convolver> conv; };   // no convolver: the sound passes through

    void run(Engine* e, const float* in, float* out, int n)
    {
        if (e != nullptr && e->conv)
        {
            e->conv->process(in, out, (size_t)n);
            for (int i = 0; i < n; ++i) out[i] *= irGain_;
        }
        else for (int i = 0; i < n; ++i) out[i] = in[i] * dryGain_;
    }

    Engine* build(int index)
    {
        auto e = std::make_unique<Engine>();
        const IrLibrary::Item& it = library_.item(index);
        if (!it.path.empty()) e->conv = load_(it.path, sampleRate_);
        return e.release();
    }

    void loop()
    {
        int seen = -1;
        for (;;)
        {
            {
                std::unique_lock<std::mutex> lk(mutex_);
                cv_.wait_for(lk, std::chrono::milliseconds(20), [this] { return stop_; });
                if (stop_) return;
            }
            if (onTick) onTick();
            std::lock_guard<std::mutex> lk(build_);
            delete trash_.exchange(nullptr, std::memory_order_acq_rel);
            const int want = wanted_.load(std::memory_order_relaxed);
            if (want != seen) { seen = want; continue; }
            if (sampleRate_ <= 0.0 || want == built_) continue;
            delete ready_.exchange(build(want), std::memory_order_acq_rel);
            built_ = want;
        }
    }

    const IrLibrary& library_;
    Loader load_;
    std::thread thread_;
    std::mutex mutex_, build_;
    std::condition_variable cv_;
    bool stop_ = false;
    std::atomic<int> wanted_{0};
    std::atomic<Engine*> ready_{nullptr}, trash_{nullptr};
    int built_ = -1;                    // under build_
    double sampleRate_ = 0.0;           // under build_
    // Audio thread only.
    std::unique_ptr<Engine> cur_, next_;
    std::vector<float> old_;
    float irGain_ = 1.0f, dryGain_ = 1.0f;
    int pos_ = 0, fadeLen_ = 661;
};

} // namespace mpc

#endif
