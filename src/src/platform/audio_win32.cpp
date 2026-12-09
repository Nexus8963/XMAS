#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include "../common/audio.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

namespace xmas {

class Win32WaveAudioOutput final : public AudioOutput {
public:
    ~Win32WaveAudioOutput() override { stop(); }

    bool start(ChiptuneSynth* synth, uint32_t sampleRate) override {
        m_synth      = synth;
        m_sampleRate = sampleRate;

        WAVEFORMATEX wfx{};
        wfx.wFormatTag      = WAVE_FORMAT_PCM;
        wfx.nChannels       = 2;
        wfx.nSamplesPerSec  = sampleRate;
        wfx.wBitsPerSample  = 16;
        wfx.nBlockAlign     = 4;
        wfx.nAvgBytesPerSec = sampleRate * 4;

        m_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        MMRESULT res = waveOutOpen(&m_hwo, WAVE_MAPPER, &wfx,
                                   reinterpret_cast<DWORD_PTR>(m_event), 0, CALLBACK_EVENT);
        if (res != MMSYSERR_NOERROR) {
            std::cerr << "[Win32Audio] waveOutOpen failed (" << res << "); running silent.\n";
            if (m_event) { CloseHandle(m_event); m_event = nullptr; }
            return false;
        }

        for (size_t i = 0; i < NUM_BUFS; ++i) {
            m_pcm[i].resize(FRAMES_PER_BUF * 2, 0);
            m_hdrs[i] = {};
            m_hdrs[i].lpData         = reinterpret_cast<LPSTR>(m_pcm[i].data());
            m_hdrs[i].dwBufferLength = static_cast<DWORD>(m_pcm[i].size() * sizeof(int16_t));
            waveOutPrepareHeader(m_hwo, &m_hdrs[i], sizeof(WAVEHDR));
            // Prime initial queue
            m_synth->renderStereo(m_pcm[i].data(), FRAMES_PER_BUF);
            waveOutWrite(m_hwo, &m_hdrs[i], sizeof(WAVEHDR));
        }

        m_running.store(true);
        m_thread = std::thread([this]() {
            const double queueLatency = static_cast<double>((NUM_BUFS - 1) * FRAMES_PER_BUF)
                                      / static_cast<double>(std::max(1u, m_sampleRate));
            while (m_running.load()) {
                WaitForSingleObject(m_event, 50);
                if (!m_running.load()) break;
                for (size_t i = 0; i < NUM_BUFS; ++i) {
                    if (m_hdrs[i].dwFlags & WHDR_DONE) {
                        bool paused = m_synth->isPaused();
                        m_synth->renderStereo(m_pcm[i].data(), FRAMES_PER_BUF);
                        waveOutWrite(m_hwo, &m_hdrs[i], sizeof(WAVEHDR));
                        if (!paused) {
                            double audible = std::max(0.0, m_synth->getSynthTimeSeconds() - queueLatency);
                            std::lock_guard<std::mutex> lk(m_clockMtx);
                            m_anchorAudioTime = audible;
                            m_anchorWall      = std::chrono::steady_clock::now();
                            m_hasAnchor       = true;
                        }
                    }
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
        if (m_event) SetEvent(m_event);
        if (m_thread.joinable()) m_thread.join();
        if (m_hwo) {
            waveOutReset(m_hwo);
            for (size_t i = 0; i < NUM_BUFS; ++i) {
                waveOutUnprepareHeader(m_hwo, &m_hdrs[i], sizeof(WAVEHDR));
            }
            waveOutClose(m_hwo);
            m_hwo = nullptr;
        }
        if (m_event) {
            CloseHandle(m_event);
            m_event = nullptr;
        }
    }

private:
    static constexpr size_t NUM_BUFS       = 4;
    static constexpr size_t FRAMES_PER_BUF = 1024;

    ChiptuneSynth* m_synth      = nullptr;
    uint32_t       m_sampleRate = 44100;
    HWAVEOUT       m_hwo        = nullptr;
    HANDLE         m_event      = nullptr;
    std::array<WAVEHDR, NUM_BUFS>              m_hdrs{};
    std::array<std::vector<int16_t>, NUM_BUFS> m_pcm{};
    std::atomic<bool>                          m_running{false};
    std::thread                                m_thread;

    mutable std::mutex                    m_clockMtx;
    double                                m_anchorAudioTime = 0.0;
    std::chrono::steady_clock::time_point m_anchorWall{};
    bool                                  m_hasAnchor = false;
};

std::unique_ptr<AudioOutput> createPlatformAudio() {
    return std::make_unique<Win32WaveAudioOutput>();
}

} // namespace xmas

#endif // defined(_WIN32)
