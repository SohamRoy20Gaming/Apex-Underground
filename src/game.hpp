#pragma once
#include <windows.h>
#include "math.hpp"
#include "track.hpp"
#include "car.hpp"
#include "renderer.hpp"
#include "ui.hpp"
#include "audio.hpp"
#include "career.hpp"
#include "controls.hpp"
#include <vector>
#include <string>
#include <fstream>
#include <cstdio>
#include <cmath>
#include <algorithm>

namespace au {

enum class GameState {
    Title,
    Career,
    TrackSelect,
    Garage,
    Settings,
    Countdown,
    Racing,
    Paused,
    Results
};

struct CarCustomV1 {
    int paintIdx = 0;
    int neonIdx = 1;
    int rimColorIdx = 2;
    int spoilerStyle = 2;
    int vinylStyle = 1;
    int bodyKit = 1;
    int engineLvl = 0;
    int turboLvl = 0;
    int tireLvl = 0;
    int nosLvl = 0;
};

struct SaveDataV1 {
    uint32_t magic = 0x41504558u;
    int cash = 2000;
    int selectedCar = 0;
    int selectedTrack = 0;
    bool ownedCars[4]{true, false, false, false};
    CarCustomV1 customs[4]{};
    float bestLaps[3]{0, 0, 0};
};

struct SaveDataV2 {
    uint32_t magic = 0x41504559u;
    int cash = 2000;
    int selectedCar = 0;
    int selectedTrack = 0;
    bool ownedCars[4]{true, false, false, false};
    CarCustomV1 customs[4]{};
    float bestLaps[3]{0, 0, 0};
    int rep = 0;
    int careerUnlocked = 1;
    bool careerCleared[12]{};
    int careerBestPlace[12]{};
    int careerBestDrift[12]{};
};

struct SaveDataV3 {
    uint32_t magic = 0x4150455Au;
    int cash = 2000;
    int selectedCar = 0;
    int selectedTrack = 0;
    bool ownedCars[4]{true, false, false, false};
    CarCustom customs[4]{};
    float bestLaps[4]{0, 0, 0, 0};
    int rep = 0;
    int totalStylePoints = 0;
    int careerUnlocked = 1;
    bool careerCleared[15]{};
    int careerBestPlace[15]{};
    int careerBestDrift[15]{};
};

struct SaveDataV4 {
    uint32_t magic = 0x4150455Bu;
    int cash = 2000;
    int selectedCar = 0;
    int selectedTrack = 0;
    bool ownedCars[4]{true, false, false, false};
    CarCustom customs[4]{};
    float bestLaps[4]{0, 0, 0, 0};
    int rep = 0;
    int totalStylePoints = 0;
    int careerUnlocked = 1;
    bool careerCleared[15]{};
    int careerBestPlace[15]{};
    int careerBestDrift[15]{};
    float masterVolume = 0.75f;
    bool musicEnabled = true;
    bool useMph = false;
    int defaultCam = 0;
    bool rainEnabled = true;
    int bloomQuality = 2;
    bool motionBlurEnabled = true;
};

struct SaveData {
    uint32_t magic = 0x4150455Cu;
    int cash = 2000;
    int selectedCar = 0;
    int selectedTrack = 0;
    bool ownedCars[4]{true, false, false, false};
    CarCustom customs[4]{};
    float bestLaps[4]{0, 0, 0, 0};
    // Career Mode progress (15-event Olympic City ladder)
    int rep = 0;
    int totalStylePoints = 0;
    int careerUnlocked = 1;            // 1..15
    bool careerCleared[15]{};
    int careerBestPlace[15]{};         // 0=unplayed, 1..4
    int careerBestDrift[15]{};
    // Persistent Settings (v4)
    float masterVolume = 0.75f;        // 0.0..1.0
    bool musicEnabled = true;
    bool useMph = false;               // false=KM/H, true=MPH
    int defaultCam = 0;                // 0=Far, 1=Close, 2=Hood
    bool rainEnabled = true;
    int bloomQuality = 2;              // 0=Off, 1=Low, 2=High
    bool motionBlurEnabled = true;
    // Custom Key Bindings (v5)
    KeyBindings keys{};
};

struct InputState {
    bool up = false, down = false, left = false, right = false;
    bool handbrake = false, nos = false;
    bool enter = false, back = false, tabPressed = false;
    bool pausePressed = false, camPressed = false, resetPressed = false, musicPressed = false;
    bool rainPressed = false, garagePressed = false;
    bool shiftUpPressed = false, shiftDownPressed = false;
    bool upPressed = false, downPressed = false, leftPressed = false, rightPressed = false;
    int lastPressedVK = 0;

    void clearPressed() {
        enter = back = tabPressed = pausePressed = camPressed = resetPressed = musicPressed = rainPressed = garagePressed = false;
        shiftUpPressed = shiftDownPressed = false;
        upPressed = downPressed = leftPressed = rightPressed = false;
        lastPressedVK = 0;
    }
};

class Game {
public:
    GameState state = GameState::Title;
    SaveData save;
    Track track;
    std::vector<CarState> cars;
    Renderer renderer;
    UIRenderer ui;
    AudioEngine audio;

    bool rainEnabled = true;
    int camMode = 0; // 0=Chase Far, 1=Chase Close, 2=Bumper/Hood
    float globalTime = 0.0f;
    float countdownTimer = 0.0f;
    int lastBeepInt = 4;
    float raceTime = 0.0f;
    float titleOrbit = 0.0f;
    float garageAngle = 0.65f;
    float screenShake = 0.0f;

    // Menu cursors
    int titleCursor = 0;
    int careerCursor = 0;
    int trackCursor = 0;
    int garageCursor = 0;
    int settingsCursor = 0;
    int controlsCursor = 0;
    bool settingsFocusRight = false;   // false=General, true=Controls rebind panel
    bool waitingForKey = false;
    int pauseCursor = 0;
    bool resetConfirmArmed = false;

    bool isCapturingKey() const { return state == GameState::Settings && waitingForKey; }
    bool isFullscreen = false;
    bool toggleFullscreenRequested = false;
    GameState returnStateFromGarage = GameState::Title;
    GameState returnStateFromSettings = GameState::Title;

    // Career race state
    bool inCareer = false;
    int activeCareerEvent = 0;
    int eliminationsDone = 0;
    int aliveCount = 4;
    bool resultsCleared = false;
    bool resultsKnockedOut = false;
    bool resultsRankedUp = false;
    bool resultsUnlockedNext = false;
    bool resultsTierBonus = false;
    int resultsTierCash = 0;
    int resultsStyleBonus = 0;
    int resultsRepEarned = 0;
    std::string resultsNewRank;

    int resultsCashEarned = 0;
    int resultsDriftBonus = 0;
    int resultsPlace = 1;
    std::string toastText;
    float toastTimer = 0.0f;

    // Camera state
    Vec3 camPos{0, 4, -10};
    Vec3 camTarget{0, 1, 0};
    float camFov = 62.0f;
    Vec3 prevTireL[4]{}, prevTireR[4]{};
    bool hasPrevTire[4]{};

    bool init(int w, int h, std::string* err = nullptr) {
        loadSave();
        if (!renderer.init(w, h, err)) return false;
        if (!ui.init(err)) return false;
        audio.init();
        applySettings();
        setupAttractRace(save.selectedTrack);
        return true;
    }

    void applySettings() {
        audio.masterVolume.store(clampf(save.masterVolume, 0.0f, 1.0f));
        audio.musicEnabled.store(save.musicEnabled);
        rainEnabled = save.rainEnabled;
        camMode = std::clamp(save.defaultCam, 0, 2);
        renderer.bloomScale = (save.bloomQuality == 0) ? 0.0f : (save.bloomQuality == 1 ? 0.45f : 1.0f);
        renderer.motionBlurEnabled = save.motionBlurEnabled;
    }

    float displaySpeed(float kmh) const {
        return save.useMph ? (kmh * 0.621371f) : kmh;
    }
    const char* speedUnit() const {
        return save.useMph ? "MPH" : "KM/H";
    }

    void shutdown() {
        saveToDisk();
        audio.shutdown();
        renderer.shutdown();
    }

    void resize(int w, int h) {
        renderer.resize(w, h);
    }

    void update(float dt, InputState& in) {
        dt = clampf(dt, 0.0f, 0.05f);
        globalTime += dt;
        toastTimer = std::max(0.0f, toastTimer - dt);
        screenShake = std::max(0.0f, screenShake - dt * 3.5f);

        if (in.musicPressed) {
            save.musicEnabled = !save.musicEnabled;
            audio.musicEnabled.store(save.musicEnabled);
            showToast(save.musicEnabled ? "MUSIC: ON" : "MUSIC: OFF");
        }
        if (in.rainPressed) {
            save.rainEnabled = !save.rainEnabled;
            rainEnabled = save.rainEnabled;
            showToast(rainEnabled ? "RAIN: ON" : "RAIN: OFF");
        }

        switch (state) {
            case GameState::Title:       updateTitle(dt, in); break;
            case GameState::Career:      updateCareer(dt, in); break;
            case GameState::TrackSelect: updateTrackSelect(dt, in); break;
            case GameState::Garage:      updateGarage(dt, in); break;
            case GameState::Settings:    updateSettings(dt, in); break;
            case GameState::Countdown:   updateCountdown(dt, in); break;
            case GameState::Racing:      updateRacing(dt, in); break;
            case GameState::Paused:      updatePaused(dt, in); break;
            case GameState::Results:     updateResults(dt, in); break;
        }
        in.clearPressed();
    }

    void render() {
        float aspect = float(renderer.width) / std::max(1, renderer.height);
        Mat4 proj = Mat4::perspective(camFov * DEG2RAD, aspect, 0.25f, 700.0f);
        Vec3 shakeOff{0, 0, 0};
        if (screenShake > 0.01f && state == GameState::Racing) {
            shakeOff = {
                std::sin(globalTime * 71.0f) * screenShake * 0.22f,
                std::cos(globalTime * 59.0f) * screenShake * 0.16f,
                0.0f
            };
        }
        Mat4 view = Mat4::lookAt(camPos + shakeOff, camTarget, {0, 1, 0});
        Vec3 camFwd = (camTarget - camPos).normalized();

        renderer.beginScenePass();
        float nosKick = 0.0f, spdNorm = 0.0f;
        if (state == GameState::Garage) {
            renderer.renderGarageScene(cars[0], garageAngle, globalTime, view, proj, camPos);
        } else {
            renderer.renderRaceScene(track, cars, view, proj, camPos, camFwd, globalTime, rainEnabled);
            if (!cars.empty() && (state == GameState::Racing || state == GameState::Paused)) {
                nosKick = cars[0].nosActive ? 1.0f : 0.0f;
                spdNorm = clampf(cars[0].speedKmh() / 280.0f, 0.0f, 1.2f);
            }
        }
        renderer.endSceneAndBloom(globalTime, nosKick, spdNorm, state == GameState::Garage ? 1.20f : 1.08f);

        // Crisp 2D HUD & Menus
        ui.begin(renderer.width, renderer.height);
        switch (state) {
            case GameState::Title:       drawTitleUI(); break;
            case GameState::Career:      drawCareerUI(); break;
            case GameState::TrackSelect: drawTrackSelectUI(); break;
            case GameState::Garage:      drawGarageUI(); break;
            case GameState::Settings:    drawSettingsUI(); break;
            case GameState::Countdown:   drawRaceHUD(); drawCountdownUI(); break;
            case GameState::Racing:      drawRaceHUD(); break;
            case GameState::Paused:      drawRaceHUD(); drawPausedUI(); break;
            case GameState::Results:     drawResultsUI(); break;
        }
        if (toastTimer > 0.0f) {
            float alpha = clampf(toastTimer * 2.0f, 0.0f, 1.0f);
            float tw = ui.measureText(toastText, 0.56f) + 44.0f;
            float cx = renderer.width * 0.5f;
            ui.rect(cx - tw * 0.5f, 26.0f, tw, 38.0f, {0.03f, 0.05f, 0.10f, 0.85f * alpha}, -0.18f);
            ui.rect(cx - tw * 0.5f, 62.0f, tw, 3.0f, {0.0f, 0.90f, 1.0f, alpha}, -0.18f);
            ui.textCentered(toastText, cx, 30.0f, 0.56f, {0.95f, 0.98f, 1.0f, alpha});
        }
        ui.end();
    }

private:
    void showToast(const std::string& msg) {
        toastText = msg;
        toastTimer = 2.0f;
    }

    static std::string fmtTime(float sec) {
        int m = int(sec) / 60;
        int s = int(sec) % 60;
        int ms = int((sec - std::floor(sec)) * 100.0f);
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%d:%02d.%02d", m, s, ms);
        return buf;
    }

    static std::string fmtCash(int c) {
        std::string s = std::to_string(c);
        int n = (int)s.size();
        std::string out;
        for (int i = 0; i < n; ++i) {
            if (i > 0 && (n - i) % 3 == 0) out += ',';
            out += s[i];
        }
        return "$" + out;
    }

    bool isDragRace() const {
        if (track.isDragStrip) return true;
        return inCareer && getCareerEvents()[activeCareerEvent].type == EventType::Drag;
    }

    bool isDriftRace() const {
        return inCareer && getCareerEvents()[activeCareerEvent].type == EventType::Drift;
    }

    void setupAttractRace(int trackIdx) {
        track.build(trackIdx);
        renderer.clearEffects();
        cars.clear();
        cars.resize(4);

        static const char* aiNames[3] = {"VIPER-X", "KAZE-7", "ZERO-2"};
        Rng rng(uint32_t(1234 + trackIdx * 89));

        // Player car at index 0
        cars[0].id = 0;
        cars[0].isPlayer = true;
        cars[0].driverName = "YOU";
        cars[0].specIdx = save.selectedCar;
        cars[0].custom = save.customs[save.selectedCar];
        cars[0].meshes.build(cars[0].specIdx, cars[0].custom);

        // 3 customized underground AI rivals!
        for (int i = 1; i < 4; ++i) {
            cars[i].id = i;
            cars[i].isPlayer = false;
            cars[i].driverName = aiNames[i - 1];
            cars[i].specIdx = (save.selectedCar + i) % (int)getCarSpecs().size();
            CarCustom cu;
            cu.paintIdx = (save.customs[save.selectedCar].paintIdx + i * 2 + 1) % (int)getPaintPalette().size();
            cu.neonIdx = 1 + ((i * 2) % ((int)getNeonPalette().size() - 1));
            cu.rimColorIdx = i % (int)getRimColors().size();
            cu.spoilerStyle = 1 + (i % 3);
            cu.vinylStyle = (i % 3) + 1;
            cu.bodyKit = (i % 2);
            cu.engineLvl = std::min(3, trackIdx + (i == 1 ? 1 : 0));
            cu.turboLvl = std::min(3, trackIdx);
            cu.tireLvl = std::min(3, trackIdx);
            cars[i].custom = cu;
            cars[i].aiSkill = 0.88f + i * 0.05f + trackIdx * 0.03f;
            cars[i].aiTargetLane = (i - 2) * 3.0f;
            cars[i].meshes.build(cars[i].specIdx, cars[i].custom);
        }

        // Grid formation just behind start line (or 4-lane drag lineup!)
        if (track.isDragStrip) {
            float lanes[4] = {-4.5f, -1.5f, 1.5f, 4.5f};
            for (int i = 0; i < 4; ++i) {
                cars[i].resetAt(track, 40.0f, lanes[i]);
                cars[i].pos = {lanes[i], 0.02f, 0.0f};
                cars[i].yaw = 0.0f;
                cars[i].lateralOffset = lanes[i];
                cars[i].trackS = 0.0f;
                cars[i].totalProgress = 0.0f;
                hasPrevTire[i] = false;
            }
        } else {
            float gridS[4] = {track.totalLength - 18.0f, track.totalLength - 18.0f, track.totalLength - 10.0f, track.totalLength - 10.0f};
            float gridLane[4] = {-3.2f, 3.2f, -3.2f, 3.2f};
            for (int i = 0; i < 4; ++i) {
                cars[i].resetAt(track, gridS[i], gridLane[i]);
                hasPrevTire[i] = false;
            }
        }
        camFov = 62.0f;
        audio.inRace.store(false);
        audio.paused.store(false);
    }

    void startRace(int trackIdx) {
        inCareer = false;
        save.selectedTrack = trackIdx;
        eliminationsDone = 0;
        setupAttractRace(trackIdx);
        aliveCount = (int)cars.size();
        state = GameState::Countdown;
        countdownTimer = 3.2f;
        lastBeepInt = 4;
        raceTime = 0.0f;
        audio.inRace.store(true);
        audio.paused.store(false);
        updateChaseCamera(1.0f);
    }

    void startCareerEvent(int eventIdx) {
        const auto& events = getCareerEvents();
        eventIdx = std::clamp(eventIdx, 0, (int)events.size() - 1);
        const auto& ev = events[eventIdx];
        inCareer = true;
        activeCareerEvent = eventIdx;
        save.selectedTrack = ev.trackId;
        eliminationsDone = 0;

        track.build(ev.trackId);
        track.theme.laps = ev.laps;
        renderer.clearEffects();
        cars.clear();

        int totalCars = (ev.type == EventType::BossDuel) ? 2 : 4;
        cars.resize(totalCars);
        aliveCount = totalCars;

        // Player car
        cars[0].id = 0;
        cars[0].isPlayer = true;
        cars[0].driverName = "YOU";
        cars[0].specIdx = save.selectedCar;
        cars[0].custom = save.customs[save.selectedCar];
        cars[0].meshes.build(cars[0].specIdx, cars[0].custom);

        static const char* aiNames[3] = {"VIPER-X", "KAZE-7", "ZERO-2"};
        for (int i = 1; i < totalCars; ++i) {
            cars[i].id = i;
            cars[i].isPlayer = false;
            CarCustom cu;
            if (ev.type == EventType::BossDuel) {
                cars[i].driverName = ev.rivalName;
                cars[i].specIdx = ev.bossSpecIdx;
                cu.paintIdx = ev.bossPaintIdx;
                cu.neonIdx = ev.bossNeonIdx;
                cu.rimColorIdx = ev.bossRimIdx;
                cu.spoilerStyle = ev.bossSpoiler;
                cu.vinylStyle = ev.bossVinyl;
                cu.bodyKit = ev.bossBodyKit;
                cu.engineLvl = ev.aiUpgradeLvl;
                cu.turboLvl = ev.aiUpgradeLvl;
                cu.tireLvl = ev.aiUpgradeLvl;
                cu.nosLvl = ev.aiUpgradeLvl;
                cars[i].aiSkill = ev.aiBaseSkill;
            } else {
                cars[i].driverName = aiNames[(i - 1) % 3];
                cars[i].specIdx = (save.selectedCar + i + ev.id) % (int)getCarSpecs().size();
                cu.paintIdx = (save.customs[save.selectedCar].paintIdx + i * 2 + ev.id + 1) % (int)getPaintPalette().size();
                cu.neonIdx = 1 + ((i * 2 + ev.id) % ((int)getNeonPalette().size() - 1));
                cu.rimColorIdx = (i + ev.tier) % (int)getRimColors().size();
                cu.spoilerStyle = 1 + ((i + ev.tier) % 3);
                cu.vinylStyle = ((i + ev.id) % 3) + 1;
                cu.bodyKit = (ev.tier >= 2 || (i % 2 == 0)) ? 1 : 0;
                cu.engineLvl = std::min(3, ev.aiUpgradeLvl + (i == 1 ? 1 : 0));
                cu.turboLvl = ev.aiUpgradeLvl;
                cu.tireLvl = ev.aiUpgradeLvl;
                cu.nosLvl = std::max(0, ev.aiUpgradeLvl - 1);
                cars[i].aiSkill = ev.aiBaseSkill + (i - 2) * 0.035f;
            }
            cars[i].custom = cu;
            cars[i].aiTargetLane = (i % 2 == 0 ? 3.0f : -3.0f);
            cars[i].meshes.build(cars[i].specIdx, cars[i].custom);
        }

        if (track.isDragStrip) {
            float lanes[4] = {-4.5f, -1.5f, 1.5f, 4.5f};
            for (int i = 0; i < totalCars; ++i) {
                cars[i].resetAt(track, 40.0f, lanes[i]);
                cars[i].pos = {lanes[i], 0.02f, 0.0f};
                cars[i].yaw = 0.0f;
                cars[i].lateralOffset = lanes[i];
                cars[i].trackS = 0.0f;
                cars[i].totalProgress = 0.0f;
                hasPrevTire[i] = false;
            }
        } else {
            float gridS[4] = {track.totalLength - 18.0f, track.totalLength - 18.0f, track.totalLength - 10.0f, track.totalLength - 10.0f};
            float gridLane[4] = {-3.2f, 3.2f, -3.2f, 3.2f};
            for (int i = 0; i < totalCars; ++i) {
                cars[i].resetAt(track, gridS[i], gridLane[i]);
                hasPrevTire[i] = false;
            }
        }
        camFov = 62.0f;
        state = GameState::Countdown;
        countdownTimer = 3.2f;
        lastBeepInt = 4;
        raceTime = 0.0f;
        audio.inRace.store(true);
        audio.paused.store(false);
        updateChaseCamera(1.0f);
        if (ev.type == EventType::BossDuel) {
            showToast("VS " + ev.rivalName + " - " + ev.title);
        } else if (ev.type == EventType::Drift) {
            showToast("TARGET: " + std::to_string(ev.driftTarget) + " DRIFT PTS");
        } else if (ev.type == EventType::Drag) {
            showToast("MANUAL SHIFT: [E] OR [SPACE]  |  REV AT LAUNCH!");
        } else if (ev.type == EventType::Knockout) {
            showToast("LAP KNOCKOUT - DON'T BE LAST!");
        }
    }

    // --- State Updates ---
    void updateTitle(float dt, InputState& in) {
        titleOrbit += dt * 0.22f;
        // Let all 4 cars cruise live in attract mode on the wet night city circuit!
        stepAICars(dt, true);
        if (!cars.empty()) {
            const auto& c = cars[0];
            Vec3 side = c.right(), fwd = c.forward();
            // Frame the car in the RIGHT half of the screen from a dramatic low rear-3/4 angle
            Vec3 goalPos = c.pos - fwd * 7.4f - side * 5.2f + Vec3{0, 2.35f, 0};
            Vec3 goalTgt = c.pos + fwd * 3.8f - side * 2.3f + Vec3{0, 0.9f, 0};
            camPos = damp(camPos, goalPos, 3.6f, dt);
            camTarget = damp(camTarget, goalTgt, 5.5f, dt);
            camFov = dampf(camFov, 56.0f, 3.0f, dt);
        }

        if (in.upPressed)   { titleCursor = (titleCursor + 5) % 6; audio.triggerClick(); }
        if (in.downPressed) { titleCursor = (titleCursor + 1) % 6; audio.triggerClick(); }
        if (in.enter) {
            audio.triggerClick();
            if (titleCursor == 0) {
                careerCursor = std::clamp(save.careerUnlocked - 1, 0, careerEventCount() - 1);
                state = GameState::Career;
            } else if (titleCursor == 1) {
                startRace(save.selectedTrack);
            } else if (titleCursor == 2) {
                trackCursor = save.selectedTrack;
                state = GameState::TrackSelect;
            } else if (titleCursor == 3) {
                garageCursor = 0;
                returnStateFromGarage = GameState::Title;
                state = GameState::Garage;
            } else if (titleCursor == 4) {
                settingsCursor = 0;
                resetConfirmArmed = false;
                returnStateFromSettings = GameState::Title;
                state = GameState::Settings;
            } else {
                PostQuitMessage(0);
            }
        }
    }

    void updateSettings(float dt, InputState& in) {
        if (returnStateFromSettings == GameState::Title) {
            titleOrbit += dt * 0.16f;
            stepAICars(dt, true);
            if (!cars.empty()) {
                const auto& c = cars[0];
                Vec3 goalPos = c.pos + Vec3{std::sin(c.yaw + 2.4f + titleOrbit * 0.2f) * 14.0f, 4.6f,
                                            std::cos(c.yaw + 2.4f + titleOrbit * 0.2f) * 14.0f};
                camPos = damp(camPos, goalPos, 2.5f, dt);
                camTarget = damp(camTarget, c.pos + Vec3{0, 1.0f, 0}, 4.5f, dt);
            }
        }

        // Key-capture mode for interactive rebinding!
        if (waitingForKey) {
            if (in.back) {
                waitingForKey = false;
                audio.triggerClick();
                showToast("REBIND CANCELLED");
            } else if (in.lastPressedVK != 0) {
                int vk = in.lastPressedVK;
                if (vk == VK_RETURN || vk == VK_ESCAPE || vk == VK_F11) {
                    showToast("KEY RESERVED - PICK ANOTHER");
                } else {
                    save.keys.assignWithSwap(controlsCursor, vk);
                    saveToDisk();
                    waitingForKey = false;
                    audio.triggerCash();
                    showToast(std::string(KeyBindings::actionLabel(controlsCursor)) + " -> " + keyCodeName(vk));
                }
            }
            return;
        }

        // TAB switches between GENERAL (left) and CONTROLS / KEY BINDS (right)!
        if (in.tabPressed) {
            settingsFocusRight = !settingsFocusRight;
            resetConfirmArmed = false;
            audio.triggerClick();
        }

        if (settingsFocusRight) {
            const int CTRL_ITEMS = KeyBindings::COUNT + 1; // 12 actions + RESET CONTROLS
            if (in.upPressed)   { controlsCursor = (controlsCursor + CTRL_ITEMS - 1) % CTRL_ITEMS; audio.triggerClick(); }
            if (in.downPressed) { controlsCursor = (controlsCursor + 1) % CTRL_ITEMS; audio.triggerClick(); }
            if (in.leftPressed) { settingsFocusRight = false; audio.triggerClick(); }
            if (in.enter) {
                if (controlsCursor < KeyBindings::COUNT) {
                    waitingForKey = true;
                    audio.triggerClick();
                    showToast(std::string("PRESS NEW KEY FOR ") + KeyBindings::actionLabel(controlsCursor));
                } else {
                    save.keys.resetDefaults();
                    saveToDisk();
                    audio.triggerCash();
                    showToast("CONTROLS RESET TO DEFAULT");
                }
            }
            if (in.back) {
                settingsFocusRight = false;
                resetConfirmArmed = false;
                saveToDisk();
                audio.triggerClick();
                state = returnStateFromSettings;
            }
            return;
        }

        const int ITEMS = 9;
        if (in.upPressed)   { settingsCursor = (settingsCursor + ITEMS - 1) % ITEMS; resetConfirmArmed = false; audio.triggerClick(); }
        if (in.downPressed) { settingsCursor = (settingsCursor + 1) % ITEMS; resetConfirmArmed = false; audio.triggerClick(); }

        int dir = (in.rightPressed ? 1 : (in.leftPressed ? -1 : 0));
        if (dir != 0 || in.enter) {
            switch (settingsCursor) {
                case 0: // Master Volume (0%..100%)
                    if (dir != 0) {
                        save.masterVolume = clampf(std::round((save.masterVolume + dir * 0.10f) * 10.0f) / 10.0f, 0.0f, 1.0f);
                        audio.masterVolume.store(save.masterVolume);
                        audio.triggerClick();
                    }
                    break;
                case 1: // Music
                    save.musicEnabled = !save.musicEnabled;
                    audio.musicEnabled.store(save.musicEnabled);
                    audio.triggerClick();
                    break;
                case 2: // Speed Units (KM/H / MPH)
                    save.useMph = !save.useMph;
                    audio.triggerClick();
                    break;
                case 3: // Default Camera
                    if (dir != 0) save.defaultCam = (save.defaultCam + 3 + dir) % 3;
                    else save.defaultCam = (save.defaultCam + 1) % 3;
                    camMode = save.defaultCam;
                    audio.triggerClick();
                    break;
                case 4: // Rain
                    save.rainEnabled = !save.rainEnabled;
                    rainEnabled = save.rainEnabled;
                    audio.triggerClick();
                    break;
                case 5: // Bloom Quality (Off / Low / High)
                    if (dir != 0) save.bloomQuality = (save.bloomQuality + 3 + dir) % 3;
                    else save.bloomQuality = (save.bloomQuality + 1) % 3;
                    renderer.bloomScale = (save.bloomQuality == 0) ? 0.0f : (save.bloomQuality == 1 ? 0.45f : 1.0f);
                    audio.triggerClick();
                    break;
                case 6: // Motion Blur
                    save.motionBlurEnabled = !save.motionBlurEnabled;
                    renderer.motionBlurEnabled = save.motionBlurEnabled;
                    audio.triggerClick();
                    break;
                case 7: // Fullscreen toggle
                    toggleFullscreenRequested = true;
                    audio.triggerClick();
                    break;
                case 8: // Reset Save Data (double-tap Enter to confirm)
                    if (in.enter) {
                        if (!resetConfirmArmed) {
                            resetConfirmArmed = true;
                            showToast("PRESS ENTER AGAIN TO RESET SAVE");
                            audio.triggerClick();
                        } else {
                            SaveData fresh;
                            fresh.masterVolume = save.masterVolume;
                            fresh.musicEnabled = save.musicEnabled;
                            fresh.useMph = save.useMph;
                            fresh.defaultCam = save.defaultCam;
                            fresh.rainEnabled = save.rainEnabled;
                            fresh.bloomQuality = save.bloomQuality;
                            fresh.motionBlurEnabled = save.motionBlurEnabled;
                            fresh.keys = save.keys;
                            save = fresh;
                            saveToDisk();
                            if (returnStateFromSettings == GameState::Title) {
                                setupAttractRace(0);
                            }
                            resetConfirmArmed = false;
                            audio.triggerCash();
                            showToast("SAVE DATA RESET");
                        }
                    }
                    break;
            }
        }

        if (in.back) {
            resetConfirmArmed = false;
            saveToDisk();
            audio.triggerClick();
            state = returnStateFromSettings;
        }
    }

    void updateCareer(float dt, InputState& in) {
        titleOrbit += dt * 0.22f;
        stepAICars(dt, true);
        if (!cars.empty()) {
            const auto& c = cars[0];
            Vec3 goalPos = c.pos + Vec3{std::sin(c.yaw + 2.2f + titleOrbit * 0.25f) * 14.0f, 4.8f,
                                        std::cos(c.yaw + 2.2f + titleOrbit * 0.25f) * 14.0f};
            camPos = damp(camPos, goalPos, 2.5f, dt);
            camTarget = damp(camTarget, c.pos + Vec3{0, 1.0f, 0}, 4.5f, dt);
            camFov = dampf(camFov, 58.0f, 3.0f, dt);
        }
        int total = careerEventCount();
        if (in.upPressed)   { careerCursor = (careerCursor + total - 1) % total; audio.triggerClick(); }
        if (in.downPressed) { careerCursor = (careerCursor + 1) % total; audio.triggerClick(); }
        if (in.garagePressed) {
            audio.triggerClick();
            garageCursor = 0;
            returnStateFromGarage = GameState::Career;
            state = GameState::Garage;
            return;
        }
        if (in.enter) {
            if (careerCursor < save.careerUnlocked) {
                audio.triggerClick();
                startCareerEvent(careerCursor);
            } else {
                showToast("EVENT LOCKED - CLEAR EVENT " + std::to_string(save.careerUnlocked));
            }
        }
        if (in.back) {
            audio.triggerClick();
            state = GameState::Title;
        }
    }

    void updateTrackSelect(float dt, InputState& in) {
        titleOrbit += dt * 0.25f;
        stepAICars(dt, true);
        if (!cars.empty()) {
            const auto& c = cars[0];
            Vec3 goalPos = c.pos + Vec3{std::sin(c.yaw + 2.4f + titleOrbit * 0.3f) * 14.0f, 5.2f,
                                        std::cos(c.yaw + 2.4f + titleOrbit * 0.3f) * 14.0f};
            camPos = damp(camPos, goalPos, 2.5f, dt);
            camTarget = damp(camTarget, c.pos + Vec3{0, 1.0f, 0}, 4.5f, dt);
        }
        int numTracks = (int)Track::themes().size();
        if (in.leftPressed || in.upPressed) {
            trackCursor = (trackCursor + numTracks - 1) % numTracks;
            setupAttractRace(trackCursor);
            audio.triggerClick();
        }
        if (in.rightPressed || in.downPressed) {
            trackCursor = (trackCursor + 1) % numTracks;
            setupAttractRace(trackCursor);
            audio.triggerClick();
        }
        if (in.enter) { audio.triggerClick(); startRace(trackCursor); }
        if (in.back) { audio.triggerClick(); state = GameState::Title; }
    }

    void updateGarage(float dt, InputState& in) {
        garageAngle += dt * 0.42f;
        if (in.left) garageAngle -= dt * 1.6f;
        if (in.right) garageAngle += dt * 1.6f;

        // Cinematic low-angle showroom camera
        camPos = damp(camPos, {4.9f, 1.95f, 5.8f}, 5.0f, dt);
        camTarget = damp(camTarget, {0.55f, 0.72f, 0.0f}, 6.0f, dt);
        camFov = dampf(camFov, 44.0f, 4.0f, dt);
        audio.inRace.store(false);

        const int ITEMS = 12;
        if (in.upPressed)   { garageCursor = (garageCursor + ITEMS - 1) % ITEMS; audio.triggerClick(); }
        if (in.downPressed) { garageCursor = (garageCursor + 1) % ITEMS; audio.triggerClick(); }

        int ci = save.selectedCar;
        auto& cu = save.customs[ci];
        bool rebuild = false;

        int dir = (in.rightPressed ? 1 : (in.leftPressed ? -1 : 0));
        if (dir != 0 || in.enter) {
            switch (garageCursor) {
                case 0: // Switch / Buy Car
                    if (dir != 0) {
                        int next = (ci + (int)getCarSpecs().size() + dir) % (int)getCarSpecs().size();
                        save.selectedCar = next;
                        cars[0].specIdx = next;
                        cars[0].custom = save.customs[next];
                        rebuild = true;
                        audio.triggerClick();
                    } else if (!save.ownedCars[ci]) {
                        int price = getCarSpecs()[ci].price;
                        if (save.cash >= price) {
                            save.cash -= price;
                            save.ownedCars[ci] = true;
                            audio.triggerCash();
                            showToast("UNLOCKED " + getCarSpecs()[ci].name + "!");
                            saveToDisk();
                        } else showToast("NEED " + fmtCash(price));
                    }
                    break;
                case 1: // Paint
                    if (dir != 0 && save.ownedCars[ci]) {
                        int n = (int)getPaintPalette().size();
                        cu.paintIdx = (cu.paintIdx + n + dir) % n;
                        rebuild = true; audio.triggerClick();
                    } break;
                case 2: // Neon Underglow
                    if (dir != 0 && save.ownedCars[ci]) {
                        int n = (int)getNeonPalette().size();
                        cu.neonIdx = (cu.neonIdx + n + dir) % n;
                        audio.triggerClick();
                    } break;
                case 3: // Rims
                    if (dir != 0 && save.ownedCars[ci]) {
                        int n = (int)getRimColors().size();
                        cu.rimColorIdx = (cu.rimColorIdx + n + dir) % n;
                        rebuild = true; audio.triggerClick();
                    } break;
                case 4: // Spoiler
                    if (dir != 0 && save.ownedCars[ci]) {
                        cu.spoilerStyle = (cu.spoilerStyle + 4 + dir) % 4;
                        rebuild = true; audio.triggerClick();
                    } break;
                case 5: // Vinyl
                    if (dir != 0 && save.ownedCars[ci]) {
                        cu.vinylStyle = (cu.vinylStyle + 4 + dir) % 4;
                        rebuild = true; audio.triggerClick();
                    } break;
                case 6: // Body Kit
                    if (dir != 0 && save.ownedCars[ci]) {
                        cu.bodyKit = 1 - cu.bodyKit;
                        rebuild = true; audio.triggerClick();
                    } break;
                case 7: // Roof Scoop (classic NFS Underground!)
                    if (dir != 0 && save.ownedCars[ci]) {
                        cu.roofScoop = 1 - cu.roofScoop;
                        rebuild = true; audio.triggerClick();
                    } break;
                case 8:  tryUpgrade(cu.engineLvl, "ENGINE",  800, in.enter); break;
                case 9:  tryUpgrade(cu.turboLvl,  "TURBO",   950, in.enter); rebuild = true; break;
                case 10: tryUpgrade(cu.tireLvl,   "TIRES",   750, in.enter); break;
                case 11: tryUpgrade(cu.nosLvl,    "NITROUS", 850, in.enter); break;
            }
            cars[0].custom = save.customs[save.selectedCar];
            if (rebuild) cars[0].meshes.build(cars[0].specIdx, cars[0].custom);
        }

        if (in.back) {
            if (!save.ownedCars[save.selectedCar]) {
                save.selectedCar = 0;
                cars[0].specIdx = 0;
                cars[0].custom = save.customs[0];
                cars[0].meshes.build(0, cars[0].custom);
            }
            saveToDisk();
            audio.triggerClick();
            setupAttractRace(save.selectedTrack);
            state = returnStateFromGarage;
        }
    }

    void tryUpgrade(int& lvl, const char* name, int baseCost, bool pressed) {
        if (!pressed || !save.ownedCars[save.selectedCar]) return;
        if (lvl >= 3) { showToast(std::string(name) + " MAXED"); return; }
        int cost = baseCost * (lvl + 1);
        if (save.cash >= cost) {
            save.cash -= cost;
            lvl++;
            audio.triggerCash();
            showToast(std::string(name) + " LVL " + std::to_string(lvl) + " INSTALLED");
            saveToDisk();
        } else {
            showToast("NEED " + fmtCash(cost));
        }
    }

    void updateCountdown(float dt, InputState& in) {
        countdownTimer -= dt;
        int cInt = (int)std::ceil(countdownTimer);
        if (cInt < lastBeepInt && cInt >= 0) {
            lastBeepInt = cInt;
            audio.triggerBeep(cInt == 0);
        }
        for (auto& c : cars) {
            if (isDragRace()) {
                c.stepDragPhysics(dt, c.isPlayer && in.up ? 1.0f : 0.4f, 0.0f, false, false, false, track, false, track.dragFinishDist);
            } else {
                c.stepPhysics(dt, c.isPlayer && in.up ? 1.0f : 0.3f, 0.0f, 0.0f, false, false, track, false);
            }
        }
        updateChaseCamera(dt);
        audio.engineRpm.store(cars[0].rpm);
        audio.throttle.store(in.up ? 0.8f : 0.1f);
        audio.driftAmount.store(0.0f);
        audio.nosActive.store(0.0f);

        if (countdownTimer <= 0.0f) {
            if (isDragRace() && cars[0].rpm >= 0.62f && cars[0].rpm <= 0.90f) {
                cars[0].speed = 7.5f; // crisp NFSU Head Start launch!
                cars[0].stylePoints += 100.0f;
                cars[0].shiftCallout = "HEAD START! +100";
                cars[0].shiftCalloutCol = {1.0f, 0.86f, 0.20f, 1.0f};
                cars[0].shiftCalloutTimer = 1.4f;
                audio.triggerBov(0.85f);
            }
            state = GameState::Racing;
        }
        if (in.pausePressed) { state = GameState::Paused; pauseCursor = 0; audio.paused.store(true); }
    }

    void updateRacing(float dt, InputState& in) {
        if (in.pausePressed) { state = GameState::Paused; pauseCursor = 0; audio.paused.store(true); return; }
        if (in.camPressed) { camMode = (camMode + 1) % 3; audio.triggerClick(); }
        if (in.resetPressed && !isDragRace()) {
            auto& p0 = cars[0];
            int keepLap = p0.lap;
            float keepBestLap = p0.bestLapTime, keepCurLap = p0.currentLapTime;
            float keepDriftTotal = p0.driftTotalScore, keepBestDrift = p0.bestSingleDrift;
            float keepStyle = p0.stylePoints, keepTop = p0.topSpeedKmh, keepNos = p0.nos;
            float keepProg = p0.totalProgress;
            p0.resetAt(track, p0.trackS, 0.0f);
            p0.lap = keepLap; p0.bestLapTime = keepBestLap; p0.currentLapTime = keepCurLap;
            p0.driftTotalScore = keepDriftTotal; p0.bestSingleDrift = keepBestDrift;
            p0.stylePoints = keepStyle; p0.topSpeedKmh = keepTop; p0.nos = keepNos;
            p0.totalProgress = keepProg;
            showToast("CAR RESET");
        }

        raceTime += dt;

        // Player car physics (Drag manual-shift vs full Circuit/Drift/Sprint/Knockout!)
        float steerIn = (in.left ? 1.0f : 0.0f) - (in.right ? 1.0f : 0.0f);
        CarState::Events ev{};
        if (isDragRace()) {
            ev = cars[0].stepDragPhysics(dt, in.up ? 1.0f : 0.0f, -steerIn,
                                         in.shiftUpPressed, in.shiftDownPressed, in.nos, track, true, track.dragFinishDist);
            // AI drag rivals (auto-shift near redline with realistic skill variation)
            for (size_t i = 1; i < cars.size(); ++i) {
                auto& ai = cars[i];
                float targetShift = clampf(0.76f + ai.aiSkill * 0.14f, 0.78f, 0.91f);
                bool aiShift = (ai.rpm >= targetShift && ai.gear < 6 && ai.shiftTimer <= 0.0f);
                bool aiNos = (ai.gear >= 3 && ai.nos > 0.2f);
                ai.stepDragPhysics(dt, 1.0f, 0.0f, aiShift, false, aiNos, track, true, track.dragFinishDist);
            }
        } else {
            // Drafting / slipstream check
            float draft = 0.0f;
            for (size_t i = 1; i < cars.size(); ++i) {
                Vec3 toAI = cars[i].pos - cars[0].pos;
                float d = toAI.len();
                if (d > 4.0f && d < 24.0f && toAI.normalized().dot(cars[0].forward()) > 0.90f) {
                    draft = std::max(draft, 1.0f - (d - 4.0f) / 20.0f);
                }
            }
            ev = cars[0].stepPhysics(dt, in.up ? 1.0f : 0.0f, in.down ? 1.0f : 0.0f,
                                     steerIn, in.handbrake, in.nos, track, true, draft);
            stepAICars(dt, false);
        }
        if (ev.shifted) audio.triggerBov(0.65f + cars[0].turboSpool * 0.35f);
        if (ev.wallHit) {
            audio.triggerImpact(ev.wallHitForce);
            screenShake = std::max(screenShake, ev.wallHitForce * 0.85f);
            renderer.spawnSparks(ev.sparkPos, -cars[0].forward(), 14);
            if (ev.driftLost) {
                showToast("WALL HIT - DRIFT LOST!");
            }
        }
        if (ev.lapDone && !ev.raceDone) {
            audio.triggerLap();
            showToast("LAP " + std::to_string(cars[0].lap) + " / " + std::to_string(track.theme.laps));
        }

        // Car-to-car elastic bump collisions
        resolveCarCollisions();

        // Update race standings
        updateStandings();

        // Visual FX (drift smoke, skidmarks, sparks, NOS glow embers)
        spawnCarEffects(dt);
        Vec3 camFwd = (camTarget - camPos).normalized();
        renderer.updateEffects(dt, camPos, camFwd, rainEnabled);

        // Update live procedural audio
        auto& p = cars[0];
        audio.engineRpm.store(p.rpm);
        audio.throttle.store(p.throttle);
        audio.turboSpool.store(p.turboSpool);
        audio.driftAmount.store(p.drifting ? clampf((p.slipAngle - 0.08f) * 1.8f, 0.15f, 1.0f) : 0.0f);
        audio.nosActive.store(p.nosActive ? 1.0f : 0.0f);
        audio.speedNorm.store(clampf(p.speedKmh() / 240.0f, 0.0f, 1.2f));

        // Update camera
        updateChaseCamera(dt);

        // Check Lap Knockout elimination each time a lap is completed!
        bool playerKnockedOut = false;
        if (inCareer && getCareerEvents()[activeCareerEvent].type == EventType::Knockout) {
            int maxCompletedLap = 0;
            for (const auto& c : cars) {
                if (!c.eliminated) maxCompletedLap = std::max(maxCompletedLap, c.lap - 1);
            }
            int targetElims = std::min((int)cars.size() - 1, maxCompletedLap);
            while (eliminationsDone < targetElims && aliveCount > 1) {
                // Find the non-eliminated car currently in last place
                int lastIdx = -1;
                float lowestProg = 1e30f;
                for (size_t i = 0; i < cars.size(); ++i) {
                    if (!cars[i].eliminated && cars[i].totalProgress < lowestProg) {
                        lowestProg = cars[i].totalProgress;
                        lastIdx = (int)i;
                    }
                }
                if (lastIdx < 0) break;
                cars[lastIdx].eliminated = true;
                eliminationsDone++;
                aliveCount--;
                audio.triggerImpact(0.85f);
                if (lastIdx == 0) {
                    playerKnockedOut = true;
                } else {
                    showToast(cars[lastIdx].driverName + " KNOCKED OUT!");
                }
            }
            updateStandings();
            if (!playerKnockedOut && aliveCount == 1 && !cars[0].eliminated) {
                ev.raceDone = true;
            }
        }

        // Check finish
        if (ev.raceDone || playerKnockedOut) {
            finalizeRaceResults(playerKnockedOut);
        }
    }

    void finalizeRaceResults(bool playerKnockedOut) {
        auto& p = cars[0];
        p.bankActiveDrift();
        p.finishTime = raceTime;
        resultsPlace = p.place;
        resultsKnockedOut = playerKnockedOut;
        resultsCleared = false;
        resultsRankedUp = false;
        resultsUnlockedNext = false;
        resultsTierBonus = false;
        resultsTierCash = 0;
        resultsStyleBonus = 0;
        resultsRepEarned = 0;

        if (inCareer) {
            const auto& ev = getCareerEvents()[activeCareerEvent];
            bool won = false;
            if (ev.type == EventType::Drift) {
                won = (!playerKnockedOut && int(p.driftTotalScore) >= ev.driftTarget);
            } else {
                won = (!playerKnockedOut && p.place == 1);
            }
            resultsCleared = won;

            float placeMult[5] = {1.0f, 1.0f, 0.55f, 0.35f, 0.20f};
            float mult = won ? 1.0f : (playerKnockedOut ? 0.15f : placeMult[std::clamp(p.place, 1, 4)]);
            resultsCashEarned = int(ev.rewardCash * mult);
            resultsDriftBonus = int(p.driftTotalScore * (ev.type == EventType::Drift ? 0.12f : 0.20f));

            // Style Star Sponsor Bonus!
            float stars = computeStyleRating(save.customs[save.selectedCar]);
            if (won) {
                resultsStyleBonus = int(resultsCashEarned * styleBonusMultiplier(stars));
            }

            // REP & Rank Up check
            std::string oldRank = getRankTitle(save.rep);
            bool firstClear = !save.careerCleared[ev.id];
            resultsRepEarned = won ? (firstClear ? ev.rewardRep : ev.rewardRep / 3) : (ev.rewardRep / 5);
            save.rep += resultsRepEarned;
            std::string newRank = getRankTitle(save.rep);
            if (newRank != oldRank) {
                resultsRankedUp = true;
                resultsNewRank = newRank;
            }

            // Track bests
            if (save.careerBestPlace[ev.id] == 0 || p.place < save.careerBestPlace[ev.id]) {
                save.careerBestPlace[ev.id] = p.place;
            }
            if (int(p.driftTotalScore) > save.careerBestDrift[ev.id]) {
                save.careerBestDrift[ev.id] = int(p.driftTotalScore);
            }

            if (won) {
                save.careerCleared[ev.id] = true;
                if (ev.id + 2 > save.careerUnlocked && ev.id + 1 < careerEventCount()) {
                    save.careerUnlocked = ev.id + 2;
                    resultsUnlockedNext = true;
                }
                // Check Tier clear bonus (boss events: 4, 9, 14)
                if (firstClear && (ev.id == 4 || ev.id == 9 || ev.id == 14)) {
                    resultsTierBonus = true;
                    resultsTierCash = (ev.id == 4) ? 2000 : (ev.id == 9 ? 3500 : 6000);
                }
            }
            save.totalStylePoints += int(p.stylePoints);
            save.cash += resultsCashEarned + resultsDriftBonus + resultsStyleBonus + resultsTierCash;
        } else {
            static const float placeMult[5] = {1.0f, 1.0f, 0.65f, 0.40f, 0.25f};
            resultsCashEarned = int(track.theme.rewardBase * placeMult[std::clamp(p.place, 1, 4)]);
            resultsDriftBonus = int(p.driftTotalScore * 0.22f);
            save.cash += resultsCashEarned + resultsDriftBonus;
        }

        if (p.bestLapTime > 0.0f && (save.bestLaps[save.selectedTrack] <= 0.0f || p.bestLapTime < save.bestLaps[save.selectedTrack])) {
            save.bestLaps[save.selectedTrack] = p.bestLapTime;
        }
        saveToDisk();
        audio.triggerLap();
        audio.inRace.store(false);
        state = GameState::Results;
    }

    void updatePaused(float dt, InputState& in) {
        if (in.upPressed)   { pauseCursor = (pauseCursor + 3) % 4; audio.triggerClick(); }
        if (in.downPressed) { pauseCursor = (pauseCursor + 1) % 4; audio.triggerClick(); }
        if (in.pausePressed || in.back) { state = GameState::Racing; audio.paused.store(false); audio.triggerClick(); }
        if (in.enter) {
            audio.triggerClick();
            if (pauseCursor == 0) {
                audio.paused.store(false);
                state = GameState::Racing;
            } else if (pauseCursor == 1) {
                settingsCursor = 0;
                resetConfirmArmed = false;
                returnStateFromSettings = GameState::Paused;
                state = GameState::Settings;
            } else if (pauseCursor == 2) {
                audio.paused.store(false);
                if (inCareer) startCareerEvent(activeCareerEvent);
                else startRace(save.selectedTrack);
            } else {
                audio.paused.store(false);
                setupAttractRace(save.selectedTrack);
                state = inCareer ? GameState::Career : GameState::Title;
            }
        }
        (void)dt;
    }

    void updateResults(float dt, InputState& in) {
        stepAICars(dt, true);
        if (!cars.empty()) {
            const auto& c = cars[0];
            Vec3 goal = c.pos + Vec3{std::sin(globalTime * 0.55f) * 9.5f, 3.0f, std::cos(globalTime * 0.55f) * 9.5f};
            camPos = damp(camPos, goal, 3.0f, dt);
            camTarget = damp(camTarget, c.pos + Vec3{0, 0.9f, 0}, 5.0f, dt);
        }
        if (in.garagePressed) {
            audio.triggerClick();
            garageCursor = 0;
            returnStateFromGarage = inCareer ? GameState::Career : GameState::Title;
            state = GameState::Garage;
            return;
        }
        if (in.enter) {
            audio.triggerClick();
            if (inCareer) {
                if (resultsCleared && activeCareerEvent + 1 < careerEventCount()) {
                    careerCursor = activeCareerEvent + 1;
                    startCareerEvent(careerCursor);
                } else {
                    startCareerEvent(activeCareerEvent);
                }
            } else {
                startRace(save.selectedTrack);
            }
        }
        if (in.back) {
            audio.triggerClick();
            setupAttractRace(save.selectedTrack);
            if (inCareer) {
                careerCursor = std::clamp(save.careerUnlocked - 1, 0, careerEventCount() - 1);
                state = GameState::Career;
            } else {
                state = GameState::Title;
            }
        }
    }

    void stepAICars(float dt, bool includePlayer) {
        if (track.isDragStrip && includePlayer) {
            for (auto& c : cars) {
                c.pos.z += 28.0f * dt;
                c.wheelSpin += 28.0f * dt / 0.34f;
                c.rpm = 0.72f;
                if (c.pos.z > 820.0f) c.pos.z = 0.0f;
            }
            return;
        }
        size_t startIdx = includePlayer ? 0 : 1;
        for (size_t i = startIdx; i < cars.size(); ++i) {
            auto& ai = cars[i];
            if (ai.eliminated) continue;
            ai.aiLaneTimer -= dt;
            if (ai.aiLaneTimer <= 0.0f) {
                ai.aiLaneTimer = 2.0f + float((i * 17 + int(globalTime * 10)) % 30) * 0.1f;
                ai.aiTargetLane = ((int(globalTime * 3) + (int)i) % 3 - 1) * 3.4f;
            }
            float lookAhead = clampf(14.0f + ai.speed * 0.42f, 14.0f, 36.0f);
            TrackSample ahead = track.sampleAtDist(ai.trackS + lookAhead);
            TrackSample farAhead = track.sampleAtDist(ai.trackS + lookAhead * 1.9f);
            Vec3 target = ahead.pos + ahead.right * ai.aiTargetLane;
            Vec3 toT = target - ai.pos;
            float targetYaw = std::atan2(toT.x, toT.z);
            float dyaw = wrapAngle(targetYaw - ai.yaw);
            float steer = clampf(dyaw * 2.1f, -1.0f, 1.0f);

            float curveMag = std::abs(ahead.curvature) + std::abs(farAhead.curvature) * 0.7f;
            float targetSpd = clampf(74.0f - curveMag * 195.0f, 32.0f, ai.topSpeedMS());

            // Gentle rubber-banding to keep races close & thrilling!
            float skill = ai.aiSkill;
            if (!includePlayer && !cars.empty()) {
                float gap = cars[0].totalProgress - ai.totalProgress;
                skill += clampf(gap * 0.0014f, -0.14f, 0.16f);
            }
            targetSpd *= clampf(skill, 0.72f, 1.15f);

            float thr = (ai.speed < targetSpd) ? 1.0f : 0.25f;
            float brk = (ai.speed > targetSpd + 10.0f) ? 0.6f : 0.0f;
            bool hb = isDriftRace() ? (curveMag > 0.065f && ai.speed > 20.0f)
                                    : (curveMag > 0.14f && ai.speed > 30.0f);
            bool useNos = (curveMag < 0.03f && ai.nos > 0.5f && !includePlayer && cars[0].totalProgress > ai.totalProgress + 15.0f);
            ai.stepPhysics(dt, thr, brk, steer, hb, useNos, track, true);
        }
        if (includePlayer) {
            spawnCarEffects(dt);
            Vec3 camFwd = (camTarget - camPos).normalized();
            renderer.updateEffects(dt, camPos, camFwd, rainEnabled);
        }
    }

    void resolveCarCollisions() {
        for (size_t i = 0; i < cars.size(); ++i) {
            if (cars[i].eliminated) continue;
            for (size_t j = i + 1; j < cars.size(); ++j) {
                if (cars[j].eliminated) continue;
                Vec3 d = cars[j].pos - cars[i].pos;
                d.y = 0;
                float dist = d.len();
                float minDist = 2.65f;
                if (dist < minDist && dist > 0.001f) {
                    Vec3 n = d * (1.0f / dist);
                    float pen = (minDist - dist) * 0.52f;
                    cars[i].pos -= n * pen;
                    cars[j].pos += n * pen;
                    Vec3 rel = cars[j].vel - cars[i].vel;
                    float vn = rel.dot(n);
                    if (vn < 0) {
                        Vec3 imp = n * (-vn * 0.65f);
                        cars[i].vel -= imp;
                        cars[j].vel += imp;
                        if (i == 0 && -vn > 2.5f) {
                            audio.triggerImpact(clampf(-vn / 14.0f, 0.25f, 0.9f));
                            screenShake = std::max(screenShake, 0.45f);
                            renderer.spawnSparks((cars[i].pos + cars[j].pos) * 0.5f + Vec3{0, 0.5f, 0}, {0, 1, 0}, 8);
                        }
                    }
                }
            }
        }
    }

    void updateStandings() {
        std::vector<int> order(cars.size());
        for (size_t i = 0; i < cars.size(); ++i) order[i] = (int)i;
        bool driftMode = isDriftRace();
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            if (cars[a].eliminated != cars[b].eliminated) return !cars[a].eliminated;
            if (driftMode) {
                float sa = cars[a].liveDriftTotal();
                float sb = cars[b].liveDriftTotal();
                return sa > sb;
            }
            if (cars[a].finished != cars[b].finished) return cars[a].finished;
            return cars[a].totalProgress > cars[b].totalProgress;
        });
        for (size_t rank = 0; rank < order.size(); ++rank) {
            cars[order[rank]].place = (int)rank + 1;
        }
    }

    void spawnCarEffects(float dt) {
        for (size_t i = 0; i < cars.size(); ++i) {
            auto& c = cars[i];
            if (c.eliminated) continue;
            const auto& sp = getCarSpecs()[c.specIdx % (int)getCarSpecs().size()];
            Vec3 rgt = c.right(), fwd = c.forward();
            float wheelHalfW = sp.width * 0.5f + (c.custom.bodyKit ? 0.11f : 0.02f);
            Vec3 tL = c.pos - rgt * wheelHalfW - fwd * (sp.length * 0.31f);
            Vec3 tR = c.pos + rgt * wheelHalfW - fwd * (sp.length * 0.31f);

            if (c.drifting) {
                if (hasPrevTire[i] && (tL - prevTireL[i]).lenSq() < 16.0f) {
                    renderer.addSkid(prevTireL[i], tL, rgt, 0.28f);
                    renderer.addSkid(prevTireR[i], tR, rgt, 0.28f);
                }
                // Tire smoke puffs scaled cleanly by real slip angle!
                float smokeI = clampf((c.slipAngle - 0.08f) * 2.2f, 0.22f, 1.0f);
                Vec3 nc = getNeonPalette()[c.custom.neonIdx % (int)getNeonPalette().size()];
                Vec4 sCol{lerpf(0.75f, nc.x, 0.20f), lerpf(0.78f, nc.y, 0.20f), lerpf(0.84f, nc.z, 0.20f), 0.20f + 0.24f * smokeI};
                float sz = 0.55f + 0.45f * smokeI;
                renderer.spawnParticle(tL + Vec3{0, 0.18f, 0}, {0, 0.6f, 0}, sCol, sz, 0.58f, 1.95f, 0);
                renderer.spawnParticle(tR + Vec3{0, 0.18f, 0}, {0, 0.6f, 0}, sCol, sz, 0.58f, 1.95f, 0);
            }
            if (c.scrapeIntensity > 0.25f) {
                renderer.spawnSparks(c.pos + rgt * (c.lateralOffset > 0 ? 1.0f : -1.0f) + Vec3{0, 0.42f, 0},
                                     -fwd, 2);
            }
            if (c.nosActive) {
                Vec3 exL = c.pos - rgt * 0.52f - fwd * (sp.length * 0.52f) + Vec3{0, 0.22f, 0};
                Vec3 exR = c.pos + rgt * 0.52f - fwd * (sp.length * 0.52f) + Vec3{0, 0.22f, 0};
                renderer.spawnParticle(exL, -fwd * 6.0f, {0.25f, 1.3f, 2.8f, 0.8f}, 0.55f, 0.12f, -1.5f, 1);
                renderer.spawnParticle(exR, -fwd * 6.0f, {0.25f, 1.3f, 2.8f, 0.8f}, 0.55f, 0.12f, -1.5f, 1);
            }
            prevTireL[i] = tL;
            prevTireR[i] = tR;
            hasPrevTire[i] = true;
        }
        (void)dt;
    }

    void updateChaseCamera(float dt) {
        if (cars.empty()) return;
        const auto& c = cars[0];
        Vec3 fwd = c.forward();
        Vec3 velDir = c.vel.lenSq() > 9.0f ? lerp(fwd, c.vel.normalized(), 0.35f).normalized() : fwd;

        Vec3 goalPos, goalTarget;
        float baseFov = 62.0f;
        if (camMode == 0) {
            goalPos = c.pos - velDir * 8.2f + Vec3{0, 3.0f, 0};
            goalTarget = c.pos + fwd * 8.0f + Vec3{0, 1.05f, 0};
            baseFov = 62.0f;
        } else if (camMode == 1) {
            goalPos = c.pos - velDir * 6.1f + Vec3{0, 2.15f, 0};
            goalTarget = c.pos + fwd * 9.0f + Vec3{0, 0.95f, 0};
            baseFov = 66.0f;
        } else {
            goalPos = c.pos + fwd * 1.45f + Vec3{0, 1.12f, 0};
            goalTarget = c.pos + fwd * 22.0f + Vec3{0, 1.0f, 0};
            baseFov = 74.0f;
        }
        float speedFov = clampf(c.speedKmh() / 260.0f, 0.0f, 1.0f) * 12.0f + (c.nosActive ? 11.0f : 0.0f);
        camPos = damp(camPos, goalPos, camMode == 2 ? 28.0f : 9.5f, dt);
        camTarget = damp(camTarget, goalTarget, camMode == 2 ? 32.0f : 14.0f, dt);
        camFov = dampf(camFov, baseFov + speedFov, 7.0f, dt);
    }

    // --- UI Drawing ---
    void drawTitleUI() {
        float W = float(renderer.width), H = float(renderer.height);
        float s = clampf(H / 720.0f, 0.72f, 1.5f);
        // Sleek slanted left menu backing (leaves all hero cars unobstructed on the right!)
        float panelW = std::min(W * 0.34f, 430.0f * s);
        ui.rect(0, 0, panelW, H, {0.015f, 0.025f, 0.06f, 0.72f});
        ui.rect(panelW, 0, 3.0f * s, H, {0.0f, 0.90f, 1.0f, 0.55f});

        float lx = 52.0f * s;
        ui.text("APEX", lx, 72.0f * s, 1.95f * s, {1.0f, 1.0f, 1.0f, 1.0f});
        ui.text("UNDERGROUND", lx + 4.0f * s, 152.0f * s, 0.98f * s, {0.0f, 0.92f, 1.0f, 1.0f});
        ui.rect(lx + 4.0f * s, 204.0f * s, 290.0f * s, 4.0f * s, {1.0f, 0.18f, 0.68f, 1.0f}, -0.25f);

        static const char* items[6] = {"CAREER MODE", "QUICK RACE", "TRACK SELECT", "GARAGE & TUNING", "SETTINGS", "EXIT"};
        for (int i = 0; i < 6; ++i) {
            bool sel = (i == titleCursor);
            float y = 230.0f * s + i * 44.0f * s;
            if (sel) {
                ui.rect(lx - 8.0f * s, y, 326.0f * s, 36.0f * s, {0.0f, 0.85f, 1.0f, 0.24f}, -0.20f);
                ui.rect(lx - 8.0f * s, y, 7.0f * s, 36.0f * s, {1.0f, 0.18f, 0.68f, 1.0f}, -0.20f);
            }
            ui.text(items[i], sel ? lx + 20.0f * s : lx + 8.0f * s, y + 4.0f * s, 0.56f * s,
                    sel ? Vec4{1.0f, 1.0f, 1.0f, 1.0f} : Vec4{0.72f, 0.78f, 0.88f, 0.90f});
        }

        // Rank, Cash & controls footer
        ui.text(std::string(getRankTitle(save.rep)) + "  //  " + std::to_string(save.rep) + " REP",
                lx + 4.0f * s, H - 128.0f * s, 0.34f * s, {1.0f, 0.82f, 0.22f, 0.95f});
        ui.text("CASH  " + fmtCash(save.cash), lx + 4.0f * s, H - 102.0f * s, 0.56f * s, {0.35f, 1.0f, 0.55f, 1.0f});
        ui.text("WASD DRIVE  |  SPACE DRIFT  |  SHIFT NOS", lx + 4.0f * s, H - 62.0f * s, 0.34f * s, {0.78f, 0.84f, 0.94f, 0.86f});
        ui.text("ENTER SELECT  |  F11 FULLSCREEN  |  M MUSIC", lx + 4.0f * s, H - 38.0f * s, 0.30f * s, {0.62f, 0.70f, 0.84f, 0.78f});

        // Bottom-right credit badge
        std::string credit = "Made by Antigravity & SohamRoy20";
        float cScale = 0.36f * s;
        float cw = ui.measureText(credit, cScale) + 28.0f * s;
        ui.rect(W - cw - 20.0f * s, H - 46.0f * s, cw, 28.0f * s, {0.015f, 0.025f, 0.06f, 0.68f}, -0.18f);
        ui.rect(W - cw - 20.0f * s, H - 19.0f * s, cw, 2.0f * s, {0.0f, 0.90f, 1.0f, 0.75f}, -0.18f);
        ui.textRight(credit, W - 32.0f * s, H - 42.0f * s, cScale, {0.86f, 0.92f, 1.0f, 0.92f});
    }

    void drawCareerUI() {
        float W = float(renderer.width), H = float(renderer.height);
        float s = clampf(H / 720.0f, 0.72f, 1.4f);
        const auto& events = getCareerEvents();
        const auto& selEv = events[std::clamp(careerCursor, 0, (int)events.size() - 1)];

        // Fullscreen moody translucent backdrop so the glowing night city peeks behind
        ui.rect(0, 0, W, H, {0.01f, 0.018f, 0.048f, 0.62f});

        // Header bar
        ui.rect(0, 0, W, 86.0f * s, {0.02f, 0.03f, 0.07f, 0.88f});
        ui.rect(0, 84.0f * s, W, 3.0f * s, {1.0f, 0.18f, 0.68f, 0.95f});
        ui.text("UNDERGROUND CAREER", 42.0f * s, 20.0f * s, 0.90f * s, {1, 1, 1, 1});

        // Rank & REP progress bar in top-center
        int prevReq = 0, nextReq = 500;
        const char* rankStr = getRankTitle(save.rep, prevReq, nextReq);
        float repFrac = (nextReq > prevReq) ? clampf(float(save.rep - prevReq) / float(nextReq - prevReq), 0.0f, 1.0f) : 1.0f;
        float rx = W * 0.45f;
        ui.text(rankStr, rx, 18.0f * s, 0.40f * s, {1.0f, 0.84f, 0.22f, 1.0f});
        ui.textRight(std::to_string(save.rep) + " REP", rx + 260.0f * s, 18.0f * s, 0.36f * s, {0.82f, 0.88f, 0.96f, 0.9f});
        ui.rect(rx, 48.0f * s, 260.0f * s, 12.0f * s, {1, 1, 1, 0.14f}, -0.20f);
        ui.rect(rx, 48.0f * s, 260.0f * s * repFrac, 12.0f * s, {0.0f, 0.90f, 1.0f, 1.0f}, -0.20f);

        ui.textRight(fmtCash(save.cash), W - 42.0f * s, 24.0f * s, 0.78f * s, {0.35f, 1.0f, 0.55f, 1.0f});

        // Left: 15-Event Underground Ladder (3 Tiers of 5 events)
        float lx = 38.0f * s, ly = 104.0f * s, lw = std::min(W * 0.54f, 680.0f * s);
        float lh = H - 156.0f * s;
        ui.rect(lx, ly, lw, lh, {0.02f, 0.03f, 0.075f, 0.86f});
        ui.rect(lx, ly, 4.0f * s, lh, {0.0f, 0.90f, 1.0f, 0.9f});

        float rowH = (lh - 16.0f * s) / float(events.size());
        for (int i = 0; i < (int)events.size(); ++i) {
            const auto& e = events[i];
            bool unlocked = (i < save.careerUnlocked);
            bool cleared = save.careerCleared[i];
            bool sel = (i == careerCursor);
            float y = ly + 8.0f * s + i * rowH;

            if (sel) {
                ui.rect(lx + 8.0f * s, y + 1.0f * s, lw - 16.0f * s, rowH - 2.0f * s,
                        unlocked ? Vec4{0.0f, 0.85f, 1.0f, 0.25f} : Vec4{0.55f, 0.58f, 0.65f, 0.18f}, -0.10f);
            } else if (i == 5 || i == 10) {
                ui.rect(lx + 10.0f * s, y, lw - 20.0f * s, 1.5f * s, {1, 1, 1, 0.18f});
            }

            char numBuf[8];
            std::snprintf(numBuf, sizeof(numBuf), "%02d", i + 1);
            Vec4 tc = unlocked ? (sel ? Vec4{1, 1, 1, 1} : Vec4{0.84f, 0.88f, 0.96f, 0.95f})
                               : Vec4{0.44f, 0.48f, 0.56f, 0.72f};
            ui.text(numBuf, lx + 18.0f * s, y + rowH * 0.22f, 0.36f * s,
                    cleared ? Vec4{0.32f, 1.0f, 0.55f, 1.0f} : (unlocked ? Vec4{0.0f, 0.90f, 1.0f, 1.0f} : tc));
            ui.text(e.title, lx + 52.0f * s, y + rowH * 0.22f, 0.36f * s, tc);

            // Event type pill
            Vec4 pillCol = unlocked ? eventTypeColor(e.type) : Vec4{0.4f, 0.42f, 0.48f, 0.5f};
            float bx = lx + lw - 224.0f * s;
            float pillY = y + rowH * 0.18f;
            float pillH = rowH * 0.64f;
            ui.rect(bx, pillY, 106.0f * s, pillH, {pillCol.x, pillCol.y, pillCol.z, 0.22f}, -0.15f);
            ui.textCentered(eventTypeName(e.type), bx + 53.0f * s, pillY + pillH * 0.20f, 0.27f * s, pillCol);

            // Status tag
            const char* status = cleared ? "CLEARED" : (unlocked ? (i == save.careerUnlocked - 1 ? "NEXT" : "OPEN") : "LOCKED");
            Vec4 stCol = cleared ? Vec4{0.32f, 1.0f, 0.55f, 1.0f}
                       : (unlocked ? Vec4{1.0f, 0.86f, 0.22f, 1.0f} : Vec4{0.48f, 0.50f, 0.58f, 0.75f});
            ui.textRight(status, lx + lw - 16.0f * s, y + rowH * 0.24f, 0.30f * s, stCol);
        }

        // Right: Selected Event Briefing & Car Style Card
        float dx = lx + lw + 26.0f * s, dw = W - dx - 38.0f * s, dy = ly, dh = lh;
        ui.rect(dx, dy, dw, dh, {0.02f, 0.03f, 0.08f, 0.88f});
        Vec4 accent = eventTypeColor(selEv.type);
        ui.rect(dx, dy, dw, 5.0f * s, accent);

        bool selUnlocked = (careerCursor < save.careerUnlocked);
        int clearedCount = 0;
        for (bool cl : save.careerCleared) if (cl) clearedCount++;

        ui.text(tierName(selEv.tier), dx + 24.0f * s, dy + 18.0f * s, 0.34f * s, accent);
        ui.text(selEv.title, dx + 24.0f * s, dy + 48.0f * s, 0.68f * s, {1, 1, 1, 1});
        ui.text(std::string(eventTypeName(selEv.type)) + "  //  " + Track::themes()[selEv.trackId].name,
                dx + 26.0f * s, dy + 94.0f * s, 0.38f * s, {0.78f, 0.86f, 0.96f, 0.92f});

        ui.rect(dx + 24.0f * s, dy + 128.0f * s, dw - 48.0f * s, 2.0f * s, {1, 1, 1, 0.14f});

        auto infoRow = [&](float oy, const char* k, const std::string& v, const Vec4& vc) {
            ui.text(k, dx + 24.0f * s, dy + oy * s, 0.38f * s, {0.68f, 0.76f, 0.88f, 0.95f});
            ui.textRight(v, dx + dw - 24.0f * s, dy + oy * s, 0.40f * s, vc);
        };
        std::string goalStr = (selEv.type == EventType::Drift)
            ? ("SCORE " + std::to_string(selEv.driftTarget) + "+ PTS")
            : (selEv.type == EventType::BossDuel ? ("BEAT " + selEv.rivalName + " (1v1)")
               : (selEv.type == EventType::Knockout ? "SURVIVE & FINISH 1ST" : "FINISH 1ST PLACE"));
        infoRow(146, "OBJECTIVE", goalStr, {1.0f, 0.86f, 0.22f, 1.0f});
        infoRow(180, "LAPS", std::to_string(selEv.laps), {1, 1, 1, 1});
        infoRow(214, "PRIZE CASH", fmtCash(selEv.rewardCash), {0.35f, 1.0f, 0.55f, 1.0f});
        infoRow(248, "REP REWARD", "+" + std::to_string(selEv.rewardRep) + " REP", {0.0f, 0.92f, 1.0f, 1.0f});
        if (selEv.type == EventType::Drift) {
            std::string bd = save.careerBestDrift[selEv.id] > 0 ? (std::to_string(save.careerBestDrift[selEv.id]) + " PTS") : "--";
            infoRow(282, "BEST DRIFT", bd, {1.0f, 0.28f, 0.72f, 1.0f});
        } else {
            std::string bp = save.careerBestPlace[selEv.id] > 0 ? ("P" + std::to_string(save.careerBestPlace[selEv.id])) : "--";
            infoRow(282, "BEST FINISH", bp, {1.0f, 1.0f, 1.0f, 1.0f});
        }

        // Style Rating & Progress Card
        float stars = computeStyleRating(save.customs[save.selectedCar]);
        int pct = int(std::round(styleBonusMultiplier(stars) * 100.0f));
        char starBuf[32];
        std::snprintf(starBuf, sizeof(starBuf), "%.1f / 5.0  (+%d%%)", stars, pct);
        ui.rect(dx + 24.0f * s, dy + 332.0f * s, dw - 48.0f * s, 2.0f * s, {1, 1, 1, 0.14f});
        infoRow(348, "CAR STYLE", starBuf, {1.0f, 0.86f, 0.22f, 1.0f});
        infoRow(382, "ACTIVE CAR", getCarSpecs()[save.selectedCar].name, {0.0f, 0.92f, 1.0f, 1.0f});
        infoRow(416, "CAREER PROGRESS", std::to_string(clearedCount) + " / " + std::to_string((int)events.size()), {0.35f, 1.0f, 0.55f, 1.0f});

        // Action prompt button
        float btnY = dy + dh - 72.0f * s;
        Vec4 btnCol = selUnlocked ? accent : Vec4{0.35f, 0.38f, 0.44f, 0.6f};
        ui.rect(dx + 28.0f * s, btnY, dw - 56.0f * s, 48.0f * s, {btnCol.x, btnCol.y, btnCol.z, selUnlocked ? 0.32f : 0.16f}, -0.15f);
        ui.rectOutline(dx + 28.0f * s, btnY, dw - 56.0f * s, 48.0f * s, 2.0f * s, btnCol, -0.15f);
        ui.textCentered(selUnlocked ? (save.careerCleared[selEv.id] ? "REPLAY EVENT [ENTER]" : "START EVENT [ENTER]") : "LOCKED",
                        dx + dw * 0.5f, btnY + 9.0f * s, 0.48f * s, selUnlocked ? Vec4{1, 1, 1, 1} : Vec4{0.65f, 0.68f, 0.75f, 0.8f});

        ui.textCentered("UP/DOWN SELECT  |  ENTER START  |  G GARAGE & UPGRADES  |  ESC BACK",
                        W * 0.5f, H - 36.0f * s, 0.38f * s, {0.84f, 0.90f, 0.98f, 0.92f});
    }

    void drawTrackSelectUI() {
        float W = float(renderer.width), H = float(renderer.height);
        const auto& themes = Track::themes();
        const auto& th = themes[trackCursor];

        ui.rect(0, 0, W, 110, {0.02f, 0.03f, 0.07f, 0.72f});
        ui.text("SELECT CIRCUIT", 64, 30, 1.05f, {1.0f, 1.0f, 1.0f, 1.0f});
        ui.textRight(fmtCash(save.cash), W - 64, 36, 0.72f, {0.35f, 1.0f, 0.55f, 1.0f});

        float bw = 540, bh = 220;
        float bx = 64, by = H - bh - 76;
        ui.rect(bx, by, bw, bh, {0.02f, 0.04f, 0.09f, 0.84f}, -0.10f);
        ui.rect(bx, by, bw, 5, {th.neonAccent.x, th.neonAccent.y, th.neonAccent.z, 1.0f}, -0.10f);

        ui.text(th.name, bx + 28, by + 26, 0.98f, {1, 1, 1, 1});
        ui.text(th.subtitle, bx + 30, by + 84, 0.46f, {th.neonAccent.x, th.neonAccent.y, th.neonAccent.z, 1.0f});
        ui.text("WIN PRIZE: " + fmtCash(th.rewardBase), bx + 30, by + 124, 0.52f, {0.35f, 1.0f, 0.55f, 1.0f});
        std::string best = save.bestLaps[trackCursor] > 0.0f ? fmtTime(save.bestLaps[trackCursor]) : "--:--.--";
        ui.text("BEST LAP: " + best, bx + 30, by + 162, 0.46f, {0.82f, 0.88f, 0.96f, 0.9f});

        ui.textCentered("<  LEFT / RIGHT TO BROWSE  |  ENTER TO RACE  |  ESC BACK  >", W * 0.5f, H - 46, 0.42f, {0.85f, 0.90f, 1.0f, 0.88f});
    }

    void drawGarageUI() {
        float W = float(renderer.width), H = float(renderer.height);
        int ci = save.selectedCar;
        const auto& sp = getCarSpecs()[ci];
        const auto& cu = save.customs[ci];
        bool owned = save.ownedCars[ci];

        // Top bar
        ui.rect(0, 0, W, 86, {0.02f, 0.03f, 0.06f, 0.82f});
        ui.rect(0, 84, W, 3, {0.0f, 0.90f, 1.0f, 0.9f});
        ui.text("UNDERGROUND GARAGE", 44, 22, 0.92f, {1, 1, 1, 1});
        ui.textRight(fmtCash(save.cash), W - 44, 24, 0.82f, {0.35f, 1.0f, 0.55f, 1.0f});

        // Left customization panel
        float px = 38, py = 110, pw = 420;
        ui.rect(px, py, pw, H - 180, {0.02f, 0.03f, 0.07f, 0.82f});
        ui.rect(px, py, 4, H - 180, {1.0f, 0.18f, 0.68f, 0.95f});

        static const char* spoilerNames[4] = {"NONE", "STREET LIP", "GT WING", "DOUBLE DRAG"};
        static const char* vinylNames[4]   = {"CLEAN", "RACING STRIPES", "SIDE SLASH", "CARBON HOOD"};
        static const char* neonNames[8]    = {"OFF", "CYAN", "BLUE", "MAGENTA", "ACID GREEN", "ORANGE", "RED", "ICE WHITE"};

        auto upgLabel = [&](int lvl, int base) {
            return lvl >= 3 ? "MAX" : ("LVL " + std::to_string(lvl) + "  (" + fmtCash(base * (lvl + 1)) + ")");
        };

        std::string vals[12] = {
            sp.name + (owned ? "" : " [" + fmtCash(sp.price) + "]"),
            "STYLE #" + std::to_string(cu.paintIdx + 1),
            neonNames[cu.neonIdx % 8],
            "COLOR #" + std::to_string(cu.rimColorIdx + 1),
            spoilerNames[cu.spoilerStyle % 4],
            vinylNames[cu.vinylStyle % 4],
            cu.bodyKit ? "WIDEBODY" : "STREET",
            cu.roofScoop ? "INSTALLED" : "NONE",
            upgLabel(cu.engineLvl, 800),
            upgLabel(cu.turboLvl, 950),
            upgLabel(cu.tireLvl, 750),
            upgLabel(cu.nosLvl, 850)
        };
        static const char* labels[12] = {
            "CAR", "PAINT", "NEON", "RIMS", "SPOILER", "VINYL", "BODY KIT", "ROOF SCOOP",
            "ENGINE", "TURBO", "TIRES", "NITROUS"
        };

        for (int i = 0; i < 12; ++i) {
            bool sel = (i == garageCursor);
            float y = py + 12.0f + i * 40.5f;
            if (sel) ui.rect(px + 8, y, pw - 16, 35, {0.0f, 0.85f, 1.0f, 0.25f}, -0.10f);
            ui.text(labels[i], px + 22, y + 6, 0.41f, sel ? Vec4{0.0f, 0.95f, 1.0f, 1.0f} : Vec4{0.68f, 0.74f, 0.84f, 0.9f});
            ui.textRight(vals[i], px + pw - 20, y + 6, 0.41f,
                         (!owned && i > 0) ? Vec4{0.45f, 0.48f, 0.55f, 0.8f} : Vec4{1, 1, 1, 1});
        }

        // Right stat bars for selected car + Style Rating
        float sx = W - 360, sy = H - 262;
        ui.rect(sx, sy, 320, 192, {0.02f, 0.03f, 0.07f, 0.80f});
        ui.text(sp.name, sx + 20, sy + 12, 0.62f, {1, 1, 1, 1});
        ui.text(sp.subtitle, sx + 22, sy + 44, 0.36f, {0.0f, 0.90f, 1.0f, 1.0f});

        float statTop = clampf((sp.baseTopSpeed + cu.engineLvl * 5.2f + cu.turboLvl * 3.5f) / 100.0f, 0.1f, 1.0f);
        float statAcc = clampf((sp.baseAccel + cu.engineLvl * 3.2f + cu.turboLvl * 2.5f) / 48.0f, 0.1f, 1.0f);
        float statGrp = clampf((sp.baseGrip + cu.tireLvl * 0.14f) / 1.7f, 0.1f, 1.0f);
        float styleStars = computeStyleRating(cu);
        drawStatBar(sx + 20, sy + 78,  278, "TOP SPEED", statTop, {0.0f, 0.90f, 1.0f, 1.0f});
        drawStatBar(sx + 20, sy + 106, 278, "ACCEL",     statAcc, {1.0f, 0.28f, 0.72f, 1.0f});
        drawStatBar(sx + 20, sy + 134, 278, "HANDLING",  statGrp, {0.32f, 1.0f, 0.52f, 1.0f});
        char stLbl[32];
        std::snprintf(stLbl, sizeof(stLbl), "STYLE %.1f/5 (+%d%%)", styleStars, int(std::round(styleBonusMultiplier(styleStars) * 100.0f)));
        ui.text(stLbl, sx + 20, sy + 162, 0.32f, {1.0f, 0.86f, 0.22f, 1.0f});

        ui.textCentered("UP/DOWN SELECT  |  LEFT/RIGHT CHANGE  |  ENTER BUY/UPGRADE  |  ESC DONE",
                        W * 0.5f, H - 38, 0.38f, {0.82f, 0.88f, 0.98f, 0.9f});
    }

    void drawStatBar(float x, float y, float w, const char* lbl, float frac, const Vec4& col) {
        ui.text(lbl, x, y - 2, 0.33f, {0.82f, 0.88f, 0.95f, 0.9f});
        float bx = x + 105, bw = w - 105;
        ui.rect(bx, y + 3, bw, 12, {1, 1, 1, 0.12f}, -0.25f);
        ui.rect(bx, y + 3, bw * frac, 12, col, -0.25f);
    }

    void drawRaceHUD() {
        if (cars.empty()) return;
        if (isDragRace()) { drawDragHUD(); return; }
        const auto& p = cars[0];
        float W = float(renderer.width), H = float(renderer.height);
        bool driftMode = isDriftRace();
        bool koMode = inCareer && getCareerEvents()[activeCareerEvent].type == EventType::Knockout;
        int activeField = koMode ? aliveCount : (int)cars.size();

        // Early-2000s icy-teal translucent tuner panel styling (NFS: Underground 2003!)
        Vec4 panelBg{0.02f, 0.06f, 0.11f, 0.68f};
        Vec4 teal{0.18f, 0.90f, 1.0f, 1.0f};

        // --- TOP-LEFT ---
        if (driftMode) {
            const auto& ev = getCareerEvents()[activeCareerEvent];
            int totalD = int(p.liveDriftTotal());
            ui.rect(24, 20, 276, 130, panelBg, -0.10f);
            ui.rect(24, 20, 5, 130, {1.0f, 0.82f, 0.16f, 1.0f}, -0.10f);
            ui.text("LAP " + std::to_string(std::min(p.lap, track.theme.laps)) + "/" + std::to_string(track.theme.laps),
                    42, 26, 0.44f, teal);
            ui.text("TOTAL: " + std::to_string(totalD) + " / " + std::to_string(ev.driftTarget),
                    42, 56, 0.37f, totalD >= ev.driftTarget ? Vec4{0.32f, 1.0f, 0.55f, 1.0f} : Vec4{1, 1, 1, 1});
            ui.text("BEST:  " + std::to_string(int(p.bestSingleDrift)), 42, 83, 0.36f, {0.78f, 0.88f, 0.96f, 0.9f});
            float nextReq = CarState::nextDriftMultiplierThreshold(p.driftComboScore);
            char mBuf[48];
            if (nextReq > 0.0f) {
                std::snprintf(mBuf, sizeof(mBuf), "GAIN X%d AT %d", int(p.driftMultiplier) + 1, int(nextReq));
            } else {
                std::snprintf(mBuf, sizeof(mBuf), "MULTIPLIER MAXED!");
            }
            ui.text(mBuf, 42, 112, 0.30f, nextReq > 0.0f ? Vec4{1.0f, 0.82f, 0.16f, 0.92f} : Vec4{0.32f, 1.0f, 0.55f, 1.0f});
            // Bold yellow integer multiplier badge!
            ui.textRight("X" + std::to_string(int(p.driftMultiplier)), 284, 22, 0.72f, {1.0f, 0.86f, 0.14f, 1.0f});
        } else {
            ui.rect(24, 20, 232, 100, panelBg, -0.10f);
            ui.rect(24, 20, 5, 100, inCareer ? eventTypeColor(getCareerEvents()[activeCareerEvent].type) : teal, -0.10f);
            ui.text("LAP  " + std::to_string(std::min(p.lap, track.theme.laps)) + "/" + std::to_string(track.theme.laps),
                    40, 24, 0.62f, teal);
            ui.text("CURRENT: " + fmtTime(p.currentLapTime), 42, 62, 0.34f, {0.92f, 0.96f, 1.0f, 0.95f});
            std::string bStr = p.bestLapTime > 0 ? fmtTime(p.bestLapTime) : "--:--.--";
            ui.text("BEST:       " + bStr, 42, 88, 0.34f, {0.68f, 0.86f, 0.94f, 0.85f});
            if (koMode) {
                bool danger = (p.place >= aliveCount && aliveCount > 1);
                ui.rect(24, 128, 210, 28, danger ? Vec4{0.62f, 0.06f, 0.10f, 0.88f} : panelBg, -0.10f);
                ui.textCentered(danger ? "DANGER: LAST!" : "KNOCKOUT LIVE", 129, 131, 0.34f,
                                danger ? Vec4{1.0f, 0.86f, 0.20f, 1.0f} : Vec4{1.0f, 0.48f, 0.18f, 1.0f});
            }
        }

        // --- MIDDLE-LEFT: Translucent Minimap ---
        drawMinimap(28, H * 0.42f, 162, 162);

        // --- TOP-RIGHT: Position + Live Standings / Drift Leaderboard + Style Points! ---
        float rw = 248, rx = W - rw - 24;
        float boardH = 66.0f + float(cars.size()) * 26.0f + 34.0f;
        ui.rect(rx, 20, rw, boardH, panelBg, -0.06f);
        ui.rect(rx + rw - 5, 20, 5, boardH, teal, -0.06f);
        static const char* ord[5] = {"", "1ST", "2ND", "3RD", "4TH"};
        ui.text(ord[std::clamp(p.place, 1, 4)], rx + 16, 22, 0.84f,
                p.place == 1 ? Vec4{1.0f, 0.86f, 0.18f, 1.0f} : Vec4{1, 1, 1, 1});
        ui.text("/ " + std::to_string(std::max(1, activeField)), rx + 98, 42, 0.44f, {0.72f, 0.86f, 0.94f, 0.9f});

        std::vector<int> order(cars.size());
        for (size_t i = 0; i < cars.size(); ++i) order[i] = (int)i;
        std::sort(order.begin(), order.end(), [&](int a, int b) { return cars[a].place < cars[b].place; });

        for (size_t k = 0; k < order.size(); ++k) {
            const auto& c = cars[order[k]];
            float sy = 76.0f + float(k) * 26.0f;
            Vec4 rowCol = c.isPlayer ? Vec4{1.0f, 0.86f, 0.22f, 1.0f}
                        : (c.eliminated ? Vec4{1.0f, 0.24f, 0.28f, 0.85f} : Vec4{0.82f, 0.90f, 0.98f, 0.88f});
            ui.text(std::to_string(k + 1) + ". " + c.driverName, rx + 16, sy, 0.34f, rowCol);
            std::string rightTxt;
            if (c.eliminated) rightTxt = "KNOCKED OUT";
            else if (driftMode) rightTxt = std::to_string(int(c.liveDriftTotal()));
            else if (c.isPlayer) rightTxt = std::to_string((int)std::round(displaySpeed(c.speedKmh()))) + (save.useMph ? " MPH" : " KMH");
            else {
                float gap = (p.totalProgress - c.totalProgress);
                char gBuf[24];
                std::snprintf(gBuf, sizeof(gBuf), "%+.0fm", -gap);
                rightTxt = gBuf;
            }
            ui.textRight(rightTxt, rx + rw - 16, sy, 0.32f, rowCol);
        }
        float styY = 76.0f + float(cars.size()) * 26.0f + 6.0f;
        ui.rect(rx + 14, styY - 3, rw - 28, 1.5f, {1, 1, 1, 0.16f});
        ui.text("STYLE", rx + 16, styY + 2, 0.32f, teal);
        ui.textRight(std::to_string(int(p.stylePoints)), rx + rw - 16, styY + 2, 0.36f, {1.0f, 0.86f, 0.20f, 1.0f});

        // --- TOP-CENTER: Floating yellow italic DRIFT combo / bank / wall-hit lost ---
        if (p.driftLostFade > 0.02f) {
            ui.textCentered("DRIFT LOST!", W * 0.5f, 80, 0.78f, {1.0f, 0.22f, 0.26f, p.driftLostFade});
        } else if (p.driftComboScore > 20.0f) {
            float cx = W * 0.5f;
            float pulse = 1.0f + 0.05f * std::sin(globalTime * 16.0f);
            char buf[64];
            if (p.driftMultiplier > 1.0f) {
                std::snprintf(buf, sizeof(buf), "DRIFT %d  X%d", (int)p.driftComboScore, (int)p.driftMultiplier);
            } else {
                std::snprintf(buf, sizeof(buf), "DRIFT %d", (int)p.driftComboScore);
            }
            ui.textCentered(buf, cx, 76, 0.88f * pulse, {1.0f, 0.86f, 0.14f, 1.0f});
            ui.rect(cx - 115, 128, 230 * clampf(p.driftTimer / 1.75f, 0.0f, 1.0f), 4, {1.0f, 0.86f, 0.14f, 0.95f}, -0.20f);
        } else if (p.driftBankFade > 0.02f && p.lastBankedScore >= 50.0f) {
            char buf[64];
            if (p.lastBankedMult > 1.0f) {
                std::snprintf(buf, sizeof(buf), "+%d DRIFT! (%d X%d)", (int)p.lastBankedScore, (int)p.lastBankedRaw, (int)p.lastBankedMult);
            } else {
                std::snprintf(buf, sizeof(buf), "+%d DRIFT!", (int)p.lastBankedScore);
            }
            ui.textCentered(buf, W * 0.5f, 82, 0.68f, {0.25f, 1.0f, 0.55f, p.driftBankFade});
        }

        // Wrong way warning
        if (p.wrongWay && std::sin(globalTime * 12.0f) > -0.2f) {
            ui.textCentered("WRONG WAY", W * 0.5f, 185, 1.15f, {1.0f, 0.16f, 0.22f, 1.0f});
        }

        // --- BOTTOM-RIGHT: Clean NFS: Underground Analog Tachometer + Digital Speedo + N2O + Turbo/Angle ---
        float cx = W - 128, cy = H - 154;
        float rIn = 80, rOut = 96;
        // Symmetrical 240-degree sweep centered straight up (120° bottom-left to 60° bottom-right)
        float aStart = 2.0944f, aEnd = 7.3304f;

        // Solid translucent dark-glass circular backing + outer cyan bezel ring
        ui.arc(cx, cy, 0.0f, rOut + 10.0f, 0.0f, TWO_PI, 40, {0.015f, 0.035f, 0.075f, 0.80f});
        ui.arc(cx, cy, rOut + 8.0f, rOut + 10.5f, 0.0f, TWO_PI, 40, {0.18f, 0.90f, 1.0f, 0.38f});
        // Base empty tachometer track
        ui.arc(cx, cy, rIn, rOut, aStart, aEnd, 40, {1.0f, 1.0f, 1.0f, 0.11f});

        // Redline zone (82% - 100%)
        ui.arc(cx, cy, rIn, rOut, lerpf(aStart, aEnd, 0.82f), aEnd, 8, {1.0f, 0.16f, 0.22f, 0.55f});

        // Active RPM sweep bar
        float rpmFrac = clampf(p.rpm, 0.0f, 1.0f);
        float aRpm = lerpf(aStart, aEnd, rpmFrac);
        Vec4 rpmCol = rpmFrac > 0.82f ? Vec4{1.0f, 0.18f, 0.24f, 1.0f}
                    : (p.nosActive ? Vec4{0.25f, 0.95f, 1.0f, 1.0f} : Vec4{0.22f, 1.0f, 0.54f, 1.0f});
        ui.arc(cx, cy, rIn, rOut, aStart, aRpm, std::max(2, int(rpmFrac * 40)), rpmCol);

        // Crisp 0..9 radial tachometer tick marks around the ring
        for (int t = 0; t <= 9; ++t) {
            float tf = float(t) / 9.0f;
            float ang = lerpf(aStart, aEnd, tf);
            float ct = std::cos(ang), st = std::sin(ang);
            Vec4 tCol = (t >= 8) ? Vec4{1.0f, 0.28f, 0.32f, 0.95f} : Vec4{0.82f, 0.92f, 1.0f, 0.72f};
            ui.line(cx + ct * (rIn - 7.0f), cy + st * (rIn - 7.0f),
                    cx + ct * (rOut + 2.0f), cy + st * (rOut + 2.0f), 2.2f, tCol);
        }

        // Crisp leading-edge needle pointer at current RPM
        {
            float cn = std::cos(aRpm), sn = std::sin(aRpm);
            ui.line(cx + cn * (rIn - 12.0f), cy + sn * (rIn - 12.0f),
                    cx + cn * (rOut + 4.0f), cy + sn * (rOut + 4.0f), 3.6f, {1.0f, 1.0f, 1.0f, 1.0f});
        }

        // Speed & Unit cleanly centered inside the dark dial face
        char spdBuf[16];
        std::snprintf(spdBuf, sizeof(spdBuf), "%d", (int)std::round(displaySpeed(p.speedKmh())));
        ui.textCentered(spdBuf, cx, cy - 48, 1.32f, {1, 1, 1, 1});
        ui.textCentered(speedUnit(), cx, cy + 16, 0.30f, teal);

        // Compact Gear badge pill at bottom inside of dial
        ui.rect(cx - 22, cy + 40, 44, 24, {0.0f, 0.85f, 1.0f, 0.16f}, -0.18f);
        ui.textCentered(std::to_string(p.gear), cx, cy + 41, 0.48f,
                        rpmFrac > 0.86f ? Vec4{1.0f, 0.24f, 0.28f, 1.0f} : Vec4{1.0f, 0.86f, 0.18f, 1.0f});

        // Dedicated crisp horizontal N2O bar centered cleanly underneath the speedometer (zero overlap!)
        float nx = cx - 82, ny = cy + rOut + 18.0f, nw = 178, nh = 13;
        ui.rect(nx, ny, nw, nh, {0.015f, 0.04f, 0.09f, 0.88f}, -0.22f);
        ui.rectOutline(nx, ny, nw, nh, 1.4f, {0.18f, 0.90f, 1.0f, 0.50f}, -0.22f);
        float nFrac = clampf(p.nos, 0.0f, 1.0f);
        ui.rect(nx + 2, ny + 2, (nw - 4) * nFrac, nh - 4,
                p.nosActive ? Vec4{0.48f, 1.0f, 1.0f, 1.0f} : Vec4{0.0f, 0.76f, 1.0f, 1.0f}, -0.22f);
        ui.textRight("N2O", nx - 8, ny - 2, 0.32f, p.nos > 0.08f ? teal : Vec4{0.5f, 0.58f, 0.68f, 0.75f});

        // Secondary mini gauge cleanly spaced to the left (generous gap from speedometer!)
        float mx = cx - 178, my = cy + 36;
        float mrIn = 34, mrOut = 43;
        ui.arc(mx, my, 0.0f, mrOut + 5.0f, 0.0f, TWO_PI, 28, {0.015f, 0.035f, 0.075f, 0.80f});
        ui.arc(mx, my, mrOut + 3.5f, mrOut + 5.2f, 0.0f, TWO_PI, 28, {0.18f, 0.90f, 1.0f, 0.32f});
        ui.arc(mx, my, mrIn, mrOut, aStart, aEnd, 24, {1, 1, 1, 0.12f});
        if (driftMode) {
            float deg = clampf(p.slipAngle * RAD2DEG, 0.0f, 90.0f);
            float dF = deg / 90.0f;
            Vec4 aCol = (deg > 45.0f) ? Vec4{1.0f, 0.42f, 0.14f, 1.0f}
                      : (deg >= 10.0f ? Vec4{1.0f, 0.86f, 0.16f, 1.0f} : teal);
            ui.arc(mx, my, mrIn, mrOut, aStart, lerpf(aStart, aEnd, dF), std::max(2, int(dF * 24)), aCol);
            ui.textCentered(std::to_string((int)deg), mx, my - 16, 0.44f, aCol);
            ui.textCentered("ANGLE", mx, my + 8, 0.24f, {0.82f, 0.88f, 0.96f, 0.88f});
        } else {
            float tF = clampf(p.turboSpool, 0.0f, 1.0f);
            ui.arc(mx, my, mrIn, mrOut, aStart, lerpf(aStart, aEnd, tF), std::max(2, int(tF * 24)), teal);
            ui.textCentered("TURBO", mx, my - 14, 0.25f, teal);
            ui.textCentered(std::to_string(int(tF * 100)) + "%", mx, my + 4, 0.32f, {1, 1, 1, 0.95f});
        }

        // Compact key hints bottom-center
        ui.textCentered("C: CAM  R: RESET  M: MUSIC  V: RAIN  ESC: PAUSE", W * 0.5f, H - 24, 0.28f, {0.75f, 0.84f, 0.94f, 0.65f});
    }

    // Iconic NFS: Underground (2003) DRAG MODE HUD with oversized vertical left tachometer!
    void drawDragHUD() {
        const auto& p = cars[0];
        float W = float(renderer.width), H = float(renderer.height);
        Vec4 panelBg{0.02f, 0.05f, 0.11f, 0.72f};
        Vec4 teal{0.18f, 0.90f, 1.0f, 1.0f};

        // --- LEFT EDGE: Oversized vertical curved Tachometer + Gear + N2O arc ---
        float cx = -110.0f, cy = H * 0.50f;
        float rIn = 235.0f, rOut = 272.0f;
        float a0 = 0.72f, a1 = -0.72f; // vertical right-facing arc (-41 deg to +41 deg)
        ui.arc(cx, cy, rIn - 12, rOut + 12, a1 - 0.04f, a0 + 0.04f, 36, panelBg);
        ui.arc(cx, cy, rIn, rOut, a1, a0, 36, {1, 1, 1, 0.14f});

        float rpmF = clampf(p.rpm, 0.0f, 1.0f);
        float aRpm = lerpf(a0, a1, rpmF);
        // Green launch / perfect shift zone indicator!
        ui.arc(cx, cy, rIn - 4, rOut + 4, lerpf(a0, a1, 0.94f), lerpf(a0, a1, 0.80f), 8, {0.22f, 1.0f, 0.52f, 0.62f});
        // Redline zone
        ui.arc(cx, cy, rIn, rOut, a1, lerpf(a0, a1, 0.94f), 5, {1.0f, 0.16f, 0.22f, 0.80f});
        Vec4 barCol = rpmF > 0.94f ? Vec4{1.0f, 0.16f, 0.22f, 1.0f} : (rpmF >= 0.80f ? Vec4{0.22f, 1.0f, 0.52f, 1.0f} : teal);
        ui.arc(cx, cy, rIn, rOut, std::min(a0, aRpm), std::max(a0, aRpm), std::max(2, int(rpmF * 36)), barCol);

        // N2O curved blue bar right outside drag tach
        ui.arc(cx, cy, rOut + 14, rOut + 26, a1, a0, 28, {0.0f, 0.12f, 0.22f, 0.75f});
        float nF = clampf(p.nos, 0.0f, 1.0f);
        float aNos = lerpf(a0, a1, nF);
        ui.arc(cx, cy, rOut + 14, rOut + 26, std::min(a0, aNos), std::max(a0, aNos), std::max(2, int(nF * 28)),
               p.nosActive ? Vec4{0.45f, 1.0f, 1.0f, 1.0f} : Vec4{0.0f, 0.72f, 1.0f, 1.0f});

        // Oversized Gear digit
        ui.text(std::to_string(p.gear), 66, cy - 68, 2.25f,
                (rpmF >= 0.80f && rpmF <= 0.94f) ? Vec4{0.22f, 1.0f, 0.52f, 1.0f} : (rpmF > 0.94f ? Vec4{1.0f, 0.18f, 0.22f, 1.0f} : Vec4{1, 1, 1, 1}));
        ui.text("SHIFT [E/SPC]", 32, cy + 44, 0.30f, {1.0f, 0.86f, 0.22f, 0.95f});
        ui.text("N2O [SHIFT]", 32, cy + 68, 0.28f, teal);

        // --- TOP-RIGHT: Position + Run Timer + KM/H + Style + Progress ---
        ui.rect(W - 266, 20, 242, 168, panelBg, -0.06f);
        ui.rect(W - 29, 20, 5, 168, {0.62f, 0.42f, 1.0f, 1.0f}, -0.06f);
        static const char* ord[5] = {"", "1ST", "2ND", "3RD", "4TH"};
        ui.text(ord[std::clamp(p.place, 1, 4)], W - 250, 22, 0.92f, p.place == 1 ? Vec4{1.0f, 0.86f, 0.18f, 1.0f} : Vec4{1, 1, 1, 1});
        ui.text("/ " + std::to_string((int)cars.size()), W - 166, 46, 0.44f, teal);
        ui.text(fmtTime(raceTime), W - 248, 78, 0.48f, {1, 1, 1, 1});
        char spdBuf[32];
        std::snprintf(spdBuf, sizeof(spdBuf), "%d %s", (int)std::round(displaySpeed(p.speedKmh())), speedUnit());
        ui.text(spdBuf, W - 248, 110, 0.56f, teal);
        ui.text("STYLE: " + std::to_string(int(p.stylePoints)), W - 248, 148, 0.36f, {1.0f, 0.86f, 0.20f, 1.0f});

        // Straight distance progress bar top-center
        float pFrac = clampf(p.pos.z / std::max(1.0f, track.dragFinishDist), 0.0f, 1.0f);
        ui.rect(W * 0.5f - 180, 26, 360, 14, panelBg, -0.15f);
        ui.rect(W * 0.5f - 178, 28, 356 * pFrac, 10, {0.22f, 1.0f, 0.62f, 1.0f}, -0.15f);
        ui.textCentered(std::to_string(int(std::max(0.0f, track.dragFinishDist - p.pos.z))) + "m TO FINISH",
                        W * 0.5f, 44, 0.34f, {0.88f, 0.94f, 1.0f, 0.92f});

        // Floating yellow/green shift callout popup!
        if (p.shiftCalloutTimer > 0.0f && !p.shiftCallout.empty()) {
            float alpha = clampf(p.shiftCalloutTimer * 1.8f, 0.0f, 1.0f);
            ui.textCentered(p.shiftCallout, W * 0.5f, H * 0.24f, 0.92f,
                            {p.shiftCalloutCol.x, p.shiftCalloutCol.y, p.shiftCalloutCol.z, alpha});
        }
        // Prompt during countdown
        if (state == GameState::Countdown) {
            ui.textCentered("HOLD [W/UP] TO REV INTO GREEN ZONE!", W * 0.5f, H * 0.58f, 0.50f, {0.22f, 1.0f, 0.52f, 1.0f});
        }
    }

    void drawMinimap(float x, float y, float w, float h) {
        ui.rect(x - 8, y - 8, w + 16, h + 16, {0.02f, 0.03f, 0.08f, 0.62f});
        ui.rectOutline(x - 8, y - 8, w + 16, h + 16, 2.0f, {0.0f, 0.86f, 1.0f, 0.45f});
        if (track.minimapPoints.size() < 2) return;
        float spanX = std::max(1.0f, track.mapMax.x - track.mapMin.x);
        float spanY = std::max(1.0f, track.mapMax.y - track.mapMin.y);
        float sc = std::min(w / spanX, h / spanY) * 0.88f;
        float ox = x + w * 0.5f - (track.mapMin.x + spanX * 0.5f) * sc;
        float oy = y + h * 0.5f - (track.mapMin.y + spanY * 0.5f) * sc;

        auto toMap = [&](float wx, float wz) -> Vec2 { return {ox + wx * sc, oy + wz * sc}; };
        for (size_t i = 0; i < track.minimapPoints.size(); ++i) {
            size_t j = (i + 1) % track.minimapPoints.size();
            Vec2 a = toMap(track.minimapPoints[i].x, track.minimapPoints[i].y);
            Vec2 b = toMap(track.minimapPoints[j].x, track.minimapPoints[j].y);
            ui.line(a.x, a.y, b.x, b.y, 4.0f, {0.82f, 0.88f, 0.96f, 0.55f});
        }
        // Car dots (AI in cool blue, player in signature NFSU orange!)
        for (int i = (int)cars.size() - 1; i >= 0; --i) {
            if (cars[i].eliminated) continue;
            Vec2 mp = toMap(cars[i].pos.x, cars[i].pos.z);
            float sz = (i == 0) ? 10.0f : 7.0f;
            Vec4 col = (i == 0) ? Vec4{1.0f, 0.56f, 0.12f, 1.0f} : Vec4{0.18f, 0.72f, 1.0f, 1.0f};
            ui.rect(mp.x - sz * 0.5f, mp.y - sz * 0.5f, sz, sz, col);
        }
    }

    void drawCountdownUI() {
        float W = float(renderer.width), H = float(renderer.height);
        int n = (int)std::ceil(countdownTimer);
        std::string txt = n > 0 ? std::to_string(n) : "GO!";
        Vec4 col = n > 0 ? Vec4{1.0f, 0.86f, 0.18f, 1.0f} : Vec4{0.20f, 1.0f, 0.55f, 1.0f};
        float frac = countdownTimer - std::floor(countdownTimer);
        float scale = 2.6f + frac * 0.85f;
        ui.textCentered(txt, W * 0.5f, H * 0.30f, scale, col);
    }

    void drawSettingsUI() {
        float W = float(renderer.width), H = float(renderer.height);
        float s = clampf(H / 720.0f, 0.72f, 1.4f);

        ui.rect(0, 0, W, H, {0.01f, 0.018f, 0.048f, 0.70f});

        // Header bar
        ui.rect(0, 0, W, 86.0f * s, {0.02f, 0.03f, 0.07f, 0.88f});
        ui.rect(0, 84.0f * s, W, 3.0f * s, {0.0f, 0.90f, 1.0f, 0.95f});
        ui.text("SETTINGS", 48.0f * s, 20.0f * s, 0.96f * s, {1, 1, 1, 1});
        ui.textRight(returnStateFromSettings == GameState::Paused ? "IN-RACE" : "GLOBAL CONFIG",
                     W - 48.0f * s, 30.0f * s, 0.44f * s, {0.18f, 0.90f, 1.0f, 0.95f});

        // Left: Interactive General Settings List
        float px = 48.0f * s, py = 114.0f * s, pw = std::min(W * 0.46f, 560.0f * s), ph = H - 180.0f * s;
        ui.rect(px, py, pw, ph, {0.02f, 0.035f, 0.08f, 0.88f});
        ui.rect(px, py, 4.0f * s, ph, !settingsFocusRight ? Vec4{0.0f, 0.90f, 1.0f, 0.95f} : Vec4{0.32f, 0.38f, 0.48f, 0.6f});

        static const char* camNames[3] = {"CHASE FAR", "CHASE CLOSE", "HOOD / BUMPER"};
        static const char* bloomNames[3] = {"OFF", "LOW", "HIGH"};

        int volPct = int(std::round(save.masterVolume * 100.0f));
        const char* labels[9] = {
            "MASTER VOLUME",
            "MUSIC",
            "SPEED UNITS",
            "DEFAULT CAMERA",
            "RAIN WEATHER",
            "BLOOM & GLOW",
            "MOTION BLUR",
            "DISPLAY MODE",
            "RESET SAVE DATA"
        };
        std::string vals[9] = {
            std::to_string(volPct) + "%",
            save.musicEnabled ? "ON" : "OFF",
            save.useMph ? "MPH" : "KM/H",
            camNames[std::clamp(save.defaultCam, 0, 2)],
            save.rainEnabled ? "ON" : "OFF",
            bloomNames[std::clamp(save.bloomQuality, 0, 2)],
            save.motionBlurEnabled ? "ON" : "OFF",
            isFullscreen ? "FULLSCREEN" : "WINDOWED",
            resetConfirmArmed ? "CONFIRM [ENTER]" : "PRESS ENTER"
        };

        float rowH = (ph - 28.0f * s) / 9.0f;
        for (int i = 0; i < 9; ++i) {
            bool sel = (!settingsFocusRight && i == settingsCursor);
            float y = py + 14.0f * s + i * rowH;
            if (sel) {
                Vec4 hl = (i == 8 && resetConfirmArmed) ? Vec4{1.0f, 0.18f, 0.24f, 0.28f} : Vec4{0.0f, 0.85f, 1.0f, 0.24f};
                ui.rect(px + 10.0f * s, y + 2.0f * s, pw - 20.0f * s, rowH - 4.0f * s, hl, -0.10f);
            }
            if (i == 8) {
                ui.rect(px + 16.0f * s, y, pw - 32.0f * s, 1.5f * s, {1, 1, 1, 0.14f});
            }
            Vec4 lc = (i == 8) ? Vec4{1.0f, 0.40f, 0.44f, 1.0f}
                    : (sel ? Vec4{0.18f, 0.94f, 1.0f, 1.0f} : Vec4{0.78f, 0.85f, 0.94f, 0.95f});
            ui.text(labels[i], px + 28.0f * s, y + rowH * 0.25f, 0.42f * s, lc);

            if (i == 0) {
                // Visual volume bar slider
                float bx = px + pw - 245.0f * s, bw = 140.0f * s;
                ui.rect(bx, y + rowH * 0.38f, bw, 12.0f * s, {1, 1, 1, 0.14f}, -0.20f);
                ui.rect(bx, y + rowH * 0.38f, bw * clampf(save.masterVolume, 0.0f, 1.0f), 12.0f * s,
                        {0.18f, 0.90f, 1.0f, 1.0f}, -0.20f);
                ui.textRight(vals[i], px + pw - 26.0f * s, y + rowH * 0.25f, 0.42f * s, {1, 1, 1, 1});
            } else {
                Vec4 vc = (i == 8 && resetConfirmArmed) ? Vec4{1.0f, 0.86f, 0.20f, 1.0f}
                        : ((vals[i] == "OFF" || vals[i] == "WINDOWED") ? Vec4{0.68f, 0.74f, 0.84f, 0.9f} : Vec4{1, 1, 1, 1});
                ui.textRight(vals[i], px + pw - 26.0f * s, y + rowH * 0.25f, 0.42f * s, vc);
            }
        }

        // Right: Interactive Key Bindings Panel!
        float cx = px + pw + 28.0f * s, cw = W - cx - 48.0f * s;
        ui.rect(cx, py, cw, ph, {0.02f, 0.035f, 0.08f, 0.88f});
        ui.rect(cx, py, 4.0f * s, ph, settingsFocusRight ? Vec4{0.0f, 0.90f, 1.0f, 0.95f} : Vec4{1.0f, 0.18f, 0.68f, 0.65f});
        ui.text("KEY BINDS", cx + 26.0f * s, py + 16.0f * s, 0.56f * s, {1, 1, 1, 1});
        ui.textRight(settingsFocusRight ? (waitingForKey ? "PRESS ANY KEY" : "ACTIVE [TAB]") : "[TAB] EDIT",
                     cx + cw - 24.0f * s, py + 22.0f * s, 0.30f * s,
                     waitingForKey ? Vec4{1.0f, 0.86f, 0.18f, 1.0f} : (settingsFocusRight ? Vec4{0.18f, 0.92f, 1.0f, 1.0f} : Vec4{0.68f, 0.76f, 0.88f, 0.85f}));
        ui.rect(cx + 24.0f * s, py + 54.0f * s, cw - 48.0f * s, 2.0f * s, {1, 1, 1, 0.14f});

        const int CTRL_ITEMS = KeyBindings::COUNT + 1;
        float crowH = (ph - 72.0f * s) / float(CTRL_ITEMS);
        for (int i = 0; i < CTRL_ITEMS; ++i) {
            bool sel = (settingsFocusRight && i == controlsCursor);
            float ry = py + 62.0f * s + i * crowH;
            if (sel) {
                Vec4 hl = (i == KeyBindings::COUNT) ? Vec4{1.0f, 0.35f, 0.20f, 0.24f}
                        : (waitingForKey ? Vec4{1.0f, 0.84f, 0.16f, 0.30f} : Vec4{0.0f, 0.85f, 1.0f, 0.24f});
                ui.rect(cx + 10.0f * s, ry + 1.0f * s, cw - 20.0f * s, crowH - 2.0f * s, hl, -0.10f);
            }
            if (i < KeyBindings::COUNT) {
                ui.text(KeyBindings::actionLabel(i), cx + 26.0f * s, ry + crowH * 0.18f, 0.32f * s,
                        sel ? Vec4{1, 1, 1, 1} : Vec4{0.74f, 0.82f, 0.94f, 0.92f});
                std::string kStr = (sel && waitingForKey) ? "PRESS KEY..." : keyCodeName(save.keys.at(i));
                Vec4 kc = (sel && waitingForKey) ? Vec4{1.0f, 0.86f, 0.18f, 1.0f} : Vec4{0.18f, 0.92f, 1.0f, 1.0f};
                ui.textRight(kStr, cx + cw - 26.0f * s, ry + crowH * 0.18f, 0.32f * s, kc);
            } else {
                ui.rect(cx + 16.0f * s, ry, cw - 32.0f * s, 1.5f * s, {1, 1, 1, 0.14f});
                ui.text("RESET CONTROLS", cx + 26.0f * s, ry + crowH * 0.20f, 0.32f * s, {1.0f, 0.56f, 0.22f, 1.0f});
                ui.textRight("PRESS ENTER", cx + cw - 26.0f * s, ry + crowH * 0.20f, 0.30f * s, {0.82f, 0.88f, 0.96f, 0.9f});
            }
        }

        const char* hint = waitingForKey
            ? "PRESS ANY KEY TO BIND  |  ESC CANCEL"
            : "UP/DOWN SELECT  |  TAB SWITCH PANEL  |  ENTER REBIND / CHANGE  |  ESC SAVE & BACK";
        ui.textCentered(hint, W * 0.5f, H - 38.0f * s, 0.36f * s, {0.84f, 0.90f, 0.98f, 0.92f});
    }

    void drawPausedUI() {
        float W = float(renderer.width), H = float(renderer.height);
        ui.rect(0, 0, W, H, {0.01f, 0.02f, 0.05f, 0.68f});
        ui.textCentered("PAUSED", W * 0.5f, H * 0.25f, 1.4f, {1, 1, 1, 1});
        static const char* opts[4] = {"RESUME", "SETTINGS", "RESTART RACE", "MAIN MENU"};
        for (int i = 0; i < 4; ++i) {
            bool sel = (i == pauseCursor);
            float y = H * 0.42f + i * 58.0f;
            if (sel) ui.rect(W * 0.5f - 180, y, 360, 44, {0.0f, 0.88f, 1.0f, 0.28f}, -0.20f);
            ui.textCentered(opts[i], W * 0.5f, y + 6, 0.64f, sel ? Vec4{0.2f, 0.96f, 1.0f, 1.0f} : Vec4{0.82f, 0.86f, 0.94f, 0.9f});
        }
    }

    void drawResultsUI() {
        float W = float(renderer.width), H = float(renderer.height);
        ui.rect(0, 0, W, H, {0.01f, 0.02f, 0.06f, 0.72f});
        float panelH = inCareer ? (resultsTierBonus ? 548.0f : 510.0f) : 430.0f;
        float px = W * 0.5f - 290, py = std::max(40.0f, H * 0.5f - panelH * 0.52f);
        ui.rect(px, py, 580, panelH, {0.02f, 0.04f, 0.09f, 0.90f}, -0.04f);
        Vec4 topCol = inCareer ? (resultsCleared ? Vec4{0.32f, 1.0f, 0.55f, 1.0f} : Vec4{1.0f, 0.22f, 0.28f, 1.0f})
                               : Vec4{0.0f, 0.92f, 1.0f, 1.0f};
        ui.rect(px, py, 580, 5, topCol, -0.04f);

        std::string heading;
        if (inCareer) {
            if (resultsKnockedOut) heading = "KNOCKED OUT!";
            else if (resultsCleared) heading = (activeCareerEvent == careerEventCount() - 1) ? "OLYMPIC CHAMPION!" : "EVENT CLEARED!";
            else heading = "EVENT FAILED";
        } else {
            static const char* rankStr[5] = {"", "1ST PLACE!", "2ND PLACE", "3RD PLACE", "4TH PLACE"};
            heading = rankStr[std::clamp(resultsPlace, 1, 4)];
        }
        ui.textCentered(heading, W * 0.5f, py + 22, inCareer && resultsCleared && activeCareerEvent == careerEventCount() - 1 ? 0.86f : 1.08f,
                        (resultsPlace == 1 || resultsCleared) ? Vec4{1.0f, 0.86f, 0.20f, 1.0f} : topCol);

        const auto& p = cars[0];
        auto row = [&](float ry, const char* k, const std::string& v, const Vec4& vc) {
            ui.text(k, px + 44, ry, 0.46f, {0.72f, 0.80f, 0.92f, 1.0f});
            ui.textRight(v, px + 536, ry, 0.46f, vc);
        };
        float ry = py + 90.0f;
        static const char* finOrd[5] = {"", "1ST", "2ND", "3RD", "4TH"};
        row(ry, "FINISH PLACE", std::string(finOrd[std::clamp(resultsPlace, 1, 4)]) + " / " + std::to_string((int)cars.size()),
            resultsPlace == 1 ? Vec4{1.0f, 0.86f, 0.20f, 1.0f} : Vec4{1, 1, 1, 1}); ry += 34;
        row(ry, "RACE TIME",   fmtTime(p.finishTime),                         {1, 1, 1, 1}); ry += 34;
        row(ry, "BEST LAP",    p.bestLapTime > 0 ? fmtTime(p.bestLapTime) : "--:--.--", {0.0f, 0.92f, 1.0f, 1.0f}); ry += 36;
        row(ry, "TOP SPEED",   std::to_string((int)std::round(displaySpeed(p.topSpeedKmh))) + " " + speedUnit(), {1, 1, 1, 1}); ry += 36;
        row(ry, "DRIFT SCORE", std::to_string((int)p.driftTotalScore),        {1.0f, 0.30f, 0.75f, 1.0f}); ry += 42;
        ui.rect(px + 44, ry - 4, 492, 2, {1, 1, 1, 0.18f}); ry += 8;
        row(ry, "RACE PRIZE",  "+" + fmtCash(resultsCashEarned),              {0.35f, 1.0f, 0.55f, 1.0f}); ry += 34;
        row(ry, "DRIFT BONUS", "+" + fmtCash(resultsDriftBonus),              {0.35f, 1.0f, 0.55f, 1.0f}); ry += 34;
        if (inCareer) {
            row(ry, "STYLE BONUS", "+" + fmtCash(resultsStyleBonus),          {1.0f, 0.86f, 0.22f, 1.0f}); ry += 34;
            row(ry, "REP EARNED",  "+" + std::to_string(resultsRepEarned) + " REP", {0.0f, 0.92f, 1.0f, 1.0f}); ry += 34;
            if (resultsTierBonus) {
                row(ry, "TIER CLEAR BONUS", "+" + fmtCash(resultsTierCash),   {1.0f, 0.86f, 0.22f, 1.0f}); ry += 34;
            }
            if (resultsRankedUp) {
                ui.textCentered("RANK UP: " + resultsNewRank + "!", W * 0.5f, py + panelH - 52, 0.48f, {1.0f, 0.86f, 0.22f, 1.0f});
            } else if (resultsUnlockedNext) {
                ui.textCentered("NEXT EVENT UNLOCKED!", W * 0.5f, py + panelH - 52, 0.46f, {0.32f, 1.0f, 0.55f, 1.0f});
            }
        }

        const char* hint = inCareer
            ? (resultsCleared && activeCareerEvent + 1 < careerEventCount()
                ? "ENTER: NEXT EVENT  |  G: GARAGE  |  ESC: CAREER BOARD"
                : "ENTER: RETRY EVENT  |  G: GARAGE  |  ESC: CAREER BOARD")
            : "ENTER: RACE AGAIN  |  G: GARAGE  |  ESC: MAIN MENU";
        ui.textCentered(hint, W * 0.5f, py + panelH + 18, 0.44f, {0.90f, 0.94f, 1.0f, 0.92f});
    }

    // --- Save / Load (with automatic migration from v1, v2, v3, and v4 to v5!) ---
    void loadSave() {
        std::ifstream f("save.dat", std::ios::binary);
        if (!f.is_open()) return;
        f.seekg(0, std::ios::end);
        std::streamoff sz = f.tellg();
        f.seekg(0, std::ios::beg);
        if (sz == (std::streamoff)sizeof(SaveData)) {
            SaveData tmp;
            f.read(reinterpret_cast<char*>(&tmp), sizeof(SaveData));
            if (tmp.magic == 0x4150455Cu) {
                save = tmp;
                save.careerUnlocked = std::clamp(save.careerUnlocked, 1, careerEventCount());
                save.masterVolume = clampf(save.masterVolume, 0.0f, 1.0f);
                save.defaultCam = std::clamp(save.defaultCam, 0, 2);
                save.bloomQuality = std::clamp(save.bloomQuality, 0, 2);
            }
        } else if (sz == (std::streamoff)sizeof(SaveDataV4)) {
            SaveDataV4 v4;
            f.read(reinterpret_cast<char*>(&v4), sizeof(SaveDataV4));
            if (v4.magic == 0x4150455Bu) {
                save.cash = v4.cash;
                save.selectedCar = v4.selectedCar;
                save.selectedTrack = std::clamp(v4.selectedTrack, 0, 3);
                for (int i = 0; i < 4; ++i) {
                    save.ownedCars[i] = v4.ownedCars[i];
                    save.customs[i] = v4.customs[i];
                    save.bestLaps[i] = v4.bestLaps[i];
                }
                save.rep = v4.rep;
                save.totalStylePoints = v4.totalStylePoints;
                save.careerUnlocked = std::clamp(v4.careerUnlocked, 1, careerEventCount());
                for (int i = 0; i < 15; ++i) {
                    save.careerCleared[i] = v4.careerCleared[i];
                    save.careerBestPlace[i] = v4.careerBestPlace[i];
                    save.careerBestDrift[i] = v4.careerBestDrift[i];
                }
                save.masterVolume = clampf(v4.masterVolume, 0.0f, 1.0f);
                save.musicEnabled = v4.musicEnabled;
                save.useMph = v4.useMph;
                save.defaultCam = std::clamp(v4.defaultCam, 0, 2);
                save.rainEnabled = v4.rainEnabled;
                save.bloomQuality = std::clamp(v4.bloomQuality, 0, 2);
                save.motionBlurEnabled = v4.motionBlurEnabled;
            }
        } else if (sz == (std::streamoff)sizeof(SaveDataV3)) {
            SaveDataV3 v3;
            f.read(reinterpret_cast<char*>(&v3), sizeof(SaveDataV3));
            if (v3.magic == 0x4150455Au) {
                save.cash = v3.cash;
                save.selectedCar = v3.selectedCar;
                save.selectedTrack = std::clamp(v3.selectedTrack, 0, 3);
                for (int i = 0; i < 4; ++i) {
                    save.ownedCars[i] = v3.ownedCars[i];
                    save.customs[i] = v3.customs[i];
                    save.bestLaps[i] = v3.bestLaps[i];
                }
                save.rep = v3.rep;
                save.totalStylePoints = v3.totalStylePoints;
                save.careerUnlocked = std::clamp(v3.careerUnlocked, 1, careerEventCount());
                for (int i = 0; i < 15; ++i) {
                    save.careerCleared[i] = v3.careerCleared[i];
                    save.careerBestPlace[i] = v3.careerBestPlace[i];
                    save.careerBestDrift[i] = v3.careerBestDrift[i];
                }
            }
        } else if (sz == (std::streamoff)sizeof(SaveDataV2)) {
            SaveDataV2 v2;
            f.read(reinterpret_cast<char*>(&v2), sizeof(SaveDataV2));
            if (v2.magic == 0x41504559u) {
                save.cash = v2.cash;
                save.selectedCar = v2.selectedCar;
                save.selectedTrack = std::clamp(v2.selectedTrack, 0, 3);
                for (int i = 0; i < 4; ++i) {
                    save.ownedCars[i] = v2.ownedCars[i];
                    save.customs[i].paintIdx = v2.customs[i].paintIdx;
                    save.customs[i].neonIdx = v2.customs[i].neonIdx;
                    save.customs[i].rimColorIdx = v2.customs[i].rimColorIdx;
                    save.customs[i].spoilerStyle = v2.customs[i].spoilerStyle;
                    save.customs[i].vinylStyle = v2.customs[i].vinylStyle;
                    save.customs[i].bodyKit = v2.customs[i].bodyKit;
                    save.customs[i].roofScoop = 1;
                    save.customs[i].engineLvl = v2.customs[i].engineLvl;
                    save.customs[i].turboLvl = v2.customs[i].turboLvl;
                    save.customs[i].tireLvl = v2.customs[i].tireLvl;
                    save.customs[i].nosLvl = v2.customs[i].nosLvl;
                }
                for (int i = 0; i < 3; ++i) save.bestLaps[i] = v2.bestLaps[i];
                save.rep = v2.rep;
                save.careerUnlocked = std::clamp(v2.careerUnlocked, 1, careerEventCount());
                for (int i = 0; i < 12; ++i) {
                    save.careerCleared[i] = v2.careerCleared[i];
                    save.careerBestPlace[i] = v2.careerBestPlace[i];
                    save.careerBestDrift[i] = v2.careerBestDrift[i];
                }
            }
        } else if (sz == (std::streamoff)sizeof(SaveDataV1)) {
            SaveDataV1 v1;
            f.read(reinterpret_cast<char*>(&v1), sizeof(SaveDataV1));
            if (v1.magic == 0x41504558u) {
                save.cash = v1.cash;
                save.selectedCar = v1.selectedCar;
                save.selectedTrack = v1.selectedTrack;
                for (int i = 0; i < 4; ++i) {
                    save.ownedCars[i] = v1.ownedCars[i];
                    save.customs[i].paintIdx = v1.customs[i].paintIdx;
                    save.customs[i].neonIdx = v1.customs[i].neonIdx;
                    save.customs[i].rimColorIdx = v1.customs[i].rimColorIdx;
                    save.customs[i].spoilerStyle = v1.customs[i].spoilerStyle;
                    save.customs[i].vinylStyle = v1.customs[i].vinylStyle;
                    save.customs[i].bodyKit = v1.customs[i].bodyKit;
                    save.customs[i].roofScoop = 1;
                    save.customs[i].engineLvl = v1.customs[i].engineLvl;
                    save.customs[i].turboLvl = v1.customs[i].turboLvl;
                    save.customs[i].tireLvl = v1.customs[i].tireLvl;
                    save.customs[i].nosLvl = v1.customs[i].nosLvl;
                }
                for (int i = 0; i < 3; ++i) save.bestLaps[i] = v1.bestLaps[i];
            }
        }
    }

    void saveToDisk() {
        std::ofstream f("save.dat", std::ios::binary | std::ios::trunc);
        if (!f.is_open()) return;
        f.write(reinterpret_cast<const char*>(&save), sizeof(SaveData));
    }
};

} // namespace au
