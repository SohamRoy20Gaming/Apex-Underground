#pragma once
#include <windows.h>
#include "gl_loader.hpp"
#include "shader.hpp"
#include "math.hpp"
#include "textures.hpp"
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace au {

struct UIVertex {
    float x, y;
    float u, v;
    float r, g, b, a;
};

struct GlyphInfo {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    float w = 0, h = 0;
    float advance = 0;
};

// Crisp 2D UI & HUD renderer using a Windows GDI-baked TrueType font atlas (zero external font files!)
class UIRenderer {
public:
    Shader shader;
    GLuint vao = 0, vbo = 0;
    Texture2D fontTex;
    GlyphInfo glyphs[96]{};
    float baseLineHeight = 42.0f;

    std::vector<UIVertex> verts;
    GLuint currentTex = 0;
    int screenW = 1280, screenH = 720;

    bool init(std::string* err = nullptr) {
        const char* vs = R"GLSL(
            #version 330 core
            layout(location=0) in vec2 aPos;
            layout(location=1) in vec2 aUV;
            layout(location=2) in vec4 aCol;
            uniform vec2 uScreen;
            out vec2 vUV;
            out vec4 vCol;
            void main() {
                vec2 ndc = (aPos / uScreen) * 2.0 - 1.0;
                ndc.y = -ndc.y;
                gl_Position = vec4(ndc, 0.0, 1.0);
                vUV = aUV;
                vCol = aCol;
            }
        )GLSL";
        const char* fs = R"GLSL(
            #version 330 core
            in vec2 vUV;
            in vec4 vCol;
            out vec4 FragColor;
            uniform sampler2D uTex;
            uniform float uUseTex;
            void main() {
                if (uUseTex > 0.5) {
                    float a = texture(uTex, vUV).a;
                    FragColor = vec4(vCol.rgb, vCol.a * a);
                } else {
                    FragColor = vCol;
                }
            }
        )GLSL";
        if (!shader.compile(vs, fs, err)) return false;

        gl::GenVertexArrays(1, &vao);
        gl::BindVertexArray(vao);
        gl::GenBuffers(1, &vbo);
        gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
        gl::BufferData(GL_ARRAY_BUFFER, 16384 * sizeof(UIVertex), nullptr, GL_STREAM_DRAW);
        gl::EnableVertexAttribArray(0);
        gl::VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)offsetof(UIVertex, x));
        gl::EnableVertexAttribArray(1);
        gl::VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)offsetof(UIVertex, u));
        gl::EnableVertexAttribArray(2);
        gl::VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)offsetof(UIVertex, r));
        gl::BindVertexArray(0);

        bakeFontAtlas();
        verts.reserve(4096);
        return true;
    }

    void begin(int w, int h) {
        screenW = w; screenH = h;
        verts.clear();
        currentTex = 0;
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        shader.use();
        shader.setVec2("uScreen", float(w), float(h));
        shader.setInt("uTex", 0);
    }

    void end() {
        flush();
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glDisable(GL_BLEND);
    }

    void flush() {
        if (verts.empty()) return;
        shader.use();
        shader.setFloat("uUseTex", currentTex ? 1.0f : 0.0f);
        if (currentTex) {
            gl::ActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, currentTex);
        }
        gl::BindVertexArray(vao);
        gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
        gl::BufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(UIVertex), verts.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)verts.size());
        gl::BindVertexArray(0);
        verts.clear();
    }

    void setTex(GLuint texId) {
        if (texId != currentTex) {
            flush();
            currentTex = texId;
        }
    }

    void rect(float x, float y, float w, float h, const Vec4& col, float skew = 0.0f) {
        setTex(0);
        float s = skew * h;
        UIVertex a{x + s, y, 0, 0, col.x, col.y, col.z, col.w};
        UIVertex b{x + w + s, y, 0, 0, col.x, col.y, col.z, col.w};
        UIVertex c{x + w, y + h, 0, 0, col.x, col.y, col.z, col.w};
        UIVertex d{x, y + h, 0, 0, col.x, col.y, col.z, col.w};
        verts.push_back(a); verts.push_back(b); verts.push_back(c);
        verts.push_back(a); verts.push_back(c); verts.push_back(d);
    }

    void rectOutline(float x, float y, float w, float h, float t, const Vec4& col, float skew = 0.0f) {
        rect(x + skew * (h - t), y, w, t, col, skew);
        rect(x, y + h - t, w, t, col, skew);
        rect(x, y, t, h, col, skew);
        rect(x + w - t, y, t, h, col, skew);
    }

    void line(float x0, float y0, float x1, float y1, float thick, const Vec4& col) {
        setTex(0);
        float dx = x1 - x0, dy = y1 - y0;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.01f) return;
        float nx = -dy / len * (thick * 0.5f);
        float ny =  dx / len * (thick * 0.5f);
        UIVertex a{x0 + nx, y0 + ny, 0, 0, col.x, col.y, col.z, col.w};
        UIVertex b{x1 + nx, y1 + ny, 0, 0, col.x, col.y, col.z, col.w};
        UIVertex c{x1 - nx, y1 - ny, 0, 0, col.x, col.y, col.z, col.w};
        UIVertex d{x0 - nx, y0 - ny, 0, 0, col.x, col.y, col.z, col.w};
        verts.push_back(a); verts.push_back(b); verts.push_back(c);
        verts.push_back(a); verts.push_back(c); verts.push_back(d);
    }

    void arc(float cx, float cy, float rIn, float rOut, float a0, float a1, int segs, const Vec4& col) {
        setTex(0);
        for (int i = 0; i < segs; ++i) {
            float t0 = float(i) / segs, t1 = float(i + 1) / segs;
            float ang0 = lerpf(a0, a1, t0), ang1 = lerpf(a0, a1, t1);
            float c0 = std::cos(ang0), s0 = std::sin(ang0);
            float c1 = std::cos(ang1), s1 = std::sin(ang1);
            UIVertex p0{cx + c0 * rIn,  cy + s0 * rIn,  0, 0, col.x, col.y, col.z, col.w};
            UIVertex p1{cx + c0 * rOut, cy + s0 * rOut, 0, 0, col.x, col.y, col.z, col.w};
            UIVertex p2{cx + c1 * rOut, cy + s1 * rOut, 0, 0, col.x, col.y, col.z, col.w};
            UIVertex p3{cx + c1 * rIn,  cy + s1 * rIn,  0, 0, col.x, col.y, col.z, col.w};
            verts.push_back(p0); verts.push_back(p1); verts.push_back(p2);
            verts.push_back(p0); verts.push_back(p2); verts.push_back(p3);
        }
    }

    float measureText(const std::string& str, float scale = 1.0f) const {
        float w = 0.0f;
        for (unsigned char ch : str) {
            if (ch < 32 || ch > 127) ch = '?';
            w += glyphs[ch - 32].advance * scale;
        }
        return w;
    }

    void text(const std::string& str, float x, float y, float scale, const Vec4& col, bool shadow = true) {
        if (shadow) {
            textRaw(str, x + 2.0f * scale, y + 2.5f * scale, scale, {0.0f, 0.0f, 0.0f, col.w * 0.72f});
        }
        textRaw(str, x, y, scale, col);
    }

    void textCentered(const std::string& str, float cx, float y, float scale, const Vec4& col, bool shadow = true) {
        float w = measureText(str, scale);
        text(str, cx - w * 0.5f, y, scale, col, shadow);
    }

    void textRight(const std::string& str, float rx, float y, float scale, const Vec4& col, bool shadow = true) {
        float w = measureText(str, scale);
        text(str, rx - w, y, scale, col, shadow);
    }

private:
    void textRaw(const std::string& str, float x, float y, float scale, const Vec4& col) {
        setTex(fontTex.id);
        float cx = x;
        for (unsigned char ch : str) {
            if (ch < 32 || ch > 127) ch = '?';
            const auto& g = glyphs[ch - 32];
            float w = g.w * scale;
            float h = g.h * scale;
            if (w > 0 && h > 0) {
                UIVertex a{cx,     y,     g.u0, g.v0, col.x, col.y, col.z, col.w};
                UIVertex b{cx + w, y,     g.u1, g.v0, col.x, col.y, col.z, col.w};
                UIVertex c{cx + w, y + h, g.u1, g.v1, col.x, col.y, col.z, col.w};
                UIVertex d{cx,     y + h, g.u0, g.v1, col.x, col.y, col.z, col.w};
                verts.push_back(a); verts.push_back(b); verts.push_back(c);
                verts.push_back(a); verts.push_back(c); verts.push_back(d);
            }
            cx += g.advance * scale;
        }
    }

    void bakeFontAtlas() {
        const int W = 1024, H = 512;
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

        std::memset(bits, 0, W * H * 4);
        HFONT font = CreateFontA(-44, 0, 0, 0, FW_HEAVY, TRUE, FALSE, FALSE,
                                 ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY, DEFAULT_PITCH, "Segoe UI");
        HGDIOBJ oldFont = SelectObject(hdc, font);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));

        int penX = 6, penY = 6, rowH = 58;
        for (int i = 0; i < 96; ++i) {
            char ch[2] = {char(32 + i), 0};
            SIZE sz{};
            GetTextExtentPoint32A(hdc, ch, 1, &sz);
            int padRight = 8; // extra room for italic slant
            int cellW = std::max(10, (int)sz.cx + padRight);
            int cellH = std::max(44, (int)sz.cy + 4);
            if (penX + cellW + 4 >= W) {
                penX = 6;
                penY += rowH + 6;
            }
            TextOutA(hdc, penX + 2, penY, ch, 1);

            glyphs[i].u0 = float(penX) / W;
            glyphs[i].v0 = float(penY) / H;
            glyphs[i].u1 = float(penX + cellW) / W;
            glyphs[i].v1 = float(penY + cellH) / H;
            glyphs[i].w = float(cellW);
            glyphs[i].h = float(cellH);
            glyphs[i].advance = float(sz.cx) * 0.96f;

            penX += cellW + 6;
        }
        GdiFlush();

        std::vector<uint8_t> rgba(W * H * 4);
        const uint8_t* src = reinterpret_cast<const uint8_t*>(bits);
        for (int i = 0; i < W * H; ++i) {
            uint8_t lum = src[i * 4 + 2]; // red channel holds anti-aliased glyph coverage
            rgba[i * 4 + 0] = 255;
            rgba[i * 4 + 1] = 255;
            rgba[i * 4 + 2] = 255;
            rgba[i * 4 + 3] = lum;
        }
        fontTex.createRGBA(W, H, rgba.data(), false, false);

        SelectObject(hdc, oldFont);
        SelectObject(hdc, oldBmp);
        DeleteObject(font);
        DeleteObject(bmp);
        DeleteDC(hdc);
    }
};

} // namespace au
