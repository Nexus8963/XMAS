#include "chiptune.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace xmas {

namespace {

constexpr int8_t REST = -1;
constexpr int8_t C4 = 60, D4 = 62, E4 = 64, F4 = 65, G4 = 67, A4 = 69, B4 = 71;
constexpr int8_t C5 = 72, D5 = 74, E5 = 76, F5 = 77, G5 = 79, A5 = 81, B5 = 83;
constexpr int8_t C6 = 84;

struct StepNote {
    int8_t midi;
    bool   trigger;
};

struct VerseData {
    StepNote lead[144];
    StepNote bell[144];
    int8_t   bass[144];
    bool     bassTrig[144];
    uint8_t  arp[12][3];
    int8_t   goaRoot[12];     // Driving Goa Trance mid-bass root per bar (C2=36, F2=41, G2=43)
    int8_t   goaSubRoot[12];  // Deep club sub-bass root per bar (43-65 Hz sweet spot: C2=36, F1=29, G1=31)
    uint8_t  goaArp[12][4];   // 4-note hypnotic Goa/acid arpeggio scale tones per bar
};

const VerseData& getSilentNightVerse() {
    static const VerseData data = []() {
        VerseData v{};
        for (int i = 0; i < 144; ++i) {
            v.lead[i]     = {REST, false};
            v.bell[i]     = {REST, false};
            v.bass[i]     = REST;
            v.bassTrig[i] = false;
        }

        struct Ev { int8_t note; uint8_t len; };
        // Traditional Silent Night (Stille Nacht) in C Major (144 steps = 12 bars x 12)
        const Ev melody[] = {
            {G4, 3}, {A4, 1}, {G4, 2}, {E4, 6},
            {G4, 3}, {A4, 1}, {G4, 2}, {E4, 6},
            {D5, 4}, {D5, 2}, {B4, 6},
            {C5, 4}, {C5, 2}, {G4, 6},
            {A4, 4}, {A4, 2}, {C5, 3}, {B4, 1}, {A4, 2},
            {G4, 3}, {A4, 1}, {G4, 2}, {E4, 6},
            {A4, 4}, {A4, 2}, {C5, 3}, {B4, 1}, {A4, 2},
            {G4, 3}, {A4, 1}, {G4, 2}, {E4, 6},
            {D5, 4}, {D5, 2}, {F5, 3}, {D5, 1}, {B4, 2},
            {C5, 6}, {E5, 6},
            {C5, 2}, {G4, 2}, {E4, 2}, {G4, 3}, {F4, 1}, {D4, 2},
            {C4, 10}, {REST, 2},
        };
        int pos = 0;
        for (const auto& ev : melody) {
            for (int k = 0; k < ev.len && pos < 144; ++k, ++pos) {
                v.lead[pos] = {ev.note, (k == 0 && ev.note != REST)};
            }
        }

        // Sparkling high Goa/trance counter-melody bell line
        const Ev bells[] = {
            {E5, 2}, {G5, 2}, {C6, 2}, {G5, 2}, {E5, 2}, {G5, 2},
            {E5, 2}, {G5, 2}, {C6, 2}, {B5, 2}, {G5, 2}, {E5, 2},
            {G5, 2}, {F5, 2}, {D5, 2}, {G5, 2}, {D5, 2}, {B5, 2},
            {E5, 2}, {G5, 2}, {C6, 2}, {G5, 2}, {E5, 2}, {C5, 2},
            {F5, 2}, {A5, 2}, {C6, 2}, {A5, 2}, {F5, 2}, {C5, 2},
            {E5, 2}, {G5, 2}, {C6, 2}, {G5, 2}, {E5, 2}, {C5, 2},
            {F5, 2}, {A5, 2}, {C6, 2}, {A5, 2}, {F5, 2}, {C5, 2},
            {E5, 2}, {G5, 2}, {C6, 2}, {G5, 2}, {E5, 2}, {G5, 2},
            {G5, 2}, {B5, 2}, {D5, 2}, {G5, 2}, {F5, 2}, {D5, 2},
            {E5, 2}, {G5, 2}, {C6, 2}, {G5, 2}, {C6, 4},
            {E5, 2}, {C5, 2}, {G5, 2}, {B5, 2}, {G5, 2}, {F5, 2},
            {E5, 2}, {G5, 2}, {C6, 6}, {REST, 2},
        };
        pos = 0;
        for (const auto& ev : bells) {
            for (int k = 0; k < ev.len && pos < 144; ++k, ++pos) {
                v.bell[pos] = {ev.note, (k == 0 && ev.note != REST)};
            }
        }

        const uint8_t chords[12][3] = {
            {60, 64, 67}, {60, 64, 67}, {59, 62, 67}, {60, 64, 67},
            {60, 65, 69}, {60, 64, 67}, {60, 65, 69}, {60, 64, 67},
            {59, 62, 65}, {60, 64, 67}, {59, 62, 67}, {60, 64, 67},
        };
        const int8_t bassRoot[12]  = {48, 48, 43, 48, 41, 48, 41, 48, 43, 48, 43, 48};
        const int8_t bassFifth[12] = {43, 43, 47, 43, 48, 43, 48, 43, 47, 43, 47, 43};
        // Deep punchy Goa Trance mid-bass roots (C2=36, G2=43, F2=41)
        const int8_t gRoot[12]     = {36, 36, 43, 36, 41, 36, 41, 36, 43, 36, 43, 36};
        // Dedicated sub-bass roots in the 43-65 Hz club sweet spot (C2=36, G1=31, F1=29)
        const int8_t gSubRoot[12]  = {36, 36, 31, 36, 29, 36, 29, 36, 31, 36, 31, 36};
        // Hypnotic 4-note Goa acid arpeggio voicings with octave leaps
        const uint8_t gArp[12][4] = {
            {60, 67, 72, 64}, // C
            {60, 64, 67, 72}, // C
            {59, 62, 67, 74}, // G
            {60, 67, 72, 76}, // C
            {60, 65, 69, 72}, // F
            {60, 64, 67, 72}, // C
            {60, 65, 69, 77}, // F
            {60, 67, 72, 76}, // C
            {59, 65, 67, 74}, // G7
            {60, 64, 72, 76}, // C
            {59, 62, 67, 71}, // G7
            {60, 67, 72, 79}, // C
        };

        for (int bar = 0; bar < 12; ++bar) {
            v.goaRoot[bar]    = gRoot[bar];
            v.goaSubRoot[bar] = gSubRoot[bar];
            for (int c = 0; c < 3; ++c) v.arp[bar][c]    = chords[bar][c];
            for (int c = 0; c < 4; ++c) v.goaArp[bar][c] = gArp[bar][c];
            int bStart = bar * 12;
            for (int s = 0; s < 12; ++s) {
                if (s < 6) {
                    v.bass[bStart + s] = bassRoot[bar];
                    v.bassTrig[bStart + s] = (s == 0);
                } else if (s < 10) {
                    v.bass[bStart + s] = bassFifth[bar];
                    v.bassTrig[bStart + s] = (s == 6);
                } else {
                    v.bass[bStart + s] = static_cast<int8_t>(bassRoot[bar] + 12);
                    v.bassTrig[bStart + s] = (s == 10);
                }
            }
        }
        return v;
    }();
    return data;
}

inline float pulseWave(double phase, float duty) {
    double p = phase - std::floor(phase);
    return (p < duty) ? 1.0f : -1.0f;
}

inline float sawWave(double phase) {
    double p = phase - std::floor(phase);
    return static_cast<float>(2.0 * p - 1.0);
}

inline float triangleWave(double phase) {
    double p = phase - std::floor(phase);
    double raw = (p < 0.5) ? (4.0 * p - 1.0) : (3.0 - 4.0 * p);
    return static_cast<float>(std::round(raw * 7.5) / 7.5);
}

// PolyBLEP anti-aliasing correction for crisp, clean analog-style Techno/Trance oscillators
inline double polyBlep(double t, double dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0;
    } else if (t > 1.0 - dt) {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

inline float sawBlep(double phase, double inc) {
    double t = phase - std::floor(phase);
    return static_cast<float>(2.0 * t - 1.0 - polyBlep(t, inc));
}

inline float pulseBlep(double phase, double inc, float duty) {
    double t = phase - std::floor(phase);
    double v = (t < duty) ? 1.0 : -1.0;
    v += polyBlep(t, inc);
    double t2 = t - duty;
    if (t2 < 0.0) t2 += 1.0;
    v -= polyBlep(t2, inc);
    return static_cast<float>(v);
}

struct SvfOut {
    float low;
    float band;
    float high;
};

inline float hzToSvf(float hz, float sr) {
    return std::clamp(6.2831853f * hz / sr, 0.008f, 0.78f);
}

// 2-pole resonant Chamberlin State-Variable Filter (lowpass / bandpass / highpass)
inline SvfOut svfProcess(float input, float cutoffNorm, float qInv, float& low, float& band) {
    float f = std::clamp(cutoffNorm, 0.008f, 0.78f);
    float q = std::clamp(qInv, 0.22f, 2.0f);
    low += f * band;
    float high = input - low - q * band;
    band += f * high;
    low  = std::clamp(low,  -3.5f, 3.5f);
    band = std::clamp(band, -3.5f, 3.5f);
    return {low, band, high};
}

// 4-pole (24dB/oct) cascaded resonant lowpass with subtle analog saturation (303/Moog style!)
inline float svf24Lowpass(float input, float cutoffNorm, float qInv,
                          float& low1, float& band1, float& low2, float& band2) {
    float s1 = svfProcess(input, cutoffNorm, std::min(1.15f, qInv + 0.35f), low1, band1).low;
    return svfProcess(std::tanh(s1 * 1.15f), cutoffNorm, qInv, low2, band2).low;
}

} // namespace

MusicSyncState evaluateMusicSync(double timeSeconds) {
    double cyc = std::fmod(std::max(0.0, timeSeconds), MUSIC_CYCLE_DURATION);
    MusicSyncState st{};
    if (cyc < MUSIC_GOA_DROP_TIME) {
        // Phase 0: Classic 8-bit chiptune; last bar (1.98s before drop) builds tension!
        double buildStart = MUSIC_GOA_DROP_TIME - 12.0 * MUSIC_CHIP_STEP_DUR;
        if (cyc >= buildStart) {
            st.buildup = static_cast<float>((cyc - buildStart) / (MUSIC_GOA_DROP_TIME - buildStart));
            st.goaEnergy = st.buildup * st.buildup * 0.35f;
        } else {
            st.buildup = 0.0f;
            st.goaEnergy = 0.0f;
        }
        // Soft waltz beat pulse
        double beat = std::fmod(cyc, MUSIC_CHIP_STEP_DUR * 6.0) / (MUSIC_CHIP_STEP_DUR * 6.0);
        st.beatPulse = static_cast<float>(std::exp(-beat * 5.0)) * 0.35f;
    } else {
        // Phase 1: Full Techno / Goa Trance 140 BPM!
        double goaT = cyc - MUSIC_GOA_DROP_TIME;
        // Quick 0.35s ramp to full energy on the drop, smooth 1.2s ease-out at very end of loop
        float rampIn  = static_cast<float>(std::min(1.0, goaT / 0.35));
        float rampOut = static_cast<float>(std::min(1.0, (MUSIC_GOA_DURATION - goaT) / 1.2));
        st.goaEnergy  = std::clamp(std::min(rampIn, rampOut), 0.0f, 1.0f);
        st.buildup    = 0.0f;

        // Sharp 4-on-the-floor 140 BPM kick pulse (every 4 sixteenth steps)
        double kickPeriod = MUSIC_GOA_STEP_DUR * 4.0;
        double kickPos    = std::fmod(goaT, kickPeriod) / kickPeriod;
        st.beatPulse      = static_cast<float>(std::exp(-kickPos * 7.0));
    }
    return st;
}

ChiptuneSynth::ChiptuneSynth(uint32_t sampleRate)
    : m_sampleRate(sampleRate) {
    reset();
}

void ChiptuneSynth::reset() {
    m_sampleIndex = 0;
    m_playedSamples.store(0, std::memory_order_release);
    m_paused.store(false, std::memory_order_release);
    m_leadPhase = m_kickPhase = m_snareBodyPhase = m_arpPhase = 0.0;
    m_bassPhase = m_bassPhase2 = m_subPhase = m_bellPhase = m_bellModPhase = m_riserPhase = 0.0;
    m_leadSmoothMidi = 67.0;
    for (double& p : m_leadPhases)  p = 0.0;
    for (double& p : m_padPhases)   p = 0.0;
    for (double& p : m_metalPhases) p = 0.0;
    // Decorrelate supersaw & pad initial phases so unison starts thick without phasing spike
    const double initSpread[7] = {0.0, 0.17, 0.31, 0.53, 0.67, 0.79, 0.91};
    for (int i = 0; i < 7; ++i) m_leadPhases[i] = initSpread[i];
    for (int i = 0; i < 6; ++i) m_padPhases[i]  = initSpread[i];

    m_lfsr = 0xACE1u;
    m_rng  = 0x2468ACE1u;
    m_heldNoise = m_heldSnare = 0.0f;

    m_bassLow = m_bassBand = m_bassLow2 = m_bassBand2 = 0.0f;
    m_acidLowL = m_acidBandL = m_acidLow2L = m_acidBand2L = 0.0f;
    m_acidLowR = m_acidBandR = m_acidLow2R = m_acidBand2R = 0.0f;
    m_arpLow = m_arpBand = m_arpLow2 = m_arpBand2 = 0.0f;
    m_padLowL = m_padBandL = m_padLowR = m_padBandR = 0.0f;
    m_hatHpPrevIn = m_hatHpOut = 0.0f;
    m_clapLow = m_clapBand = m_crashLow = m_crashBand = m_riserLow = m_riserBand = 0.0f;
    m_lpL = m_lpR = m_bassShelfL = m_bassShelfR = m_delayHpL = m_delayHpR = 0.0f;
    m_dcInL = m_dcOutL = m_dcInR = m_dcOutR = 0.0f;

    std::memset(m_echoBufL, 0, sizeof(m_echoBufL));
    std::memset(m_echoBufR, 0, sizeof(m_echoBufR));
    m_echoWrite = 0;
    m_currentPhase = -1;
    m_currentStep  = -1;
    m_leadMidi = m_bellMidi = m_bassMidi = m_bassSubMidi = REST;
    m_bassVel  = 1.0f;
    m_stepTime = m_leadNoteTime = m_bassNoteTime = m_bellNoteTime = 0.0;
    m_kickTime = m_hatTime = m_snareTime = 1.0;
    m_crashTime = 10.0;
    m_hatOpen = false;
}

double ChiptuneSynth::midiToFreq(double midi) {
    return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0);
}

float ChiptuneSynth::nextNoise() {
    uint32_t bit = ((m_lfsr >> 0) ^ (m_lfsr >> 2) ^ (m_lfsr >> 3) ^ (m_lfsr >> 5)) & 1u;
    m_lfsr = (m_lfsr >> 1) | (bit << 15);
    return (m_lfsr & 1u) ? 1.0f : -1.0f;
}

float ChiptuneSynth::nextWhiteNoise() {
    uint32_t x = m_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    m_rng = x;
    return static_cast<float>(static_cast<int32_t>(x)) * (1.0f / 2147483648.0f);
}

void ChiptuneSynth::advanceChipStep(int localStep) {
    const auto& verse = getSilentNightVerse();
    int barIdx    = localStep / 12;
    int stepInBar = localStep % 12;

    if (verse.lead[localStep].trigger) {
        m_leadMidi = verse.lead[localStep].midi;
        m_leadNoteTime = 0.0;
    } else if (verse.lead[localStep].midi == REST) {
        m_leadMidi = REST;
    }

    if (verse.bassTrig[localStep]) {
        m_bassMidi = verse.bass[localStep];
        m_bassNoteTime = 0.0;
    }

    // Classic gentle sleigh-bell tick in bars 1..11; dramatic Goa snare-roll buildup in bar 12!
    if (barIdx == 11) {
        // Accelerating Goa trance buildup snare/kick roll right into the drop!
        m_snareTime = 0.0;
        if (stepInBar >= 6 || (stepInBar % 2 == 0)) {
            m_kickTime = 0.0;
            m_kickPhase = 0.0;
        }
    } else if (stepInBar == 0 || stepInBar == 2 || stepInBar == 4 || stepInBar == 6 || stepInBar == 8 || stepInBar == 10) {
        m_hatTime = 0.0;
        m_hatOpen = false;
    }
}

void ChiptuneSynth::advanceGoaStep(int goaStep) {
    const auto& verse = getSilentNightVerse();
    int goaVerse  = goaStep / 144; // 0 = Techno/Goa Drive, 1 = Full Euphoric Acid Climax!
    int localStep = goaStep % 144;
    int barIdx    = localStep / 12;

    // Crash cymbal + sub-drop impact right on the Techno Drop and Verse 2 Climax!
    if (goaStep == 0 || goaStep == 144) {
        m_crashTime = 0.0;
    }

    // Silent Night melody played on huge 7-voice stereo Supersaw + Acid Lead
    if (verse.lead[localStep].trigger) {
        bool wasRest = (m_leadMidi == REST || goaStep == 0);
        m_leadMidi = verse.lead[localStep].midi;
        m_leadNoteTime = 0.0;
        if (wasRest) {
            m_leadSmoothMidi = static_cast<double>(m_leadMidi + (goaVerse == 1 ? 12 : 0));
        }
    } else if (verse.lead[localStep].midi == REST) {
        m_leadMidi = REST;
    }

    // Crystalline 2-Op FM Trance Pluck/Bell counter-melody in Climax (Verse 2)
    if (goaVerse == 1) {
        if (verse.bell[localStep].trigger) {
            m_bellMidi     = verse.bell[localStep].midi;
            m_bellNoteTime = 0.0;
            m_bellPhase    = 0.0;
            m_bellModPhase = 0.0;
        } else if (verse.bell[localStep].midi == REST) {
            m_bellMidi = REST;
        }
    } else {
        m_bellMidi = REST;
    }

    // Driving 16th-note Techno/Psytrance rolling bassline (K-B-B-B pocket with phase-locked sub!)
    int beatPhase = goaStep % 4;
    if (beatPhase == 0) {
        // 4-on-the-floor pounding 909/Psytrance Kick!
        m_kickTime    = 0.0;
        m_kickPhase   = 0.0;
        m_bassMidi    = REST;
        m_bassSubMidi = REST;
    } else {
        int8_t root    = verse.goaRoot[barIdx];
        int8_t subRoot = verse.goaSubRoot[barIdx];
        // Punchy octave bounce on syncopated steps for hypnotic rolling drive
        bool octaveBounce = (beatPhase == 3 && ((goaStep % 8) == 7 || (goaVerse == 1 && (goaStep % 16) == 11)));
        m_bassMidi     = octaveBounce ? static_cast<int8_t>(root + 12) : root;
        m_bassSubMidi  = subRoot; // Keep sub-bass rock-solid in the 43-65 Hz club range!
        m_bassVel      = (beatPhase == 2) ? 1.00f : ((beatPhase == 3) ? 0.92f : 0.84f);
        m_bassNoteTime = 0.0;
        // Phase-lock sub & primary bass osc on every trigger for laser-tight low-end punch!
        m_subPhase     = 0.0;
        m_bassPhase    = 0.0;
        m_bassPhase2   = 0.23;
    }

    // Crisp TR-909 metallic hi-hats: sizzling open hat on offbeat (2), tight closed tick on 1 & 3
    if (beatPhase == 2) {
        m_hatTime = 0.0;
        m_hatOpen = true;
    } else if (beatPhase == 1 || beatPhase == 3) {
        m_hatTime = 0.0;
        m_hatOpen = false;
    }

    // Multi-tap Club Clap + Punchy Snare Body on beats 2 & 4 (goaStep % 8 == 4)
    if ((goaStep % 8) == 4) {
        m_snareTime      = 0.0;
        m_snareBodyPhase = 0.0;
    }
}

void ChiptuneSynth::renderStereo(int16_t* outInterleaved, size_t frameCount) {
    if (m_paused.load(std::memory_order_acquire)) {
        std::memset(outInterleaved, 0, frameCount * 2 * sizeof(int16_t));
        return;
    }

    const auto& verse = getSilentNightVerse();
    const double dt   = 1.0 / static_cast<double>(m_sampleRate);
    const float  srF  = static_cast<float>(m_sampleRate);

    // Precomputed 1-pole filter coefficients
    const float bassShelfCoeff = 1.0f - std::exp(-6.2831853f * 105.0f / srF);
    const float delayHpCoeff   = 1.0f - std::exp(-6.2831853f * 280.0f / srF);
    const float hatHpCoeff     = std::exp(-6.2831853f * 6800.0f / srF);
    const float dcBlockCoeff   = 1.0f - (6.2831853f * 24.0f / srF);

    // 7-voice JP-8000 style Supersaw detune offsets (semitones) & stereo panning weights
    static constexpr double SUPERSAW_DETUNE[7] = {-0.26, -0.14, -0.055, 0.0, 0.055, 0.14, 0.26};
    static constexpr float  SUPERSAW_PAN_L[7]  = {0.22f, 0.23f, 0.20f, 0.26f, 0.10f, 0.06f, 0.03f};
    static constexpr float  SUPERSAW_PAN_R[7]  = {0.03f, 0.06f, 0.10f, 0.26f, 0.20f, 0.23f, 0.22f};

    // Classic TR-909 inharmonic metallic hi-hat / cymbal oscillator frequencies (Hz)
    static constexpr double METAL_FREQS[6] = {2053.0, 3044.0, 3696.0, 5227.0, 5400.0, 8000.0};

    for (size_t i = 0; i < frameCount; ++i) {
        double tGlobal = static_cast<double>(m_sampleIndex) * dt;
        double cycT    = std::fmod(tGlobal, MUSIC_CYCLE_DURATION);

        bool isGoa = (cycT >= MUSIC_GOA_DROP_TIME);
        int  phase = isGoa ? 1 : 0;

        float outL = 0.0f;
        float outR = 0.0f;

        if (!isGoa) {
            // ================================================================
            //  PHASE 0: CLASSIC 8-BIT CHIPTUNE "SILENT NIGHT" (Verse 1)
            // ================================================================
            int localStep = std::min(MUSIC_CHIP_STEPS - 1, static_cast<int>(cycT / MUSIC_CHIP_STEP_DUR));
            if (phase != m_currentPhase || localStep != m_currentStep) {
                m_currentPhase = phase;
                m_currentStep  = localStep;
                m_stepTime     = 0.0;
                advanceChipStep(localStep);
            }
            int barIdx = localStep / 12;

            float mixL = 0.0f;
            float mixR = 0.0f;

            // Channel 1: Warm 8-bit Pulse Lead with gentle vibrato
            if (m_leadMidi != REST) {
                double vib = (m_leadNoteTime > 0.14)
                           ? std::sin(m_leadNoteTime * 6.0 * 6.2831853) * 0.16 * std::min(1.0, (m_leadNoteTime - 0.14) * 4.0)
                           : 0.0;
                m_leadPhase += midiToFreq(static_cast<double>(m_leadMidi) + vib) * dt;
                float att = static_cast<float>(std::min(1.0, m_leadNoteTime / 0.008));
                float dec = static_cast<float>(0.52 + 0.48 * std::exp(-m_leadNoteTime * 2.8));
                float s = pulseWave(m_leadPhase, 0.25f) * att * dec * 0.22f;
                mixL += s * 0.92f;
                mixR += s * 1.08f;
            }

            // Channel 2: Classic fast 8-bit 3-note chord arpeggio
            {
                int arpTick = static_cast<int>(cycT * 24.0) % 3;
                m_arpPhase += midiToFreq(verse.arp[barIdx][arpTick]) * dt;
                float env = static_cast<float>(0.45 + 0.55 * std::exp(-m_stepTime * 5.0));
                float s = pulseWave(m_arpPhase, 0.18f) * env * 0.09f;
                mixL += s * 1.15f;
                mixR += s * 0.78f;
            }

            // Channel 3: Warm NES Triangle Bass
            if (m_bassMidi != REST) {
                m_bassPhase += midiToFreq(m_bassMidi) * dt;
                float env = static_cast<float>(std::exp(-m_bassNoteTime * 2.4));
                float s = triangleWave(m_bassPhase) * env * 0.27f;
                mixL += s;
                mixR += s;
            }

            // Channel 4: Delicate sleigh-bell tick (bars 1..11) OR epic Techno buildup (bar 12)!
            if (barIdx == 11) {
                double buildFrac = std::clamp((cycT - 11.0 * 12.0 * MUSIC_CHIP_STEP_DUR) / (12.0 * MUSIC_CHIP_STEP_DUR), 0.0, 1.0);
                float  bf        = static_cast<float>(buildFrac);

                // Sweeping resonant white-noise riser + rising pitch sawtooth!
                double riserInc  = (160.0 + buildFrac * buildFrac * 1250.0) * dt;
                m_riserPhase    += riserInc;
                float pitchRise  = sawBlep(m_riserPhase, riserInc) * bf * 0.14f;
                float wn         = nextWhiteNoise();
                float noiseSweep = svfProcess(wn, hzToSvf(350.0f + bf * bf * 5200.0f, srF), 0.35f, m_riserLow, m_riserBand).band;
                float riserSig   = pitchRise + noiseSweep * bf * 0.24f;
                mixL += riserSig * (0.85f + 0.30f * std::sin(bf * 14.0f));
                mixR += riserSig * (0.85f - 0.30f * std::sin(bf * 14.0f));

                // Tightening club snare roll into the drop
                float rollRate = 28.0f - bf * 14.0f;
                float sn = svfProcess(wn, hzToSvf(1300.0f + bf * 900.0f, srF), 0.55f, m_clapLow, m_clapBand).band
                         * static_cast<float>(std::exp(-m_snareTime * rollRate)) * (0.14f + 0.26f * bf);
                mixL += sn;
                mixR += sn;

                // Punchy buildup kick pre-hits
                if (m_kickTime < 0.16) {
                    double kFreq = 50.0 + 160.0 * std::exp(-m_kickTime * 45.0);
                    m_kickPhase += kFreq * dt;
                    float k = std::tanh(static_cast<float>(std::sin(m_kickPhase * 6.2831853)) * 1.4f)
                            * static_cast<float>(std::exp(-m_kickTime * 16.0)) * (0.28f + 0.18f * bf);
                    mixL += k;
                    mixR += k;
                }
            } else if (m_hatTime < 0.12) {
                if ((m_sampleIndex % 3) == 0) m_heldNoise = nextNoise();
                float h = m_heldNoise * static_cast<float>(std::exp(-m_hatTime * 48.0)) * 0.055f;
                mixL += h;
                mixR += h;
            }

            // Classic chiptune stereo delay
            size_t delaySamples = static_cast<size_t>(MUSIC_CHIP_STEP_DUR * 3.0 * m_sampleRate);
            delaySamples = std::min(delaySamples, ECHO_BUF_SIZE - 1);
            size_t rIdx = (m_echoWrite + ECHO_BUF_SIZE - delaySamples) % ECHO_BUF_SIZE;
            float eL = m_echoBufR[rIdx] * 0.25f;
            float eR = m_echoBufL[rIdx] * 0.25f;
            m_echoBufL[m_echoWrite] = mixL + eL * 0.34f;
            m_echoBufR[m_echoWrite] = mixR + eR * 0.34f;
            m_echoWrite = (m_echoWrite + 1) % ECHO_BUF_SIZE;

            outL = mixL + eL;
            outR = mixR + eR;
            m_lpL += 0.62f * (outL - m_lpL);
            m_lpR += 0.62f * (outR - m_lpR);
            outL = m_lpL;
            outR = m_lpR;
        } else {
            // ================================================================
            //  PHASE 1: CLUB TECHNO / GOA TRANCE "SILENT NIGHT" REMIX (140 BPM!)
            //  Upgraded engine:
            //   - Heavy 909/Psytrance Kick (dual pitch-sweep + warm saturation)
            //   - Layered Rolling Bass (phase-locked 43-65 Hz sine sub + 24dB/oct acid saw)
            //   - 7-Voice Stereo Supersaw Lead with portamento & 24dB/oct filter
            //   - Lush Sidechained Stereo Trance Chord Pad
            //   - 24dB/oct 303 Acid Arp + 2-Op FM Crystalline Trance Bell
            //   - Authentic TR-909 Metallic Hi-Hats, Multi-Tap Club Clap & Drop Crash
            // ================================================================
            double goaT = cycT - MUSIC_GOA_DROP_TIME;
            int goaStep = std::min(MUSIC_GOA_STEPS - 1, static_cast<int>(goaT / MUSIC_GOA_STEP_DUR));
            if (phase != m_currentPhase || goaStep != m_currentStep) {
                m_currentPhase = phase;
                m_currentStep  = goaStep;
                m_stepTime     = 0.0;
                advanceGoaStep(goaStep);
            }
            int goaVerse  = goaStep / 144;
            int localStep = goaStep % 144;
            int barIdx    = localStep / 12;

            const float wn = nextWhiteNoise();

            // Sidechain pumping envelopes locked to the 4-on-the-floor kick!
            float leadSidechain = static_cast<float>(1.0 - 0.56 * std::exp(-m_kickTime * 14.5));
            float padSidechain  = static_cast<float>(1.0 - 0.80 * std::exp(-m_kickTime * 10.5));

            // Keep low-end (kick + sub + bass) 100% dry & mono-centered for maximum punch!
            float lowMono = 0.0f;
            float synL    = 0.0f;
            float synR    = 0.0f;
            float percL   = 0.0f;
            float percR   = 0.0f;

            // ----------------------------------------------------------------
            // 1. Heavy 4-on-the-floor Club 909 / Psytrance Kick Drum
            // ----------------------------------------------------------------
            if (m_kickTime < 0.25) {
                // Two-stage pitch sweep: crisp transient snap + deep 49 Hz chest-thump body
                double kFreq = 49.0
                             + 135.0 * std::exp(-m_kickTime * 34.0)
                             + 460.0 * std::exp(-m_kickTime * 175.0);
                m_kickPhase += kFreq * dt;
                double pRad  = m_kickPhase * 6.2831853;

                float kAtt   = static_cast<float>(std::min(1.0, m_kickTime / 0.0012));
                float kTail  = static_cast<float>(std::exp(-m_kickTime * 9.8));
                float kGate  = (m_kickTime > 0.19) ? static_cast<float>((0.25 - m_kickTime) / 0.06) : 1.0f;
                float kEnv   = kAtt * kTail * kGate;

                float subBody = static_cast<float>(std::sin(pRad)) * kEnv;
                // Subtle 2nd harmonic warmth makes kick punchy even on laptop/small speakers
                float warmth  = static_cast<float>(std::sin(pRad * 2.0)) * kAtt * static_cast<float>(std::exp(-m_kickTime * 28.0)) * 0.24f;
                float click   = static_cast<float>(std::exp(-m_kickTime * 340.0)) * 0.52f
                              + wn * static_cast<float>(std::exp(-m_kickTime * 260.0)) * 0.20f;

                float kick = std::tanh((subBody * 1.60f + warmth + click) * 1.28f) * 0.60f;
                lowMono += kick;
            }

            // ----------------------------------------------------------------
            // 2. Massive Layered Rolling Bass: Phase-Locked Sub + 24dB/oct Acid Saw
            // ----------------------------------------------------------------
            if (m_bassMidi != REST && m_bassSubMidi != REST) {
                double subInc   = midiToFreq(m_bassSubMidi) * dt;
                double bassInc1 = midiToFreq(m_bassMidi) * dt;
                double bassInc2 = midiToFreq(static_cast<double>(m_bassMidi) + 0.07) * dt; // subtle fat detune
                m_subPhase   += subInc;
                m_bassPhase  += bassInc1;
                m_bassPhase2 += bassInc2;

                float bAtt = static_cast<float>(std::min(1.0, m_bassNoteTime / 0.002));
                // Layer A: Rock-solid phase-locked Sub-Bass (43-65 Hz sine + warm 2nd harmonic)
                float subEnv  = bAtt * static_cast<float>(std::exp(-m_bassNoteTime * 11.5));
                double subRad = m_subPhase * 6.2831853;
                float subTone = static_cast<float>(std::sin(subRad) + 0.14 * std::sin(subRad * 2.0));
                float subOut  = std::tanh(subTone * 1.25f) * subEnv * m_bassVel * 0.44f;

                // Layer B: Punchy 24dB/oct Resonant Mid-Bass (dual PolyBLEP saw + sub-square bite)
                float rawMid  = 0.58f * sawBlep(m_bassPhase, bassInc1)
                              + 0.26f * sawBlep(m_bassPhase2, bassInc2)
                              + 0.16f * pulseBlep(m_bassPhase * 0.5, bassInc1 * 0.5, 0.5f);
                float pluckEnv = static_cast<float>(std::exp(-m_bassNoteTime * 24.0));
                float midEnv   = bAtt * static_cast<float>(0.22 + 0.78 * std::exp(-m_bassNoteTime * 15.0));
                float barLfo   = 0.5f + 0.5f * static_cast<float>(std::sin(goaT * 0.55));
                float cutHz    = 175.0f + pluckEnv * (1650.0f + goaVerse * 450.0f) + barLfo * 340.0f;
                float filtMid  = svf24Lowpass(rawMid, hzToSvf(cutHz, srF), 0.46f,
                                              m_bassLow, m_bassBand, m_bassLow2, m_bassBand2);
                float midOut   = std::tanh(filtMid * 1.65f) * midEnv * m_bassVel * 0.36f;

                lowMono += subOut + midOut;
            }

            // ----------------------------------------------------------------
            // 3. Lush Stereo Trance Chord Pad (Heavily Sidechained Glue!)
            // ----------------------------------------------------------------
            {
                const int padNotes[3] = {
                    static_cast<int>(verse.arp[barIdx][0]) - 12,
                    static_cast<int>(verse.arp[barIdx][1]),
                    static_cast<int>(verse.arp[barIdx][2])
                };
                float padRawL = 0.0f;
                float padRawR = 0.0f;
                for (int c = 0; c < 3; ++c) {
                    double incA = midiToFreq(static_cast<double>(padNotes[c]) - 0.09) * dt;
                    double incB = midiToFreq(static_cast<double>(padNotes[c]) + 0.09) * dt;
                    m_padPhases[c * 2 + 0] += incA;
                    m_padPhases[c * 2 + 1] += incB;
                    float sA = sawBlep(m_padPhases[c * 2 + 0], incA);
                    float sB = sawBlep(m_padPhases[c * 2 + 1], incB);
                    padRawL += sA * 0.24f + sB * 0.10f;
                    padRawR += sA * 0.10f + sB * 0.24f;
                }
                float padSweep = 0.5f + 0.5f * static_cast<float>(std::sin(goaT * 0.35 - 1.2));
                float padCutHz = (goaVerse == 1 ? 1100.0f : 680.0f) + padSweep * 1350.0f;
                float padF     = hzToSvf(padCutHz, srF);
                float padL     = svfProcess(padRawL, padF, 0.72f, m_padLowL, m_padBandL).low;
                float padR     = svfProcess(padRawR, padF, 0.72f, m_padLowR, m_padBandR).low;
                float padGain  = (goaVerse == 1 ? 0.22f : 0.16f) * padSidechain;
                synL += padL * padGain;
                synR += padR * padGain;
            }

            // ----------------------------------------------------------------
            // 4. 7-Voice Stereo JP-8000 Supersaw + 303 Acid Lead ("Silent Night")
            // ----------------------------------------------------------------
            if (m_leadMidi != REST) {
                double targetMidi = static_cast<double>(m_leadMidi + (goaVerse == 1 ? 12 : 0));
                // Smooth ~22ms analog portamento glide between melody notes
                m_leadSmoothMidi += (targetMidi - m_leadSmoothMidi) * std::min(1.0, dt * 45.0);
                double vib = (m_leadNoteTime > 0.12)
                           ? std::sin(m_leadNoteTime * 6.2 * 6.2831853) * 0.11 * std::min(1.0, (m_leadNoteTime - 0.12) * 5.0)
                           : 0.0;
                double note = m_leadSmoothMidi + vib;

                float ssL = 0.0f;
                float ssR = 0.0f;
                for (int v = 0; v < 7; ++v) {
                    double inc = midiToFreq(note + SUPERSAW_DETUNE[v]) * dt;
                    m_leadPhases[v] += inc;
                    float s = sawBlep(m_leadPhases[v], inc);
                    ssL += s * SUPERSAW_PAN_L[v];
                    ssR += s * SUPERSAW_PAN_R[v];
                }

                // Sweeping 24dB/oct stereo resonant filter (euphoric trance + acid edge)
                float lfo     = 0.5f + 0.5f * static_cast<float>(std::sin(goaT * 0.85));
                float nEnv    = static_cast<float>(std::exp(-m_leadNoteTime * 5.2));
                float leadHz  = 1250.0f + lfo * 2400.0f + nEnv * 2900.0f + (goaVerse == 1 ? 800.0f : 0.0f);
                float leadF   = hzToSvf(leadHz, srF);
                float leadQ   = (goaVerse == 1) ? 0.35f : 0.42f;

                float filtL = svf24Lowpass(ssL, leadF, leadQ, m_acidLowL, m_acidBandL, m_acidLow2L, m_acidBand2L);
                float filtR = svf24Lowpass(ssR, leadF, leadQ, m_acidLowR, m_acidBandR, m_acidLow2R, m_acidBand2R);

                float att   = static_cast<float>(std::min(1.0, m_leadNoteTime / 0.006));
                float amp   = att * static_cast<float>(0.62 + 0.38 * std::exp(-m_leadNoteTime * 3.0))
                            * leadSidechain * 0.33f;
                synL += std::tanh(filtL * 1.15f) * amp;
                synR += std::tanh(filtR * 1.15f) * amp;
            }

            // ----------------------------------------------------------------
            // 5. Hypnotic 16th-Note 303 Acid Arpeggio Spiral (24dB/oct Squelch)
            // ----------------------------------------------------------------
            {
                int arpIdx = (goaStep + (goaStep / 4)) % 4;
                uint8_t arpMidi = verse.goaArp[barIdx][arpIdx];
                if ((goaStep % 6) == 5) arpMidi += 12;
                double arpInc = midiToFreq(arpMidi) * dt;
                m_arpPhase   += arpInc;

                float rawA  = 0.72f * sawBlep(m_arpPhase, arpInc)
                            + 0.28f * pulseBlep(m_arpPhase, arpInc, 0.28f);
                float aEnv  = static_cast<float>(std::exp(-m_stepTime * 17.0));
                float aCut  = 520.0f + aEnv * 4400.0f + 1100.0f * (0.5f + 0.5f * static_cast<float>(std::sin(goaT * 1.55)));
                float aFilt = svf24Lowpass(rawA, hzToSvf(aCut, srF), 0.30f,
                                           m_arpLow, m_arpBand, m_arpLow2, m_arpBand2);
                float aSig  = std::tanh(aFilt * 1.35f) * aEnv * leadSidechain * 0.21f;
                // Stereo auto-pan swirl
                float pan   = 0.5f + 0.44f * static_cast<float>(std::sin(goaT * 2.9));
                synL += aSig * (1.35f - pan);
                synR += aSig * (0.35f + pan);
            }

            // ----------------------------------------------------------------
            // 6. Crystalline 2-Op FM Trance Pluck/Bell Counter-Melody (Verse 2 Climax)
            // ----------------------------------------------------------------
            if (m_bellMidi != REST) {
                double bellFreq = midiToFreq(m_bellMidi);
                m_bellPhase    += bellFreq * dt;
                m_bellModPhase += bellFreq * 3.0 * dt; // 3:1 harmonic ratio = glossy glass/bell pluck
                float modIdx    = static_cast<float>(std::exp(-m_bellNoteTime * 18.0)) * 2.8f;
                float modSig    = static_cast<float>(std::sin(m_bellModPhase * 6.2831853)) * modIdx;
                float carrier   = static_cast<float>(std::sin(m_bellPhase * 6.2831853 + modSig));
                float bAtt      = static_cast<float>(std::min(1.0, m_bellNoteTime / 0.002));
                float bEnv      = bAtt * static_cast<float>(std::exp(-m_bellNoteTime * 7.5));
                float bSig      = carrier * bEnv * leadSidechain * 0.16f;
                synL += bSig * 0.68f;
                synR += bSig * 1.28f;
            }

            // ----------------------------------------------------------------
            // 7. Authentic TR-909 Metallic Hi-Hats, Multi-Tap Clap/Snare & Drop Crash
            // ----------------------------------------------------------------
            // Compute 6-oscillator 909 metallic bank whenever hats or crash are active
            float metalSum = 0.0f;
            if (m_hatTime < 0.18 || m_crashTime < 2.2) {
                for (int m = 0; m < 6; ++m) {
                    m_metalPhases[m] += METAL_FREQS[m] * dt;
                    double mp = m_metalPhases[m] - std::floor(m_metalPhases[m]);
                    metalSum += (mp < 0.5) ? 0.1667f : -0.1667f;
                }
            }

            // 909 Crisp Metallic Hi-Hats (open offbeat + tight closed 16ths)
            if (m_hatTime < 0.18) {
                float rawHat = 0.55f * metalSum + 0.45f * wn;
                // 1-pole highpass (~6.8 kHz) for crisp sizzling club top-end
                float hp = hatHpCoeff * (m_hatHpOut + rawHat - m_hatHpPrevIn);
                m_hatHpPrevIn = rawHat;
                m_hatHpOut    = hp;

                float decay = m_hatOpen ? 18.5f : 66.0f;
                float vol   = m_hatOpen ? 0.225f : 0.105f;
                // Slightly brighter & more driving in Verse 2 Climax
                if (goaVerse == 1) vol *= 1.15f;
                float h = hp * static_cast<float>(std::exp(-m_hatTime * decay)) * vol;
                percL += h * 1.07f;
                percR += h * 0.93f;
            }

            // Multi-tap 909 Club Clap + Snappy Snare Body on beats 2 & 4
            if (m_snareTime < 0.22) {
                // 4 micro-spaced clap transients (0ms, 10ms, 21ms, 31ms) + lush tail
                auto burst = [](double t, double delay, double rate) -> float {
                    if (t < delay) return 0.0f;
                    return static_cast<float>(std::exp(-(t - delay) * rate));
                };
                float clapEnv = burst(m_snareTime, 0.000, 145.0) * 0.85f
                              + burst(m_snareTime, 0.010, 145.0) * 0.90f
                              + burst(m_snareTime, 0.021, 145.0) * 0.95f
                              + burst(m_snareTime, 0.031, 19.0)  * 0.80f;
                float clapBand = svfProcess(wn, hzToSvf(1550.0f, srF), 0.48f, m_clapLow, m_clapBand).band;
                float clapSig  = clapBand * clapEnv * 0.34f;

                // Snappy pitched snare body (215 Hz -> 132 Hz) for punchy backbeat crack
                double snFreq     = 132.0 + 83.0 * std::exp(-m_snareTime * 45.0);
                m_snareBodyPhase += snFreq * dt;
                float snBody = static_cast<float>(std::sin(m_snareBodyPhase * 6.2831853))
                             * static_cast<float>(std::exp(-m_snareTime * 28.0)) * 0.14f;

                percL += clapSig * 1.08f + snBody;
                percR += clapSig * 0.92f + snBody;
            }

            // Drop / Climax Impact Crash Cymbal + Mini-Riser into Verse 2 Climax
            if (m_crashTime < 2.2) {
                float rawCr = 0.45f * metalSum + 0.55f * wn;
                float crSig = svfProcess(rawCr, hzToSvf(4200.0f, srF), 0.65f, m_crashLow, m_crashBand).high
                            * static_cast<float>(std::exp(-m_crashTime * 2.1)) * 0.22f;
                percL += crSig * 1.12f;
                percR += crSig * 0.88f;
            }
            if (goaStep >= 120 && goaStep < 144) {
                float rFrac = static_cast<float>(goaT - 120.0 * MUSIC_GOA_STEP_DUR)
                            / static_cast<float>(24.0 * MUSIC_GOA_STEP_DUR);
                rFrac = std::clamp(rFrac, 0.0f, 1.0f);
                float sweep = svfProcess(wn, hzToSvf(500.0f + rFrac * rFrac * 4800.0f, srF), 0.35f, m_riserLow, m_riserBand).band;
                float rSig  = sweep * rFrac * rFrac * 0.20f * padSidechain;
                synL += rSig * 1.15f;
                synR += rSig * 0.85f;
            }

            // ----------------------------------------------------------------
            // 8. High-Passed Tempo-Synced Stereo Ping-Pong Delay (Synths & Clap ONLY!)
            //    Low-end (kick + sub + bass) stays 100% dry & tight!
            // ----------------------------------------------------------------
            size_t delaySamples = static_cast<size_t>(MUSIC_GOA_STEP_DUR * 3.0 * m_sampleRate);
            delaySamples = std::min(delaySamples, ECHO_BUF_SIZE - 1);
            size_t rIdx = (m_echoWrite + ECHO_BUF_SIZE - delaySamples) % ECHO_BUF_SIZE;

            float rawEL = m_echoBufR[rIdx];
            float rawER = m_echoBufL[rIdx];
            // High-pass filter the delay taps (~280 Hz) so echo tails stay sparkling clean!
            m_delayHpL += delayHpCoeff * (rawEL - m_delayHpL);
            m_delayHpR += delayHpCoeff * (rawER - m_delayHpR);
            float eL = (rawEL - m_delayHpL) * 0.30f;
            float eR = (rawER - m_delayHpR) * 0.30f;

            float sendL = synL + percL * 0.28f;
            float sendR = synR + percR * 0.28f;
            m_echoBufL[m_echoWrite] = sendL + eL * 0.42f;
            m_echoBufR[m_echoWrite] = sendR + eR * 0.42f;
            m_echoWrite = (m_echoWrite + 1) % ECHO_BUF_SIZE;

            // Combine dry mono low-end + stereo synths + 909 drums + sparkling delay
            float sumL = lowMono + synL + percL + eL;
            float sumR = lowMono + synR + percR + eR;

            // Warm club low-shelf bass boost (~+2.2 dB below 105 Hz)
            m_bassShelfL += bassShelfCoeff * (sumL - m_bassShelfL);
            m_bassShelfR += bassShelfCoeff * (sumR - m_bassShelfR);
            sumL += m_bassShelfL * 0.26f;
            sumR += m_bassShelfR * 0.26f;

            // Bright crisp top-end smoothing
            m_lpL += 0.94f * (sumL - m_lpL);
            m_lpR += 0.94f * (sumR - m_lpR);
            outL = m_lpL;
            outR = m_lpR;
        }

        // DC blocker (~24 Hz) keeps sub-bass centered & maximizes clean loudness
        float dcL = outL - m_dcInL + dcBlockCoeff * m_dcOutL;
        m_dcInL   = outL;
        m_dcOutL  = dcL;
        float dcR = outR - m_dcInR + dcBlockCoeff * m_dcOutR;
        m_dcInR   = outR;
        m_dcOutR  = dcR;

        // Smooth analog-style master limiter / soft-clipper
        float finalL = std::tanh(dcL * 1.04f);
        float finalR = std::tanh(dcR * 1.04f);

        outInterleaved[i * 2 + 0] = static_cast<int16_t>(std::clamp(finalL, -1.0f, 1.0f) * 30500.0f);
        outInterleaved[i * 2 + 1] = static_cast<int16_t>(std::clamp(finalR, -1.0f, 1.0f) * 30500.0f);

        m_sampleIndex++;
        m_stepTime     += dt;
        m_leadNoteTime += dt;
        m_bassNoteTime += dt;
        m_bellNoteTime += dt;
        m_kickTime     += dt;
        m_hatTime      += dt;
        m_snareTime    += dt;
        m_crashTime    += dt;
    }

    m_playedSamples.store(m_sampleIndex, std::memory_order_release);
}

bool ChiptuneSynth::exportWav(const char* path, float seconds) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    uint32_t totalFrames = static_cast<uint32_t>(seconds * m_sampleRate);
    uint32_t dataBytes = totalFrames * 4;
    uint32_t riffSize = 36 + dataBytes;
    uint16_t audioFormat = 1, numChannels = 2, blockAlign = 4, bitsPerSample = 16;
    uint32_t byteRate = m_sampleRate * 4;
    uint32_t fmtSize = 16;

    std::fwrite("RIFF", 1, 4, f);
    std::fwrite(&riffSize, 4, 1, f);
    std::fwrite("WAVEfmt ", 1, 8, f);
    std::fwrite(&fmtSize, 4, 1, f);
    std::fwrite(&audioFormat, 2, 1, f);
    std::fwrite(&numChannels, 2, 1, f);
    std::fwrite(&m_sampleRate, 4, 1, f);
    std::fwrite(&byteRate, 4, 1, f);
    std::fwrite(&blockAlign, 2, 1, f);
    std::fwrite(&bitsPerSample, 2, 1, f);
    std::fwrite("data", 1, 4, f);
    std::fwrite(&dataBytes, 4, 1, f);

    std::vector<int16_t> buf(2048 * 2);
    uint32_t written = 0;
    while (written < totalFrames) {
        uint32_t chunk = std::min<uint32_t>(2048, totalFrames - written);
        renderStereo(buf.data(), chunk);
        std::fwrite(buf.data(), 4, chunk, f);
        written += chunk;
    }
    std::fclose(f);
    return true;
}

} // namespace xmas
