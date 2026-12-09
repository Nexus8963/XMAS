#if !defined(_WIN32)

#include "../common/audio.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <dlfcn.h>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

namespace xmas {

namespace {

// Minimal ABI definitions for libpulse-simple.so.0 (loaded dynamically so no -dev headers needed)
struct pa_simple;
struct pa_sample_spec {
    int      format;   // PA_SAMPLE_S16LE = 3
    uint32_t rate;
    uint8_t  channels;
};
struct pa_buffer_attr {
    uint32_t maxlength;
    uint32_t tlength;
    uint32_t prebuf;
    uint32_t minreq;
    uint32_t fragsize;
};

using FnPaNew        = pa_simple* (*)(const char*, const char*, int, const char*, const char*,
                                      const pa_sample_spec*, const void*, const pa_buffer_attr*, int*);
using FnPaWrite      = int (*)(pa_simple*, const void*, size_t, int*);
using FnPaGetLatency = uint64_t (*)(pa_simple*, int*);
using FnPaFree       = void (*)(pa_simple*);

} // namespace

class LinuxPulseAudioOutput final : public AudioOutput {
public:
    ~LinuxPulseAudioOutput() override { stop(); }

    bool start(ChiptuneSynth* synth, uint32_t sampleRate) override {
        m_synth = synth;
        m_lib = dlopen("libpulse-simple.so.0", RTLD_LAZY);
        if (!m_lib) {
            std::cerr << "[Audio] libpulse-simple.so.0 not found; running silent.\n";
            return false;
        }
        auto fnNew     = reinterpret_cast<FnPaNew>(dlsym(m_lib, "pa_simple_new"));
        m_fnWrite      = reinterpret_cast<FnPaWrite>(dlsym(m_lib, "pa_simple_write"));
        m_fnGetLatency = reinterpret_cast<FnPaGetLatency>(dlsym(m_lib, "pa_simple_get_latency"));
        m_fnFree       = reinterpret_cast<FnPaFree>(dlsym(m_lib, "pa_simple_free"));
        if (!fnNew || !m_fnWrite || !m_fnFree) {
            dlclose(m_lib);
            m_lib = nullptr;
            return false;
        }

        pa_sample_spec ss{};
        ss.format   = 3; // PA_SAMPLE_S16LE
        ss.rate     = sampleRate;
        ss.channels = 2;

        pa_buffer_attr attr{};
        attr.maxlength = static_cast<uint32_t>(-1);
        attr.tlength   = sampleRate * 4 / 15; // ~66 ms latency
        attr.prebuf    = static_cast<uint32_t>(-1);
        attr.minreq    = static_cast<uint32_t>(-1);
        attr.fragsize  = static_cast<uint32_t>(-1);

        int err = 0;
        // PA_STREAM_PLAYBACK = 1
        m_pa = fnNew(nullptr, "SilentNightDemo", 1, nullptr, "8-bit Silent Night Chiptune",
                     &ss, nullptr, &attr, &err);
        if (!m_pa) {
            std::cerr << "[Audio] Failed to connect to PulseAudio/PipeWire (err=" << err << "); running silent.\n";
            dlclose(m_lib);
            m_lib = nullptr;
            return false;
        }

        m_running.store(true);
        m_thread = std::thread([this]() {
            std::vector<int16_t> buf(1024 * 2);
            while (m_running.load()) {
                bool paused = m_synth->isPaused();
                m_synth->renderStereo(buf.data(), 1024);
                int werr = 0;
                if (m_fnWrite(m_pa, buf.data(), buf.size() * sizeof(int16_t), &werr) < 0) {
                    break;
                }
                if (!paused) {
                    uint64_t latUs = 66000;
                    if (m_fnGetLatency) {
                        int lerr = 0;
                        uint64_t q = m_fnGetLatency(m_pa, &lerr);
                        if (q != static_cast<uint64_t>(-1) && q < 1000000ULL) {
                            latUs = q;
                        }
                    }
                    double audible = std::max(0.0, m_synth->getSynthTimeSeconds() - static_cast<double>(latUs) * 1e-6);
                    std::lock_guard<std::mutex> lk(m_clockMtx);
                    m_anchorAudioTime = audible;
                    m_anchorWall      = std::chrono::steady_clock::now();
                    m_hasAnchor       = true;
                }
            }
        });
        return true;
    }

    double getPlaybackTimeSeconds() const override {
        std::lock_guard<std::mutex> lk(m_clockMtx);
        if (!m_hasAnchor) return 0.0;
        if (m_synth && m_synth->isPaused()) return m_anchorAudioTime;
        double since = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_anchorWall).count();
        return m_anchorAudioTime + std::clamp(since, 0.0, 0.08);
    }

    void stop() override {
        m_running.store(false);
        if (m_thread.joinable()) m_thread.join();
        if (m_pa && m_fnFree) {
            m_fnFree(m_pa);
            m_pa = nullptr;
        }
        if (m_lib) {
            dlclose(m_lib);
            m_lib = nullptr;
        }
    }

private:
    ChiptuneSynth*    m_synth        = nullptr;
    void*             m_lib          = nullptr;
    pa_simple*        m_pa           = nullptr;
    FnPaWrite         m_fnWrite      = nullptr;
    FnPaGetLatency    m_fnGetLatency = nullptr;
    FnPaFree          m_fnFree       = nullptr;
    std::atomic<bool> m_running{false};
    std::thread       m_thread;

    mutable std::mutex                    m_clockMtx;
    double                                m_anchorAudioTime = 0.0;
    std::chrono::steady_clock::time_point m_anchorWall{};
    bool                                  m_hasAnchor = false;
};

std::unique_ptr<AudioOutput> createPlatformAudio() {
    return std::make_unique<LinuxPulseAudioOutput>();
}

} // namespace xmas

#endif // !defined(_WIN32)
