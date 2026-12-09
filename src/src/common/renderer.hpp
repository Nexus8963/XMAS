#pragma once

#include "geometry.hpp"
#include "font.hpp"
#include "scene.hpp"
#include <cstdint>
#include <memory>
#include <string>

namespace xmas {

struct NativeWindowHandle {
#if defined(_WIN32)
    void* hwnd      = nullptr;
    void* hinstance = nullptr;
#else
    void*    display = nullptr; // Display*
    uint64_t window  = 0;       // Window (XID)
#endif
    uint32_t width  = 1280;
    uint32_t height = 720;
};

class IPlatformWindow {
public:
    virtual ~IPlatformWindow() = default;
    virtual bool create(const char* title, uint32_t width, uint32_t height) = 0;
    virtual bool pollEvents() = 0; // returns false when user requests quit
    virtual NativeWindowHandle getHandle() const = 0;
    virtual bool wasResized(uint32_t& outW, uint32_t& outH) = 0;
    virtual bool isPaused() const = 0;
    virtual void toggleFullscreen() = 0;
};

class IRenderer {
public:
    virtual ~IRenderer() = default;
    virtual bool init(const NativeWindowHandle& window,
                      const DemoMeshes& meshes,
                      const FontAtlas& fontAtlas) = 0;
    virtual void resize(uint32_t width, uint32_t height) = 0;
    virtual void renderFrame(const FrameData& frame) = 0;
    // Optional: render a frame and read back RGBA pixels (for automated visual QA / screenshots)
    virtual bool captureFrameRGBA(const FrameData& frame, std::vector<uint8_t>& outRGBA,
                                  uint32_t& outW, uint32_t& outH) {
        (void)frame; (void)outRGBA; (void)outW; (void)outH;
        return false;
    }
    virtual void shutdown() = 0;
};

std::unique_ptr<IPlatformWindow> createPlatformWindow();
std::unique_ptr<IRenderer>       createPlatformRenderer();

} // namespace xmas
