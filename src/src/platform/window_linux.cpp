#if !defined(_WIN32)

#include "../common/renderer.hpp"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <cstring>
#include <iostream>

namespace xmas {

class LinuxX11Window final : public IPlatformWindow {
public:
    ~LinuxX11Window() override { destroy(); }

    bool create(const char* title, uint32_t width, uint32_t height) override {
        m_width  = width;
        m_height = height;
        m_display = XOpenDisplay(nullptr);
        if (!m_display) {
            std::cerr << "[Window] Failed to open X11 display.\n";
            return false;
        }
        int screen = DefaultScreen(m_display);
        Window root = RootWindow(m_display, screen);

        XSetWindowAttributes attrs{};
        attrs.background_pixel = BlackPixel(m_display, screen);
        attrs.event_mask = ExposureMask | KeyPressMask | StructureNotifyMask;

        m_window = XCreateWindow(
            m_display, root,
            100, 100, width, height, 0,
            CopyFromParent, InputOutput, CopyFromParent,
            CWBackPixel | CWEventMask, &attrs
        );
        if (!m_window) {
            std::cerr << "[Window] XCreateWindow failed.\n";
            return false;
        }

        XStoreName(m_display, m_window, title);
        m_wmDelete = XInternAtom(m_display, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(m_display, m_window, &m_wmDelete, 1);

        XMapWindow(m_display, m_window);
        XFlush(m_display);
        return true;
    }

    bool pollEvents() override {
        if (!m_display) return false;
        while (XPending(m_display) > 0) {
            XEvent ev{};
            XNextEvent(m_display, &ev);
            if (ev.type == ClientMessage) {
                if (static_cast<Atom>(ev.xclient.data.l[0]) == m_wmDelete) {
                    return false;
                }
            } else if (ev.type == ConfigureNotify) {
                uint32_t nw = static_cast<uint32_t>(ev.xconfigure.width);
                uint32_t nh = static_cast<uint32_t>(ev.xconfigure.height);
                if (nw > 0 && nh > 0 && (nw != m_width || nh != m_height)) {
                    m_width  = nw;
                    m_height = nh;
                    m_resized = true;
                }
            } else if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_Escape || ks == XK_q || ks == XK_Q) {
                    return false;
                } else if (ks == XK_space) {
                    m_paused = !m_paused;
                } else if (ks == XK_f || ks == XK_F || ks == XK_F11) {
                    toggleFullscreen();
                }
            }
        }
        return true;
    }

    NativeWindowHandle getHandle() const override {
        NativeWindowHandle h{};
        h.display = m_display;
        h.window  = static_cast<uint64_t>(m_window);
        h.width   = m_width;
        h.height  = m_height;
        return h;
    }

    bool wasResized(uint32_t& outW, uint32_t& outH) override {
        if (!m_resized) return false;
        m_resized = false;
        outW = m_width;
        outH = m_height;
        return true;
    }

    bool isPaused() const override { return m_paused; }

    void toggleFullscreen() override {
        if (!m_display || !m_window) return;
        m_fullscreen = !m_fullscreen;
        Atom wmState = XInternAtom(m_display, "_NET_WM_STATE", False);
        Atom wmFull  = XInternAtom(m_display, "_NET_WM_STATE_FULLSCREEN", False);
        XEvent xev{};
        xev.type = ClientMessage;
        xev.xclient.window = m_window;
        xev.xclient.message_type = wmState;
        xev.xclient.format = 32;
        xev.xclient.data.l[0] = m_fullscreen ? 1 : 0;
        xev.xclient.data.l[1] = static_cast<long>(wmFull);
        xev.xclient.data.l[2] = 0;
        xev.xclient.data.l[3] = 1;
        XSendEvent(m_display, DefaultRootWindow(m_display), False,
                   SubstructureRedirectMask | SubstructureNotifyMask, &xev);
        XFlush(m_display);
    }

private:
    void destroy() {
        if (m_display) {
            if (m_window) XDestroyWindow(m_display, m_window);
            XCloseDisplay(m_display);
            m_window = 0;
            m_display = nullptr;
        }
    }

    Display* m_display = nullptr;
    Window   m_window  = 0;
    Atom     m_wmDelete = 0;
    uint32_t m_width  = 1280;
    uint32_t m_height = 720;
    bool     m_resized = false;
    bool     m_paused  = false;
    bool     m_fullscreen = false;
};

std::unique_ptr<IPlatformWindow> createPlatformWindow() {
    return std::make_unique<LinuxX11Window>();
}

} // namespace xmas

#endif // !defined(_WIN32)
