#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "../common/renderer.hpp"
#include <iostream>
#include <string>

namespace xmas {

class Win32Window final : public IPlatformWindow {
public:
    ~Win32Window() override { destroy(); }

    bool create(const char* title, uint32_t width, uint32_t height) override {
        m_hinstance = GetModuleHandleW(nullptr);
        m_width     = width;
        m_height    = height;

        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(WNDCLASSEXW);
        wc.style         = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc   = &Win32Window::wndProcStatic;
        wc.hInstance     = m_hinstance;
        wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"XmasDemoDX12WindowClass";
        RegisterClassExW(&wc);

        RECT rc{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
        AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

        int wlen = MultiByteToWideChar(CP_UTF8, 0, title, -1, nullptr, 0);
        std::wstring wtitle(static_cast<size_t>(wlen), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, title, -1, wtitle.data(), wlen);

        m_hwnd = CreateWindowExW(
            0, wc.lpszClassName, wtitle.c_str(),
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT,
            rc.right - rc.left, rc.bottom - rc.top,
            nullptr, nullptr, m_hinstance, this
        );
        if (!m_hwnd) {
            std::cerr << "[Win32] CreateWindowExW failed.\n";
            return false;
        }

        ShowWindow(m_hwnd, SW_SHOW);
        UpdateWindow(m_hwnd);
        return true;
    }

    bool pollEvents() override {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                m_quit = true;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return !m_quit;
    }

    NativeWindowHandle getHandle() const override {
        NativeWindowHandle h{};
        h.hwnd      = m_hwnd;
        h.hinstance = m_hinstance;
        h.width     = m_width;
        h.height    = m_height;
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
        if (!m_hwnd) return;
        m_fullscreen = !m_fullscreen;
        if (m_fullscreen) {
            m_savedStyle = GetWindowLongW(m_hwnd, GWL_STYLE);
            GetWindowRect(m_hwnd, &m_savedRect);
            HMONITOR mon = MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi{sizeof(MONITORINFO)};
            GetMonitorInfoW(mon, &mi);
            SetWindowLongW(m_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
            SetWindowPos(m_hwnd, HWND_TOP,
                         mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_FRAMECHANGED | SWP_NOACTIVATE);
        } else {
            SetWindowLongW(m_hwnd, GWL_STYLE, m_savedStyle);
            SetWindowPos(m_hwnd, nullptr,
                         m_savedRect.left, m_savedRect.top,
                         m_savedRect.right - m_savedRect.left,
                         m_savedRect.bottom - m_savedRect.top,
                         SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }

private:
    void destroy() {
        if (m_hwnd) {
            DestroyWindow(m_hwnd);
            m_hwnd = nullptr;
        }
    }

    static LRESULT CALLBACK wndProcStatic(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        Win32Window* self = nullptr;
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = reinterpret_cast<Win32Window*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        } else {
            self = reinterpret_cast<Win32Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }
        return self ? self->wndProc(hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
    }

    LRESULT wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
            case WM_CLOSE:
            case WM_DESTROY:
                m_quit = true;
                PostQuitMessage(0);
                return 0;
            case WM_SIZE: {
                uint32_t nw = LOWORD(lp);
                uint32_t nh = HIWORD(lp);
                if (nw > 0 && nh > 0 && (nw != m_width || nh != m_height)) {
                    m_width   = nw;
                    m_height  = nh;
                    m_resized = true;
                }
                return 0;
            }
            case WM_KEYDOWN:
                if (wp == VK_ESCAPE || wp == 'Q') {
                    m_quit = true;
                } else if (wp == VK_SPACE) {
                    m_paused = !m_paused;
                } else if (wp == 'F' || wp == VK_F11) {
                    toggleFullscreen();
                }
                return 0;
            default:
                return DefWindowProcW(hwnd, msg, wp, lp);
        }
    }

    HINSTANCE m_hinstance  = nullptr;
    HWND      m_hwnd       = nullptr;
    uint32_t  m_width      = 1280;
    uint32_t  m_height     = 720;
    bool      m_resized    = false;
    bool      m_quit       = false;
    bool      m_paused     = false;
    bool      m_fullscreen = false;
    LONG      m_savedStyle = 0;
    RECT      m_savedRect{};
};

std::unique_ptr<IPlatformWindow> createPlatformWindow() {
    return std::make_unique<Win32Window>();
}

} // namespace xmas

#endif // defined(_WIN32)
