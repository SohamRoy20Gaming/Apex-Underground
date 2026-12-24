#pragma once
#include "math.hpp"
#include "mesh.hpp"
#include "track.hpp"
#include <vector>
#include <string>
#include <cmath>

namespace au {

struct CarSpec {
    std::string name;
    std::string subtitle;
    int price = 0;
    float baseAccel = 22.0f;
    float baseTopSpeed = 68.0f;   // m/s (~245 km/h)
    float baseGrip = 1.0f;
    float baseDrift = 1.0f;
    float length = 4.45f;
    float width = 1.92f;
    float cabinHeight = 1.26f;
    float hoodHeight = 0.72f;
    float cabinStart = -0.35f;    // Z offset of rear cabin edge
    float cabinEnd = 0.55f;       // Z offset of front windshield base
};

inline const std::vector<CarSpec>& getCarSpecs() {
    static const std::vector<CarSpec> specs = {
        {"VORTEX GT-R",   "AWD STREET ICON",      0,     24.5f, 70.0f, 1.12f, 1.00f, 4.55f, 1.94f, 1.30f, 0.75f, -0.45f, 0.62f},
        {"KAZE RX-S",     "ROTARY DRIFT WEAPON",  3500,  26.0f, 73.0f, 1.04f, 1.26f, 4.32f, 1.96f, 1.20f, 0.68f, -0.55f, 0.58f},
        {"APEX SUPR-X",   "TWIN-TURBO MONSTER",   6500,  27.8f, 79.0f, 1.06f, 1.10f, 4.52f, 2.02f, 1.24f, 0.72f, -0.50f, 0.45f},
        {"STRIKE EVO-9",  "TURBO RALLY BEAST",    9500,  30.0f, 76.0f, 1.25f, 1.18f, 4.42f, 1.96f, 1.36f, 0.76f, -0.38f, 0.68f}
    };
    return specs;
}

inline const std::vector<Vec3>& getPaintPalette() {
    static const std::vector<Vec3> c = {
        {0.08f, 0.46f, 0.96f}, // Bayview Blue
        {0.92f, 0.10f, 0.18f}, // Crimson Red
        {0.98f, 0.50f, 0.06f}, // Underground Orange
        {0.10f, 0.82f, 0.34f}, // Acid Lime
        {0.62f, 0.14f, 0.92f}, // Midnight Violet
        {0.96f, 0.82f, 0.10f}, // Street Gold
        {0.08f, 0.82f, 0.88f}, // Electric Cyan
        {0.92f, 0.93f, 0.96f}, // Pearl White
        {0.10f, 0.11f, 0.14f}, // Stealth Obsidian
        {0.96f, 0.16f, 0.62f}  // Tokyo Magenta
    };
    return c;
}

inline const std::vector<Vec3>& getNeonPalette() {
    static const std::vector<Vec3> c = {
        {0.0f, 0.0f, 0.0f},    // Off
        {0.0f, 0.90f, 1.0f},   // Neon Cyan
        {0.18f, 0.38f, 1.0f},  // Electric Blue
        {1.0f, 0.12f, 0.72f},  // Hot Magenta
        {0.20f, 1.0f, 0.32f},  // Acid Green
        {1.0f, 0.46f, 0.08f},  // Blaze Orange
        {1.0f, 0.10f, 0.14f},  // Blood Red
        {0.85f, 0.92f, 1.0f}   // Ice White
    };
    return c;
}

inline const std::vector<Vec3>& getRimColors() {
    static const std::vector<Vec3> c = {
        {0.82f, 0.84f, 0.88f}, // Chrome Silver
        {0.12f, 0.13f, 0.16f}, // Matte Black
        {0.92f, 0.72f, 0.24f}, // Racing Gold
        {0.0f, 0.88f, 1.0f},   // Neon Cyan
        {0.95f, 0.18f, 0.26f}  // Anodized Red
    };
    return c;
}

struct CarCustom {
    int paintIdx = 0;
    int neonIdx = 1;
    int rimColorIdx = 2;
    int spoilerStyle = 2;   // 0=None, 1=Lip, 2=GT Wing, 3=Double Drag
    int vinylStyle = 1;     // 0=Clean, 1=Center Stripes, 2=Side Slash, 3=Two-Tone Hood
    int bodyKit = 1;        // 0=Street, 1=Widebody
    int roofScoop = 1;      // 0=None, 1=Rally Roof Scoop (classic NFSU!)
    int engineLvl = 0;      // 0..3
    int turboLvl = 0;       // 0..3
    int tireLvl = 0;        // 0..3
    int nosLvl = 0;         // 0..3
};

struct CarMeshSet {
    Mesh body;          // painted metal parts (shader applies clearcoat!)
    Mesh darkTrim;      // chassis, diffuser, splitter, interior, tires
    Mesh glass;         // tinted reflective windows
    Mesh rims;          // wheel spokes & hubs (separate for spinning!)
    Mesh headlights;    // emissive front headlights
    Mesh taillights;    // emissive rear taillights (brightens on brake!)
    Mesh vinyl;         // contrasting decal/stripe panels
    int builtSpec = -1;
    CarCustom builtCustom;

    void build(int specIdx, const CarCustom& cu) {
        builtSpec = specIdx;
        builtCustom = cu;
        const auto& sp = getCarSpecs()[specIdx % (int)getCarSpecs().size()];
        Vec3 paint = getPaintPalette()[cu.paintIdx % (int)getPaintPalette().size()];
        Vec3 rimCol = getRimColors()[cu.rimColorIdx % (int)getRimColors().size()];
        Vec3 vinylCol = (cu.paintIdx == 7) ? Vec3{0.10f, 0.14f, 0.25f} : Vec3{0.94f, 0.96f, 1.0f};
        if (cu.paintIdx == 0) vinylCol = {0.95f, 0.97f, 1.0f};
        if (cu.paintIdx == 8) vinylCol = {1.0f, 0.28f, 0.10f};
        if (cu.paintIdx == 1) vinylCol = {0.10f, 0.11f, 0.14f};

        float hw = sp.width * 0.5f + (cu.bodyKit ? 0.10f : 0.0f);
        float hl = sp.length * 0.5f;
        Vec4 pCol{paint.x, paint.y, paint.z, 1.0f};
        Vec4 dCol{0.07f, 0.08f, 0.10f, 1.0f};
        Vec4 carbonCol{0.11f, 0.12f, 0.15f, 1.0f};
        Vec4 gCol{0.06f, 0.10f, 0.16f, 0.92f};
        Vec4 vCol{vinylCol.x, vinylCol.y, vinylCol.z, 1.0f};

        MeshBuilder bodyMB, trimMB, glassMB, rimMB, hlMB, tlMB, vinMB;

        // Lower widebody chassis hull (wider & sleeker with lower stance!)
        float fw = hw + (cu.bodyKit ? 0.09f : 0.02f);
        bodyMB.addTrapezoid(
            {-fw, 0.22f, -hl + 0.08f}, { fw, 0.22f, -hl + 0.08f}, { fw, 0.20f, hl - 0.14f}, {-fw, 0.20f, hl - 0.14f},
            {-hw + 0.05f, sp.hoodHeight, -hl + 0.14f}, { hw - 0.05f, sp.hoodHeight, -hl + 0.14f},
            { hw - 0.12f, sp.hoodHeight - 0.07f, hl - 0.06f}, {-hw + 0.12f, sp.hoodHeight - 0.07f, hl - 0.06f},
            pCol
        );

        // Front nose bumper bevel (aggressive wedge nose)
        bodyMB.addTrapezoid(
            {-fw + 0.04f, 0.17f, hl - 0.16f}, { fw - 0.04f, 0.17f, hl - 0.16f}, { hw - 0.16f, 0.18f, hl + 0.10f}, {-hw + 0.16f, 0.18f, hl + 0.10f},
            {-hw + 0.10f, sp.hoodHeight - 0.07f, hl - 0.06f}, { hw - 0.10f, sp.hoodHeight - 0.07f, hl - 0.06f},
            { hw - 0.22f, sp.hoodHeight - 0.21f, hl + 0.07f}, {-hw + 0.22f, sp.hoodHeight - 0.21f, hl + 0.07f},
            pCol
        );

        // Tapered integrated side skirts (no blocky floating fender boxes clipping tires!)
        for (int s = -1; s <= 1; s += 2) {
            float xIn = s * (fw - 0.04f);
            float xOut = s * (fw + (cu.bodyKit ? 0.06f : 0.01f));
            // Lower aero skirt between front & rear wheels
            trimMB.addBox({(xIn + xOut) * 0.5f, 0.17f, 0.0f}, {0.065f, 0.05f, hl * 0.44f}, carbonCol);
            // Subtle body shoulder crease running full flank
            bodyMB.addBox({s * (hw - 0.01f), sp.hoodHeight - 0.16f, 0.0f}, {0.065f, 0.11f, hl * 0.62f}, pCol);
            // Dark recessed wheel well arch backers so tires never look clipped into paint
            float zF = sp.length * 0.30f;
            float zR = -sp.length * 0.31f;
            trimMB.addBox({s * (fw - 0.16f), 0.36f, zF}, {0.14f, 0.24f, 0.39f}, {0.02f, 0.02f, 0.03f, 1.0f});
            trimMB.addBox({s * (fw - 0.16f), 0.36f, zR}, {0.14f, 0.24f, 0.39f}, {0.02f, 0.02f, 0.03f, 1.0f});
        }

        // Front splitter & aggressive grille
        trimMB.addBox({0, 0.15f, hl + 0.02f}, {hw - 0.08f, 0.04f, 0.24f}, carbonCol);
        trimMB.addBox({0, 0.34f, hl + 0.05f}, {hw * 0.50f, 0.12f, 0.04f}, {0.03f, 0.03f, 0.04f, 1.0f});
        // Rear diffuser & dual/quad exhaust tips
        trimMB.addBox({0, 0.21f, -hl - 0.01f}, {hw - 0.12f, 0.09f, 0.10f}, carbonCol);
        for (int s = -1; s <= 1; s += 2) {
            trimMB.addCylinderX({s * 0.52f, 0.20f, -hl - 0.08f}, 0.07f, 0.07f, 8, {0.55f, 0.58f, 0.65f, 1.0f}, {0.08f, 0.08f, 0.1f, 1.0f});
            if (cu.bodyKit) {
                trimMB.addCylinderX({s * 0.36f, 0.20f, -hl - 0.08f}, 0.06f, 0.06f, 8, {0.55f, 0.58f, 0.65f, 1.0f}, {0.08f, 0.08f, 0.1f, 1.0f});
            }
        }

        // Hood scoop / power bulge
        if (specIdx == 1 || specIdx == 3 || cu.turboLvl >= 2) {
            trimMB.addBox({0, sp.hoodHeight + 0.01f, hl * 0.44f}, {0.34f, 0.05f, 0.46f}, carbonCol);
        }

        // Cabin greenhouse (dark glass core + painted roof cap)
        float cwBot = hw - 0.16f;
        float cwTop = hw - 0.34f;
        glassMB.addTrapezoid(
            {-cwBot, sp.hoodHeight - 0.02f, sp.cabinStart - 0.65f}, { cwBot, sp.hoodHeight - 0.02f, sp.cabinStart - 0.65f},
            { cwBot, sp.hoodHeight - 0.02f, sp.cabinEnd + 0.46f},   {-cwBot, sp.hoodHeight - 0.02f, sp.cabinEnd + 0.46f},
            {-cwTop, sp.cabinHeight - 0.04f, sp.cabinStart - 0.12f}, { cwTop, sp.cabinHeight - 0.04f, sp.cabinStart - 0.12f},
            { cwTop, sp.cabinHeight - 0.04f, sp.cabinEnd - 0.12f},   {-cwTop, sp.cabinHeight - 0.04f, sp.cabinEnd - 0.12f},
            gCol
        );
        // Painted roof panel (or carbon two-tone!)
        Vec4 roofCol = (cu.vinylStyle == 3) ? carbonCol : pCol;
        float roofZ = (sp.cabinStart + sp.cabinEnd) * 0.5f - 0.12f;
        bodyMB.addBox({0, sp.cabinHeight - 0.01f, roofZ},
                      {cwTop + 0.03f, 0.045f, (sp.cabinEnd - sp.cabinStart) * 0.5f + 0.04f}, roofCol);

        // Iconic NFS Underground roof scoop!
        if (cu.roofScoop > 0) {
            bodyMB.addTrapezoid(
                {-0.18f, sp.cabinHeight + 0.02f, roofZ - 0.28f}, { 0.18f, sp.cabinHeight + 0.02f, roofZ - 0.28f},
                { 0.15f, sp.cabinHeight + 0.02f, roofZ + 0.22f}, {-0.15f, sp.cabinHeight + 0.02f, roofZ + 0.22f},
                {-0.10f, sp.cabinHeight + 0.08f, roofZ - 0.18f}, { 0.10f, sp.cabinHeight + 0.08f, roofZ - 0.18f},
                { 0.14f, sp.cabinHeight + 0.14f, roofZ + 0.22f}, {-0.14f, sp.cabinHeight + 0.14f, roofZ + 0.22f},
                (cu.vinylStyle == 3) ? carbonCol : pCol
            );
            // Dark intake opening on front face of scoop
            trimMB.addBox({0, sp.cabinHeight + 0.08f, roofZ + 0.22f}, {0.11f, 0.045f, 0.02f}, {0.02f, 0.02f, 0.03f, 1.0f});
        }

        // Rear "UNDRGND" illuminated license plate panel
        trimMB.addBox({0, 0.38f, -hl + 0.02f}, {0.34f, 0.10f, 0.03f}, {0.08f, 0.12f, 0.16f, 1.0f});
        hlMB.addBox({0, 0.38f, -hl + 0.005f}, {0.26f, 0.065f, 0.015f}, {0.82f, 0.96f, 1.0f, 1.0f});

        // Side mirrors
        for (int s = -1; s <= 1; s += 2) {
            bodyMB.addBox({s * (cwBot + 0.15f), sp.hoodHeight + 0.10f, sp.cabinEnd + 0.06f},
                          {0.11f, 0.06f, 0.09f}, pCol);
        }

        // Spoilers
        if (cu.spoilerStyle == 1) {
            // Subtle street lip
            bodyMB.addBox({0, sp.hoodHeight + 0.07f, -hl + 0.12f}, {hw - 0.10f, 0.06f, 0.18f}, pCol);
        } else if (cu.spoilerStyle == 2) {
            // Iconic GT Wing!
            for (int s = -1; s <= 1; s += 2) {
                trimMB.addBox({s * 0.55f, sp.hoodHeight + 0.24f, -hl + 0.20f}, {0.04f, 0.24f, 0.14f}, carbonCol);
                trimMB.addBox({s * (hw - 0.02f), sp.hoodHeight + 0.46f, -hl + 0.18f}, {0.03f, 0.14f, 0.24f}, pCol);
            }
            trimMB.addBox({0, sp.hoodHeight + 0.47f, -hl + 0.16f}, {hw, 0.035f, 0.22f}, carbonCol);
        } else if (cu.spoilerStyle == 3) {
            // Double-deck drag wing
            for (int s = -1; s <= 1; s += 2) {
                trimMB.addBox({s * 0.60f, sp.hoodHeight + 0.34f, -hl + 0.18f}, {0.04f, 0.34f, 0.18f}, carbonCol);
                trimMB.addBox({s * (hw + 0.04f), sp.hoodHeight + 0.62f, -hl + 0.16f}, {0.03f, 0.20f, 0.28f}, pCol);
            }
            trimMB.addBox({0, sp.hoodHeight + 0.46f, -hl + 0.20f}, {hw + 0.02f, 0.035f, 0.20f}, carbonCol);
            trimMB.addBox({0, sp.hoodHeight + 0.68f, -hl + 0.10f}, {hw + 0.05f, 0.035f, 0.24f}, pCol);
        }

        // Vinyl liveries (flush paper-thin decal strips, +Y CCW winding!)
        if (cu.vinylStyle == 1) {
            // Classic twin racing stripes flush with hood/roof/trunk
            for (int s = -1; s <= 1; s += 2) {
                float sx = s * 0.17f;
                float sw = 0.095f;
                // Hood stripe (follows exact downward hood slope!)
                vinMB.addQuad({sx - sw, sp.hoodHeight - 0.062f, hl - 0.08f},
                              {sx + sw, sp.hoodHeight - 0.062f, hl - 0.08f},
                              {sx + sw, sp.hoodHeight + 0.006f, hl * 0.22f},
                              {sx - sw, sp.hoodHeight + 0.006f, hl * 0.22f},
                              Vec3{0, 1, 0.08f}.normalized(), vCol);
                // Roof stripe
                float rZ0 = sp.cabinStart - 0.18f, rZ1 = sp.cabinEnd - 0.10f;
                vinMB.addQuad({sx - sw, sp.cabinHeight + 0.042f, rZ1},
                              {sx + sw, sp.cabinHeight + 0.042f, rZ1},
                              {sx + sw, sp.cabinHeight + 0.042f, rZ0},
                              {sx - sw, sp.cabinHeight + 0.042f, rZ0},
                              {0, 1, 0}, vCol);
                // Rear trunk stripe
                vinMB.addQuad({sx - sw, sp.hoodHeight + 0.008f, -hl * 0.44f},
                              {sx + sw, sp.hoodHeight + 0.008f, -hl * 0.44f},
                              {sx + sw, sp.hoodHeight + 0.008f, -hl + 0.16f},
                              {sx - sw, sp.hoodHeight + 0.008f, -hl + 0.16f},
                              {0, 1, 0}, vCol);
            }
        } else if (cu.vinylStyle == 2) {
            // Diagonal underground side slash graphics
            for (int s = -1; s <= 1; s += 2) {
                float sx = s * (fw + 0.015f);
                if (s > 0) {
                    vinMB.addQuad({sx, 0.28f, hl * 0.25f}, {sx, 0.28f, -hl * 0.68f},
                                  {sx, 0.56f, -hl * 0.80f}, {sx, 0.56f, hl * 0.05f},
                                  {1, 0, 0}, vCol);
                    vinMB.addQuad({sx, 0.28f, hl * 0.60f}, {sx, 0.28f, hl * 0.35f},
                                  {sx, 0.48f, hl * 0.20f}, {sx, 0.48f, hl * 0.46f},
                                  {1, 0, 0}, vCol);
                } else {
                    vinMB.addQuad({sx, 0.28f, -hl * 0.68f}, {sx, 0.28f, hl * 0.25f},
                                  {sx, 0.56f, hl * 0.05f}, {sx, 0.56f, -hl * 0.80f},
                                  {-1, 0, 0}, vCol);
                    vinMB.addQuad({sx, 0.28f, hl * 0.35f}, {sx, 0.28f, hl * 0.60f},
                                  {sx, 0.48f, hl * 0.46f}, {sx, 0.48f, hl * 0.20f},
                                  {-1, 0, 0}, vCol);
                }
            }
        } else if (cu.vinylStyle == 3) {
            // Two-tone carbon hood accent flush with slope (+Y CCW)
            vinMB.addQuad({-hw * 0.46f, sp.hoodHeight - 0.062f, hl - 0.08f},
                          { hw * 0.46f, sp.hoodHeight - 0.062f, hl - 0.08f},
                          { hw * 0.52f, sp.hoodHeight + 0.006f, hl * 0.22f},
                          {-hw * 0.52f, sp.hoodHeight + 0.006f, hl * 0.22f},
                          Vec3{0, 1, 0.08f}.normalized(), carbonCol);
        }

        // Headlights (aggressive dual HID eyes!)
        for (int s = -1; s <= 1; s += 2) {
            hlMB.addBox({s * (hw - 0.34f), sp.hoodHeight - 0.22f, hl + 0.06f}, {0.22f, 0.065f, 0.04f}, {2.8f, 3.0f, 3.6f, 1.0f});
        }
        // Taillights (iconic quad circle/bar LEDs!)
        if (specIdx == 0) {
            for (int s = -1; s <= 1; s += 2) {
                tlMB.addBox({s * (hw - 0.30f), sp.hoodHeight - 0.16f, -hl + 0.03f}, {0.11f, 0.09f, 0.05f}, {2.6f, 0.14f, 0.18f, 1.0f});
                tlMB.addBox({s * (hw - 0.56f), sp.hoodHeight - 0.16f, -hl + 0.03f}, {0.10f, 0.08f, 0.05f}, {2.6f, 0.14f, 0.18f, 1.0f});
            }
        } else {
            for (int s = -1; s <= 1; s += 2) {
                tlMB.addBox({s * (hw - 0.38f), sp.hoodHeight - 0.16f, -hl + 0.03f}, {0.26f, 0.065f, 0.05f}, {2.8f, 0.12f, 0.18f, 1.0f});
            }
        }

        // Single wheel mesh centered at origin (instanced 4x with spin & steer!)
        MeshBuilder wTrim, wRim;
        wTrim.addCylinderX({0, 0, 0}, 0.34f, 0.28f, 16, {0.06f, 0.06f, 0.07f, 1.0f}, {0.08f, 0.08f, 0.09f, 1.0f});
        // Deep-dish alloy rim & 5 bold spokes (flush with solid tire sidewall!)
        Vec4 rCol{rimCol.x, rimCol.y, rimCol.z, 1.0f};
        wRim.addCylinderX({0, 0, 0}, 0.23f, 0.292f, 14, rCol, {0.14f, 0.15f, 0.18f, 1.0f});
        for (int k = 0; k < 5; ++k) {
            float a = (float(k) / 5.0f) * TWO_PI;
            float cy = std::cos(a) * 0.12f, cz = std::sin(a) * 0.12f;
            wRim.addBox({0, cy, cz}, {0.152f, 0.028f, 0.028f}, rCol);
        }
        // Center hub
        wRim.addCylinderX({0, 0, 0}, 0.06f, 0.304f, 8, {0.85f, 0.88f, 0.92f, 1.0f}, {0.9f, 0.9f, 0.95f, 1.0f});

        // Pack tire into static rims mesh? We separate tire+rim in renderer by returning wheel meshes from a dedicated method.
        bodyMB.toMesh(body);
        trimMB.toMesh(darkTrim);
        glassMB.toMesh(glass);
        hlMB.toMesh(headlights);
        tlMB.toMesh(taillights);
        vinMB.toMesh(vinyl);
        wRim.toMesh(rims); // wheel spokes
        (void)wTrim;
    }
};

struct CarState {
    int id = 0;
    int specIdx = 0;
    CarCustom custom;
    bool isPlayer = false;
    std::string driverName = "PLAYER";

    // Spatial state
    Vec3 pos{0, 0, 0};
    Vec3 vel{0, 0, 0};
    float yaw = 0.0f;           // 0 faces +Z
    float angularVel = 0.0f;
    float steerAngle = 0.0f;    // visual front wheel angle
    float wheelSpin = 0.0f;
    float pitch = 0.0f;         // squat/dive
    float roll = 0.0f;          // body roll
    float speed = 0.0f;         // signed forward speed m/s
    float lateralSpeed = 0.0f;

    // Drivetrain
    int gear = 1;               // 1..6
    float rpm = 0.18f;          // 0..1
    float throttle = 0.0f;
    float brake = 0.0f;
    float turboSpool = 0.0f;
    float shiftTimer = 0.0f;
    float backfireTimer = 0.0f;

    // NOS
    float nos = 1.0f;           // 0..1 normalized
    bool nosActive = false;

    // Drifting & Scoring
    bool drifting = false;
    float slipAngle = 0.0f;         // unsigned radians (0..PI/2)
    float signedSlipAngle = 0.0f;   // signed radians (atan2(vel.dot(car.right()), fwdVel); positive on right turns)
    float driftTimer = 0.0f;
    float driftComboScore = 0.0f;   // RAW unmultiplied active combo points
    float driftTotalScore = 0.0f;   // banked total drift score
    float driftMultiplier = 1.0f;   // X1..X5 derived strictly from raw driftComboScore
    float driftBankFade = 0.0f;
    float driftLostFade = 0.0f;
    float lastBankedScore = 0.0f;
    float lastBankedRaw = 0.0f;
    float lastBankedMult = 1.0f;
    float bestSingleDrift = 0.0f;
    float stylePoints = 0.0f;       // live NFSU Style Points accumulator

    static float driftMultiplierForRaw(float rawCombo) {
        if (rawCombo >= 1750.0f) return 5.0f;
        if (rawCombo >= 1100.0f) return 4.0f;
        if (rawCombo >= 600.0f)  return 3.0f;
        if (rawCombo >= 250.0f)  return 2.0f;
        return 1.0f;
    }

    static float nextDriftMultiplierThreshold(float rawCombo) {
        if (rawCombo < 250.0f)  return 250.0f;
        if (rawCombo < 600.0f)  return 600.0f;
        if (rawCombo < 1100.0f) return 1100.0f;
        if (rawCombo < 1750.0f) return 1750.0f;
        return 0.0f; // already maxed at X5
    }

    float activeDriftScore() const { return driftComboScore * driftMultiplier; }
    float liveDriftTotal() const { return driftTotalScore + activeDriftScore(); }

    void bankActiveDrift() {
        float banked = driftComboScore * driftMultiplier;
        if (banked >= 50.0f) {
            lastBankedScore = banked;
            lastBankedRaw = driftComboScore;
            lastBankedMult = driftMultiplier;
            if (banked > bestSingleDrift) bestSingleDrift = banked;
            driftTotalScore += banked;
            driftBankFade = 1.0f;
        }
        driftComboScore = 0.0f;
        driftMultiplier = 1.0f;
        driftTimer = 0.0f;
    }

    // Drag race state
    float dragOverrev = 0.0f;
    bool engineBlown = false;
    float shiftCalloutTimer = 0.0f;
    std::string shiftCallout;
    Vec4 shiftCalloutCol{1, 1, 1, 1};

    // Race progress
    int trackHint = 0;
    float trackS = 0.0f;
    float lateralOffset = 0.0f;
    float prevTrackS = 0.0f;
    int lap = 1;                // 1..totalLaps
    float totalProgress = 0.0f; // lap * len + s
    float currentLapTime = 0.0f;
    float bestLapTime = 0.0f;
    float finishTime = 0.0f;
    bool finished = false;
    bool eliminated = false;
    bool wrongWay = false;
    int place = 1;              // 1..4
    float topSpeedKmh = 0.0f;
    float impactCooldown = 0.0f;
    float scrapeIntensity = 0.0f;

    // AI personality
    float aiTargetLane = 0.0f;
    float aiLaneTimer = 0.0f;
    float aiSkill = 1.0f;

    // Visual mesh cache
    CarMeshSet meshes;

    Vec3 forward() const { return {std::sin(yaw), 0.0f, std::cos(yaw)}; }
    Vec3 right() const { return {std::cos(yaw), 0.0f, -std::sin(yaw)}; }

    float speedKmh() const { return std::abs(vel.len()) * 3.6f; }

    float topSpeedMS() const {
        const auto& sp = getCarSpecs()[specIdx % (int)getCarSpecs().size()];
        return sp.baseTopSpeed + custom.engineLvl * 5.2f + custom.turboLvl * 3.5f;
    }

    float accelPower() const {
        const auto& sp = getCarSpecs()[specIdx % (int)getCarSpecs().size()];
        return sp.baseAccel + custom.engineLvl * 3.2f + custom.turboLvl * 2.5f;
    }

    void resetAt(const Track& track, float sOffset, float laneOffset) {
        TrackSample ts = track.sampleAtDist(sOffset);
        pos = ts.pos + ts.right * laneOffset;
        pos.y += 0.02f;
        yaw = std::atan2(ts.forward.x, ts.forward.z);
        vel = {0, 0, 0};
        angularVel = 0; steerAngle = 0; speed = 0; lateralSpeed = 0;
        pitch = 0; roll = 0; gear = 1; rpm = 0.16f;
        throttle = 0; brake = 0; turboSpool = 0; shiftTimer = 0; backfireTimer = 0;
        nos = 1.0f; nosActive = false;
        drifting = false; slipAngle = 0; signedSlipAngle = 0; driftTimer = 0; driftComboScore = 0;
        driftTotalScore = 0; driftMultiplier = 1.0f; driftBankFade = 0; driftLostFade = 0;
        lastBankedScore = 0; lastBankedRaw = 0; lastBankedMult = 1.0f; bestSingleDrift = 0;
        stylePoints = 0.0f;
        dragOverrev = 0.0f; engineBlown = false; shiftCalloutTimer = 0.0f; shiftCallout.clear();
        trackHint = track.findNearestSample(pos);
        trackS = sOffset;
        prevTrackS = sOffset;
        lateralOffset = laneOffset;
        lap = 1;
        totalProgress = sOffset;
        if (sOffset > track.totalLength * 0.85f) totalProgress = sOffset - track.totalLength;
        currentLapTime = 0; bestLapTime = 0; finishTime = 0;
        finished = false; eliminated = false; wrongWay = false; topSpeedKmh = 0;
        impactCooldown = 0; scrapeIntensity = 0;
    }

    struct Events {
        bool shifted = false;
        bool wallHit = false;
        bool driftLost = false;
        float wallHitForce = 0.0f;
        bool lapDone = false;
        bool raceDone = false;
        Vec3 sparkPos{0, 0, 0};
    };

    Events stepPhysics(float dt, float inThrottle, float inBrake, float inSteer,
                       bool inHandbrake, bool inNos, const Track& track,
                       bool raceLive, float draftBonus = 0.0f) {
        Events ev{};
        const auto& sp = getCarSpecs()[specIdx % (int)getCarSpecs().size()];

        impactCooldown = std::max(0.0f, impactCooldown - dt);
        backfireTimer = std::max(0.0f, backfireTimer - dt);
        driftBankFade = std::max(0.0f, driftBankFade - dt * 0.8f);
        driftLostFade = std::max(0.0f, driftLostFade - dt * 0.85f);
        scrapeIntensity = std::max(0.0f, scrapeIntensity - dt * 3.0f);

        if (!raceLive) {
            throttle = inThrottle * 0.4f;
            rpm = dampf(rpm, 0.16f + inThrottle * 0.72f, 9.0f, dt);
            brake = 1.0f;
            vel = {0, 0, 0};
            return ev;
        }

        throttle = clampf(inThrottle, 0.0f, 1.0f);
        brake = clampf(inBrake, 0.0f, 1.0f);

        Vec3 fwd = forward();
        Vec3 rgt = right();
        float fwdVel = vel.dot(fwd);
        float latVel = vel.dot(rgt);
        speed = fwdVel;
        lateralSpeed = latVel;
        float absSpd = std::abs(fwdVel);

        // Smooth visual steering angle
        float targetSteer = inSteer * lerpf(0.55f, 0.28f, clampf(absSpd / 65.0f, 0.0f, 1.0f));
        steerAngle = dampf(steerAngle, targetSteer, 14.0f, dt);

        // --- Gearbox & RPM ---
        float maxSpd = topSpeedMS();
        float nosCapMult = 1.0f + custom.nosLvl * 0.22f;
        nosActive = inNos && nos > 0.015f && throttle > 0.1f && fwdVel > 2.0f;
        if (nosActive) {
            float drainRate = 0.22f / nosCapMult;
            nos = std::max(0.0f, nos - drainRate * dt);
            maxSpd *= 1.18f + custom.nosLvl * 0.03f;
        } else {
            nos = std::min(1.0f, nos + 0.012f * dt); // slow trickle recharge
        }

        static const float gearMaxRatio[7] = {0.0f, 0.22f, 0.37f, 0.54f, 0.71f, 0.87f, 1.08f};
        if (shiftTimer > 0.0f) shiftTimer -= dt;
        float spdRatio = absSpd / std::max(10.0f, maxSpd);
        int desiredGear = gear;
        // Clean hysteresis so gears never rapidly hunt back & forth at shift points
        if (gear < 6 && spdRatio > gearMaxRatio[gear]) {
            desiredGear = gear + 1;
        } else if (gear > 1 && spdRatio < gearMaxRatio[gear - 1] * 0.82f) {
            desiredGear = gear - 1;
        }
        if (desiredGear > gear && shiftTimer <= 0.0f && fwdVel > 3.0f) {
            gear = desiredGear;
            shiftTimer = 0.14f;
            backfireTimer = 0.16f;
            ev.shifted = true;
        } else if (desiredGear < gear && shiftTimer <= 0.0f) {
            gear = desiredGear;
            shiftTimer = 0.10f;
        }
        float gLo = gear > 1 ? gearMaxRatio[gear - 1] * 0.72f : 0.0f;
        float gHi = gearMaxRatio[gear];
        float targetRpm = clampf((spdRatio - gLo) / std::max(0.08f, gHi - gLo), 0.16f, 0.99f);
        if (nosActive) targetRpm = std::min(1.0f, targetRpm + 0.08f);
        if (shiftTimer > 0.0f) targetRpm = std::max(0.28f, targetRpm - 0.22f);
        rpm = dampf(rpm, targetRpm, 12.0f, dt);

        // Turbo spool
        float targetSpool = (throttle > 0.5f ? clampf((rpm - 0.35f) * 1.6f, 0.0f, 1.0f) : 0.0f);
        if (nosActive) targetSpool = 1.0f;
        turboSpool = dampf(turboSpool, targetSpool, targetSpool > turboSpool ? 4.2f : 8.0f, dt);

        // --- Longitudinal acceleration ---
        float torqueCurve = 0.72f + 0.38f * std::sin(clampf(rpm, 0.0f, 1.0f) * PI);
        float engForce = accelPower() * torqueCurve * throttle * (shiftTimer > 0.0f ? 0.35f : 1.0f);
        if (nosActive) engForce += (18.5f + custom.nosLvl * 4.0f);
        engForce += draftBonus * 9.0f;

        // Braking & reversing
        float brakeForce = 0.0f;
        if (brake > 0.05f) {
            if (fwdVel > 1.5f) brakeForce = -42.0f * brake;
            else engForce -= 14.0f * brake;
        }
        if (inHandbrake && absSpd > 2.0f) {
            brakeForce -= 6.5f * (fwdVel > 0 ? 1.0f : -1.0f);
        }

        // Aerodynamic drag & rolling resistance (realistic scaling so cars pull smoothly through all 6 gears!)
        float drag = 0.0038f * fwdVel * std::abs(fwdVel) + 0.08f * fwdVel;
        if (fwdVel > maxSpd) drag += (fwdVel - maxSpd) * 5.2f;

        // Apply longitudinal forces in WORLD space along the car's CURRENT heading
        // (Preserving world-space velocity is what creates real, natural slip angles when steering!)
        float longAccel = (engForce + brakeForce - drag);
        vel += fwd * (longAccel * dt);
        vel.y = 0.0f;

        // --- Arcade-sim steering & true world-space NFS: Underground drift physics ---
        float turnFactor = clampf(absSpd / 10.0f, 0.0f, 1.0f);
        float speedSteerDamp = lerpf(1.0f, 0.58f, clampf(absSpd / 85.0f, 0.0f, 1.0f));
        float baseTurnRate = 2.45f * (0.88f + sp.baseGrip * 0.14f + custom.tireLvl * 0.04f);
        float steerDir = fwdVel >= -0.5f ? 1.0f : -1.0f;

        float preSlipSigned = (absSpd > 6.0f) ? std::atan2(latVel, std::max(1.0f, fwdVel)) : 0.0f;
        float preSlipAbs = std::abs(preSlipSigned);
        bool brakeDriftEntry = (brake > 0.25f && std::abs(inSteer) > 0.40f && fwdVel > 18.0f);
        bool isSliding = (fwdVel > 9.0f && (inHandbrake || brakeDriftEntry || preSlipAbs > 0.14f));

        // More authoritative rotation on handbrake/drift entry; counter-steer snaps smoothly back
        // Note: in our basis (+X = screen-left = car.right()), steering INTO a slide has inSteer * slip < 0,
        // while COUNTER-steering OUT of a slide has inSteer * slip > 0.
        float yawBoost = 1.0f;
        if (inHandbrake && absSpd > 10.0f) yawBoost = 1.28f;
        else if (brakeDriftEntry) yawBoost = 1.16f;
        else if (isSliding && inSteer * preSlipSigned > 0.0f) yawBoost = 1.22f; // crisp counter-steer!

        // Soft angular resistance above ~44 deg when steering deeper into the slide (prevents spinouts!)
        if (fwdVel > 8.0f && preSlipAbs > 0.76f && inSteer * preSlipSigned < 0.0f) {
            yawBoost *= clampf(1.0f - (preSlipAbs - 0.76f) * 2.8f, 0.15f, 1.0f);
        }

        float targetYawRate = inSteer * baseTurnRate * yawBoost * turnFactor * speedSteerDamp * steerDir;
        angularVel = dampf(angularVel, targetYawRate, inHandbrake ? 10.0f : 12.0f, dt);
        yaw = wrapAngle(yaw + angularVel * dt);

        // Decompose UNCHANGED world-space velocity onto the NEW heading basis!
        fwd = forward();
        rgt = right();
        float newFwd = vel.dot(fwd);
        float newLat = vel.dot(rgt);

        // Dynamic lateral grip curve: planted street-tuner grip normally, silky slides on drift entry!
        float gripBase = 10.8f * sp.baseGrip * (1.0f + custom.tireLvl * 0.08f);
        float latGrip = gripBase;
        if (inHandbrake && newFwd > 8.0f) {
            latGrip = 1.95f / sp.baseDrift;
        } else if (brakeDriftEntry && newFwd > 14.0f) {
            latGrip = 3.05f / sp.baseDrift;
        } else if (newFwd > 10.0f && std::abs(std::atan2(newLat, std::max(1.0f, newFwd))) > 0.24f) {
            // Steering INTO the slide + throttle sustains a controllable power-slide;
            // counter-steering or straightening the wheel cleanly hooks up and exits the drift!
            if (inSteer * newLat > 0.5f) {
                latGrip = gripBase * 1.25f; // crisp counter-steer recovery without pendulum fishtail
            } else if (std::abs(inSteer) <= 0.15f) {
                latGrip = gripBase * 0.92f; // straightening wheel smoothly hooks up out of the apex
            } else {
                float holdGrip = 3.85f / sp.baseDrift;
                latGrip = lerpf(gripBase * 0.85f, holdGrip, clampf(throttle, 0.0f, 1.0f));
            }
        } else if (std::abs(inSteer) > 0.80f && newFwd > 32.0f) {
            // Mild natural tail breakaway when throwing hard into fast sweepers
            latGrip *= 0.82f;
        }

        // Apply lateral tire grip damping (keeping forward momentum!)
        newLat = dampf(newLat, 0.0f, latGrip, dt);

        // Hard arcade slip cap (~55 deg) so the car stays thrillingly controllable instead of spinning out
        if (newFwd > 8.0f) {
            float maxLatForFwd = newFwd * 1.43f; // tan(55 deg) ≈ 1.43
            newLat = clampf(newLat, -maxLatForFwd, maxLatForFwd);
        }

        vel = fwd * newFwd + rgt * newLat;
        vel.y = 0.0f;
        speed = newFwd;
        lateralSpeed = newLat;

        pos += vel * dt;

        // Suspension pitch & roll
        float targetPitch = clampf(-longAccel * 0.0022f, -0.055f, 0.055f);
        if (nosActive) targetPitch -= 0.025f;
        float targetRoll = clampf(-newLat * 0.0042f + angularVel * 0.020f, -0.09f, 0.09f);
        pitch = dampf(pitch, targetPitch, 9.0f, dt);
        roll = dampf(roll, targetRoll, 10.0f, dt);

        // Wheel spin
        wheelSpin += newFwd * dt / 0.34f;

        // --- Track projection, height following & guardrail collisions ---
        // (Updated BEFORE drift scoring so wrongWay & wall-hit drift loss apply on the exact same tick!)
        prevTrackS = trackS;
        TrackSample ts;
        float h = pos.y;
        track.projectPoint(pos, trackHint, trackS, lateralOffset, h, ts);
        pos.y = dampf(pos.y, h + 0.02f, 22.0f, dt);

        float maxLat = ts.halfWidth - 0.55f;
        if (std::abs(lateralOffset) > maxLat) {
            float sign = lateralOffset > 0 ? 1.0f : -1.0f;
            pos -= ts.right * (lateralOffset - sign * maxLat);
            lateralOffset = sign * maxLat;

            float intoWall = vel.dot(ts.right * sign);
            if (intoWall > 0.5f) {
                vel -= ts.right * (sign * intoWall * 1.32f);
                // Preserve speed nicely on glancing scrapes, punish head-on hits slightly
                vel *= clampf(1.0f - intoWall * 0.008f, 0.72f, 0.99f);
                scrapeIntensity = clampf(intoWall / 12.0f + 0.35f, 0.0f, 1.0f);
                if (intoWall > 3.2f && impactCooldown <= 0.0f) {
                    ev.wallHit = true;
                    ev.wallHitForce = clampf(intoWall / 18.0f, 0.25f, 1.0f);
                    ev.sparkPos = pos + ts.right * (sign * 0.95f) + Vec3{0, 0.45f, 0};
                    impactCooldown = 0.22f;
                    // Classic NFS Underground rule: hard guardrail slam cancels an unbanked drift combo!
                    if (intoWall > 7.5f && driftComboScore >= 50.0f) {
                        driftComboScore = 0.0f;
                        driftMultiplier = 1.0f;
                        driftTimer = 0.0f;
                        driftLostFade = 1.0f;
                        ev.driftLost = true;
                    }
                }
            }
            // Gently align nose away from wall so players never get stuck
            float wallYaw = std::atan2(ts.forward.x, ts.forward.z);
            float dyaw = wrapAngle(wallYaw - yaw);
            yaw = wrapAngle(yaw + dyaw * clampf(dt * 4.5f, 0.0f, 0.2f));
        }

        // Wrong way detection (always up-to-date before scoring!)
        wrongWay = (fwd.dot(ts.forward) < -0.35f && vel.len() > 3.0f);

        // --- Drift detection & non-compounding X1..X5 combo scoring (charges NOS!) ---
        float curSpd = vel.len();
        float sSlip = (curSpd > 5.0f && newFwd > 1.0f) ? std::atan2(newLat, newFwd) : 0.0f;
        float curSlip = std::abs(sSlip);
        signedSlipAngle = sSlip;
        slipAngle = curSlip;

        // Valid drift: moving forward (>29 km/h), not wrong way, realistic slip angle (9°-72° or 6°+ w/ handbrake)
        bool validFwd = (newFwd > 8.0f && !wrongWay && !ev.driftLost);
        float minSlip = inHandbrake ? 0.11f : 0.16f;
        drifting = validFwd && curSlip >= minSlip && curSlip <= 1.25f;

        if (drifting) {
            driftTimer = 1.75f; // generous grace time to chain S-bends!
            float angleFactor = std::sin(std::min(curSlip, 1.05f)); // peaks cleanly around 60 deg
            float driftBonusMult = 0.85f + 0.15f * sp.baseDrift;
            float rawPts = angleFactor * curSpd * 8.5f * driftBonusMult * dt;
            driftComboScore += rawPts; // ALWAYS raw unmultiplied points (no exponential bug!)
            driftMultiplier = driftMultiplierForRaw(driftComboScore);
            // Drifting charges NOS smoothly!
            nos = std::min(1.0f, nos + 0.075f * dt * nosCapMult);
        } else if (driftTimer > 0.0f) {
            driftTimer -= dt;
            if (driftTimer <= 0.0f) {
                bankActiveDrift();
            }
        }

        // Top speed tracking
        float kmh = curSpd * 3.6f;
        if (kmh > topSpeedKmh) topSpeedKmh = kmh;

        // Live Style Points (earned from high speed, NOS, drafting, and drifting!)
        if (curSpd > 48.0f) stylePoints += (curSpd - 48.0f) * 0.35f * dt;
        if (nosActive) stylePoints += 22.0f * dt;
        if (draftBonus > 0.1f) stylePoints += 35.0f * draftBonus * dt;
        if (drifting) stylePoints += (curSlip * curSpd * 8.0f) * dt;

        // Lap counting (cross start/finish from >85% to <15%)
        currentLapTime += dt;
        float halfLen = track.totalLength * 0.5f;
        if (prevTrackS > track.totalLength * 0.80f && trackS < track.totalLength * 0.20f) {
            if (totalProgress > halfLen) {
                if (bestLapTime <= 0.0f || currentLapTime < bestLapTime) bestLapTime = currentLapTime;
                currentLapTime = 0.0f;
                ev.lapDone = true;
                if (lap >= track.theme.laps && !finished) {
                    finished = true;
                    ev.raceDone = true;
                } else {
                    lap++;
                }
            }
        }
        // Handle starting just behind the line on lap 1, and never wrap progress backward on final finish!
        if (finished) {
            totalProgress = float(track.theme.laps) * track.totalLength + trackS;
        } else if (lap == 1 && trackS > track.totalLength * 0.80f && totalProgress < halfLen) {
            totalProgress = trackS - track.totalLength;
        } else {
            totalProgress = float(lap - 1) * track.totalLength + trackS;
        }

        return ev;
    }

    // Authentic NFS: Underground Drag Race physics with manual shifting, perfect launch & overrev!
    Events stepDragPhysics(float dt, float inThrottle, float inLaneSteer, bool shiftUp, bool shiftDown,
                           bool inNos, const Track& track, bool raceLive, float finishDist) {
        Events ev{};
        shiftCalloutTimer = std::max(0.0f, shiftCalloutTimer - dt);
        backfireTimer = std::max(0.0f, backfireTimer - dt);
        impactCooldown = std::max(0.0f, impactCooldown - dt);

        if (!raceLive) {
            throttle = inThrottle;
            float tgtRpm = 0.16f + inThrottle * 0.82f;
            rpm = dampf(rpm, tgtRpm, 7.5f, dt);
            brake = 1.0f;
            return ev;
        }

        if (engineBlown) {
            throttle = 0.0f;
            speed = dampf(speed, 0.0f, 1.5f, dt);
            vel = forward() * speed;
            pos += vel * dt;
            rpm = dampf(rpm, 0.08f, 4.0f, dt);
            wheelSpin += speed * dt / 0.34f;
            return ev;
        }

        throttle = clampf(inThrottle, 0.0f, 1.0f);
        brake = 0.0f;
        float maxSpd = topSpeedMS() * 1.24f; // blistering drag top speed (300+ km/h!)
        float nosCapMult = 1.0f + custom.nosLvl * 0.22f;

        nosActive = inNos && nos > 0.015f && throttle > 0.1f && speed > 4.0f;
        if (nosActive) {
            nos = std::max(0.0f, nos - (0.28f / nosCapMult) * dt);
            maxSpd *= 1.16f;
            stylePoints += 28.0f * dt;
        }

        // Manual shift logic!
        if (shiftTimer > 0.0f) shiftTimer -= dt;
        if (shiftUp && gear < 6 && shiftTimer <= 0.0f) {
            bool perfect = (rpm >= 0.80f && rpm <= 0.94f);
            bool good    = (rpm >= 0.68f && rpm < 0.80f);
            bool early   = (rpm < 0.68f);
            gear++;
            shiftTimer = perfect ? 0.06f : 0.14f;
            backfireTimer = perfect ? 0.24f : 0.14f;
            ev.shifted = true;
            if (perfect) {
                speed += 3.6f; // punchy NFSU Perfect Shift boost!
                stylePoints += 150.0f;
                nos = std::min(1.0f, nos + 0.08f);
                shiftCallout = "PERFECT SHIFT! +150";
                shiftCalloutCol = {0.25f, 1.0f, 0.55f, 1.0f};
            } else if (good) {
                speed += 1.4f;
                stylePoints += 75.0f;
                shiftCallout = "GOOD SHIFT +75";
                shiftCalloutCol = {1.0f, 0.86f, 0.22f, 1.0f};
            } else if (early) {
                shiftCallout = "EARLY SHIFT";
                shiftCalloutCol = {0.72f, 0.84f, 1.0f, 1.0f};
            } else {
                shiftCallout = "LATE SHIFT!";
                shiftCalloutCol = {1.0f, 0.45f, 0.18f, 1.0f};
            }
            shiftCalloutTimer = 1.15f;
            rpm = std::max(0.32f, rpm - 0.34f);
            dragOverrev = std::max(0.0f, dragOverrev - 0.45f);
        }
        if (shiftDown && gear > 1 && shiftTimer <= 0.0f) {
            gear--;
            rpm = std::min(1.0f, rpm + 0.28f);
            shiftTimer = 0.08f;
        }

        // Acceleration by gear ratio
        static const float gearSpeedCap[7] = {0.0f, 0.20f, 0.36f, 0.54f, 0.72f, 0.89f, 1.10f};
        float gMax = maxSpd * gearSpeedCap[gear];
        float gPrev = (gear > 1) ? maxSpd * gearSpeedCap[gear - 1] * 0.65f : 0.0f;
        float engForce = accelPower() * 1.18f * throttle * (shiftTimer > 0.0f ? 0.2f : 1.0f);
        if (nosActive) engForce += 22.0f + custom.nosLvl * 4.5f;
        if (speed > gMax && gear < 6) {
            // Hitting rev limiter in current gear!
            engForce = 0.0f;
            dragOverrev += dt * 0.55f;
            if (dragOverrev > 0.45f) {
                shiftCallout = "OVERREV! SHIFT NOW!";
                shiftCalloutCol = {1.0f, 0.22f, 0.24f, 1.0f};
                shiftCalloutTimer = 0.25f;
            }
            if (dragOverrev >= 1.55f && isPlayer) {
                engineBlown = true;
                shiftCallout = "ENGINE BLOWN!";
                shiftCalloutCol = {1.0f, 0.14f, 0.18f, 1.0f};
                shiftCalloutTimer = 3.0f;
                ev.wallHit = true;
                ev.wallHitForce = 0.9f;
            }
        } else {
            dragOverrev = std::max(0.0f, dragOverrev - dt * 1.2f);
        }

        float drag = 0.0028f * speed * speed + 0.06f * speed;
        if (speed > maxSpd) drag += (speed - maxSpd) * 4.5f;
        speed = std::max(0.0f, speed + (engForce - drag) * dt);

        float tgtRpm = clampf((speed - gPrev) / std::max(8.0f, gMax - gPrev), 0.18f, 1.0f);
        if (speed > gMax && gear < 6) tgtRpm = 0.97f + 0.03f * std::sin(currentLapTime * 45.0f);
        rpm = dampf(rpm, tgtRpm, 14.0f, dt);
        turboSpool = dampf(turboSpool, throttle > 0.5f ? clampf((rpm - 0.30f) * 1.5f, 0.0f, 1.0f) : 0.0f, 6.0f, dt);

        // Smooth lane-change steering straight down the highway (+Z)
        float maxLat = 7.8f;
        lateralSpeed = dampf(lateralSpeed, inLaneSteer * 11.5f, 10.0f, dt);
        lateralOffset = clampf(lateralOffset + lateralSpeed * dt, -maxLat, maxLat);
        yaw = dampf(yaw, clampf(lateralSpeed * 0.016f, -0.14f, 0.14f), 14.0f, dt);
        roll = dampf(roll, clampf(-lateralSpeed * 0.004f, -0.05f, 0.05f), 10.0f, dt);
        pitch = dampf(pitch, clampf(-engForce * 0.0018f, -0.055f, 0.04f), 9.0f, dt);

        pos.x = lateralOffset;
        pos.z += speed * dt;
        pos.y = 0.02f;
        vel = {lateralSpeed, 0.0f, speed};
        wheelSpin += speed * dt / 0.34f;
        trackS = pos.z;
        totalProgress = pos.z;
        steerAngle = dampf(steerAngle, inLaneSteer * 0.18f, 12.0f, dt);

        float kmh = speed * 3.6f;
        if (kmh > topSpeedKmh) topSpeedKmh = kmh;
        currentLapTime += dt;

        if (pos.z >= finishDist && !finished) {
            finished = true;
            ev.raceDone = true;
        }
        (void)track;
        return ev;
    }
};

} // namespace au
