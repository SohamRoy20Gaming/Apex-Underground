#pragma once
#include "gl_loader.hpp"
#include "shader.hpp"
#include "mesh.hpp"
#include "textures.hpp"
#include "track.hpp"
#include "car.hpp"
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

namespace au {

struct Particle {
    Vec3 pos;
    Vec3 vel;
    Vec4 color;
    float size = 0.5f;
    float life = 0.0f;
    float maxLife = 1.0f;
    float growth = 0.0f;
    int kind = 0; // 0=smoke, 1=glow/flame, 2=spark
};

struct SkidQuad {
    Vec3 a, b, c, d;
    float alpha = 0.5f;
};

class Renderer {
public:
    int width = 1280;
    int height = 720;
    TextureLibrary tex;

    // Shaders
    Shader sceneShader;
    Shader emissiveShader;
    Shader skyShader;
    Shader particleShader;
    Shader brightShader;
    Shader blurShader;
    Shader compositeShader;

    // HDR + Bloom FBOs
    GLuint hdrFbo = 0, hdrTex = 0, hdrDepth = 0;
    GLuint bloomFbo[2]{0, 0}, bloomTex[2]{0, 0};
    int bloomW = 0, bloomH = 0;

    // Shared helper meshes
    Mesh screenQuad;
    Mesh tireMesh;
    Mesh underglowQuad;
    Mesh headlightCone;
    Mesh flameMesh;
    Mesh garageFloorMesh;
    Mesh garageWallsMesh;
    Mesh garageLightsMesh;
    Mesh dynamicParticles;
    Mesh dynamicSkids;
    Mesh dynamicRain;

    std::vector<Particle> particles;
    std::vector<SkidQuad> skids;
    std::vector<Vec3> rainDrops;
    Rng rng{424242u};

    // Runtime graphics settings
    float bloomScale = 1.0f;         // 0.0=Off, 0.45=Low, 1.0=High
    bool motionBlurEnabled = true;

    bool init(int w, int h, std::string* err = nullptr) {
        width = w; height = h;
        tex.initAll();
        if (!compileShaders(err)) return false;
        buildHelperMeshes();
        resize(w, h);
        initRain();
        dynamicParticles.initDynamic(2400 * 6, GL_TRIANGLES);
        dynamicSkids.initDynamic(1200 * 6, GL_TRIANGLES);
        dynamicRain.initDynamic(900 * 2, GL_LINES);
        particles.reserve(1024);
        skids.reserve(1024);
        return true;
    }

    void shutdown() {
        destroyFBOs();
    }

    void resize(int w, int h) {
        width = std::max(64, w);
        height = std::max(64, h);
        destroyFBOs();

        // Main HDR scene framebuffer (fallback to RGBA8 if RGBA16F unavailable)
        gl::GenFramebuffers(1, &hdrFbo);
        gl::BindFramebuffer(GL_FRAMEBUFFER, hdrFbo);

        glGenTextures(1, &hdrTex);
        glBindTexture(GL_TEXTURE_2D, hdrTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdrTex, 0);

        gl::GenRenderbuffers(1, &hdrDepth);
        gl::BindRenderbuffer(GL_RENDERBUFFER, hdrDepth);
        gl::RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
        gl::FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, hdrDepth);

        if (gl::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            glBindTexture(GL_TEXTURE_2D, hdrTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        }

        // Half-res ping-pong Gaussian bloom FBOs
        bloomW = std::max(32, width / 2);
        bloomH = std::max(32, height / 2);
        gl::GenFramebuffers(2, bloomFbo);
        glGenTextures(2, bloomTex);
        for (int i = 0; i < 2; ++i) {
            gl::BindFramebuffer(GL_FRAMEBUFFER, bloomFbo[i]);
            glBindTexture(GL_TEXTURE_2D, bloomTex[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bloomW, bloomH, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomTex[i], 0);
            if (gl::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, bloomW, bloomH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            }
        }
        gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void clearEffects() {
        particles.clear();
        skids.clear();
    }

    void spawnParticle(const Vec3& pos, const Vec3& vel, const Vec4& col,
                       float size, float life, float growth, int kind) {
        if (particles.size() >= 1800) return;
        particles.push_back({pos, vel, col, size, life, life, growth, kind});
    }

    void spawnSparks(const Vec3& pos, const Vec3& dir, int count) {
        for (int i = 0; i < count; ++i) {
            Vec3 v = dir * rng.range(4.0f, 12.0f) +
                     Vec3{rng.range(-5, 5), rng.range(2.5f, 8.5f), rng.range(-5, 5)};
            Vec4 col{rng.range(1.6f, 2.8f), rng.range(0.8f, 1.8f), rng.range(0.15f, 0.45f), 1.0f};
            spawnParticle(pos, v, col, rng.range(0.14f, 0.28f), rng.range(0.20f, 0.50f), -0.1f, 2);
        }
    }

    void addSkid(const Vec3& p0, const Vec3& p1, const Vec3& rightVec, float widthW = 0.24f) {
        if (skids.size() > 900) skids.erase(skids.begin(), skids.begin() + 120);
        Vec3 off = rightVec * (widthW * 0.5f);
        Vec3 lift{0, 0.032f, 0};
        skids.push_back({p0 - off + lift, p0 + off + lift, p1 + off + lift, p1 - off + lift, 0.55f});
    }

    void updateEffects(float dt, const Vec3& camPos, const Vec3& camFwd, bool rainEnabled) {
        for (size_t i = 0; i < particles.size();) {
            auto& p = particles[i];
            p.life -= dt;
            if (p.life <= 0.0f) {
                particles[i] = particles.back();
                particles.pop_back();
                continue;
            }
            p.pos += p.vel * dt;
            p.size = std::max(0.02f, p.size + p.growth * dt);
            if (p.kind == 0) { p.vel *= (1.0f - dt * 1.4f); p.vel.y += dt * 0.6f; }
            if (p.kind == 2) { p.vel.y -= 18.0f * dt; if (p.pos.y < 0.05f) { p.vel.y = std::abs(p.vel.y) * 0.35f; } }
            ++i;
        }

        if (rainEnabled) {
            for (auto& d : rainDrops) {
                d.y -= 34.0f * dt;
                d.x -= 2.2f * dt;
                if (d.y < camPos.y - 6.0f || (d - camPos).lenSq() > 55.0f * 55.0f) {
                    Vec3 c = camPos + camFwd * 16.0f;
                    d = {c.x + rng.range(-26, 26), camPos.y + rng.range(8, 28), c.z + rng.range(-26, 26)};
                }
            }
        }
    }

    void beginScenePass() {
        gl::BindFramebuffer(GL_FRAMEBUFFER, hdrFbo);
        glViewport(0, 0, width, height);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glDisable(GL_BLEND);
        glClearColor(0.02f, 0.025f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void endSceneAndBloom(float time, float nosIntensity, float speedNorm, float exposure = 1.05f) {
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);

        // 1. Bright-pass downsample
        gl::BindFramebuffer(GL_FRAMEBUFFER, bloomFbo[0]);
        glViewport(0, 0, bloomW, bloomH);
        brightShader.use();
        gl::ActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, hdrTex);
        brightShader.setInt("uTex", 0);
        brightShader.setFloat("uThreshold", 0.85f);
        screenQuad.draw();

        // 2. Separable Gaussian blur ping-pong (6 passes total = lush neon bloom!)
        blurShader.use();
        blurShader.setInt("uTex", 0);
        bool horizontal = true;
        for (int i = 0; i < 6; ++i) {
            int dst = horizontal ? 1 : 0;
            int src = horizontal ? 0 : 1;
            gl::BindFramebuffer(GL_FRAMEBUFFER, bloomFbo[dst]);
            glBindTexture(GL_TEXTURE_2D, bloomTex[src]);
            blurShader.setVec2("uDir", horizontal ? 1.0f / bloomW : 0.0f, horizontal ? 0.0f : 1.0f / bloomH);
            screenQuad.draw();
            horizontal = !horizontal;
        }

        // 3. Final ACES tone map + bloom composite + speed vignette + NOS radial kick
        gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        compositeShader.use();
        gl::ActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, hdrTex);
        gl::ActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, bloomTex[0]);
        compositeShader.setInt("uScene", 0);
        compositeShader.setInt("uBloom", 1);
        compositeShader.setFloat("uExposure", exposure);
        compositeShader.setFloat("uBloomStrength", (0.62f + nosIntensity * 0.25f) * bloomScale);
        compositeShader.setFloat("uNos", nosIntensity);
        compositeShader.setFloat("uSpeed", motionBlurEnabled ? speedNorm : 0.0f);
        compositeShader.setFloat("uTime", time);
        screenQuad.draw();
    }

    void renderRaceScene(const Track& track, const std::vector<CarState>& cars,
                         const Mat4& view, const Mat4& proj, const Vec3& camPos,
                         const Vec3& camFwd, float time, bool rainEnabled) {
        Mat4 vp = proj * view;

        // 1. Sky dome
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        skyShader.use();
        Mat4 viewNoTrans = view;
        viewNoTrans.m[12] = viewNoTrans.m[13] = viewNoTrans.m[14] = 0.0f;
        skyShader.setMat4("uVP", proj * viewNoTrans);
        skyShader.setVec3("uSkyTop", track.theme.skyTop);
        skyShader.setVec3("uSkyHorizon", track.theme.skyHorizon);
        skyShader.setVec3("uAccent", track.theme.neonAccent);
        skyShader.setFloat("uTime", time);
        screenQuad.draw();
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);

        // Gather up to 16 nearest dynamic point lights (cars underglow + track streetlamps)
        static constexpr int MAX_LIGHTS = 16;
        Vec4 lightPosRad[MAX_LIGHTS]{};
        Vec4 lightColInt[MAX_LIGHTS]{};
        int numLights = 0;

        // Car neon underglow & headlight throw lights first (most visually impactful!)
        for (const auto& c : cars) {
            if (c.eliminated) continue;
            if (numLights >= MAX_LIGHTS) break;
            Vec3 nc = getNeonPalette()[c.custom.neonIdx % (int)getNeonPalette().size()];
            if (nc.lenSq() > 0.01f) {
                lightPosRad[numLights] = {c.pos + Vec3{0, 0.35f, 0}, 9.5f};
                lightColInt[numLights] = {nc * 1.45f, 1.0f};
                numLights++;
            }
            if (numLights < MAX_LIGHTS) {
                Vec3 hPos = c.pos + c.forward() * 5.8f + Vec3{0, 0.8f, 0};
                lightPosRad[numLights] = {hPos, 17.0f};
                lightColInt[numLights] = {{0.85f, 0.92f, 1.0f}, c.isPlayer ? 1.55f : 0.85f};
                numLights++;
            }
        }
        // Nearest streetlamps
        std::vector<std::pair<float, int>> lampSort;
        lampSort.reserve(track.lights.size());
        for (int i = 0; i < (int)track.lights.size(); ++i) {
            float d2 = (track.lights[i].pos - camPos).lenSq();
            if (d2 < 140.0f * 140.0f) lampSort.push_back({d2, i});
        }
        std::sort(lampSort.begin(), lampSort.end());
        for (const auto& p : lampSort) {
            if (numLights >= MAX_LIGHTS) break;
            const auto& tl = track.lights[p.second];
            lightPosRad[numLights] = {tl.pos, tl.radius};
            lightColInt[numLights] = {tl.color, 1.85f};
            numLights++;
        }

        // Common lit shader uniforms
        sceneShader.use();
        sceneShader.setMat4("uVP", vp);
        sceneShader.setMat4("uModel", Mat4::identity());
        sceneShader.setVec3("uCamPos", camPos);
        sceneShader.setVec3("uFogColor", track.theme.fogColor);
        sceneShader.setFloat("uFogDensity", track.theme.fogDensity);
        sceneShader.setInt("uNumLights", numLights);
        sceneShader.setVec4Array("uLightPosRad", lightPosRad, MAX_LIGHTS);
        sceneShader.setVec4Array("uLightColInt", lightColInt, MAX_LIGHTS);
        sceneShader.setFloat("uTime", time);
        sceneShader.setInt("uTex", 0);

        // 2. Wet asphalt road (mode 1 = wet puddle reflections & ripples!)
        sceneShader.setInt("uMode", 1);
        sceneShader.setFloat("uUseTex", 1.0f);
        sceneShader.setFloat("uSpecular", 1.35f);
        sceneShader.setFloat("uEmissiveScale", 0.0f);
        tex.asphalt.bind(0);
        track.roadMesh.draw();

        // Start/finish checkered line
        sceneShader.setInt("uMode", 0);
        sceneShader.setFloat("uSpecular", 0.55f);
        tex.checkerLine.bind(0);
        track.startLineMesh.draw();

        // Curbs & highway deck
        sceneShader.setFloat("uUseTex", 0.0f);
        sceneShader.setFloat("uSpecular", 0.25f);
        track.curbMesh.draw();

        // Concrete barriers with emissive chevron hazard band (double-sided for guaranteed solidity!)
        sceneShader.setFloat("uUseTex", 1.0f);
        sceneShader.setFloat("uEmissiveScale", 0.85f);
        sceneShader.setFloat("uSpecular", 0.35f);
        tex.concreteBarrier.bind(0);
        glDisable(GL_CULL_FACE);
        track.barrierMesh.draw();
        glEnable(GL_CULL_FACE);

        // Skyscrapers with emissive glowing windows (mode 2 = alpha is emissive mask!)
        sceneShader.setInt("uMode", 2);
        sceneShader.setFloat("uEmissiveScale", 1.35f);
        sceneShader.setFloat("uSpecular", 0.20f);
        tex.buildingWindows.bind(0);
        track.buildingMesh.draw();

        // Lamp poles & gantry steel
        sceneShader.setInt("uMode", 0);
        sceneShader.setFloat("uUseTex", 0.0f);
        sceneShader.setFloat("uEmissiveScale", 0.0f);
        sceneShader.setFloat("uSpecular", 0.45f);
        track.propMesh.draw();

        // Emissive track neon lights & corner chevrons (match fog density so rooftop crowns stay attached!)
        emissiveShader.use();
        emissiveShader.setMat4("uVP", vp);
        emissiveShader.setMat4("uModel", Mat4::identity());
        emissiveShader.setVec3("uFogColor", track.theme.fogColor);
        emissiveShader.setFloat("uFogDensity", track.theme.fogDensity * 1.0f);
        emissiveShader.setFloat("uUseTex", 0.0f);
        emissiveShader.setVec4("uTint", {1, 1, 1, 1});
        track.emissiveMesh.draw();

        // Glowing neon billboards
        emissiveShader.setFloat("uUseTex", 1.0f);
        emissiveShader.setInt("uTex", 0);
        emissiveShader.setVec4("uTint", {1.35f, 1.35f, 1.35f, 1.0f});
        glDisable(GL_CULL_FACE);
        for (const auto& bb : track.billboards) {
            if ((Vec3{bb.model.m[12], bb.model.m[13], bb.model.m[14]} - camPos).lenSq() > 380.0f * 380.0f) continue;
            tex.billboards[bb.texIndex % 4].bind(0);
            emissiveShader.setMat4("uModel", bb.model);
            track.billboardQuad.draw();
        }
        glEnable(GL_CULL_FACE);

        // Tire skid marks on wet asphalt
        if (!skids.empty()) {
            std::vector<Vertex> sv;
            sv.reserve(skids.size() * 6);
            for (const auto& sq : skids) {
                Vec4 col{0.03f, 0.03f, 0.04f, sq.alpha};
                sv.push_back({sq.a, {0, 1, 0}, {0, 0}, col});
                sv.push_back({sq.b, {0, 1, 0}, {1, 0}, col});
                sv.push_back({sq.c, {0, 1, 0}, {1, 1}, col});
                sv.push_back({sq.a, {0, 1, 0}, {0, 0}, col});
                sv.push_back({sq.c, {0, 1, 0}, {1, 1}, col});
                sv.push_back({sq.d, {0, 1, 0}, {0, 1}, col});
            }
            dynamicSkids.updateDynamic(sv);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            emissiveShader.use();
            emissiveShader.setMat4("uVP", vp);
            emissiveShader.setMat4("uModel", Mat4::identity());
            emissiveShader.setFloat("uUseTex", 0.0f);
            emissiveShader.setVec4("uTint", {1, 1, 1, 1});
            dynamicSkids.draw();
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }

        // 3. Cars!
        for (const auto& c : cars) {
            if (c.eliminated) continue;
            renderCar(c, vp, camPos, track.theme.fogColor, track.theme.fogDensity, time);
        }

        // 4. Particles (drift smoke, sparks, NOS embers) & Rain streaks
        renderParticles(vp, camPos, camFwd, rainEnabled, time);
    }

    void renderCar(const CarState& c, const Mat4& vp, const Vec3& camPos,
                   const Vec3& fogCol, float fogDensity, float time) {
        const auto& sp = getCarSpecs()[c.specIdx % (int)getCarSpecs().size()];
        Mat4 model = Mat4::translate(c.pos) *
                     Mat4::rotateY(c.yaw) *
                     Mat4::rotateX(c.pitch) *
                     Mat4::rotateZ(c.roll);

        sceneShader.use();
        sceneShader.setMat4("uVP", vp);
        sceneShader.setVec3("uCamPos", camPos);
        sceneShader.setVec3("uFogColor", fogCol);
        sceneShader.setFloat("uFogDensity", fogDensity);
        sceneShader.setFloat("uUseTex", 0.0f);
        sceneShader.setFloat("uEmissiveScale", 0.0f);

        // Painted body with metallic clear-coat Fresnel highlight! (mode 3)
        sceneShader.setMat4("uModel", model);
        sceneShader.setInt("uMode", 3);
        sceneShader.setFloat("uSpecular", 2.2f);
        c.meshes.body.draw();

        // Vinyl liveries
        sceneShader.setInt("uMode", 0);
        sceneShader.setFloat("uSpecular", 1.1f);
        c.meshes.vinyl.draw();

        // Dark trim / carbon / diffuser
        sceneShader.setFloat("uSpecular", 0.45f);
        c.meshes.darkTrim.draw();

        // Reflective tinted glass windows
        sceneShader.setInt("uMode", 3);
        sceneShader.setFloat("uSpecular", 3.0f);
        c.meshes.glass.draw();

        // 4 spinning/steering wheels (flush inside wheel arches!)
        float hw = sp.width * 0.5f + (c.custom.bodyKit ? 0.11f : 0.02f);
        float zF = sp.length * 0.30f;
        float zR = -sp.length * 0.31f;
        Vec3 wheelOffsets[4] = {
            {-hw, 0.34f, zF}, {hw, 0.34f, zF},
            {-hw, 0.34f, zR}, {hw, 0.34f, zR}
        };
        sceneShader.setInt("uMode", 0);
        for (int w = 0; w < 4; ++w) {
            float st = (w < 2) ? c.steerAngle : 0.0f;
            Mat4 wm = model * Mat4::translate(wheelOffsets[w]) * Mat4::rotateY(st) * Mat4::rotateX(c.wheelSpin);
            sceneShader.setMat4("uModel", wm);
            sceneShader.setFloat("uSpecular", 0.25f);
            tireMesh.draw();
            sceneShader.setFloat("uSpecular", 1.8f);
            c.meshes.rims.draw();
        }

        // Emissive headlights & taillights (brake flares red!)
        emissiveShader.use();
        emissiveShader.setMat4("uVP", vp);
        emissiveShader.setMat4("uModel", model);
        emissiveShader.setVec3("uFogColor", fogCol);
        emissiveShader.setFloat("uFogDensity", fogDensity * 0.5f);
        emissiveShader.setFloat("uUseTex", 0.0f);
        emissiveShader.setVec4("uTint", {1.25f, 1.3f, 1.55f, 1.0f});
        c.meshes.headlights.draw();

        float brakeBoost = 1.0f + c.brake * 2.1f;
        emissiveShader.setVec4("uTint", {brakeBoost, 0.8f, 0.85f, 1.0f});
        c.meshes.taillights.draw();

        // Additive glow layers: Neon Underglow + Headlight Volumetric Cones + NOS Flames!
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);

        // Neon underglow halo projected onto wet road
        Vec3 nc = getNeonPalette()[c.custom.neonIdx % (int)getNeonPalette().size()];
        if (nc.lenSq() > 0.01f) {
            emissiveShader.setFloat("uUseTex", 1.0f);
            tex.softGlow.bind(0);
            float pulse = 0.92f + 0.08f * std::sin(time * 3.5f + c.id);
            Mat4 nm = Mat4::translate(c.pos + Vec3{0, 0.055f, 0}) * Mat4::rotateY(c.yaw) *
                      Mat4::scale({sp.width * 2.45f, 1.0f, sp.length * 1.65f});
            emissiveShader.setMat4("uModel", nm);
            emissiveShader.setVec4("uTint", {nc.x * 2.25f * pulse, nc.y * 2.25f * pulse, nc.z * 2.25f * pulse, 0.88f});
            underglowQuad.draw();
        }

        // Headlight beams projected ahead on road
        emissiveShader.setFloat("uUseTex", 0.0f);
        for (int s = -1; s <= 1; s += 2) {
            Mat4 hm = model * Mat4::translate({s * (hw - 0.34f), 0.44f, sp.length * 0.5f + 0.1f});
            emissiveShader.setMat4("uModel", hm);
            emissiveShader.setVec4("uTint", {0.72f, 0.85f, 1.0f, 0.14f});
            headlightCone.draw();
        }

        // NOS / gear-shift backfire exhaust flames!
        if (c.nosActive || c.backfireTimer > 0.0f) {
            float flicker = 0.8f + 0.45f * std::sin(time * 68.0f + c.id * 4.0f);
            float fLen = c.nosActive ? (1.45f * flicker) : (0.95f * (c.backfireTimer / 0.16f));
            Vec4 flameCol = c.nosActive
                ? Vec4{0.25f, 1.35f, 3.0f, 0.90f}
                : Vec4{3.2f, 1.25f, 0.25f, 0.92f};
            for (int s = -1; s <= 1; s += 2) {
                Mat4 fm = model * Mat4::translate({s * 0.52f, 0.22f, -sp.length * 0.5f - 0.08f}) *
                          Mat4::scale({1.0f, 1.0f, fLen});
                emissiveShader.setMat4("uModel", fm);
                emissiveShader.setVec4("uTint", flameCol);
                flameMesh.draw();
            }
        }

        glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // Dedicated underground neon garage turntable scene!
    void renderGarageScene(CarState& playerCar, float turntableAngle, float time,
                           const Mat4& view, const Mat4& proj, const Vec3& camPos) {
        Mat4 vp = proj * view;

        // Dark moody backdrop
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        skyShader.use();
        Mat4 viewNoT = view;
        viewNoT.m[12] = viewNoT.m[13] = viewNoT.m[14] = 0;
        skyShader.setMat4("uVP", proj * viewNoT);
        skyShader.setVec3("uSkyTop", {0.015f, 0.02f, 0.04f});
        skyShader.setVec3("uSkyHorizon", {0.05f, 0.06f, 0.12f});
        skyShader.setVec3("uAccent", getNeonPalette()[playerCar.custom.neonIdx % (int)getNeonPalette().size()]);
        skyShader.setFloat("uTime", time);
        screenQuad.draw();
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);

        Vec3 neon = getNeonPalette()[playerCar.custom.neonIdx % (int)getNeonPalette().size()];
        if (neon.lenSq() < 0.05f) neon = {0.0f, 0.85f, 1.0f};

        static constexpr int MAX_LIGHTS = 16;
        Vec4 lightPosRad[MAX_LIGHTS]{};
        Vec4 lightColInt[MAX_LIGHTS]{};
        lightPosRad[0] = {{0, 5.2f, 0}, 20.0f};     lightColInt[0] = {{1.0f, 0.96f, 0.92f}, 2.4f};
        lightPosRad[1] = {{5.8f, 3.0f, 4.5f}, 18.0f}; lightColInt[1] = {{0.12f, 0.82f, 1.0f}, 2.1f};
        lightPosRad[2] = {{-5.8f, 3.0f, -4.0f}, 18.0f}; lightColInt[2] = {{1.0f, 0.18f, 0.65f}, 1.9f};
        lightPosRad[3] = {{0, 0.4f, 0}, 10.0f};     lightColInt[3] = {neon * 1.6f, 1.3f};

        sceneShader.use();
        sceneShader.setMat4("uVP", vp);
        sceneShader.setMat4("uModel", Mat4::identity());
        sceneShader.setVec3("uCamPos", camPos);
        sceneShader.setVec3("uFogColor", {0.02f, 0.025f, 0.05f});
        sceneShader.setFloat("uFogDensity", 0.022f);
        sceneShader.setInt("uNumLights", 4);
        sceneShader.setVec4Array("uLightPosRad", lightPosRad, MAX_LIGHTS);
        sceneShader.setVec4Array("uLightColInt", lightColInt, MAX_LIGHTS);
        sceneShader.setFloat("uTime", time);
        sceneShader.setInt("uTex", 0);

        // Wet polished concrete garage floor
        sceneShader.setInt("uMode", 1);
        sceneShader.setFloat("uUseTex", 1.0f);
        sceneShader.setFloat("uSpecular", 1.6f);
        sceneShader.setFloat("uEmissiveScale", 0.0f);
        tex.garageFloor.bind(0);
        garageFloorMesh.draw();

        // Walls & turntable ring
        sceneShader.setInt("uMode", 0);
        sceneShader.setFloat("uUseTex", 0.0f);
        sceneShader.setFloat("uSpecular", 0.5f);
        garageWallsMesh.draw();

        // Glowing overhead LED tubes
        emissiveShader.use();
        emissiveShader.setMat4("uVP", vp);
        emissiveShader.setMat4("uModel", Mat4::identity());
        emissiveShader.setFloat("uUseTex", 0.0f);
        emissiveShader.setVec3("uFogColor", {0.02f, 0.025f, 0.05f});
        emissiveShader.setFloat("uFogDensity", 0.01f);
        emissiveShader.setVec4("uTint", {1.2f, 1.2f, 1.2f, 1.0f});
        garageLightsMesh.draw();

        // Player car rotating on turntable!
        Vec3 savedPos = playerCar.pos;
        float savedYaw = playerCar.yaw, savedPitch = playerCar.pitch, savedRoll = playerCar.roll;
        float savedSteer = playerCar.steerAngle, savedBrake = playerCar.brake, savedBackfire = playerCar.backfireTimer;
        bool savedNos = playerCar.nosActive;

        playerCar.pos = {0, 0.04f, 0};
        playerCar.yaw = turntableAngle;
        playerCar.pitch = 0.0f;
        playerCar.roll = 0.0f;
        playerCar.steerAngle = 0.28f;
        playerCar.brake = 0.25f;
        playerCar.nosActive = false;
        playerCar.backfireTimer = 0.0f;
        renderCar(playerCar, vp, camPos, {0.02f, 0.025f, 0.05f}, 0.015f, time);

        playerCar.pos = savedPos;
        playerCar.yaw = savedYaw;
        playerCar.pitch = savedPitch;
        playerCar.roll = savedRoll;
        playerCar.steerAngle = savedSteer;
        playerCar.brake = savedBrake;
        playerCar.nosActive = savedNos;
        playerCar.backfireTimer = savedBackfire;
    }

private:
    void destroyFBOs() {
        if (hdrFbo) { gl::DeleteFramebuffers(1, &hdrFbo); hdrFbo = 0; }
        if (hdrTex) { glDeleteTextures(1, &hdrTex); hdrTex = 0; }
        if (hdrDepth) { gl::DeleteRenderbuffers(1, &hdrDepth); hdrDepth = 0; }
        for (int i = 0; i < 2; ++i) {
            if (bloomFbo[i]) { gl::DeleteFramebuffers(1, &bloomFbo[i]); bloomFbo[i] = 0; }
            if (bloomTex[i]) { glDeleteTextures(1, &bloomTex[i]); bloomTex[i] = 0; }
        }
    }

    void initRain() {
        rainDrops.resize(420);
        for (auto& d : rainDrops) {
            d = {rng.range(-26, 26), rng.range(0, 26), rng.range(-26, 26)};
        }
    }

    void renderParticles(const Mat4& vp, const Vec3& camPos, const Vec3& camFwd, bool rainEnabled, float time) {
        Vec3 camRight = camFwd.cross({0, 1, 0}).normalized();
        Vec3 camUp = camRight.cross(camFwd).normalized();

        // Smoke puffs (alpha blended)
        std::vector<Vertex> smokeVerts, glowVerts;
        for (const auto& p : particles) {
            float t = clampf(p.life / p.maxLife, 0.0f, 1.0f);
            float hs = p.size * 0.5f;
            Vec3 a = p.pos - camRight * hs - camUp * hs;
            Vec3 b = p.pos + camRight * hs - camUp * hs;
            Vec3 c = p.pos + camRight * hs + camUp * hs;
            Vec3 d = p.pos - camRight * hs + camUp * hs;
            Vec4 col = p.color;
            col.w *= t;
            auto& dst = (p.kind == 0) ? smokeVerts : glowVerts;
            dst.push_back({a, {0, 1, 0}, {0, 0}, col});
            dst.push_back({b, {0, 1, 0}, {1, 0}, col});
            dst.push_back({c, {0, 1, 0}, {1, 1}, col});
            dst.push_back({a, {0, 1, 0}, {0, 0}, col});
            dst.push_back({c, {0, 1, 0}, {1, 1}, col});
            dst.push_back({d, {0, 1, 0}, {0, 1}, col});
        }

        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);

        particleShader.use();
        particleShader.setMat4("uVP", vp);
        particleShader.setInt("uTex", 0);

        if (!smokeVerts.empty()) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            tex.smokePuff.bind(0);
            dynamicParticles.updateDynamic(smokeVerts);
            dynamicParticles.draw();
        }
        if (!glowVerts.empty()) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            tex.softGlow.bind(0);
            dynamicParticles.updateDynamic(glowVerts);
            dynamicParticles.draw();
        }

        // Rain streaks!
        if (rainEnabled) {
            std::vector<Vertex> rv;
            rv.reserve(rainDrops.size() * 2);
            Vec4 rc{0.58f, 0.72f, 0.95f, 0.28f};
            for (const auto& d : rainDrops) {
                rv.push_back({d, {0, 1, 0}, {0, 0}, rc});
                rv.push_back({d + Vec3{0.08f, 1.35f, 0.0f}, {0, 1, 0}, {0, 1}, {rc.x, rc.y, rc.z, 0.0f}});
            }
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            emissiveShader.use();
            emissiveShader.setMat4("uVP", vp);
            emissiveShader.setMat4("uModel", Mat4::identity());
            emissiveShader.setFloat("uUseTex", 0.0f);
            emissiveShader.setFloat("uFogDensity", 0.01f);
            emissiveShader.setVec4("uTint", {1, 1, 1, 1});
            dynamicRain.updateDynamic(rv);
            dynamicRain.draw();
        }

        glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        (void)camPos; (void)time;
    }

    void buildHelperMeshes() {
        // Fullscreen quad
        MeshBuilder sq;
        sq.addQuad({-1, -1, 0}, {1, -1, 0}, {1, 1, 0}, {-1, 1, 0}, {0, 0, 1}, {1, 1, 1, 1});
        sq.toMesh(screenQuad);

        // Tire rubber cylinder
        MeshBuilder tm;
        tm.addCylinderX({0, 0, 0}, 0.34f, 0.28f, 16, {0.06f, 0.06f, 0.07f, 1.0f}, {0.08f, 0.08f, 0.09f, 1.0f});
        tm.toMesh(tireMesh);

        // Flat underglow quad
        MeshBuilder ug;
        ug.addQuad({-0.5f, 0, -0.5f}, {0.5f, 0, -0.5f}, {0.5f, 0, 0.5f}, {-0.5f, 0, 0.5f}, {0, 1, 0}, {1, 1, 1, 1});
        ug.toMesh(underglowQuad);

        // Soft headlight volumetric beam quad
        MeshBuilder hl;
        hl.addQuad({-0.24f, -0.05f, 0}, {0.24f, -0.05f, 0}, {2.6f, -0.34f, 14.0f}, {-2.6f, -0.34f, 14.0f},
                   {0, 1, 0}, {1, 1, 1, 1});
        hl.addQuad({-0.18f, 0.0f, 0}, {0.18f, 0.0f, 0}, {1.8f, 0.1f, 12.0f}, {-1.8f, 0.1f, 12.0f},
                   {0, 1, 0}, {0.9f, 0.95f, 1.0f, 0.7f});
        hl.toMesh(headlightCone);

        // Exhaust NOS flame cone
        MeshBuilder fm;
        fm.addConeZ({0, 0, -1.0f}, 1.0f, 0.11f, 10, {0.8f, 1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f});
        fm.toMesh(flameMesh);

        // Underground Garage Bay geometry
        MeshBuilder gf, gw, glb;
        gf.addQuad({-18, 0, -18}, {18, 0, -18}, {18, 0, 18}, {-18, 0, 18}, {0, 1, 0}, {1, 1, 1, 1}, {0, 0}, {6, 0}, {6, 6}, {0, 6});
        // Circular raised turntable pad
        gf.addCylinderY({0, 0, 0}, 3.65f, 3.55f, 0.06f, 36, {0.22f, 0.24f, 0.28f, 1.0f});
        gf.toMesh(garageFloorMesh);

        // Industrial back & side walls + concrete pillars
        gw.addBox({0, 4.5f, -13.0f}, {16.0f, 4.5f, 0.5f}, {0.10f, 0.11f, 0.14f, 1.0f});
        gw.addBox({-13.0f, 4.5f, 0}, {0.5f, 4.5f, 16.0f}, {0.09f, 0.10f, 0.13f, 1.0f});
        gw.addBox({13.0f, 4.5f, 0}, {0.5f, 4.5f, 16.0f}, {0.09f, 0.10f, 0.13f, 1.0f});
        for (int s = -1; s <= 1; s += 2) {
            gw.addBox({s * 6.5f, 4.0f, -6.5f}, {0.42f, 4.0f, 0.42f}, {0.16f, 0.17f, 0.21f, 1.0f});
            gw.addBox({s * 6.5f, 4.0f,  5.5f}, {0.42f, 4.0f, 0.42f}, {0.16f, 0.17f, 0.21f, 1.0f});
        }
        gw.addBox({0, 7.2f, 0}, {14.0f, 0.35f, 14.0f}, {0.06f, 0.07f, 0.09f, 1.0f});
        gw.toMesh(garageWallsMesh);

        // Overhead neon light tubes & turntable rim LEDs
        for (int i = -1; i <= 1; ++i) {
            Vec4 lc = (i == 0) ? Vec4{2.2f, 2.3f, 2.6f, 1.0f} : (i < 0 ? Vec4{2.4f, 0.25f, 1.5f, 1.0f} : Vec4{0.15f, 2.1f, 2.6f, 1.0f});
            glb.addBox({i * 3.4f, 6.75f, 0}, {0.16f, 0.08f, 4.2f}, lc);
        }
        // Horizontal neon accent strips on back wall
        glb.addBox({0, 3.6f, -12.4f}, {10.5f, 0.09f, 0.08f}, {0.15f, 2.2f, 2.8f, 1.0f});
        glb.addBox({0, 1.2f, -12.4f}, {10.5f, 0.07f, 0.08f}, {2.6f, 0.22f, 1.5f, 1.0f});
        // Turntable LED ring segments
        for (int i = 0; i < 36; ++i) {
            float a0 = (float(i) / 36.0f) * TWO_PI;
            float cx = std::cos(a0) * 3.65f, cz = std::sin(a0) * 3.65f;
            glb.addBox({cx, 0.065f, cz}, {0.18f, 0.03f, 0.18f}, {0.15f, 1.9f, 2.4f, 1.0f});
        }
        glb.toMesh(garageLightsMesh);
    }

    bool compileShaders(std::string* err) {
        const char* sceneVS = R"GLSL(
            #version 330 core
            layout(location=0) in vec3 aPos;
            layout(location=1) in vec3 aNormal;
            layout(location=2) in vec2 aUV;
            layout(location=3) in vec4 aColor;
            uniform mat4 uVP;
            uniform mat4 uModel;
            out vec3 vWorldPos;
            out vec3 vNormal;
            out vec2 vUV;
            out vec4 vColor;
            void main() {
                vec4 wp = uModel * vec4(aPos, 1.0);
                vWorldPos = wp.xyz;
                vNormal = normalize(mat3(uModel) * aNormal);
                vUV = aUV;
                vColor = aColor;
                gl_Position = uVP * wp;
            }
        )GLSL";

        const char* sceneFS = R"GLSL(
            #version 330 core
            in vec3 vWorldPos;
            in vec3 vNormal;
            in vec2 vUV;
            in vec4 vColor;
            out vec4 FragColor;

            uniform sampler2D uTex;
            uniform float uUseTex;
            uniform int uMode; // 0=standard, 1=wet road, 2=building windows, 3=car clearcoat
            uniform float uSpecular;
            uniform float uEmissiveScale;
            uniform vec3 uCamPos;
            uniform vec3 uFogColor;
            uniform float uFogDensity;
            uniform float uTime;
            uniform int uNumLights;
            uniform vec4 uLightPosRad[16];
            uniform vec4 uLightColInt[16];

            void main() {
                vec3 N = normalize(vNormal);
                vec3 V = normalize(uCamPos - vWorldPos);
                vec4 texel = (uUseTex > 0.5) ? texture(uTex, vUV) : vec4(1.0);
                vec3 albedo = texel.rgb * vColor.rgb;
                float wetness = (uMode == 1) ? texel.a : 0.0;

                // Subtle animated rain ripple perturbation on wet asphalt puddles
                if (uMode == 1 && wetness > 0.35) {
                    float r1 = sin(vWorldPos.x * 3.1 + uTime * 7.5) * cos(vWorldPos.z * 2.9 - uTime * 6.2);
                    float r2 = sin((vWorldPos.x + vWorldPos.z) * 5.2 - uTime * 9.0);
                    N = normalize(N + vec3(r1 * 0.045, 0.0, r2 * 0.045) * wetness);
                }

                // Ambient night sky hemisphere fill
                vec3 ambUp = vec3(0.14, 0.17, 0.28);
                vec3 ambDn = vec3(0.05, 0.05, 0.09);
                vec3 lit = albedo * mix(ambDn, ambUp, N.y * 0.5 + 0.5);

                // Cool moonlight key
                vec3 moonDir = normalize(vec3(0.35, 0.85, 0.42));
                float mDiff = max(dot(N, moonDir), 0.0);
                lit += albedo * vec3(0.28, 0.36, 0.56) * mDiff;
                vec3 mH = normalize(moonDir + V);
                float mSpecPow = (uMode == 3) ? 96.0 : ((uMode == 1) ? mix(24.0, 92.0, wetness) : 32.0);
                float mSpec = pow(max(dot(N, mH), 0.0), mSpecPow) * uSpecular * ((uMode == 1) ? (0.35 + wetness * 0.95) : 0.55);
                lit += vec3(0.45, 0.58, 0.85) * mSpec;

                // Dynamic streetlamp + car underglow + headlight point lights!
                for (int i = 0; i < uNumLights; ++i) {
                    vec3 Lvec = uLightPosRad[i].xyz - vWorldPos;
                    float dist = length(Lvec);
                    float rad = uLightPosRad[i].w;
                    if (dist >= rad) continue;
                    vec3 L = Lvec / max(dist, 0.001);
                    float att = pow(clamp(1.0 - dist / rad, 0.0, 1.0), 1.75) * uLightColInt[i].w;
                    vec3 lc = uLightColInt[i].rgb;
                    float diff = max(dot(N, L), 0.0);
                    lit += albedo * lc * diff * att;

                    vec3 H = normalize(L + V);
                    float sp = pow(max(dot(N, H), 0.0), mSpecPow);
                    float specMult = uSpecular * ((uMode == 1) ? (0.28 + wetness * 1.45) : 0.65);
                    lit += lc * sp * att * specMult;
                }

                // Metallic clear-coat Fresnel rim on cars (gives that iconic glossy NFSU sheen!)
                if (uMode == 3) {
                    float fres = pow(1.0 - max(dot(N, V), 0.0), 3.6);
                    vec3 skyRefl = mix(vec3(0.18, 0.14, 0.28), vec3(0.28, 0.65, 0.98), clamp(reflect(-V, N).y * 0.5 + 0.5, 0.0, 1.0));
                    lit = mix(lit, skyRefl + lit * 0.7, fres * 0.58);
                }

                // Emissive channel from texture alpha (buildings & hazard barriers)
                if ((uMode == 2 || uMode == 0) && uUseTex > 0.5 && uEmissiveScale > 0.0) {
                    lit += texel.rgb * texel.a * uEmissiveScale;
                }

                // Exponential midnight city fog
                float distCam = length(uCamPos - vWorldPos);
                float fog = clamp(1.0 - exp(-pow(distCam * uFogDensity, 1.35)), 0.0, 1.0);
                vec3 col = mix(lit, uFogColor, fog);
                FragColor = vec4(col, 1.0);
            }
        )GLSL";

        const char* emissiveVS = R"GLSL(
            #version 330 core
            layout(location=0) in vec3 aPos;
            layout(location=2) in vec2 aUV;
            layout(location=3) in vec4 aColor;
            uniform mat4 uVP;
            uniform mat4 uModel;
            out vec2 vUV;
            out vec4 vColor;
            out float vDepth;
            void main() {
                vec4 wp = uModel * vec4(aPos, 1.0);
                vUV = aUV;
                vColor = aColor;
                vec4 cp = uVP * wp;
                vDepth = cp.w;
                gl_Position = cp;
            }
        )GLSL";

        const char* emissiveFS = R"GLSL(
            #version 330 core
            in vec2 vUV;
            in vec4 vColor;
            in float vDepth;
            out vec4 FragColor;
            uniform sampler2D uTex;
            uniform float uUseTex;
            uniform vec4 uTint;
            uniform vec3 uFogColor;
            uniform float uFogDensity;
            void main() {
                vec4 c = vColor * uTint;
                if (uUseTex > 0.5) c *= texture(uTex, vUV);
                float fog = clamp(1.0 - exp(-pow(max(vDepth, 0.0) * uFogDensity, 1.35)), 0.0, 1.0);
                FragColor = vec4(mix(c.rgb, uFogColor, fog * 0.72), c.a);
            }
        )GLSL";

        const char* skyVS = R"GLSL(
            #version 330 core
            layout(location=0) in vec3 aPos;
            uniform mat4 uVP;
            out vec2 vNDC;
            void main() {
                vNDC = aPos.xy;
                gl_Position = vec4(aPos.xy, 0.9999, 1.0);
            }
        )GLSL";

        const char* skyFS = R"GLSL(
            #version 330 core
            in vec2 vNDC;
            out vec4 FragColor;
            uniform vec3 uSkyTop;
            uniform vec3 uSkyHorizon;
            uniform vec3 uAccent;
            uniform float uTime;
            float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
            void main() {
                float h = clamp(vNDC.y * 0.5 + 0.5, 0.0, 1.0);
                vec3 col = mix(uSkyHorizon, uSkyTop, pow(clamp((h - 0.35) / 0.65, 0.0, 1.0), 0.75));
                // Glowing atmospheric neon horizon band
                float band = exp(-pow((h - 0.44) * 5.2, 2.0));
                col += uAccent * band * 0.14;
                // Subtle distant full moon glow
                vec2 moonPos = vec2(-0.42, 0.54);
                float md = length(vNDC - moonPos);
                col += vec3(0.75, 0.85, 1.0) * exp(-md * 9.0) * 0.45;
                col += vec3(1.15, 1.22, 1.35) * smoothstep(0.065, 0.052, md);
                // Faint twinkling night stars
                if (h > 0.54) {
                    vec2 cell = floor((vNDC + vec2(0.0, 1.0)) * 90.0);
                    float s = hash(cell);
                    if (s > 0.992) {
                        float tw = 0.55 + 0.45 * sin(uTime * 3.0 + s * 100.0);
                        col += vec3(0.85, 0.92, 1.0) * tw * smoothstep(0.54, 0.85, h) * 0.65;
                    }
                }
                FragColor = vec4(col, 1.0);
            }
        )GLSL";

        const char* partVS = R"GLSL(
            #version 330 core
            layout(location=0) in vec3 aPos;
            layout(location=2) in vec2 aUV;
            layout(location=3) in vec4 aColor;
            uniform mat4 uVP;
            out vec2 vUV;
            out vec4 vColor;
            void main() {
                vUV = aUV;
                vColor = aColor;
                gl_Position = uVP * vec4(aPos, 1.0);
            }
        )GLSL";

        const char* partFS = R"GLSL(
            #version 330 core
            in vec2 vUV;
            in vec4 vColor;
            out vec4 FragColor;
            uniform sampler2D uTex;
            void main() {
                vec4 t = texture(uTex, vUV) * vColor;
                if (t.a < 0.01) discard;
                FragColor = t;
            }
        )GLSL";

        const char* fsQuadVS = R"GLSL(
            #version 330 core
            layout(location=0) in vec3 aPos;
            layout(location=2) in vec2 aUV;
            out vec2 vUV;
            void main() {
                vUV = aUV;
                gl_Position = vec4(aPos.xy, 0.0, 1.0);
            }
        )GLSL";

        const char* brightFS = R"GLSL(
            #version 330 core
            in vec2 vUV;
            out vec4 FragColor;
            uniform sampler2D uTex;
            uniform float uThreshold;
            void main() {
                vec3 c = texture(uTex, vUV).rgb;
                float lum = dot(c, vec3(0.2126, 0.7152, 0.0722));
                float soft = clamp((lum - uThreshold) / max(lum, 0.001), 0.0, 1.0);
                FragColor = vec4(c * soft, 1.0);
            }
        )GLSL";

        const char* blurFS = R"GLSL(
            #version 330 core
            in vec2 vUV;
            out vec4 FragColor;
            uniform sampler2D uTex;
            uniform vec2 uDir;
            void main() {
                vec3 res = texture(uTex, vUV).rgb * 0.227027;
                res += texture(uTex, vUV + uDir * 1.384615).rgb * 0.316216;
                res += texture(uTex, vUV - uDir * 1.384615).rgb * 0.316216;
                res += texture(uTex, vUV + uDir * 3.230769).rgb * 0.070270;
                res += texture(uTex, vUV - uDir * 3.230769).rgb * 0.070270;
                FragColor = vec4(res, 1.0);
            }
        )GLSL";

        const char* compFS = R"GLSL(
            #version 330 core
            in vec2 vUV;
            out vec4 FragColor;
            uniform sampler2D uScene;
            uniform sampler2D uBloom;
            uniform float uExposure;
            uniform float uBloomStrength;
            uniform float uNos;
            uniform float uSpeed;
            uniform float uTime;

            vec3 aces(vec3 x) {
                return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
            }

            void main() {
                vec2 centered = vUV - 0.5;
                float r2 = dot(centered, centered);
                // Subtle chromatic aberration kick during NOS & high speed!
                float ca = (uNos * 0.009 + max(0.0, uSpeed - 0.65) * 0.004) * r2;
                // Authentic NFS: Underground (2003) peripheral radial motion blur at high speed / NOS!
                float blurAmt = (uNos * 0.018 + max(0.0, uSpeed - 0.56) * 0.016) * r2 * 2.2;
                vec3 hdr = vec3(0.0);
                if (blurAmt > 0.0008) {
                    for (int t = 0; t < 5; ++t) {
                        float f = float(t) / 4.0;
                        vec2 uvT = vUV - centered * (blurAmt * f);
                        hdr.r += texture(uScene, uvT + centered * ca).r;
                        hdr.g += texture(uScene, uvT).g;
                        hdr.b += texture(uScene, uvT - centered * ca).b;
                    }
                    hdr *= 0.2;
                } else {
                    hdr.r = texture(uScene, vUV + centered * ca).r;
                    hdr.g = texture(uScene, vUV).g;
                    hdr.b = texture(uScene, vUV - centered * ca).b;
                }

                vec3 bloom = texture(uBloom, vUV).rgb * (uBloomStrength + max(0.0, uSpeed - 0.65) * 0.14);
                vec3 col = hdr + bloom;

                // NOS & high-speed radial streaks near screen edges
                float ang = atan(centered.y, centered.x);
                float dist = length(centered);
                float streak = pow(max(sin(ang * 42.0 + uTime * 18.0) * sin(ang * 19.0 - uTime * 11.0), 0.0), 6.0);
                float edgeMask = smoothstep(0.24, 0.72, dist);
                col += vec3(0.14, 0.76, 1.0) * streak * edgeMask * (uNos * 0.72 + max(0.0, uSpeed - 0.66) * 0.42);

                // ACES filmic tone map + subtle vignette
                col = aces(col * uExposure);
                float vig = 1.0 - r2 * (0.58 + uNos * 0.35);
                col *= clamp(vig, 0.35, 1.0);
                col = pow(col, vec3(1.0 / 2.2));
                FragColor = vec4(col, 1.0);
            }
        )GLSL";

        if (!sceneShader.compile(sceneVS, sceneFS, err)) return false;
        if (!emissiveShader.compile(emissiveVS, emissiveFS, err)) return false;
        if (!skyShader.compile(skyVS, skyFS, err)) return false;
        if (!particleShader.compile(partVS, partFS, err)) return false;
        if (!brightShader.compile(fsQuadVS, brightFS, err)) return false;
        if (!blurShader.compile(fsQuadVS, blurFS, err)) return false;
        if (!compositeShader.compile(fsQuadVS, compFS, err)) return false;
        return true;
    }
};

} // namespace au
