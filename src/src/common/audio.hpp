#pragma once

#include "chiptune.hpp"
#include <memory>

namespace xmas {

class AudioOutput {
public:
    virtual ~AudioOutput() = default;
    virtual bool start(ChiptuneSynth* synth, uint32_t sampleRate) = 0;
    virtual void stop() = 0;
    // Returns exact audible playback time in seconds (compensated for audio buffer latency)
    virtual double getPlaybackTimeSeconds() const = 0;
};

std::unique_ptr<AudioOutput> createPlatformAudio();

} // namespace xmas
