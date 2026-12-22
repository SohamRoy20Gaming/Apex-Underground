#include <windows.h>
#include "gl_loader.hpp"
#include "game.hpp"
#include <string>

static au::Game* g_game = nullptr;
static au::InputState g_input;
static bool g_fullscreen = false;
static WINDOWPLACEMENT g_winPrev{sizeof(WINDOWPLACEMENT)};
static int g_winW = 1280, g_winH = 720;

static void toggleFullscreen(HWND hwnd) {
    DWORD style = GetWindowLong(hwnd, GWL_STYLE);
    if (!g_fullscreen) {
        MONITORINFO mi{sizeof(mi)};
        if (GetWindowPlacement(hwnd, &g_winPrev) &&
            GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(hwnd, HWND_TOP,
                         mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            g_fullscreen = true;
        }
    } else {
        SetWindowLong(hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd, &g_winPrev);
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        g_fullscreen = false;
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CLOSE:
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            g_winW = LOWORD(lp);
            g_winH = HIWORD(lp);
            if (g_game && g_winW > 0 && g_winH > 0) g_game->resize(g_winW, g_winH);
            return 0;
        case WM_SYSCOMMAND:
            // Prevent Alt/F10 from entering the modal Windows menu loop and freezing the game
            if ((wp & 0xFFF0) == SC_KEYMENU) return 0;
            return DefWindowProcA(hwnd, msg, wp, lp);
        case WM_SYSCHAR:
            // Suppress system beep on Alt+key combinations
            return 0;
        case WM_SYSKEYDOWN:
            // Keep Alt+F4 working normally to close the window
            if (wp == VK_F4) return DefWindowProcA(hwnd, msg, wp, lp);
            if (wp == VK_RETURN && ((lp & (1 << 30)) == 0)) { toggleFullscreen(hwnd); return 0; }
            if (wp == VK_MENU || wp == VK_LMENU || wp == VK_RMENU || wp == VK_F10) return 0;
            // Handle normal gameplay keys pressed while Alt is held
            goto handle_keydown;
        case WM_SYSKEYUP:
            if (wp == VK_F4) return DefWindowProcA(hwnd, msg, wp, lp);
            if (wp == VK_MENU || wp == VK_LMENU || wp == VK_RMENU || wp == VK_F10) return 0;
            goto handle_keyup;
        case WM_KEYDOWN:
        handle_keydown: {
            bool first = ((lp & (1 << 30)) == 0);
            if (g_game && g_game->isCapturingKey()) {
                if (first) {
                    if (wp == VK_ESCAPE) {
                        g_input.back = true;
                    } else if (wp != VK_LWIN && wp != VK_RWIN) {
                        g_input.lastPressedVK = au::normalizeVK(wp);
                    }
                }
                return 0;
            }
            const auto& kb = g_game ? g_game->save.keys : au::KeyBindings{};
            // Menu navigation (arrows always work + bound accel/brake/left/right!)
            if (first) {
                if (wp == VK_UP || au::vkMatches(kb.accel, wp))         g_input.upPressed = true;
                if (wp == VK_DOWN || au::vkMatches(kb.brake, wp))       g_input.downPressed = true;
                if (wp == VK_LEFT || au::vkMatches(kb.steerLeft, wp))   g_input.leftPressed = true;
                if (wp == VK_RIGHT || au::vkMatches(kb.steerRight, wp)) g_input.rightPressed = true;
                if (wp == VK_TAB)                                       g_input.tabPressed = true;
                if (wp == VK_RETURN)                                    g_input.enter = true;
                if (wp == VK_ESCAPE) { g_input.back = true; g_input.pausePressed = true; }
                if (wp == 'P')                                          g_input.pausePressed = true;
                if (wp == 'G')                                          g_input.garagePressed = true;
                if (wp == VK_F11)                                       toggleFullscreen(hwnd);
                if (au::vkMatches(kb.shiftUp, wp))                      g_input.shiftUpPressed = true;
                if (au::vkMatches(kb.shiftDown, wp))                    g_input.shiftDownPressed = true;
                if (au::vkMatches(kb.camera, wp))                       g_input.camPressed = true;
                if (au::vkMatches(kb.resetCar, wp))                     g_input.resetPressed = true;
                if (au::vkMatches(kb.music, wp))                        g_input.musicPressed = true;
                if (au::vkMatches(kb.rain, wp))                         g_input.rainPressed = true;
            }
            // Driving held states (respect user custom binds!)
            if (au::vkMatches(kb.accel, wp) || wp == VK_UP)             g_input.up = true;
            if (au::vkMatches(kb.brake, wp) || wp == VK_DOWN)           g_input.down = true;
            if (au::vkMatches(kb.steerLeft, wp) || wp == VK_LEFT)       g_input.left = true;
            if (au::vkMatches(kb.steerRight, wp) || wp == VK_RIGHT)     g_input.right = true;
            if (au::vkMatches(kb.handbrake, wp)) {
                g_input.handbrake = true;
                if (first && kb.shiftUp == 'E') g_input.shiftUpPressed = true;
            }
            if (au::vkMatches(kb.nos, wp) || (kb.nos == VK_SHIFT && wp == 'N')) g_input.nos = true;
            return 0;
        }
        case WM_KEYUP:
        handle_keyup: {
            const auto& kb = g_game ? g_game->save.keys : au::KeyBindings{};
            if (au::vkMatches(kb.accel, wp) || wp == VK_UP)             g_input.up = false;
            if (au::vkMatches(kb.brake, wp) || wp == VK_DOWN)           g_input.down = false;
            if (au::vkMatches(kb.steerLeft, wp) || wp == VK_LEFT)       g_input.left = false;
            if (au::vkMatches(kb.steerRight, wp) || wp == VK_RIGHT)     g_input.right = false;
            if (au::vkMatches(kb.handbrake, wp))                        g_input.handbrake = false;
            if (au::vkMatches(kb.nos, wp) || (kb.nos == VK_SHIFT && wp == 'N')) g_input.nos = false;
            return 0;
        }
        case WM_KILLFOCUS:
            g_input.up = g_input.down = g_input.left = g_input.right = false;
            g_input.handbrake = g_input.nos = false;
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wp, lp);
    }
}

static HGLRC createGL33Context(HWND hwnd, HDC hdc) {
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;

    int pf = ChoosePixelFormat(hdc, &pfd);
    if (!pf || !SetPixelFormat(hdc, pf, &pfd)) return nullptr;

    // Bootstrap dummy context to get wglCreateContextAttribsARB
    HGLRC temp = wglCreateContext(hdc);
    if (!temp) return nullptr;
    wglMakeCurrent(hdc, temp);

    auto wglCreateContextAttribsARB =
        reinterpret_cast<au::gl::PFN_wglCreateContextAttribsARB>(au::gl::loadProc("wglCreateContextAttribsARB"));
    HGLRC ctx = temp;
    if (wglCreateContextAttribsARB) {
        int attribs[] = {
            WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
            WGL_CONTEXT_MINOR_VERSION_ARB, 3,
            WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
            0
        };
        HGLRC core = wglCreateContextAttribsARB(hdc, nullptr, attribs);
        if (core) {
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(temp);
            wglMakeCurrent(hdc, core);
            ctx = core;
        }
    }
    return ctx;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    SetProcessDPIAware();
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = static_cast<HICON>(LoadImageA(hInst, MAKEINTRESOURCEA(101), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED));
    wc.hIconSm = static_cast<HICON>(LoadImageA(hInst, MAKEINTRESOURCEA(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.lpszClassName = "ApexUndergroundWnd";
    RegisterClassExA(&wc);

    RECT rc{0, 0, g_winW, g_winH};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowExA(
        0, wc.lpszClassName, "APEX UNDERGROUND - Street Racing",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    RECT clientRc{};
    GetClientRect(hwnd, &clientRc);
    if (clientRc.right > 0 && clientRc.bottom > 0) {
        g_winW = clientRc.right;
        g_winH = clientRc.bottom;
    }

    HDC hdc = GetDC(hwnd);
    HGLRC glCtx = createGL33Context(hwnd, hdc);
    if (!glCtx || !au::gl::loadAll()) {
        MessageBoxA(hwnd, "OpenGL 3.3 Core is required to run Apex Underground.", "Graphics Error", MB_ICONERROR);
        return 1;
    }
    if (au::gl::wglSwapIntervalEXT) au::gl::wglSwapIntervalEXT(1);

    au::Game game;
    g_game = &game;
    std::string err;
    if (!game.init(g_winW, g_winH, &err)) {
        MessageBoxA(hwnd, err.c_str(), "Initialization Error", MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    LARGE_INTEGER freq, prev;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    const float fixedDt = 1.0f / 120.0f;
    float accum = 0.0f;
    bool running = true;
    MSG msg{};

    while (running) {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (!running) break;

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        float frameDt = float(double(now.QuadPart - prev.QuadPart) / double(freq.QuadPart));
        prev = now;
        frameDt = au::clampf(frameDt, 0.0f, 0.05f);
        accum += frameDt;

        while (accum >= fixedDt) {
            game.isFullscreen = g_fullscreen;
            game.update(fixedDt, g_input);
            if (game.toggleFullscreenRequested) {
                game.toggleFullscreenRequested = false;
                toggleFullscreen(hwnd);
                game.isFullscreen = g_fullscreen;
            }
            accum -= fixedDt;
        }
        game.render();
        SwapBuffers(hdc);
    }

    game.shutdown();
    g_game = nullptr;
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(glCtx);
    ReleaseDC(hwnd, hdc);
    DestroyWindow(hwnd);
    return 0;
}
