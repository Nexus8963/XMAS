#pragma once

#include <atomic>
#include <cstdint>
#include <cstddef>

namespace xmas {

// Shared musical timeline constants so 3D visuals sync tightly with the music!
// Phase 0 (Chiptune Silent Night): 12 bars x 12 steps x 0.165s = 23.76s
// Phase 1 (Goa Trance Silent Night): 24 bars (2 verses) x 12 steps x 0.10714s (~140 BPM) = 30.857s
// Total cycle before seamless loop = 54.617s
inline constexpr double MUSIC_CHIP_STEP_DUR  = 0.165;
inline constexpr int    MUSIC_CHIP_STEPS     = 144;
inline constexpr double MUSIC_GOA_DROP_TIME  = MUSIC_CHIP_STEPS * MUSIC_CHIP_STEP_DUR; // 23.76s
inline constexpr double MUSIC_GOA_STEP_DUR   = 60.0 / 140.0 / 4.0; // 140 BPM 16th-note (~0.107143s)
inline constexpr int    MUSIC_GOA_STEPS      = 288;                // 2 full verses of Goa Trance
inline constexpr double MUSIC_GOA_DURATION   = MUSIC_GOA_STEPS * MUSIC_GOA_STEP_DUR;   // ~30.857s
inline constexpr double MUSIC_CYCLE_DURATION = MUSIC_GOA_DROP_TIME + MUSIC_GOA_DURATION; // ~54.617s

// Returns smoothed Goa Trance energy [0..1] and kick beat pulse [0..1] at any demo timestamp
struct MusicSyncState {
    float goaEnergy;   // 0 = cozy 8-bit chiptune, 0..1 buildup, 1 = full Goa Trance!
    float beatPulse;   // sharp 0..1 pulse on each 4-on-the-floor kick / beat
    float buildup;     // 0..1 tension riser during bar 12 right before the Goa drop!
};

MusicSyncState evaluateMusicSync(double timeSeconds);

// Real-time synthesizer: starts with classic 8-bit chiptune "Silent Night" for 1 full
// playthrough (23.76s), builds up with a snare roll & riser, then drops into a driving
// 140 BPM Techno / Goa Trance remix (rolling psy-bass, 303 acid resonant lead & arps,
// 4-on-the-floor kick, crisp hats, stereo ping-pong delay)!
class ChiptuneSynth {
public:
    explicit ChiptuneSynth(uint32_t sampleRate = 44100);

    void reset();
    // Fills interleaved stereo int16 samples (frameCount * 2 int16s)
    void renderStereo(int16_t* outInterleaved, size_t frameCount);

    // Optional debug helper: write N seconds to a WAV file
    bool exportWav(const char* path, float seconds);

    // Master audio clock & pause control so 3D visuals stay 100% locked to the music forever!
    void   setPaused(bool paused) { m_paused.store(paused, std::memory_order_release); }
    bool   isPaused() const       { return m_paused.load(std::memory_order_acquire); }
    double getSynthTimeSeconds() const {
        return static_cast<double>(m_playedSamples.load(std::memory_order_acquire))
             / static_cast<double>(m_sampleRate);
    }

private:
    uint32_t              m_sampleRate;
    uint64_t              m_sampleIndex = 0;
    std::atomic<uint64_t> m_playedSamples{0};
    std::atomic<bool>     m_paused{false};

    // Oscillator phases
    double m_leadPhase       = 0.0;
    double m_leadPhases[7]   = {};  // 7-voice stereo supersaw for Techno/Trance lead
    double m_leadSmoothMidi  = 67.0;
    double m_kickPhase       = 0.0;
    double m_snareBodyPhase  = 0.0;
    double m_arpPhase        = 0.0;
    double m_bassPhase       = 0.0;
    double m_bassPhase2      = 0.0; // detuned second osc for thick rolling bass
    double m_subPhase        = 0.0; // dedicated phase-locked sine sub-bass
    double m_padPhases[6]    = {};  // 3-note x 2 detuned stereo trance chord pad
    double m_bellPhase       = 0.0;
    double m_bellModPhase    = 0.0; // 2-op FM modulator for crystalline trance pluck
    double m_riserPhase      = 0.0;
    double m_metalPhases[6]  = {};  // 6 inharmonic TR-909 metallic hi-hat oscillators

    // Noise generators (16-bit LFSR for 8-bit chiptune, xorshift32 for crisp 909/trance drums)
    uint32_t m_lfsr      = 0xACE1u;
    uint32_t m_rng       = 0x2468ACE1u;
    float    m_heldNoise = 0.0f;
    float    m_heldSnare = 0.0f;

    // Resonant state-variable filters (24dB/oct 4-pole cascaded for bass, supersaw & acid arp)
    float m_bassLow  = 0.0f, m_bassBand  = 0.0f;
    float m_bassLow2 = 0.0f, m_bassBand2 = 0.0f;
    float m_acidLowL  = 0.0f, m_acidBandL  = 0.0f;
    float m_acidLow2L = 0.0f, m_acidBand2L = 0.0f;
    float m_acidLowR  = 0.0f, m_acidBandR  = 0.0f;
    float m_acidLow2R = 0.0f, m_acidBand2R = 0.0f;
    float m_arpLow   = 0.0f, m_arpBand   = 0.0f;
    float m_arpLow2  = 0.0f, m_arpBand2  = 0.0f;
    float m_padLowL  = 0.0f, m_padBandL  = 0.0f;
    float m_padLowR  = 0.0f, m_padBandR  = 0.0f;

    // Percussion & riser filters
    float m_hatHpPrevIn = 0.0f, m_hatHpOut = 0.0f;
    float m_clapLow     = 0.0f, m_clapBand = 0.0f;
    float m_crashLow    = 0.0f, m_crashBand = 0.0f;
    float m_riserLow    = 0.0f, m_riserBand = 0.0f;

    // Master bus filters: output smoothing, bass shelf, delay HPF & DC blocker
    float m_lpL        = 0.0f, m_lpR        = 0.0f;
    float m_bassShelfL = 0.0f, m_bassShelfR = 0.0f;
    float m_delayHpL   = 0.0f, m_delayHpR   = 0.0f;
    float m_dcInL      = 0.0f, m_dcOutL     = 0.0f;
    float m_dcInR      = 0.0f, m_dcOutR     = 0.0f;

    // Stereo ping-pong delay buffer
    static constexpr size_t ECHO_BUF_SIZE = 32768;
    float  m_echoBufL[ECHO_BUF_SIZE] = {};
    float  m_echoBufR[ECHO_BUF_SIZE] = {};
    size_t m_echoWrite = 0;

    // Sequencer step state
    int    m_currentPhase    = -1;
    int    m_currentStep     = -1;
    int    m_leadMidi        = -1;
    int    m_bellMidi        = -1;
    int    m_bassMidi        = -1;
    int    m_bassSubMidi     = -1;
    float  m_bassVel         = 1.0f;
    double m_stepTime        = 0.0;
    double m_leadNoteTime    = 0.0;
    double m_bassNoteTime    = 0.0;
    double m_bellNoteTime    = 0.0;
    double m_kickTime        = 1.0;
    double m_hatTime         = 1.0;
    double m_snareTime       = 1.0;
    double m_crashTime       = 10.0;
    bool   m_hatOpen         = false;

    static double midiToFreq(double midi);
    float nextNoise();
    float nextWhiteNoise();
    void advanceChipStep(int localStep);
    void advanceGoaStep(int goaStep);
};

} // namespace xmas
