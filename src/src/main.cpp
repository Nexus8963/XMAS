#include "../include/config.hpp"
#include "common/audio.hpp"
#include "common/chiptune.hpp"
#include "common/font.hpp"
#include "common/geometry.hpp"
#include "common/renderer.hpp"
#include "common/scene.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool writePPM(const std::string& path, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    std::fprintf(f, "P6\n%u %u\n255\n", w, h);
    std::vector<uint8_t> rgb(static_cast<size_t>(w) * h * 3);
    for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
        rgb[i * 3 + 0] = rgba[i * 4 + 0];
        rgb[i * 3 + 1] = rgba[i * 4 + 1];
        rgb[i * 3 + 2] = rgba[i * 4 + 2];
    }
    std::fwrite(rgb.data(), 1, rgb.size(), f);
    std::fclose(f);
    return true;
}

} // namespace

int main(int argc, char** argv) {
    uint32_t width  = xmas::DEFAULT_WIDTH;
    uint32_t height = xmas::DEFAULT_HEIGHT;
    bool enableAudio = true;
    std::string scrollerText = xmas::SCROLLER_TEXT;
    std::string screenshotPath;
    float screenshotTime = 2.5f;
    std::string exportWavPath;
    float exportWavSeconds = 24.0f;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--width" && i + 1 < argc) {
            width = static_cast<uint32_t>(std::atoi(argv[++i]));
        } else if (arg == "--height" && i + 1 < argc) {
            height = static_cast<uint32_t>(std::atoi(argv[++i]));
        } else if (arg == "--no-audio") {
            enableAudio = false;
        } else if (arg == "--text" && i + 1 < argc) {
            scrollerText = argv[++i];
        } else if (arg == "--screenshot" && i + 1 < argc) {
            screenshotPath = argv[++i];
        } else if (arg == "--time" && i + 1 < argc) {
            screenshotTime = std::strtof(argv[++i], nullptr);
        } else if (arg == "--export-wav" && i + 1 < argc) {
            exportWavPath = argv[++i];
        } else if (arg == "--seconds" && i + 1 < argc) {
            exportWavSeconds = std::strtof(argv[++i], nullptr);
        } else if (arg == "--help" || arg == "-h") {
            std::cout
                << "Silent Night 3D Christmas Demo\n"
                << "Usage: " << argv[0] << " [options]\n"
                << "  --width N             Window width (default 1280)\n"
                << "  --height N            Window height (default 720)\n"
                << "  --text \"...\"          Override bottom scroller text\n"
                << "  --no-audio            Disable 8-bit chiptune audio\n"
                << "  --screenshot out.ppm  Render single offscreen frame and exit (Linux Vulkan)\n"
                << "  --time SEC            Timestamp in seconds for --screenshot\n"
                << "  --export-wav out.wav  Export 8-bit Silent Night chiptune to WAV and exit\n"
                << "Controls: ESC/Q = Quit, F/F11 = Fullscreen, SPACE = Pause\n";
            return 0;
        }
    }

    // Optional standalone WAV export for the 8-bit chiptune synthesizer
    if (!exportWavPath.empty()) {
        xmas::ChiptuneSynth synth(xmas::AUDIO_SAMPLE_RATE);
        if (!synth.exportWav(exportWavPath.c_str(), exportWavSeconds)) {
            std::cerr << "Failed to write WAV: " << exportWavPath << "\n";
            return 1;
        }
        std::cout << "Exported " << exportWavSeconds << "s 8-bit Silent Night chiptune to "
                  << exportWavPath << "\n";
        return 0;
    }

    std::cout << "Building procedural 3D Christmas assets & snowy retro font...\n";
    xmas::DemoMeshes meshes = xmas::buildAllDemoMeshes();
    xmas::FontAtlas  font   = xmas::buildSnowyFontAtlas();

    xmas::DemoScene scene;
    scene.init(font, scrollerText);

    // Headless single-frame capture mode (for Linux Vulkan visual inspection)
    if (!screenshotPath.empty()) {
        auto renderer = xmas::createPlatformRenderer();
        xmas::NativeWindowHandle headless{};
        headless.width  = width;
        headless.height = height;
        if (!renderer->init(headless, meshes, font)) {
            std::cerr << "Failed to initialize renderer for screenshot.\n";
            return 1;
        }
        xmas::FrameData frame;
        scene.buildFrame(screenshotTime, width, height, frame);
        std::vector<uint8_t> rgba;
        uint32_t outW = 0, outH = 0;
        bool ok = renderer->captureFrameRGBA(frame, rgba, outW, outH);
        renderer->shutdown();
        if (!ok || !writePPM(screenshotPath, rgba, outW, outH)) {
            std::cerr << "Failed to capture/write screenshot.\n";
            return 1;
        }
        std::cout << "Saved frame (t=" << screenshotTime << "s, " << outW << "x" << outH
                  << ") to " << screenshotPath << "\n";
        return 0;
    }

    // Interactive real-time demo window + renderer + 8-bit chiptune audio
    auto window = xmas::createPlatformWindow();
    if (!window->create(xmas::WINDOW_TITLE, width, height)) {
        return 1;
    }

    auto renderer = xmas::createPlatformRenderer();
    if (!renderer->init(window->getHandle(), meshes, font)) {
        std::cerr << "Failed to initialize graphics renderer.\n";
        return 1;
    }

    xmas::ChiptuneSynth synth(xmas::AUDIO_SAMPLE_RATE);
    std::unique_ptr<xmas::AudioOutput> audio;
    bool audioActive = false;
    if (enableAudio) {
        audio = xmas::createPlatformAudio();
        audioActive = audio->start(&synth, xmas::AUDIO_SAMPLE_RATE);
    }

    std::cout << "Running! Controls: [ESC/Q] Quit  [F/F11] Fullscreen  [SPACE] Pause\n";

    xmas::FrameData frame;
    auto prevTime = std::chrono::steady_clock::now();
    double demoTime = 0.0;

    while (window->pollEvents()) {
        uint32_t rw = 0, rh = 0;
        if (window->wasResized(rw, rh)) {
            width  = rw;
            height = rh;
            renderer->resize(width, height);
        }

        auto now = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(now - prevTime).count();
        prevTime = now;
        if (dt > 0.1) dt = 0.1;

        const bool paused = window->isPaused();
        synth.setPaused(paused);

        if (!paused) {
            if (audioActive) {
                // Phase-lock visual clock smoothly to the live audio playback clock!
                // Eliminates any cumulative A/V drift across multiple loops or frame hitches.
                double audioTime = audio->getPlaybackTimeSeconds();
                demoTime += dt;
                double err = audioTime - demoTime;
                if (std::abs(err) > 0.25) {
                    demoTime = audioTime;
                } else {
                    demoTime += err * std::min(1.0, dt * 8.0);
                }
            } else {
                demoTime += dt;
            }
        }

        scene.buildFrame(demoTime, width, height, frame);
        renderer->renderFrame(frame);
    }

    if (audio) audio->stop();
    renderer->shutdown();
    return 0;
}
