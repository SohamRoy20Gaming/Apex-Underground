#pragma once
#include <windows.h>
#include "gl_loader.hpp"
#include "math.hpp"
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstring>

namespace au {

struct Texture2D {
    GLuint id = 0;
    int width = 0;
    int height = 0;

    ~Texture2D() { destroy(); }
    Texture2D() = default;
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    Texture2D(Texture2D&& o) noexcept { *this = std::move(o); }
    Texture2D& operator=(Texture2D&& o) noexcept {
        if (this != &o) {
            destroy();
            id = o.id; width = o.width; height = o.height;
            o.id = 0; o.width = o.height = 0;
        }
        return *this;
    }

    void destroy() {
        if (id) { glDeleteTextures(1, &id); id = 0; }
        width = height = 0;
    }

    void createRGBA(int w, int h, const uint8_t* data, bool repeat = true, bool mipmap = true) {
        destroy();
        width = w; height = h;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        if (mipmap) gl::GenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void bind(int slot = 0) const {
        gl::ActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, id);
    }
};

struct TextureLibrary {
    Texture2D asphalt;
    Texture2D buildingWindows;
    Texture2D concreteBarrier;
    Texture2D billboards[4];
    Texture2D softGlow;
    Texture2D smokePuff;
    Texture2D garageFloor;
    Texture2D checkerLine;

    static float hash2(int x, int y, int seed = 0) {
        uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(seed) * 1442695041u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return float((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f;
    }

    static float valueNoise(float x, float y, int period, int seed = 0) {
        int xi = (int)std::floor(x);
        int yi = (int)std::floor(y);
        float xf = x - xi;
        float yf = y - yi;
        float u = xf * xf * (3.0f - 2.0f * xf);
        float v = yf * yf * (3.0f - 2.0f * yf);
        auto wrap = [period](int a) { int r = a % period; return r < 0 ? r + period : r; };
        float a = hash2(wrap(xi), wrap(yi), seed);
        float b = hash2(wrap(xi + 1), wrap(yi), seed);
        float c = hash2(wrap(xi), wrap(yi + 1), seed);
        float d = hash2(wrap(xi + 1), wrap(yi + 1), seed);
        return lerpf(lerpf(a, b, u), lerpf(c, d, u), v);
    }

    void initAll() {
        generateAsphalt();
        generateBuildingWindows();
        generateConcreteBarrier();
        generateBillboards();
        generateSoftGlow();
        generateSmokePuff();
        generateGarageFloor();
        generateCheckerLine();
    }

private:
    // Wet night asphalt with lane markings, puddles encoded in alpha (alpha = wetness)
    void generateAsphalt() {
        const int W = 512, H = 512;
        std::vector<uint8_t> px(W * H * 4);
        for (int y = 0; y < H; ++y) {
            float v = float(y) / H;
            for (int x = 0; x < W; ++x) {
                float u = float(x) / W;
                float fine = hash2(x, y, 1) * 0.5f + hash2(x / 2, y / 2, 2) * 0.5f;
                float med = valueNoise(u * 16.0f, v * 16.0f, 16, 3);
                float puddle = valueNoise(u * 6.0f, v * 6.0f, 6, 7) * 0.65f +
                               valueNoise(u * 12.0f, v * 12.0f, 12, 11) * 0.35f;

                // Dark wet charcoal asphalt base
                float tireTrack = 0.0f;
                tireTrack += std::exp(-std::pow((u - 0.25f) * 14.0f, 2.0f));
                tireTrack += std::exp(-std::pow((u - 0.38f) * 14.0f, 2.0f));
                tireTrack += std::exp(-std::pow((u - 0.62f) * 14.0f, 2.0f));
                tireTrack += std::exp(-std::pow((u - 0.75f) * 14.0f, 2.0f));

                float base = 0.085f + fine * 0.045f + med * 0.03f - tireTrack * 0.025f;
                float wetness = clampf(smoothstep(0.42f, 0.76f, puddle) * 0.85f + tireTrack * 0.35f + 0.18f, 0.0f, 1.0f);

                // Slightly darker inside deep puddles
                base *= lerpf(1.0f, 0.65f, wetness * 0.6f);

                float r = base, g = base * 1.02f, b = base * 1.08f;

                // Edge shoulder lines (bright crisp white/cyan tint)
                bool leftEdge = (u > 0.045f && u < 0.068f);
                bool rightEdge = (u > 0.932f && u < 0.955f);
                if (leftEdge || rightEdge) {
                    r = 0.82f; g = 0.86f; b = 0.90f;
                    wetness = 0.35f;
                }

                // Double yellow/amber center line
                if ((u > 0.478f && u < 0.493f) || (u > 0.507f && u < 0.522f)) {
                    r = 0.98f; g = 0.72f; b = 0.16f;
                    wetness = 0.4f;
                }

                // Dashed lane dividers
                float dash = std::fmod(v * 4.0f, 1.0f);
                if (dash < 0.42f && ((u > 0.244f && u < 0.256f) || (u > 0.744f && u < 0.756f))) {
                    r = 0.75f; g = 0.78f; b = 0.84f;
                    wetness = 0.35f;
                }

                int idx = (y * W + x) * 4;
                px[idx + 0] = (uint8_t)clampf(r * 255.0f, 0, 255);
                px[idx + 1] = (uint8_t)clampf(g * 255.0f, 0, 255);
                px[idx + 2] = (uint8_t)clampf(b * 255.0f, 0, 255);
                px[idx + 3] = (uint8_t)clampf(wetness * 255.0f, 0, 255);
            }
        }
        asphalt.createRGBA(W, H, px.data(), true, true);
    }

    // Skyscraper facade with glowing office windows + neon strips (alpha = emissive mask!)
    void generateBuildingWindows() {
        const int W = 512, H = 512;
        std::vector<uint8_t> px(W * H * 4);
        const int cols = 16, rows = 32;
        int cellW = W / cols, cellH = H / rows;
        Rng rng(20031117u);

        struct WinStyle { float r, g, b, e; };
        std::vector<WinStyle> grid(cols * rows);
        for (int gy = 0; gy < rows; ++gy) {
            float floorLitChance = rng.range(0.18f, 0.65f);
            bool floorBand = (gy % 8 == 0);
            for (int gx = 0; gx < cols; ++gx) {
                WinStyle ws{0.03f, 0.04f, 0.07f, 0.0f};
                if (!floorBand && rng.next01() < floorLitChance) {
                    float c = rng.next01();
                    float br = rng.range(0.45f, 1.0f);
                    if (c < 0.42f) { // warm office amber
                        ws = {1.0f * br, 0.78f * br, 0.42f * br, 0.75f * br};
                    } else if (c < 0.72f) { // cool cyan/white fluorescent
                        ws = {0.55f * br, 0.85f * br, 1.0f * br, 0.70f * br};
                    } else if (c < 0.88f) { // crisp white
                        ws = {0.92f * br, 0.94f * br, 1.0f * br, 0.65f * br};
                    } else { // subtle neon magenta/teal penthouse accent
                        if (rng.next01() < 0.5f)
                            ws = {1.0f * br, 0.28f * br, 0.72f * br, 0.95f * br};
                        else
                            ws = {0.15f * br, 0.95f * br, 0.85f * br, 0.95f * br};
                    }
                }
                grid[gy * cols + gx] = ws;
            }
        }

        for (int y = 0; y < H; ++y) {
            int gy = y / cellH;
            int ly = y % cellH;
            for (int x = 0; x < W; ++x) {
                int gx = x / cellW;
                int lx = x % cellW;
                float u = float(lx) / cellW;
                float v = float(ly) / cellH;
                int idx = (y * W + x) * 4;

                bool frame = (u < 0.16f || u > 0.84f || v < 0.22f || v > 0.82f);
                if (frame) {
                    float concrete = 0.045f + hash2(x, y, 5) * 0.015f;
                    px[idx + 0] = (uint8_t)(concrete * 255);
                    px[idx + 1] = (uint8_t)(concrete * 1.05f * 255);
                    px[idx + 2] = (uint8_t)(concrete * 1.35f * 255);
                    px[idx + 3] = 0; // non-emissive
                } else {
                    const auto& ws = grid[gy * cols + gx];
                    // subtle vertical blinds/curtain variation
                    float grad = lerpf(1.1f, 0.65f, v);
                    px[idx + 0] = (uint8_t)clampf(ws.r * grad * 255.0f, 0, 255);
                    px[idx + 1] = (uint8_t)clampf(ws.g * grad * 255.0f, 0, 255);
                    px[idx + 2] = (uint8_t)clampf(ws.b * grad * 255.0f, 0, 255);
                    px[idx + 3] = (uint8_t)clampf(ws.e * 255.0f, 0, 255);
                }
            }
        }
        buildingWindows.createRGBA(W, H, px.data(), true, true);
    }

    void generateConcreteBarrier() {
        const int W = 256, H = 64;
        std::vector<uint8_t> px(W * H * 4);
        for (int y = 0; y < H; ++y) {
            float v = float(y) / H;
            for (int x = 0; x < W; ++x) {
                float u = float(x) / W;
                float n = hash2(x, y, 9) * 0.07f;
                float r = 0.22f + n, g = 0.23f + n, b = 0.26f + n;
                float em = 0.0f;
                // Glowing reflective chevron hazard band in middle
                if (v > 0.36f && v < 0.68f) {
                    float band = std::fmod(u * 4.0f + v * 0.9f, 1.0f);
                    if (band < 0.45f) {
                        r = 0.95f; g = 0.35f; b = 0.12f; em = 0.55f;
                    } else {
                        r = 0.86f; g = 0.90f; b = 0.95f; em = 0.25f;
                    }
                }
                int idx = (y * W + x) * 4;
                px[idx + 0] = (uint8_t)clampf(r * 255.0f, 0, 255);
                px[idx + 1] = (uint8_t)clampf(g * 255.0f, 0, 255);
                px[idx + 2] = (uint8_t)clampf(b * 255.0f, 0, 255);
                px[idx + 3] = (uint8_t)clampf(em * 255.0f, 0, 255);
            }
        }
        concreteBarrier.createRGBA(W, H, px.data(), true, true);
    }

    // Use Windows GDI to render sharp glowing neon billboard textures!
    void makeBillboard(Texture2D& out, const char* title, const char* sub,
                       COLORREF bgTop, COLORREF bgBot, COLORREF neonCol, COLORREF accentCol) {
        const int W = 512, H = 192;
        HDC hdc = CreateCompatibleDC(nullptr);
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = W;
        bmi.bmiHeader.biHeight = -H; // top-down
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HBITMAP bmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        HGDIOBJ oldBmp = SelectObject(hdc, bmp);

        // Background vertical gradient
        uint8_t* p = reinterpret_cast<uint8_t*>(bits);
        for (int y = 0; y < H; ++y) {
            float t = float(y) / H;
            uint8_t r = (uint8_t)lerpf(GetRValue(bgTop), GetRValue(bgBot), t);
            uint8_t g = (uint8_t)lerpf(GetGValue(bgTop), GetGValue(bgBot), t);
            uint8_t b = (uint8_t)lerpf(GetBValue(bgTop), GetBValue(bgBot), t);
            for (int x = 0; x < W; ++x) {
                float scan = (y % 4 == 0) ? 0.85f : 1.0f;
                int i = (y * W + x) * 4;
                p[i + 0] = (uint8_t)(b * scan);
                p[i + 1] = (uint8_t)(g * scan);
                p[i + 2] = (uint8_t)(r * scan);
                p[i + 3] = 255;
            }
        }

        // Neon border frame
        HPEN pen = CreatePen(PS_SOLID, 6, neonCol);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, 6, 6, W - 6, H - 6);

        // Diagonal accent bar
        HBRUSH bar = CreateSolidBrush(accentCol);
        RECT rcBar{24, H - 56, W - 24, H - 50};
        FillRect(hdc, &rcBar, bar);
        DeleteObject(bar);

        SetBkMode(hdc, TRANSPARENT);
        HFONT fBig = CreateFontA(76, 0, 0, 0, FW_HEAVY, TRUE, FALSE, FALSE,
                                 ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY, DEFAULT_PITCH, "Impact");
        HFONT fSub = CreateFontA(30, 0, 0, 0, FW_BOLD, TRUE, FALSE, FALSE,
                                 ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY, DEFAULT_PITCH, "Segoe UI");
        HGDIOBJ oldFont = SelectObject(hdc, fBig);

        // Soft offset shadow / neon glow
        SetTextColor(hdc, neonCol);
        RECT r1{12, 24, W - 12, 128};
        DrawTextA(hdc, title, -1, &r1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SetTextColor(hdc, RGB(255, 255, 255));
        RECT r2{14, 22, W - 10, 126};
        DrawTextA(hdc, title, -1, &r2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, fSub);
        SetTextColor(hdc, accentCol);
        RECT r3{12, 128, W - 12, 178};
        DrawTextA(hdc, sub, -1, &r3, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        GdiFlush();

        // Convert BGRA -> RGBA (flip Y for OpenGL UVs)
        std::vector<uint8_t> rgba(W * H * 4);
        for (int y = 0; y < H; ++y) {
            int sy = H - 1 - y;
            for (int x = 0; x < W; ++x) {
                int si = (sy * W + x) * 4;
                int di = (y * W + x) * 4;
                rgba[di + 0] = p[si + 2];
                rgba[di + 1] = p[si + 1];
                rgba[di + 2] = p[si + 0];
                rgba[di + 3] = 255;
            }
        }
        out.createRGBA(W, H, rgba.data(), false, true);

        SelectObject(hdc, oldFont);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        SelectObject(hdc, oldBmp);
        DeleteObject(fBig);
        DeleteObject(fSub);
        DeleteObject(pen);
        DeleteObject(bmp);
        DeleteDC(hdc);
    }

    void generateBillboards() {
        makeBillboard(billboards[0], "APEX TUNING", "STREET PERFORMANCE  //  BAYVIEW",
                      RGB(8, 18, 42), RGB(4, 8, 22), RGB(0, 220, 255), RGB(255, 80, 190));
        makeBillboard(billboards[1], "NITROX LAB", "BOOST  //  PURGE  //  SEND IT",
                      RGB(26, 6, 36), RGB(10, 4, 18), RGB(255, 45, 165), RGB(0, 240, 255));
        makeBillboard(billboards[2], "KAZE MOTOR", "MIDNIGHT DRIFT DIVISION",
                      RGB(28, 12, 4), RGB(12, 6, 4), RGB(255, 130, 20), RGB(255, 220, 80));
        makeBillboard(billboards[3], "UNDERGROUND", "NO RULES  //  ALL NIGHT",
                      RGB(4, 24, 22), RGB(2, 10, 14), RGB(60, 255, 160), RGB(0, 200, 255));
    }

    void generateSoftGlow() {
        const int S = 128;
        std::vector<uint8_t> px(S * S * 4);
        for (int y = 0; y < S; ++y) {
            for (int x = 0; x < S; ++x) {
                float dx = (x + 0.5f) / S * 2.0f - 1.0f;
                float dy = (y + 0.5f) / S * 2.0f - 1.0f;
                float d = std::sqrt(dx * dx + dy * dy);
                float a = clampf(std::exp(-d * d * 4.5f) * smoothstep(1.0f, 0.2f, d), 0.0f, 1.0f);
                float core = clampf(std::exp(-d * d * 18.0f), 0.0f, 1.0f);
                float lum = clampf(0.65f + core * 0.35f, 0.0f, 1.0f);
                int i = (y * S + x) * 4;
                px[i + 0] = (uint8_t)(lum * 255);
                px[i + 1] = (uint8_t)(lum * 255);
                px[i + 2] = (uint8_t)(lum * 255);
                px[i + 3] = (uint8_t)(a * 255);
            }
        }
        softGlow.createRGBA(S, S, px.data(), false, false);
    }

    void generateSmokePuff() {
        const int S = 128;
        std::vector<uint8_t> px(S * S * 4);
        for (int y = 0; y < S; ++y) {
            for (int x = 0; x < S; ++x) {
                float dx = (x + 0.5f) / S * 2.0f - 1.0f;
                float dy = (y + 0.5f) / S * 2.0f - 1.0f;
                float d = std::sqrt(dx * dx + dy * dy);
                float n = valueNoise(x * 0.08f, y * 0.08f, 128, 23) * 0.35f;
                float a = clampf((1.0f - smoothstep(0.25f, 0.96f, d - n * 0.25f)) * 0.85f, 0.0f, 1.0f);
                float v = lerpf(0.55f, 0.92f, 1.0f - d * 0.6f);
                int i = (y * S + x) * 4;
                px[i + 0] = (uint8_t)(v * 255);
                px[i + 1] = (uint8_t)(v * 255);
                px[i + 2] = (uint8_t)(v * 255);
                px[i + 3] = (uint8_t)(a * 255);
            }
        }
        smokePuff.createRGBA(S, S, px.data(), false, false);
    }

    void generateGarageFloor() {
        const int S = 256;
        std::vector<uint8_t> px(S * S * 4);
        for (int y = 0; y < S; ++y) {
            for (int x = 0; x < S; ++x) {
                float u = float(x) / S;
                float v = float(y) / S;
                float n = hash2(x, y, 42) * 0.04f + valueNoise(u * 8.0f, v * 8.0f, 8, 9) * 0.05f;
                bool seam = (x % 64 < 2 || y % 64 < 2);
                float base = seam ? 0.04f : (0.09f + n);
                float wet = seam ? 0.2f : clampf(0.55f + valueNoise(u * 5.0f, v * 5.0f, 5, 19) * 0.45f, 0.0f, 1.0f);
                int i = (y * S + x) * 4;
                px[i + 0] = (uint8_t)(base * 255);
                px[i + 1] = (uint8_t)(base * 1.06f * 255);
                px[i + 2] = (uint8_t)(base * 1.18f * 255);
                px[i + 3] = (uint8_t)(wet * 255);
            }
        }
        garageFloor.createRGBA(S, S, px.data(), true, true);
    }

    void generateCheckerLine() {
        const int W = 256, H = 64;
        std::vector<uint8_t> px(W * H * 4);
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                bool white = (((x / 16) + (y / 16)) & 1) == 0;
                uint8_t c = white ? 238 : 22;
                int i = (y * W + x) * 4;
                px[i + 0] = c; px[i + 1] = c; px[i + 2] = c; px[i + 3] = 255;
            }
        }
        checkerLine.createRGBA(W, H, px.data(), true, true);
    }
};

} // namespace au
