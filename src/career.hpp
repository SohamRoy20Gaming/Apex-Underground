#pragma once
#include "car.hpp"
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

namespace au {

enum class EventType {
    Circuit,
    Knockout,
    Drift,
    BossDuel
};

struct CareerEvent {
    int id = 0;                 // 0..11
    int tier = 1;               // 1..3
    std::string title;
    std::string rivalName;      // Boss name for BossDuel, empty otherwise
    EventType type = EventType::Circuit;
    int trackId = 0;            // 0=Bayview, 1=Neon Docks, 2=Canyon Express
    int laps = 2;
    int rewardCash = 1200;
    int rewardRep = 150;
    float aiBaseSkill = 0.85f;
    int aiUpgradeLvl = 0;       // 0..3
    int driftTarget = 0;        // target drift points for EventType::Drift
    int bossSpecIdx = 0;        // boss car spec
    int bossPaintIdx = 0;
    int bossNeonIdx = 0;
    int bossRimIdx = 0;
    int bossSpoiler = 2;
    int bossVinyl = 2;
    int bossBodyKit = 1;
};

inline const char* eventTypeName(EventType t) {
    switch (t) {
        case EventType::Circuit:  return "CIRCUIT";
        case EventType::Knockout: return "KNOCKOUT";
        case EventType::Drift:    return "DRIFT";
        case EventType::BossDuel: return "BOSS DUEL";
    }
    return "RACE";
}

inline Vec4 eventTypeColor(EventType t) {
    switch (t) {
        case EventType::Circuit:  return {0.0f, 0.90f, 1.0f, 1.0f};
        case EventType::Knockout: return {1.0f, 0.42f, 0.14f, 1.0f};
        case EventType::Drift:    return {1.0f, 0.20f, 0.72f, 1.0f};
        case EventType::BossDuel: return {1.0f, 0.18f, 0.24f, 1.0f};
    }
    return {1, 1, 1, 1};
}

inline const char* tierName(int tier) {
    switch (tier) {
        case 1: return "TIER 1 // EAST BAY ROOKIE";
        case 2: return "TIER 2 // NIGHT RUNNER";
        case 3: return "TIER 3 // UNDERGROUND ELITE";
    }
    return "UNDERGROUND";
}

inline const std::vector<CareerEvent>& getCareerEvents() {
    static const std::vector<CareerEvent> list = {
        // TIER 1: EAST BAY ROOKIE
        {0, 1, "BAYVIEW WARMUP",       "",       EventType::Circuit,  0, 2,  1200,  150, 0.80f, 0,    0, 0,0,0,0,0,0,0},
        {1, 1, "NEON SHAKEDOWN",       "",       EventType::Drift,    1, 2,  1500,  200, 0.76f, 0, 2500, 0,0,0,0,0,0,0},
        {2, 1, "DOCKSIDE ELIMINATION", "",       EventType::Knockout, 1, 3,  1800,  250, 0.84f, 0,    0, 0,0,0,0,0,0,0},
        {3, 1, "QUEEN OF NEON",        "KORA",   EventType::BossDuel, 0, 2,  2800,  400, 0.92f, 1,    0, 1,9,3,3,2,2,1},

        // TIER 2: NIGHT RUNNER
        {4, 2, "HARBOR MIDNIGHT",      "",       EventType::Circuit,  1, 3,  2400,  300, 0.90f, 1,    0, 0,0,0,0,0,0,0},
        {5, 2, "CANYON OVERDRIVE",     "",       EventType::Circuit,  2, 2,  2800,  350, 0.93f, 1,    0, 0,0,0,0,0,0,0},
        {6, 2, "SMOKE & STEEL",        "",       EventType::Drift,    0, 2,  3200,  400, 0.86f, 1, 5500, 0,0,0,0,0,0,0},
        {7, 2, "CANYON WARLORD",       "REX",    EventType::BossDuel, 2, 3,  4500,  550, 1.00f, 2,    0, 3,3,4,1,3,2,1},

        // TIER 3: UNDERGROUND ELITE
        {8,  3, "CANYON KNOCKOUT",     "",       EventType::Knockout, 2, 3,  4200,  500, 1.00f, 2,    0, 0,0,0,0,0,0,0},
        {9,  3, "APEX DRIFT FINALS",   "",       EventType::Drift,    1, 3,  5000,  650, 0.94f, 2, 9000, 0,0,0,0,0,0,0},
        {10, 3, "MIDNIGHT MARATHON",   "",       EventType::Circuit,  0, 4,  6000,  750, 1.04f, 3,    0, 0,0,0,0,0,0,0},
        {11, 3, "UNDERGROUND CROWN",   "ZERO-X", EventType::BossDuel, 2, 3, 10000, 1200, 1.09f, 3,    0, 2,8,6,4,3,3,1}
    };
    return list;
}

inline int careerEventCount() { return (int)getCareerEvents().size(); }

// Visual star rating (1.0 - 5.0 stars), just like NFS Underground's Style Rating!
inline float computeStyleRating(const CarCustom& cu) {
    float stars = 1.0f;
    if (cu.paintIdx != 0) stars += 0.45f;
    if (cu.neonIdx > 0) stars += 0.85f;
    if (cu.rimColorIdx != 0) stars += 0.40f;
    if (cu.spoilerStyle == 1) stars += 0.35f;
    else if (cu.spoilerStyle == 2) stars += 0.70f;
    else if (cu.spoilerStyle == 3) stars += 0.95f;
    if (cu.vinylStyle > 0) stars += 0.65f;
    if (cu.bodyKit > 0) stars += 0.80f;
    return clampf(std::round(stars * 10.0f) / 10.0f, 1.0f, 5.0f);
}

inline float styleBonusMultiplier(float stars) {
    return (stars - 1.0f) * 0.10f; // up to +40% bonus cash at 5.0 stars!
}

inline const char* getRankTitle(int rep, int& outPrevReq, int& outNextReq) {
    static const int reqs[5] = {0, 500, 1400, 2800, 4500};
    static const char* names[5] = {
        "STREET ROOKIE", "NIGHT RUNNER", "DRIFT PRO", "UNDERGROUND ACE", "BAYVIEW LEGEND"
    };
    int idx = 0;
    for (int i = 0; i < 5; ++i) {
        if (rep >= reqs[i]) idx = i;
    }
    outPrevReq = reqs[idx];
    outNextReq = (idx < 4) ? reqs[idx + 1] : reqs[4];
    return names[idx];
}

inline const char* getRankTitle(int rep) {
    int a = 0, b = 0;
    return getRankTitle(rep, a, b);
}

} // namespace au
