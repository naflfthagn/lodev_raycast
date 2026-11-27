// game.cpp - interactive Win32 viewer for the raycasting engine.
//
// Controls: W/S forward-back, A/D strafe, mouse look, Space opens a door,
//           M toggles the minimap, Shift runs, Esc quits.
//
// Build: g++ -std=c++17 -O2 -Isrc src/game.cpp -o build/game.exe -lgdi32 -luser32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "engine.hpp"
#include "scene_io.hpp"
#include "textures.hpp"

namespace {

constexpr int kWidth = 1024;
constexpr int kHeight = 640;
constexpr double kPlane = 0.80; // w/(2h): square pixels, FOV = 2*atan(0.8) = 77.3 deg
constexpr double kPi = 3.14159265358979323846;

rc::Scene g_scene;
rc::SceneConfig g_cfg;
rc::Camera g_cam;
rc::RenderOptions g_opt;
rc::Renderer* g_renderer = nullptr;

HWND g_hwnd = nullptr;
HDC g_hdc = nullptr;
HBITMAP g_dib = nullptr;
void* g_bits = nullptr;

bool g_quit = false;
bool g_minimap = false;
bool g_mouseCaptured = false;
double g_yaw = -kPi / 2.0;
double g_pitch = 0.0;

double nowSeconds() {
    static LARGE_INTEGER freq = {};
    static bool init = false;
    LARGE_INTEGER c;
    if (!init) {
        QueryPerformanceFrequency(&freq);
        init = true;
    }
    QueryPerformanceCounter(&c);
    return double(c.QuadPart) / double(freq.QuadPart);
}

bool keyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

// Edge-triggered key state, polled every frame. Polling (rather than WM_KEYDOWN)
// keeps interaction working even when the console window owns the keyboard focus.
struct KeyEdge {
    bool prev = false;
    bool pressed(int vk) {
        const bool now = (GetAsyncKeyState(vk) & 0x8000) != 0;
        const bool hit = now && !prev;
        prev = now;
        return hit;
    }
};

KeyEdge g_spaceKey, g_mapKey, g_escKey;

bool blockedAt(double x, double y) {
    const double r = 0.22;
    for (int i = 0; i < 4; ++i) {
        const double px = x + ((i & 1) ? r : -r);
        const double py = y + ((i & 2) ? r : -r);
        if (g_scene.map.blocks(int(std::floor(px)), int(std::floor(py)))) return true;
    }
    return false;
}

void tryMove(rc::Vec2 d) {
    if (!blockedAt(g_cam.pos.x + d.x, g_cam.pos.y)) g_cam.pos.x += d.x;
    if (!blockedAt(g_cam.pos.x, g_cam.pos.y + d.y)) g_cam.pos.y += d.y;
}

void updateDoors(double dt) {
    for (auto& d : g_scene.map.doors) {
        if (d.state == 1) {
            d.timer += dt / std::max(0.05, g_cfg.openTime);
            if (d.timer >= 1.0) { d.timer = 1.0; d.state = 2; }
        } else if (d.state == 3) {
            d.timer -= dt / std::max(0.05, g_cfg.openTime);
            if (d.timer <= 0.0) { d.timer = 0.0; d.state = 0; }
        }
    }
}

// Returns the nearest door that is close to the player and roughly in front.
int doorInFront() {
    int best = -1;
    double bestDist = 1e9;
    for (size_t i = 0; i < g_scene.map.doors.size(); ++i) {
        const rc::Door& d = g_scene.map.doors[i];
        const rc::Vec2 center{d.x + 0.5, d.y + 0.5};
        const rc::Vec2 v = center - g_cam.pos;
        const double dist = std::sqrt(v.x * v.x + v.y * v.y);
        if (dist > 1.9 || dist < 1e-6) continue;
        const double facing = (v.x * g_cam.dir.x + v.y * g_cam.dir.y) / dist;
        if (facing < 0.25) continue; // must be roughly ahead of the player
        if (dist < bestDist) {
            bestDist = dist;
            best = int(i);
        }
    }
    return best;
}

void toggleDoor() {
    const int di = doorInFront();
    if (di < 0) return;
    auto& d = g_scene.map.doors[size_t(di)];
    if (d.state == 0) d.state = 1;
    else if (d.state == 2) d.state = 3;
    else if (d.state == 1) d.state = 3;
    else if (d.state == 3) d.state = 1;
}

// Screen-right unit vector. `plane` already points at the right edge, so this is
// just a normalization; rotating it again would give -dir (the W/S axis).
rc::Vec2 strafeRight(const rc::Camera& c) {
    rc::Vec2 r = c.plane;
    const double l = std::sqrt(r.x * r.x + r.y * r.y);
    return (l > 1e-9) ? r * (1.0 / l) : rc::Vec2{0, 0};
}

void moveCamera(double dt) {
    double speed = 3.0;
    if (keyDown(VK_SHIFT)) speed *= 1.8;

    const rc::Vec2 right = strafeRight(g_cam);

    rc::Vec2 wish{0, 0};
    if (keyDown('W')) wish = wish + g_cam.dir;
    if (keyDown('S')) wish = wish - g_cam.dir;
    if (keyDown('A')) wish = wish - right;
    if (keyDown('D')) wish = wish + right;

    const double wl = std::sqrt(wish.x * wish.x + wish.y * wish.y);
    if (wl > 1e-9) {
        wish = wish * (1.0 / wl);
        tryMove(wish * (speed * dt));
    }
}

// Headless diagnostic: verifies the strafe axis and the door interaction path
// using the same functions the game loop uses.
void runProbe() {
    g_cam.pos = {9.5, 10.6};
    g_cam.dir = rc::fromAngle(-kPi / 2.0);
    g_cam.plane = rc::Vec2(-g_cam.dir.y, g_cam.dir.x) * kPlane;

    const rc::Vec2 r = strafeRight(g_cam);
    std::printf("strafe right = (%.3f, %.3f)   expect (1.000, 0.000) facing north\n", r.x, r.y);

    const int di = doorInFront();
    std::printf("door in front = %d\n", di);

    const rc::RayHit before = rc::castRay(g_scene.map, g_cam, 0.0);
    std::printf("ray before : hit=%d door=%d dist=%.3f\n", int(before.hit), int(before.isDoor),
                before.dist);

    toggleDoor();
    for (int i = 0; i < 10; ++i) updateDoors(0.2);

    const rc::RayHit after = rc::castRay(g_scene.map, g_cam, 0.0);
    std::printf("ray after  : hit=%d door=%d dist=%.3f\n", int(after.hit), int(after.isDoor),
                after.dist);

    const bool ok = di >= 0 && before.isDoor && !after.isDoor && after.dist > before.dist + 2.0;
    std::printf("%s\n", ok ? "PROBE OK" : "PROBE FAILED");
}

void lookWithMouse() {
    if (!g_mouseCaptured) return;
    POINT p;
    if (!GetCursorPos(&p)) return;
    ScreenToClient(g_hwnd, &p);
    const int dx = p.x - kWidth / 2;
    const int dy = p.y - kHeight / 2;
    if (dx == 0 && dy == 0) return;

    g_yaw += double(dx) * 0.0022;
    g_pitch -= double(dy) * 1.1;
    const double limit = kHeight * 0.45;
    g_pitch = std::clamp(g_pitch, -limit, limit);

    g_cam.dir = rc::fromAngle(g_yaw);
    g_cam.plane = rc::Vec2(-g_cam.dir.y, g_cam.dir.x) * kPlane;
    g_cam.pitch = g_pitch;

    POINT c{kWidth / 2, kHeight / 2};
    ClientToScreen(g_hwnd, &c);
    SetCursorPos(c.x, c.y);
}

void captureMouse(bool on) {
    if (on == g_mouseCaptured) return;
    g_mouseCaptured = on;
    if (on) {
        ShowCursor(FALSE);
        SetCapture(g_hwnd);
        RECT rc;
        GetClientRect(g_hwnd, &rc);
        POINT tl{rc.left, rc.top}, br{rc.right, rc.bottom};
        ClientToScreen(g_hwnd, &tl);
        ClientToScreen(g_hwnd, &br);
        RECT clip{tl.x, tl.y, br.x, br.y};
        ClipCursor(&clip);
        POINT c{kWidth / 2, kHeight / 2};
        ClientToScreen(g_hwnd, &c);
        SetCursorPos(c.x, c.y);
    } else {
        ClipCursor(nullptr);
        ReleaseCapture();
        ShowCursor(TRUE);
    }
}

void drawCrosshair(rc::Renderer& r) {
    const int cx = r.w / 2, cy = r.h / 2;
    const rc::Color c = rc::rgb(235, 235, 235);
    for (int i = -6; i <= 6; ++i) {
        if (i >= -1 && i <= 1) continue;
        r.fb[size_t(cy) * size_t(r.w) + size_t(cx + i)] = c;
        r.fb[size_t(cy + i) * size_t(r.w) + size_t(cx)] = c;
    }
}

void blit() {
    if (!g_bits) return;
    std::uint32_t* dst = static_cast<std::uint32_t*>(g_bits);
    const std::vector<rc::Color>& src = g_renderer->fb;
    const size_t n = src.size();
    for (size_t i = 0; i < n; ++i) {
        const std::uint32_t c = src[i];
        dst[i] = (c & 0xFF00FF00u) | ((c & 0xFFu) << 16) | ((c >> 16) & 0xFFu);
    }
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = kWidth;
    bmi.bmiHeader.biHeight = -kHeight;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(g_hdc, 0, 0, kWidth, kHeight, 0, 0, 0, kHeight, g_bits, &bmi,
                      DIB_RGB_COLORS);
}

void updateTitle(double fps) {
    char hint[64] = "";
    if (doorInFront() >= 0) std::snprintf(hint, sizeof(hint), "  |  [Space] open door");
    char buf[320];
    std::snprintf(buf, sizeof(buf),
                  "raycast-engine  |  W/S move  A/D strafe  mouse look  M map  Shift run  "
                  "Esc quit%s  |  %.0f fps",
                  hint, fps);
    SetWindowTextA(g_hwnd, buf);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_DESTROY:
            g_quit = true;
            PostQuitMessage(0);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_ACTIVATEAPP:
            if (wp == FALSE) captureMouse(false);
            return 0;
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE) g_quit = true;
            return 0;
        case WM_SETFOCUS:
            captureMouse(true);
            return 0;
        case WM_LBUTTONDOWN:
            captureMouse(true);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wp, lp);
    }
}

bool initWindow(HINSTANCE hinst, bool visible) {
    WNDCLASSA wc{};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hinst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = "RaycastEngineWindow";
    if (!RegisterClassA(&wc)) return false;

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{0, 0, kWidth, kHeight};
    AdjustWindowRect(&rc, style, FALSE);
    g_hwnd = CreateWindowExA(0, wc.lpszClassName, "raycast-engine", style,
                             CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                             nullptr, nullptr, hinst, nullptr);
    if (!g_hwnd) return false;

    g_hdc = GetDC(g_hwnd);

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = kWidth;
    bmi.bmiHeader.biHeight = -kHeight;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    g_dib = CreateDIBSection(g_hdc, &bmi, DIB_RGB_COLORS, &g_bits, nullptr, 0);
    if (!g_dib) return false;

    ShowWindow(g_hwnd, visible ? SW_SHOW : SW_HIDE);
    UpdateWindow(g_hwnd);
    return true;
}

void shutdown() {
    captureMouse(false);
    if (g_dib) DeleteObject(g_dib);
    if (g_hdc) ReleaseDC(g_hwnd, g_hdc);
    if (g_hwnd) DestroyWindow(g_hwnd);
}

} // namespace

int main(int argc, char** argv) {
    bool selftest = false;
    bool probe = false;
    int maxFrames = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--selftest") {
            selftest = true;
            maxFrames = 1;
        } else if (a == "--probe") {
            probe = true;
        } else if (a == "--frames" && i + 1 < argc) {
            maxFrames = std::atoi(argv[++i]);
        }
    }

    SetProcessDPIAware();

    std::string scenePath = "scenes/demo.scene";
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--scene" && i + 1 < argc) scenePath = argv[++i];
    }

    std::string err;
    bool loaded = false;
    const std::string candidates[] = {scenePath, "../scenes/demo.scene", "scenes/demo.scene",
                                      "../../scenes/demo.scene"};
    for (const std::string& candidate : candidates) {
        if (rc::loadScene(candidate, g_scene, g_cfg, err)) {
            loaded = true;
            break;
        }
    }
    if (!loaded) {
        MessageBoxA(nullptr, err.c_str(), "scene error", MB_ICONERROR);
        return 1;
    }
    g_scene.tex = rc::makeTextures();

    if (probe) {
        runProbe();
        return 0;
    }

    // start in the corridor, facing north
    g_cam.pos = {9.5, 16.2};
    g_cam.dir = rc::fromAngle(g_yaw);
    g_cam.plane = rc::Vec2(-g_cam.dir.y, g_cam.dir.x) * kPlane;

    g_opt.fogStart = g_cfg.fogStart;
    g_opt.fogEnd = g_cfg.fogEnd;
    g_opt.fogColor = g_cfg.fogColor;
    g_opt.minimap = false;

    HINSTANCE hinst = GetModuleHandleA(nullptr);
    const bool hidden = selftest || maxFrames > 0;
    if (!initWindow(hinst, !hidden)) {
        MessageBoxA(nullptr, "failed to create the window", "error", MB_ICONERROR);
        return 1;
    }

    g_renderer = new rc::Renderer(kWidth, kHeight);

    if (!hidden) {
        ShowWindow(g_hwnd, SW_SHOW);
        SetForegroundWindow(g_hwnd);
        SetFocus(g_hwnd);
        captureMouse(true);
    }

    double last = nowSeconds();
    double fpsT = last;
    int frames = 0;
    int rendered = 0;
    MSG msg;

    while (!g_quit) {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) g_quit = true;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (g_quit) break;

        const double now = nowSeconds();
        const double dt = std::min(0.05, std::max(0.0, now - last));
        last = now;

        moveCamera(dt);
        updateDoors(dt);
        lookWithMouse();

        // polled (not WM_KEYDOWN) so interaction works regardless of focus
        if (g_spaceKey.pressed(VK_SPACE)) toggleDoor();
        if (g_mapKey.pressed('M')) g_minimap = !g_minimap;
        if (GetForegroundWindow() == g_hwnd && g_escKey.pressed(VK_ESCAPE)) g_quit = true;

        g_opt.minimap = g_minimap;
        g_renderer->render(g_scene, g_cam, g_opt);
        drawCrosshair(*g_renderer);
        blit();

        ++rendered;
        if (maxFrames > 0 && rendered >= maxFrames) break;

        ++frames;
        if (now - fpsT >= 0.5) {
            updateTitle(double(frames) / (now - fpsT));
            frames = 0;
            fpsT = now;
        }

        const double frameTime = nowSeconds() - now;
        const double budget = 1.0 / 120.0;
        if (frameTime < budget) Sleep(DWORD((budget - frameTime) * 1000.0));
    }

    if (maxFrames > 0) g_renderer->writePPM("out/loop.ppm");

    shutdown();
    delete g_renderer;
    return 0;
}
