#pragma once
#include "math.hpp"
#include "mesh.hpp"
#include <vector>
#include <string>
#include <cmath>

namespace au {

struct TrackSample {
    Vec3 pos;
    Vec3 forward;
    Vec3 right;
    Vec3 up;
    float dist = 0.0f;       // cumulative distance along centerline
    float halfWidth = 10.5f;
    float curvature = 0.0f;  // signed curvature for AI speed control & barrier glow
};

struct TrackLight {
    Vec3 pos;
    Vec3 color;
    float radius = 26.0f;
};

struct BillboardInst {
    Mat4 model;
    int texIndex = 0;
    Vec3 glowColor;
};

struct TrackTheme {
    std::string name;
    std::string subtitle;
    int laps = 3;
    Vec3 skyTop;
    Vec3 skyHorizon;
    Vec3 fogColor;
    float fogDensity = 0.0042f;
    Vec3 lampColorA;
    Vec3 lampColorB;
    Vec3 neonAccent;
    float roadHalfWidth = 11.0f;
    int rewardBase = 1500;
};

class Track {
public:
    int trackId = 0;
    TrackTheme theme;
    std::vector<TrackSample> samples;
    float totalLength = 0.0f;
    bool isDragStrip = false;
    float dragFinishDist = 900.0f;

    Mesh roadMesh;
    Mesh curbMesh;
    Mesh barrierMesh;
    Mesh buildingMesh;
    Mesh propMesh;        // lamp poles, gantry trusses, arch columns
    Mesh emissiveMesh;    // lamp bulbs, chevron sign strips, finish gate lights, roof beacons
    Mesh startLineMesh;
    std::vector<BillboardInst> billboards;
    Mesh billboardQuad;
    std::vector<TrackLight> lights;
    std::vector<Vec2> minimapPoints;
    Vec2 mapMin, mapMax;

    static const std::vector<TrackTheme>& themes() {
        static const std::vector<TrackTheme> list = {
            {
                "BAYVIEW LOOP", "DOWNTOWN SKYLINE  //  3 LAPS", 3,
                {0.025f, 0.045f, 0.11f}, {0.14f, 0.09f, 0.22f}, {0.06f, 0.055f, 0.13f}, 0.0038f,
                {1.0f, 0.72f, 0.36f}, {0.18f, 0.78f, 1.0f}, {0.0f, 0.90f, 1.0f}, 11.2f, 1500
            },
            {
                "NEON DOCKS", "HARBOR DRIFT CIRCUIT  //  3 LAPS", 3,
                {0.04f, 0.02f, 0.09f}, {0.22f, 0.06f, 0.20f}, {0.08f, 0.035f, 0.11f}, 0.0042f,
                {1.0f, 0.24f, 0.72f}, {0.12f, 0.95f, 0.88f}, {1.0f, 0.22f, 0.70f}, 10.6f, 2200
            },
            {
                "CANYON EXPRESS", "HIGHWAY OVERDRIVE  //  3 LAPS", 3,
                {0.018f, 0.05f, 0.08f}, {0.09f, 0.16f, 0.20f}, {0.035f, 0.065f, 0.095f}, 0.0034f,
                {0.35f, 1.0f, 0.65f}, {1.0f, 0.62f, 0.22f}, {0.25f, 1.0f, 0.55f}, 11.6f, 3000
            },
            {
                "OLYMPIC DRAG", "STRAIGHTWAY 900M  //  MANUAL SHIFT", 1,
                {0.028f, 0.035f, 0.095f}, {0.18f, 0.10f, 0.24f}, {0.055f, 0.045f, 0.12f}, 0.0032f,
                {1.0f, 0.78f, 0.30f}, {0.16f, 0.85f, 1.0f}, {0.62f, 0.42f, 1.0f}, 9.5f, 2500
            }
        };
        return list;
    }

    void build(int id) {
        trackId = id % (int)themes().size();
        theme = themes()[trackId];
        isDragStrip = (trackId == 3);
        dragFinishDist = 900.0f;
        samples.clear();

        if (isDragStrip) {
            const int S = 220;
            const float step = 5.0f; // 1100m straightaway
            samples.reserve(S);
            for (int i = 0; i < S; ++i) {
                TrackSample s;
                s.pos = {0.0f, 0.0f, float(i) * step - 40.0f};
                s.forward = {0.0f, 0.0f, 1.0f};
                s.right = {1.0f, 0.0f, 0.0f};
                s.up = {0.0f, 1.0f, 0.0f};
                s.dist = float(i) * step;
                s.halfWidth = theme.roadHalfWidth;
                s.curvature = 0.0f;
                samples.push_back(s);
            }
            totalLength = float(S - 1) * step;
            buildMinimap();
            buildGeometry();
            return;
        }

        std::vector<Vec3> ctrl = controlPointsFor(trackId);

        const int N = (int)ctrl.size();
        const int subPerSeg = 22;
        samples.clear();
        samples.reserve(N * subPerSeg);

        for (int i = 0; i < N; ++i) {
            const Vec3& p0 = ctrl[(i - 1 + N) % N];
            const Vec3& p1 = ctrl[i];
            const Vec3& p2 = ctrl[(i + 1) % N];
            const Vec3& p3 = ctrl[(i + 2) % N];
            for (int j = 0; j < subPerSeg; ++j) {
                float t = float(j) / subPerSeg;
                TrackSample s;
                s.pos = catmullRom(p0, p1, p2, p3, t);
                s.halfWidth = theme.roadHalfWidth;
                samples.push_back(s);
            }
        }

        // Compute frames, lengths, curvatures
        int S = (int)samples.size();
        totalLength = 0.0f;
        for (int i = 0; i < S; ++i) {
            Vec3 prev = samples[(i - 1 + S) % S].pos;
            Vec3 next = samples[(i + 1) % S].pos;
            if (i > 0) totalLength += (samples[i].pos - prev).len();
            Vec3 fwd = (next - prev).normalized();
            Vec3 right = fwd.cross({0, 1, 0}).normalized();
            Vec3 up = right.cross(fwd).normalized();
            samples[i].forward = fwd;
            samples[i].right = right;
            samples[i].up = up;
            samples[i].dist = totalLength;
        }
        totalLength += (samples[0].pos - samples.back().pos).len();

        for (int i = 0; i < S; ++i) {
            Vec3 fPrev = samples[(i - 2 + S) % S].forward;
            Vec3 fNext = samples[(i + 2) % S].forward;
            Vec3 df = fNext - fPrev;
            samples[i].curvature = df.dot(samples[i].right);
        }

        buildMinimap();
        buildGeometry();
    }

    int findNearestSample(const Vec3& p, int hintIdx = -1) const {
        int S = (int)samples.size();
        if (S == 0) return 0;
        if (hintIdx >= 0 && hintIdx < S) {
            int best = hintIdx;
            float bestD = (samples[hintIdx].pos - p).lenSq();
            for (int off = -14; off <= 14; ++off) {
                int idx = (hintIdx + off + S) % S;
                float d = (samples[idx].pos - p).lenSq();
                if (d < bestD) { bestD = d; best = idx; }
            }
            if (bestD < 900.0f) return best;
        }
        int best = 0;
        float bestD = 1e30f;
        for (int i = 0; i < S; ++i) {
            float d = (samples[i].pos - p).lenSq();
            if (d < bestD) { bestD = d; best = i; }
        }
        return best;
    }

    // Distance along track + lateral offset from centerline
    void projectPoint(const Vec3& p, int& hintIdx, float& outS, float& outLateral, float& outHeight, TrackSample& outSample) const {
        int idx = findNearestSample(p, hintIdx);
        hintIdx = idx;
        outSample = samples[idx];
        Vec3 delta = p - outSample.pos;
        float along = delta.dot(outSample.forward);
        outS = outSample.dist + along;
        while (outS < 0.0f) outS += totalLength;
        while (outS >= totalLength) outS -= totalLength;
        outLateral = delta.dot(outSample.right);
        outHeight = outSample.pos.y + delta.dot(outSample.forward) * outSample.forward.y;
    }

    // Interpolated sample at distance s
    TrackSample sampleAtDist(float s) const {
        int S = (int)samples.size();
        while (s < 0.0f) s += totalLength;
        while (s >= totalLength) s -= totalLength;
        // Binary search
        int lo = 0, hi = S - 1;
        while (lo < hi) {
            int mid = (lo + hi + 1) / 2;
            if (samples[mid].dist <= s) lo = mid; else hi = mid - 1;
        }
        int nxt = (lo + 1) % S;
        float segLen = (nxt == 0 ? totalLength : samples[nxt].dist) - samples[lo].dist;
        float t = segLen > 1e-4f ? clampf((s - samples[lo].dist) / segLen, 0.0f, 1.0f) : 0.0f;
        TrackSample r;
        r.pos = lerp(samples[lo].pos, samples[nxt].pos, t);
        r.forward = lerp(samples[lo].forward, samples[nxt].forward, t).normalized();
        r.right = r.forward.cross({0, 1, 0}).normalized();
        r.up = r.right.cross(r.forward).normalized();
        r.dist = s;
        r.halfWidth = lerpf(samples[lo].halfWidth, samples[nxt].halfWidth, t);
        r.curvature = lerpf(samples[lo].curvature, samples[nxt].curvature, t);
        return r;
    }

private:
    static std::vector<Vec3> controlPointsFor(int id) {
        if (id == 0) {
            // Bayview Loop: sweeping city circuit with fast straight & dramatic S-curves
            return {
                {   0,  0,    0},
                {   0,  0,  110},
                {  25,  1,  220},
                { 115,  3,  275},
                { 225,  2,  240},
                { 270, -1,  140},
                { 215, -2,   45},
                { 260,  0,  -65},
                { 235,  4, -185},
                { 130,  5, -235},
                {  30,  2, -185},
                {  -8,  0, -105}
            };
        } else if (id == 1) {
            // Neon Docks: technical drift hairpins + high-speed harbor bridge straight
            return {
                {   0,  0,    0},
                {   0,  0,  125},
                {  60,  0,  215},
                { 165,  0,  210},
                { 210,  2,  130},
                { 140,  3,   65},
                { 190,  1,  -20},
                { 275,  0,  -95},
                { 230,  0, -210},
                { 115,  2, -255},
                { -30,  2, -210},
                { -60,  0, -105}
            };
        } else {
            // Canyon Express: long blazing fast highway sweepers with bold elevation changes
            return {
                {   0,  0,    0},
                {   5,  2,  150},
                {  55,  7,  295},
                { 180, 12,  345},
                { 310,  8,  265},
                { 340,  0,  120},
                { 290, -5,  -30},
                { 330, -3, -180},
                { 245,  4, -295},
                { 105,  9, -280},
                {  15,  4, -180},
                {  -5,  0,  -95}
            };
        }
    }

    void buildMinimap() {
        minimapPoints.clear();
        mapMin = {1e9f, 1e9f};
        mapMax = {-1e9f, -1e9f};
        for (int i = 0; i < (int)samples.size(); i += 2) {
            Vec2 pt{samples[i].pos.x, samples[i].pos.z};
            minimapPoints.push_back(pt);
            mapMin.x = std::min(mapMin.x, pt.x);
            mapMin.y = std::min(mapMin.y, pt.y);
            mapMax.x = std::max(mapMax.x, pt.x);
            mapMax.y = std::max(mapMax.y, pt.y);
        }
    }

    // Add oriented box helper along local basis (right, up, forward)
    static void addOrientedBox(MeshBuilder& mb, const Vec3& center,
                               const Vec3& right, const Vec3& up, const Vec3& fwd,
                               const Vec3& half, const Vec4& col,
                               float uvX = 1.0f, float uvY = 1.0f) {
        auto pt = [&](float sx, float sy, float sz) {
            return center + right * (sx * half.x) + up * (sy * half.y) + fwd * (sz * half.z);
        };
        Vec3 c000 = pt(-1, -1, -1), c100 = pt(1, -1, -1), c110 = pt(1, 1, -1), c010 = pt(-1, 1, -1);
        Vec3 c001 = pt(-1, -1,  1), c101 = pt(1, -1,  1), c111 = pt(1, 1,  1), c011 = pt(-1, 1,  1);
        mb.addQuad(c001, c101, c111, c011, fwd,    col, {0, 0}, {uvX, 0}, {uvX, uvY}, {0, uvY});
        mb.addQuad(c100, c000, c010, c110, -fwd,   col, {0, 0}, {uvX, 0}, {uvX, uvY}, {0, uvY});
        mb.addQuad(c101, c100, c110, c111, right,  col, {0, 0}, {uvX, 0}, {uvX, uvY}, {0, uvY});
        mb.addQuad(c000, c001, c011, c010, -right, col, {0, 0}, {uvX, 0}, {uvX, uvY}, {0, uvY});
        mb.addQuad(c011, c111, c110, c010, up,     col, {0, 0}, {uvX, 0}, {uvX, uvY}, {0, uvY});
        mb.addQuad(c000, c100, c101, c001, -up,    col, {0, 0}, {uvX, 0}, {uvX, uvY}, {0, uvY});
    }

    static bool isTooCloseToRoad(const Vec3& p, float minDist, const std::vector<TrackSample>& samples) {
        float minSq = minDist * minDist;
        for (size_t i = 0; i < samples.size(); i += 3) {
            float dx = p.x - samples[i].pos.x;
            float dz = p.z - samples[i].pos.z;
            if (dx * dx + dz * dz < minSq) return true;
        }
        return false;
    }

    void buildGeometry() {
        MeshBuilder roadMB, curbMB, barMB, bldMB, propMB, emMB, startMB;
        billboards.clear();
        lights.clear();

        int S = (int)samples.size();
        float vAccum = 0.0f;
        Rng rng(uint32_t(90210 + trackId * 7771));

        for (int i = 0; i < (isDragStrip ? S - 1 : S); ++i) {
            int j = isDragStrip ? (i + 1) : ((i + 1) % S);
            const auto& a = samples[i];
            const auto& b = samples[j];
            float segLen = (b.pos - a.pos).len();
            float v0 = vAccum / 18.0f;
            float v1 = (vAccum + segLen) / 18.0f;

            // Road surface
            Vec3 aL = a.pos - a.right * a.halfWidth;
            Vec3 aR = a.pos + a.right * a.halfWidth;
            Vec3 bL = b.pos - b.right * b.halfWidth;
            Vec3 bR = b.pos + b.right * b.halfWidth;
            roadMB.addQuad(aL, aR, bR, bL, lerp(a.up, b.up, 0.5f).normalized(),
                           {1, 1, 1, 1}, {0, v0}, {1, v0}, {1, v1}, {0, v1});

            // Underside apron/deck so elevation dips look like solid elevated highways
            Vec3 drop{0, -4.5f, 0};
            curbMB.addQuadAuto(aL + drop, bL + drop, bL, aL, {0.06f, 0.07f, 0.10f, 1.0f});
            curbMB.addQuadAuto(bR + drop, aR + drop, aR, bR, {0.06f, 0.07f, 0.10f, 1.0f});

            // Rumble curbs (alternating neon/white-red stripes near corners)
            float curbW = 0.72f;
            float curbH = 0.14f;
            bool sharpCorner = std::abs(a.curvature) > 0.045f;
            Vec4 curbCol = ((i & 1) == 0)
                ? (sharpCorner ? Vec4{1.0f, 0.18f, 0.35f, 1.0f} : Vec4{0.82f, 0.85f, 0.90f, 1.0f})
                : Vec4{0.10f, 0.12f, 0.16f, 1.0f};
            for (int side = -1; side <= 1; side += 2) {
                Vec3 pA0 = a.pos + a.right * (side * a.halfWidth);
                Vec3 pA1 = a.pos + a.right * (side * (a.halfWidth + curbW)) + Vec3{0, curbH, 0};
                Vec3 pB0 = b.pos + b.right * (side * b.halfWidth);
                Vec3 pB1 = b.pos + b.right * (side * (b.halfWidth + curbW)) + Vec3{0, curbH, 0};
                if (side < 0) curbMB.addQuadAuto(pA1, pA0, pB0, pB1, curbCol);
                else curbMB.addQuadAuto(pA0, pA1, pB1, pB0, curbCol);
            }

            // Concrete barriers with hazard chevron strip (both inner AND outer faces + top lip!)
            float bw = a.halfWidth + 0.72f;
            float bwB = b.halfWidth + 0.72f;
            float bh = 1.48f;
            float u0 = vAccum / 8.0f, u1 = (vAccum + segLen) / 8.0f;
            for (int side = -1; side <= 1; side += 2) {
                Vec3 aIn = a.pos + a.right * (side * bw);
                Vec3 bIn = b.pos + b.right * (side * bwB);
                Vec3 aTop = aIn + Vec3{0, bh, 0};
                Vec3 bTop = bIn + Vec3{0, bh, 0};
                Vec3 nIn = a.right * (-float(side));
                Vec3 e1 = bIn - aIn, e2 = aTop - aIn;
                if (e1.cross(e2).dot(nIn) >= 0.0f) {
                    barMB.addQuad(aIn, bIn, bTop, aTop, nIn, {1, 1, 1, 1}, {u0, 0}, {u1, 0}, {u1, 1}, {u0, 1});
                } else {
                    barMB.addQuad(bIn, aIn, aTop, bTop, nIn, {1, 1, 1, 1}, {u1, 0}, {u0, 0}, {u0, 1}, {u1, 1});
                }
                // Barrier top lip (CCW facing +Y)
                Vec3 out = a.right * (float(side) * 0.72f);
                Vec3 outB = b.right * (float(side) * 0.72f);
                barMB.addQuadAuto(aTop, aTop + out, bTop + outB, bTop, {0.20f, 0.22f, 0.27f, 1.0f});
                // Outer vertical face so barriers look thick from any angle
                Vec3 aOut = aIn + out, bOut = bIn + outB;
                barMB.addQuadAuto(aOut, bOut, bTop + outB, aTop + out, {0.10f, 0.12f, 0.16f, 1.0f});
                // Glowing neon corner guide arrows on sharp bends!
                if (sharpCorner && (i % 2 == 0) && ((side > 0 && a.curvature < 0) || (side < 0 && a.curvature > 0))) {
                    Vec3 cPos = a.pos + a.right * (side * (bw - 0.14f)) + Vec3{0, 0.92f, 0};
                    addOrientedBox(emMB, cPos, a.right, a.up, a.forward, {0.06f, 0.20f, 0.55f},
                                   {theme.neonAccent.x * 2.2f, theme.neonAccent.y * 2.2f, theme.neonAccent.z * 2.2f, 1.0f});
                }
            }

            // Streetlamps every 6 samples (alternating colors for rich reflections on wet asphalt!)
            if (i % 6 == 0) {
                bool swapSide = ((i / 6) & 1) == 0;
                for (int side = -1; side <= 1; side += 2) {
                    if (trackId == 1 && ((i / 6) % 2 == 0) && side < 0) continue; // asymmetric harbor look
                    Vec3 base = a.pos + a.right * (side * (a.halfWidth + 1.15f));
                    float poleH = 8.4f;
                    Vec3 armDir = a.right * (-float(side));
                    // Pole
                    addOrientedBox(propMB, base + Vec3{0, poleH * 0.5f, 0}, a.right, {0, 1, 0}, a.forward,
                                   {0.14f, poleH * 0.5f, 0.14f}, {0.14f, 0.16f, 0.20f, 1.0f});
                    // Horizontal arm
                    Vec3 armC = base + Vec3{0, poleH, 0} + armDir * 2.1f;
                    addOrientedBox(propMB, armC, a.right, {0, 1, 0}, a.forward,
                                   {2.1f, 0.10f, 0.12f}, {0.16f, 0.18f, 0.22f, 1.0f});
                    // Glowing bulb
                    Vec3 bulbPos = base + Vec3{0, poleH - 0.18f, 0} + armDir * 3.8f;
                    Vec3 lc = (swapSide ? theme.lampColorA : theme.lampColorB);
                    addOrientedBox(emMB, bulbPos, a.right, {0, 1, 0}, a.forward,
                                   {0.62f, 0.10f, 0.28f}, {lc.x * 2.6f, lc.y * 2.6f, lc.z * 2.6f, 1.0f});
                    if ((i % 12 == 0) && (side == (swapSide ? 1 : -1))) {
                        lights.push_back({bulbPos - Vec3{0, 1.4f, 0}, lc * 1.4f, 34.0f});
                    }
                }
            }

            // Concrete rail/highway tunnel arches (National Rail / Olympic Tunnel vibe!)
            bool inTunnel = (trackId == 0 && i >= 152 && i <= 184) ||
                            (trackId == 3 && i >= 95 && i <= 130);
            if (inTunnel && (i % 2 == 0)) {
                float th = 8.4f;
                for (int side = -1; side <= 1; side += 2) {
                    Vec3 wPos = a.pos + a.right * (side * (a.halfWidth + 1.35f)) + Vec3{0, th * 0.5f, 0};
                    addOrientedBox(propMB, wPos, a.right, {0, 1, 0}, a.forward,
                                   {0.45f, th * 0.5f, 4.4f}, {0.11f, 0.12f, 0.16f, 1.0f});
                }
                Vec3 ceilC = a.pos + Vec3{0, th, 0};
                addOrientedBox(propMB, ceilC, a.right, {0, 1, 0}, a.forward,
                               {a.halfWidth + 1.8f, 0.55f, 4.5f}, {0.09f, 0.10f, 0.14f, 1.0f});
                // Glowing tunnel strip light every 4 samples
                if (i % 4 == 0) {
                    addOrientedBox(emMB, ceilC - Vec3{0, 0.58f, 0}, a.right, {0, 1, 0}, a.forward,
                                   {2.8f, 0.10f, 1.8f}, {1.8f, 2.2f, 2.8f, 1.0f});
                }
            }

            // Stacked industrial shipping containers on Neon Docks!
            if (trackId == 1 && (i % 9 == 0) && !sharpCorner) {
                static const Vec4 containerCols[4] = {
                    {0.58f, 0.12f, 0.16f, 1.0f},
                    {0.10f, 0.34f, 0.58f, 1.0f},
                    {0.12f, 0.44f, 0.32f, 1.0f},
                    {0.62f, 0.38f, 0.08f, 1.0f}
                };
                for (int side = -1; side <= 1; side += 2) {
                    if (rng.next01() < 0.35f) continue;
                    int stacks = rng.rangeInt(1, 3);
                    Vec3 cBase = a.pos + a.right * (side * (a.halfWidth + 4.2f));
                    Vec4 cc = containerCols[rng.rangeInt(0, 3)];
                    for (int st = 0; st < stacks; ++st) {
                        addOrientedBox(propMB, cBase + Vec3{0, 1.35f + st * 2.75f, 0}, a.right, {0, 1, 0}, a.forward,
                                       {1.35f, 1.32f, 3.8f}, cc);
                    }
                }
            }

            // Overhead neon highway gantries every 40 samples
            if (i > 0 && i % 40 == 0) {
                float gh = 9.2f;
                for (int side = -1; side <= 1; side += 2) {
                    Vec3 colPos = a.pos + a.right * (side * (a.halfWidth + 1.8f)) + Vec3{0, gh * 0.5f, 0};
                    addOrientedBox(propMB, colPos, a.right, {0, 1, 0}, a.forward,
                                   {0.42f, gh * 0.5f, 0.42f}, {0.12f, 0.14f, 0.18f, 1.0f});
                }
                Vec3 beamC = a.pos + Vec3{0, gh, 0};
                addOrientedBox(propMB, beamC, a.right, {0, 1, 0}, a.forward,
                               {a.halfWidth + 2.2f, 0.55f, 0.5f}, {0.11f, 0.13f, 0.17f, 1.0f});
                // Glowing accent strip
                Vec3 sc = (i % 80 == 0) ? theme.lampColorA : theme.neonAccent;
                addOrientedBox(emMB, beamC - a.forward * 0.55f, a.right, {0, 1, 0}, a.forward,
                               {a.halfWidth + 0.6f, 0.18f, 0.08f}, {sc.x * 2.5f, sc.y * 2.5f, sc.z * 2.5f, 1.0f});
                addOrientedBox(emMB, beamC + a.forward * 0.55f, a.right, {0, 1, 0}, a.forward,
                               {a.halfWidth + 0.6f, 0.18f, 0.08f}, {sc.x * 2.5f, sc.y * 2.5f, sc.z * 2.5f, 1.0f});

                // Billboard mounted on gantry!
                BillboardInst bb;
                Mat4 rot = Mat4::identity();
                rot.m[0] = a.right.x;   rot.m[1] = a.right.y;   rot.m[2] = a.right.z;
                rot.m[4] = 0;           rot.m[5] = 1;           rot.m[6] = 0;
                rot.m[8] = -a.forward.x; rot.m[9] = -a.forward.y; rot.m[10] = -a.forward.z;
                bb.model = Mat4::translate(beamC + Vec3{0, 1.85f, 0} - a.forward * 0.6f) * rot * Mat4::scale({10.5f, 3.8f, 1.0f});
                bb.texIndex = (i / 40) % 4;
                bb.glowColor = sc;
                billboards.push_back(bb);
            }

            // Trackside skyscrapers & neon buildings (carefully checked not to overlap road!)
            if (i % 4 == 0) {
                for (int side = -1; side <= 1; side += 2) {
                    if (rng.next01() < 0.2f) continue;
                    float distOut = a.halfWidth + rng.range(18.0f, 34.0f);
                    float w = rng.range(11.0f, 22.0f);
                    float d = rng.range(11.0f, 22.0f);
                    float h = rng.range(trackId == 2 ? 16.0f : 26.0f, trackId == 2 ? 52.0f : 92.0f);
                    Vec3 bCenter = a.pos + a.right * (side * (distOut + w * 0.5f));
                    bCenter.y = a.pos.y - 4.0f;
                    if (isTooCloseToRoad(bCenter, a.halfWidth + w * 0.65f + 5.0f, samples)) continue;

                    float uvX = std::max(1.0f, std::round(w / 7.0f));
                    float uvY = std::max(1.0f, std::round(h / 16.0f));
                    Vec4 tint{rng.range(0.75f, 1.05f), rng.range(0.78f, 1.05f), rng.range(0.9f, 1.18f), 1.0f};
                    addOrientedBox(bldMB, bCenter + Vec3{0, h * 0.5f, 0}, a.right, {0, 1, 0}, a.forward,
                                   {w * 0.5f, h * 0.5f, d * 0.5f}, tint, uvX, uvY);

                    // Rooftop neon trim crown on tall towers
                    if (h > 44.0f && rng.next01() < 0.68f) {
                        Vec3 crownC = (rng.next01() < 0.5f) ? theme.lampColorA : theme.lampColorB;
                        addOrientedBox(emMB, bCenter + Vec3{0, h - 0.5f, 0}, a.right, {0, 1, 0}, a.forward,
                                       {w * 0.51f, 0.30f, d * 0.51f},
                                       {crownC.x * 1.25f, crownC.y * 1.25f, crownC.z * 1.25f, 1.0f});
                    }
                    // Occasional towering side-mounted neon billboard
                    if (rng.next01() < 0.14f) {
                        Vec3 faceDir = a.right * (-float(side));
                        Vec3 bbPos = bCenter + faceDir * (w * 0.52f) + Vec3{0, rng.range(9.0f, 18.0f), 0};
                        Mat4 rot = Mat4::identity();
                        Vec3 bbRight = Vec3{0, 1, 0}.cross(faceDir).normalized();
                        rot.m[0] = bbRight.x; rot.m[1] = bbRight.y; rot.m[2] = bbRight.z;
                        rot.m[4] = 0;         rot.m[5] = 1;         rot.m[6] = 0;
                        rot.m[8] = faceDir.x; rot.m[9] = faceDir.y; rot.m[10] = faceDir.z;
                        BillboardInst bb;
                        bb.model = Mat4::translate(bbPos) * rot * Mat4::scale({11.5f, 4.3f, 1.0f});
                        bb.texIndex = rng.rangeInt(0, 3);
                        bb.glowColor = theme.neonAccent;
                        billboards.push_back(bb);
                    }
                }
            }

            vAccum += segLen;
        }

        // Start/finish checkered road strip + towering neon portal arch
        {
            const auto& s0 = samples[0];
            Vec3 p0 = s0.pos - s0.right * s0.halfWidth - s0.forward * 2.2f + Vec3{0, 0.045f, 0};
            Vec3 p1 = s0.pos + s0.right * s0.halfWidth - s0.forward * 2.2f + Vec3{0, 0.045f, 0};
            Vec3 p2 = s0.pos + s0.right * s0.halfWidth + s0.forward * 2.2f + Vec3{0, 0.045f, 0};
            Vec3 p3 = s0.pos - s0.right * s0.halfWidth + s0.forward * 2.2f + Vec3{0, 0.045f, 0};
            startMB.addQuad(p0, p1, p2, p3, {0, 1, 0}, {1, 1, 1, 1}, {0, 0}, {4, 0}, {4, 1}, {0, 1});

            // Start arch pillars & neon banner
            float ah = 10.6f;
            for (int side = -1; side <= 1; side += 2) {
                Vec3 colP = s0.pos + s0.right * (side * (s0.halfWidth + 1.8f)) + Vec3{0, ah * 0.5f, 0};
                addOrientedBox(propMB, colP, s0.right, {0, 1, 0}, s0.forward,
                               {0.7f, ah * 0.5f, 0.9f}, {0.10f, 0.12f, 0.16f, 1.0f});
                addOrientedBox(emMB, colP - s0.right * (side * 0.72f), s0.right, {0, 1, 0}, s0.forward,
                               {0.08f, ah * 0.48f, 0.25f},
                               {theme.neonAccent.x * 2.8f, theme.neonAccent.y * 2.8f, theme.neonAccent.z * 2.8f, 1.0f});
            }
            addOrientedBox(propMB, s0.pos + Vec3{0, ah, 0}, s0.right, {0, 1, 0}, s0.forward,
                           {s0.halfWidth + 2.6f, 0.9f, 0.9f}, {0.10f, 0.12f, 0.16f, 1.0f});
            addOrientedBox(emMB, s0.pos + Vec3{0, ah - 0.55f, 0} - s0.forward * 0.92f, s0.right, {0, 1, 0}, s0.forward,
                           {s0.halfWidth + 1.4f, 0.22f, 0.08f}, {3.2f, 3.2f, 3.2f, 1.0f});
            addOrientedBox(emMB, s0.pos + Vec3{0, ah + 0.55f, 0} - s0.forward * 0.92f, s0.right, {0, 1, 0}, s0.forward,
                           {s0.halfWidth + 1.4f, 0.20f, 0.08f},
                           {theme.lampColorA.x * 3.0f, theme.lampColorA.y * 3.0f, theme.lampColorA.z * 3.0f, 1.0f});
        }

        // Dark ground plane slab under the whole city so no void ever peeks behind curbs
        Vec3 gc{(mapMin.x + mapMax.x) * 0.5f, -4.8f, (mapMin.y + mapMax.y) * 0.5f};
        float gs = 900.0f;
        curbMB.addQuad({gc.x - gs, gc.y, gc.z + gs}, {gc.x + gs, gc.y, gc.z + gs},
                       {gc.x + gs, gc.y, gc.z - gs}, {gc.x - gs, gc.y, gc.z - gs},
                       {0, 1, 0}, {0.035f, 0.042f, 0.07f, 1.0f});

        // Finish portal banner for straight Drag Strip!
        if (isDragStrip) {
            TrackSample sf = sampleAtDist(dragFinishDist);
            float fh = 10.6f;
            for (int side = -1; side <= 1; side += 2) {
                Vec3 colP = sf.pos + sf.right * (side * (sf.halfWidth + 1.8f)) + Vec3{0, fh * 0.5f, 0};
                addOrientedBox(propMB, colP, sf.right, {0, 1, 0}, sf.forward, {0.7f, fh * 0.5f, 0.9f}, {0.10f, 0.12f, 0.16f, 1.0f});
                addOrientedBox(emMB, colP - sf.right * (side * 0.72f), sf.right, {0, 1, 0}, sf.forward, {0.08f, fh * 0.48f, 0.25f}, {3.2f, 1.1f, 2.8f, 1.0f});
            }
            addOrientedBox(propMB, sf.pos + Vec3{0, fh, 0}, sf.right, {0, 1, 0}, sf.forward, {sf.halfWidth + 2.6f, 0.9f, 0.9f}, {0.10f, 0.12f, 0.16f, 1.0f});
            addOrientedBox(emMB, sf.pos + Vec3{0, fh - 0.5f, 0} - sf.forward * 0.92f, sf.right, {0, 1, 0}, sf.forward, {sf.halfWidth + 1.4f, 0.24f, 0.08f}, {1.2f, 3.2f, 2.2f, 1.0f});
            // Iconic lit Art Deco skyline spire straight ahead at end of drag strip!
            bldMB.addBox({0, 82.0f, 1140.0f}, {32.0f, 86.0f, 24.0f}, {0.75f, 0.80f, 0.98f, 1.0f}, 4.0f, 9.0f);
            emMB.addBox({0, 174.0f, 1140.0f}, {4.0f, 12.0f, 4.0f}, {0.6f, 2.2f, 3.0f, 1.0f});
            emMB.addBox({0, 168.0f, 1140.0f}, {33.0f, 0.8f, 25.0f}, {2.6f, 0.8f, 2.2f, 1.0f});
        }

        // Distant skyline silhouette ring around the whole map for epic midnight atmosphere
        Vec2 mapCenter = (mapMin + mapMax) * 0.5f;
        float mapRad = std::max(mapMax.x - mapMin.x, mapMax.y - mapMin.y) * 0.62f + 120.0f;
        for (int i = 0; i < 42; ++i) {
            float a = (float(i) / 42.0f) * TWO_PI + rng.range(-0.04f, 0.04f);
            float r = mapRad + rng.range(10.0f, 130.0f);
            float w = rng.range(24.0f, 54.0f);
            float d = rng.range(24.0f, 50.0f);
            float h = rng.range(70.0f, 210.0f);
            Vec3 c{mapCenter.x + std::cos(a) * r, -16.0f + h * 0.5f, mapCenter.y + std::sin(a) * r};
            bldMB.addBox(c, {w * 0.5f, h * 0.5f, d * 0.5f}, {0.65f, 0.72f, 0.95f, 1.0f}, 3.0f, std::round(h / 20.0f));
            if (rng.next01() < 0.45f) {
                Vec3 bc = (rng.next01() < 0.5f) ? theme.lampColorA : theme.lampColorB;
                emMB.addBox({c.x, -16.0f + h - 0.5f, c.z}, {w * 0.49f, 0.42f, d * 0.49f},
                            {bc.x * 1.1f, bc.y * 1.1f, bc.z * 1.1f, 1.0f});
            }
        }

        // Shared unit billboard quad (-0.5..0.5 in X/Y)
        MeshBuilder qmb;
        qmb.addQuad({-0.5f, -0.5f, 0}, {0.5f, -0.5f, 0}, {0.5f, 0.5f, 0}, {-0.5f, 0.5f, 0},
                    {0, 0, 1}, {1, 1, 1, 1}, {0, 0}, {1, 0}, {1, 1}, {0, 1});
        qmb.toMesh(billboardQuad);

        roadMB.toMesh(roadMesh);
        curbMB.toMesh(curbMesh);
        barMB.toMesh(barrierMesh);
        bldMB.toMesh(buildingMesh);
        propMB.toMesh(propMesh);
        emMB.toMesh(emissiveMesh);
        startMB.toMesh(startLineMesh);
    }
};

} // namespace au
