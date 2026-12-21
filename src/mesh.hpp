#pragma once
#include "gl_loader.hpp"
#include "math.hpp"
#include <vector>
#include <cstdint>

namespace au {

struct Vertex {
    Vec3 pos;
    Vec3 normal;
    Vec2 uv;
    Vec4 color = {1, 1, 1, 1};
};

class Mesh {
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLsizei indexCount = 0;
    GLsizei vertexCount = 0;
    bool indexed = true;
    GLenum mode = GL_TRIANGLES;

    Mesh() = default;
    ~Mesh() { destroy(); }

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& o) noexcept { *this = std::move(o); }
    Mesh& operator=(Mesh&& o) noexcept {
        if (this != &o) {
            destroy();
            vao = o.vao; vbo = o.vbo; ebo = o.ebo;
            indexCount = o.indexCount; vertexCount = o.vertexCount;
            indexed = o.indexed; mode = o.mode;
            o.vao = o.vbo = o.ebo = 0; o.indexCount = o.vertexCount = 0;
        }
        return *this;
    }

    void destroy() {
        if (vao) { gl::DeleteVertexArrays(1, &vao); vao = 0; }
        if (vbo) { gl::DeleteBuffers(1, &vbo); vbo = 0; }
        if (ebo) { gl::DeleteBuffers(1, &ebo); ebo = 0; }
        indexCount = vertexCount = 0;
    }

    void upload(const std::vector<Vertex>& verts, const std::vector<uint32_t>& indices,
                GLenum usage = GL_STATIC_DRAW, GLenum drawMode = GL_TRIANGLES) {
        destroy();
        indexed = !indices.empty();
        mode = drawMode;
        vertexCount = (GLsizei)verts.size();
        indexCount = (GLsizei)indices.size();

        gl::GenVertexArrays(1, &vao);
        gl::BindVertexArray(vao);

        gl::GenBuffers(1, &vbo);
        gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
        gl::BufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.empty() ? nullptr : verts.data(), usage);

        if (indexed) {
            gl::GenBuffers(1, &ebo);
            gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
            gl::BufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(), usage);
        }

        setupAttribs();
        gl::BindVertexArray(0);
    }

    void initDynamic(size_t maxVerts, GLenum drawMode = GL_TRIANGLES) {
        destroy();
        indexed = false;
        mode = drawMode;
        gl::GenVertexArrays(1, &vao);
        gl::BindVertexArray(vao);
        gl::GenBuffers(1, &vbo);
        gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
        gl::BufferData(GL_ARRAY_BUFFER, maxVerts * sizeof(Vertex), nullptr, GL_STREAM_DRAW);
        setupAttribs();
        gl::BindVertexArray(0);
    }

    void updateDynamic(const std::vector<Vertex>& verts) {
        if (!vao || verts.empty()) { vertexCount = 0; return; }
        vertexCount = (GLsizei)verts.size();
        gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
        gl::BufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STREAM_DRAW);
    }

    void draw() const {
        if (!vao) return;
        gl::BindVertexArray(vao);
        if (indexed) {
            if (indexCount > 0) glDrawElements(mode, indexCount, GL_UNSIGNED_INT, nullptr);
        } else {
            if (vertexCount > 0) glDrawArrays(mode, 0, vertexCount);
        }
        gl::BindVertexArray(0);
    }

private:
    static void setupAttribs() {
        gl::EnableVertexAttribArray(0);
        gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
        gl::EnableVertexAttribArray(1);
        gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
        gl::EnableVertexAttribArray(2);
        gl::VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
        gl::EnableVertexAttribArray(3);
        gl::VertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));
    }
};

struct MeshBuilder {
    std::vector<Vertex> verts;
    std::vector<uint32_t> indices;

    void clear() { verts.clear(); indices.clear(); }

    void addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                 const Vec3& normal, const Vec4& col,
                 Vec2 ua = {0, 0}, Vec2 ub = {1, 0}, Vec2 uc = {1, 1}, Vec2 ud = {0, 1}) {
        uint32_t base = (uint32_t)verts.size();
        verts.push_back({a, normal, ua, col});
        verts.push_back({b, normal, ub, col});
        verts.push_back({c, normal, uc, col});
        verts.push_back({d, normal, ud, col});
        indices.push_back(base + 0); indices.push_back(base + 1); indices.push_back(base + 2);
        indices.push_back(base + 0); indices.push_back(base + 2); indices.push_back(base + 3);
    }

    void addQuadAuto(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                     const Vec4& col,
                     Vec2 ua = {0, 0}, Vec2 ub = {1, 0}, Vec2 uc = {1, 1}, Vec2 ud = {0, 1}) {
        Vec3 n = (b - a).cross(c - a).normalized();
        addQuad(a, b, c, d, n, col, ua, ub, uc, ud);
    }

    void addBox(const Vec3& center, const Vec3& halfSize, const Vec4& col,
                float uvScaleX = 1.0f, float uvScaleY = 1.0f) {
        Vec3 mn = center - halfSize;
        Vec3 mx = center + halfSize;
        // +Z (front)
        addQuad({mn.x, mn.y, mx.z}, {mx.x, mn.y, mx.z}, {mx.x, mx.y, mx.z}, {mn.x, mx.y, mx.z},
                {0, 0, 1}, col, {0, 0}, {uvScaleX, 0}, {uvScaleX, uvScaleY}, {0, uvScaleY});
        // -Z (back)
        addQuad({mx.x, mn.y, mn.z}, {mn.x, mn.y, mn.z}, {mn.x, mx.y, mn.z}, {mx.x, mx.y, mn.z},
                {0, 0, -1}, col, {0, 0}, {uvScaleX, 0}, {uvScaleX, uvScaleY}, {0, uvScaleY});
        // +X (right)
        addQuad({mx.x, mn.y, mx.z}, {mx.x, mn.y, mn.z}, {mx.x, mx.y, mn.z}, {mx.x, mx.y, mx.z},
                {1, 0, 0}, col, {0, 0}, {uvScaleX, 0}, {uvScaleX, uvScaleY}, {0, uvScaleY});
        // -X (left)
        addQuad({mn.x, mn.y, mn.z}, {mn.x, mn.y, mx.z}, {mn.x, mx.y, mx.z}, {mn.x, mx.y, mn.z},
                {-1, 0, 0}, col, {0, 0}, {uvScaleX, 0}, {uvScaleX, uvScaleY}, {0, uvScaleY});
        // +Y (top)
        addQuad({mn.x, mx.y, mx.z}, {mx.x, mx.y, mx.z}, {mx.x, mx.y, mn.z}, {mn.x, mx.y, mn.z},
                {0, 1, 0}, col, {0, 0}, {uvScaleX, 0}, {uvScaleX, uvScaleY}, {0, uvScaleY});
        // -Y (bottom)
        addQuad({mn.x, mn.y, mn.z}, {mx.x, mn.y, mn.z}, {mx.x, mn.y, mx.z}, {mn.x, mn.y, mx.z},
                {0, -1, 0}, col, {0, 0}, {uvScaleX, 0}, {uvScaleX, uvScaleY}, {0, uvScaleY});
    }

    // Tapered box for sleek car hulls, cabins, splitters, spoilers
    void addTrapezoid(const Vec3& b0, const Vec3& b1, const Vec3& b2, const Vec3& b3,
                      const Vec3& t0, const Vec3& t1, const Vec3& t2, const Vec3& t3,
                      const Vec4& col) {
        // bottom: b0(-x,-z), b1(+x,-z), b2(+x,+z), b3(-x,+z)
        // top:    t0(-x,-z), t1(+x,-z), t2(+x,+z), t3(-x,+z)
        addQuadAuto(b3, b2, t2, t3, col); // +Z
        addQuadAuto(b1, b0, t0, t1, col); // -Z
        addQuadAuto(b2, b1, t1, t2, col); // +X
        addQuadAuto(b0, b3, t3, t0, col); // -X
        addQuadAuto(t3, t2, t1, t0, col); // +Y
        addQuadAuto(b0, b1, b2, b3, col); // -Y
    }

    // Cylinder along X axis (perfect for car wheels) - outward CCW winding
    void addCylinderX(const Vec3& center, float radius, float width, int segs, const Vec4& sideCol, const Vec4& capCol) {
        float hx = width * 0.5f;
        uint32_t baseSide = (uint32_t)verts.size();
        for (int i = 0; i <= segs; ++i) {
            float a = (float(i) / segs) * TWO_PI;
            float cy = std::cos(a), cz = std::sin(a);
            Vec3 n = {0, cy, cz};
            verts.push_back({{center.x - hx, center.y + cy * radius, center.z + cz * radius}, n, {0, float(i) / segs}, sideCol});
            verts.push_back({{center.x + hx, center.y + cy * radius, center.z + cz * radius}, n, {1, float(i) / segs}, sideCol});
        }
        for (int i = 0; i < segs; ++i) {
            uint32_t b = baseSide + i * 2;
            // Outward normal is (0, cos, sin): (b1 - b0) = (+X), (b2 - b0) = (-sin, cos) -> cross = (0, -cos, -sin)!
            // So swap winding: (b, b+1, b+2) and (b+1, b+3, b+2)
            indices.push_back(b); indices.push_back(b + 1); indices.push_back(b + 2);
            indices.push_back(b + 1); indices.push_back(b + 3); indices.push_back(b + 2);
        }
        // Caps (outward CCW when viewed from outside)
        for (int side = -1; side <= 1; side += 2) {
            uint32_t cIdx = (uint32_t)verts.size();
            Vec3 n = {float(side), 0, 0};
            verts.push_back({{center.x + side * hx, center.y, center.z}, n, {0.5f, 0.5f}, capCol});
            for (int i = 0; i <= segs; ++i) {
                float a = (float(i) / segs) * TWO_PI;
                float cy = std::cos(a), cz = std::sin(a);
                verts.push_back({{center.x + side * hx, center.y + cy * radius, center.z + cz * radius},
                                 n, {0.5f + cy * 0.5f, 0.5f + cz * 0.5f}, capCol});
            }
            for (int i = 0; i < segs; ++i) {
                if (side > 0) {
                    indices.push_back(cIdx); indices.push_back(cIdx + 1 + i); indices.push_back(cIdx + 1 + i + 1);
                } else {
                    indices.push_back(cIdx); indices.push_back(cIdx + 1 + i + 1); indices.push_back(cIdx + 1 + i);
                }
            }
        }
    }

    // Cylinder along Y axis (for pillars, lamps, turntable)
    void addCylinderY(const Vec3& bottomCenter, float rBot, float rTop, float height, int segs, const Vec4& col) {
        uint32_t base = (uint32_t)verts.size();
        for (int i = 0; i <= segs; ++i) {
            float a = (float(i) / segs) * TWO_PI;
            float cx = std::cos(a), cz = std::sin(a);
            Vec3 n = Vec3{cx, 0, cz}.normalized();
            verts.push_back({{bottomCenter.x + cx * rBot, bottomCenter.y, bottomCenter.z + cz * rBot}, n, {float(i) / segs, 0}, col});
            verts.push_back({{bottomCenter.x + cx * rTop, bottomCenter.y + height, bottomCenter.z + cz * rTop}, n, {float(i) / segs, 1}, col});
        }
        for (int i = 0; i < segs; ++i) {
            uint32_t b = base + i * 2;
            indices.push_back(b); indices.push_back(b + 1); indices.push_back(b + 2);
            indices.push_back(b + 1); indices.push_back(b + 3); indices.push_back(b + 2);
        }
        // Top cap
        uint32_t tc = (uint32_t)verts.size();
        verts.push_back({{bottomCenter.x, bottomCenter.y + height, bottomCenter.z}, {0, 1, 0}, {0.5f, 0.5f}, col});
        for (int i = 0; i <= segs; ++i) {
            float a = (float(i) / segs) * TWO_PI;
            float cx = std::cos(a), cz = std::sin(a);
            verts.push_back({{bottomCenter.x + cx * rTop, bottomCenter.y + height, bottomCenter.z + cz * rTop},
                             {0, 1, 0}, {0.5f + cx * 0.5f, 0.5f + cz * 0.5f}, col});
        }
        for (int i = 0; i < segs; ++i) {
            indices.push_back(tc); indices.push_back(tc + 1 + i + 1); indices.push_back(tc + 1 + i);
        }
    }

    // Cone along +Z or -Z (exhaust flames, headlight cones)
    void addConeZ(const Vec3& apex, float zOffset, float radius, int segs, const Vec4& apexCol, const Vec4& baseCol) {
        uint32_t aIdx = (uint32_t)verts.size();
        verts.push_back({apex, {0, 0, zOffset > 0 ? -1.0f : 1.0f}, {0.5f, 0.0f}, apexCol});
        for (int i = 0; i <= segs; ++i) {
            float a = (float(i) / segs) * TWO_PI;
            float cx = std::cos(a), cy = std::sin(a);
            Vec3 n = Vec3{cx, cy, zOffset > 0 ? -0.3f : 0.3f}.normalized();
            verts.push_back({{apex.x + cx * radius, apex.y + cy * radius, apex.z + zOffset}, n, {float(i) / segs, 1.0f}, baseCol});
        }
        for (int i = 0; i < segs; ++i) {
            indices.push_back(aIdx);
            indices.push_back(aIdx + 1 + i);
            indices.push_back(aIdx + 1 + i + 1);
        }
    }

    void toMesh(Mesh& m, GLenum usage = GL_STATIC_DRAW) const {
        m.upload(verts, indices, usage, GL_TRIANGLES);
    }
};

} // namespace au
