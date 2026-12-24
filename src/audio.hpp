#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <thread>
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "math.hpp"

namespace au {

// Lock-free procedural audio engine using Win32 waveOut (44.1kHz stereo 16-bit)
// Generates dynamic tuner engine note, turbo spool & BOV flutter, tire drift screech,
// NOS boost roar, impacts, UI/race cues, and an atmospheric underground synthwave beat.
class AudioEngine {
public:
    std::atomic<float> engineRpm{0.18f};     // 0..1
    std::atomic<float> throttle{0.0f};       // 0..1
    std::atomic<float> turboSpool{0.0f};     // 0..1
    std::atomic<float> driftAmount{0.0f};    // 0..1
    std::atomic<float> nosActive{0.0f};      // 0..1
    std::atomic<float> speedNorm{0.0f};      // 0..1
    std::atomic<bool>  inRace{false};
    std::atomic<bool>  paused{false};
    std::atomic<bool>  musicEnabled{true};
    std::atomic<float> masterVolume{0.75f};

    ~AudioEngine() { shutdown(); }

    void init() {
        if (running_) return;
        WAVEFORMATEX wf{};
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = 2;
        wf.nSamplesPerSec = SAMPLE_RATE;
        wf.wBitsPerSample = 16;
        wf.nBlockAlign = (wf.nChannels * wf.wBitsPerSample) / 8;
        wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;

        if (waveOutOpen(&hwo_, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            hwo_ = nullptr;
            return;
        }

        for (int i = 0; i < NUM_BUFS; ++i) {
            buffers_[i].resize(BUF_SAMPLES * 2, 0);
            headers_[i] = WAVEHDR{};
            headers_[i].lpData = reinterpret_cast<LPSTR>(buffers_[i].data());
            headers_[i].dwBufferLength = BUF_SAMPLES * 2 * sizeof(int16_t);
            waveOutPrepareHeader(hwo_, &headers_[i], sizeof(WAVEHDR));
            headers_[i].dwFlags |= WHDR_DONE;
        }

        running_ = true;
        thread_ = std::thread(&AudioEngine::audioLoop, this);
    }

    void shutdown() {
        if (!running_) return;
        running_ = false;
        if (thread_.joinable()) thread_.join();
        if (hwo_) {
            waveOutReset(hwo_);
            for (int i = 0; i < NUM_BUFS; ++i) {
                waveOutUnprepareHeader(hwo_, &headers_[i], sizeof(WAVEHDR));
            }
            waveOutClose(hwo_);
            hwo_ = nullptr;
        }
    }

    // One-shot sound triggers
    void triggerBov(float intensity = 1.0f) { bovTimer_.store(clampf(intensity, 0.3f, 1.0f)); }
    void triggerImpact(float intensity = 0.8f) { impactTimer_.store(clampf(intensity, 0.1f, 1.0f)); }
    void triggerBeep(bool go) { beepPitch_.store(go ? 880.0f : 440.0f); beepTimer_.store(go ? 0.36f : 0.16f); }
    void triggerClick() { beepPitch_.store(660.0f); beepTimer_.store(0.055f); }
    void triggerCash() { cashTimer_.store(0.42f); }
    void triggerLap() { lapTimer_.store(0.55f); }

private:
    static constexpr int SAMPLE_RATE = 44100;
    static constexpr int NUM_BUFS = 4;
    static constexpr int BUF_SAMPLES = 1024;

    HWAVEOUT hwo_ = nullptr;
    WAVEHDR headers_[NUM_BUFS]{};
    std::vector<int16_t> buffers_[NUM_BUFS];
    std::atomic<bool> running_{false};
    std::thread thread_;

    std::atomic<float> bovTimer_{0.0f};
    std::atomic<float> impactTimer_{0.0f};
    std::atomic<float> beepTimer_{0.0f};
    std::atomic<float> beepPitch_{440.0f};
    std::atomic<float> cashTimer_{0.0f};
    std::atomic<float> lapTimer_{0.0f};

    void audioLoop() {
        double engPhase = 0.0;
        double engPhase2 = 0.0;
        double turboPhase = 0.0;
        double beepPhase = 0.0;
        double musicTime = 0.0;
        float lpNoise = 0.0f, bpPrev = 0.0f, bpState = 0.0f;
        float screechLp = 0.0f;
        float engLp = 0.0f, engLp2 = 0.0f;
        float bovEnv = 0.0f, impactEnv = 0.0f, beepEnv = 0.0f, cashEnv = 0.0f, lapEnv = 0.0f;
        float curBeepFreq = 440.0f;
        uint32_t rng = 0x1337C0DEu;
        int curBuf = 0;

        auto nextNoise = [&]() -> float {
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            return (float(rng & 0xFFFFu) / 32768.0f) - 1.0f;
        };

        while (running_) {
            WAVEHDR& hdr = headers_[curBuf];
            if (!(hdr.dwFlags & WHDR_DONE)) {
                Sleep(2);
                continue;
            }

            // Pick up one-shot triggers
            float bt = bovTimer_.exchange(0.0f);
            if (bt > 0.0f) bovEnv = std::max(bovEnv, bt * 0.45f);
            float it = impactTimer_.exchange(0.0f);
            if (it > 0.0f) impactEnv = std::max(impactEnv, it);
            float bpt = beepTimer_.exchange(0.0f);
            if (bpt > 0.0f) { beepEnv = bpt; curBeepFreq = beepPitch_.load(); }
            float ct = cashTimer_.exchange(0.0f);
            if (ct > 0.0f) cashEnv = ct;
            float lt = lapTimer_.exchange(0.0f);
            if (lt > 0.0f) lapEnv = lt;

            float rpm = clampf(engineRpm.load(), 0.08f, 1.05f);
            float thr = clampf(throttle.load(), 0.0f, 1.0f);
            float spool = clampf(turboSpool.load(), 0.0f, 1.0f);
            float drift = clampf(driftAmount.load(), 0.0f, 1.0f);
            float nos = clampf(nosActive.load(), 0.0f, 1.0f);
            float spd = clampf(speedNorm.load(), 0.0f, 1.2f);
            bool race = inRace.load() && !paused.load();
            bool music = musicEnabled.load();
            float master = clampf(masterVolume.load(), 0.0f, 1.0f);

            int16_t* out = buffers_[curBuf].data();
            const double dt = 1.0 / double(SAMPLE_RATE);

            for (int i = 0; i < BUF_SAMPLES; ++i) {
                float noise = nextNoise();
                lpNoise += (noise - lpNoise) * 0.14f;

                float sampleL = 0.0f, sampleR = 0.0f;

                // --- 1. Warm tuned engine harmonic synth (2-pole low-pass removes harsh buzz!) ---
                if (race) {
                    float engFreq = lerpf(54.0f, 235.0f, rpm * rpm * 0.55f + rpm * 0.45f);
                    engPhase += engFreq * dt;
                    engPhase2 += engFreq * 1.50 * dt; // warm 5th harmonic (tuned inline-6 growl!)
                    if (engPhase >= 1.0) engPhase -= 1.0;
                    if (engPhase2 >= 1.0) engPhase2 -= 1.0;

                    float saw1 = float(engPhase * 2.0 - 1.0);
                    float tri2 = 1.0f - 4.0f * std::abs(float(engPhase2) - 0.5f);
                    float sub = std::sin(float(engPhase * TWO_PI));
                    float rawEng = std::tanh((saw1 * 0.38f + tri2 * 0.30f + sub * 0.72f) * (1.25f + thr * 0.75f));

                    // Dynamic 2-pole low-pass filter opens softly with throttle & RPM (no harsh mosquito buzz!)
                    float cutoff = clampf(0.055f + thr * 0.085f + rpm * 0.070f, 0.04f, 0.24f);
                    engLp  += (rawEng - engLp) * cutoff;
                    engLp2 += (engLp  - engLp2) * cutoff;

                    float exhaustNoise = lpNoise * (0.06f + thr * 0.09f) * (0.4f + rpm * 0.6f);
                    float engVol = (0.14f + thr * 0.11f + nos * 0.04f);
                    float engSig = (engLp2 + exhaustNoise) * engVol;
                    sampleL += engSig;
                    sampleR += engSig;

                    // --- 2. Subtle airy turbo spool (replaces piercing high-pitched sine beep!) ---
                    float tFreq = lerpf(900.0f, 1950.0f, spool);
                    turboPhase += tFreq * dt;
                    if (turboPhase >= 1.0) turboPhase -= 1.0;
                    float tAir = (noise - lpNoise) * 0.012f * spool + std::sin(float(turboPhase * TWO_PI)) * spool * 0.0055f;
                    sampleL += tAir * 0.9f;
                    sampleR += tAir * 1.1f;

                    // --- 3. Blow-off valve flutter (softened pshh-tututu on shifts!) ---
                    if (bovEnv > 0.001f) {
                        float flutter = 0.55f + 0.45f * std::sin(bovEnv * 92.0f);
                        float hp = noise - lpNoise;
                        float bov = hp * bovEnv * flutter * 0.24f;
                        sampleL += bov;
                        sampleR += bov;
                        bovEnv = std::max(0.0f, bovEnv - float(dt * 1.65));
                    }

                    // --- 4. Tire drift screech (resonant bandpass noise) ---
                    float bp = noise - bpPrev;
                    bpPrev = noise;
                    bpState += (bp - bpState) * lerpf(0.28f, 0.48f, spd * 0.5f);
                    screechLp += (bpState - screechLp) * 0.35f;
                    if (drift > 0.02f) {
                        float sqMod = 0.8f + 0.2f * std::sin(float(musicTime * 42.0));
                        float screech = (bpState - screechLp * 0.4f) * drift * sqMod * 0.26f;
                        sampleL += screech * 1.05f;
                        sampleR += screech * 0.92f;
                    }

                    // --- 5. NOS jet boost roar ---
                    if (nos > 0.02f) {
                        float nosRoar = (lpNoise * 0.9f + (noise - lpNoise) * 0.35f) * nos * 0.30f;
                        sampleL += nosRoar;
                        sampleR += nosRoar;
                    }
                }

                // --- 6. Impact thud ---
                if (impactEnv > 0.001f) {
                    float thud = (std::sin(impactEnv * 190.0f) * 0.65f + lpNoise * 0.7f) * impactEnv * 0.45f;
                    sampleL += thud;
                    sampleR += thud;
                    impactEnv = std::max(0.0f, impactEnv - float(dt * 4.5));
                }

                // --- 7. Atmospheric underground synthwave/breakbeat loop ---
                if (music) {
                    musicTime += dt;
                    const double bpm = 128.0;
                    const double beatLen = 60.0 / bpm;
                    double beat = musicTime / beatLen;
                    double beatFrac = beat - std::floor(beat);
                    int step = int(std::floor(beat * 4.0)) % 16;
                    double stepFrac = (beat * 4.0) - std::floor(beat * 4.0);
                    int bar = int(std::floor(beat / 4.0)) % 4;

                    // Dark minor progression: F1 - Db1 - Eb1 - C1
                    static const float bassRoots[4] = {43.65f, 34.65f, 38.89f, 32.70f};
                    static const float leadNotes[4][4] = {
                        {261.63f, 311.13f, 349.23f, 415.30f},
                        {277.18f, 349.23f, 415.30f, 311.13f},
                        {311.13f, 392.00f, 466.16f, 349.23f},
                        {261.63f, 311.13f, 392.00f, 349.23f}
                    };

                    // Kick on 4-on-the-floor
                    float kickEnv = std::exp(-float(beatFrac) * 9.5f);
                    float kick = std::sin(TWO_PI * (46.0f + 95.0f * kickEnv) * float(beatFrac * beatLen)) * kickEnv * 0.24f;

                    // Off-beat hi-hat
                    float hat = 0.0f;
                    if (step % 4 == 2) {
                        hat = (noise - lpNoise) * std::exp(-float(stepFrac) * 14.0f) * 0.055f;
                    }

                    // Driving 16th-note rolling synth bass
                    float root = bassRoots[bar];
                    float octave = (step % 2 == 1) ? 2.0f : 1.0f;
                    float bFreq = root * octave;
                    float bPhase = float(std::fmod(musicTime * bFreq, 1.0));
                    float bSaw = bPhase * 2.0f - 1.0f;
                    float bEnv = 0.45f + 0.55f * std::exp(-float(stepFrac) * 5.0f);
                    float bass = std::tanh(bSaw * 1.6f) * bEnv * 0.095f;

                    // Shimmering arpeggio lead (stereo ping-pong!)
                    float arpFreq = leadNotes[bar][step % 4];
                    float aPhase = float(std::fmod(musicTime * arpFreq, 1.0));
                    float arp = (std::sin(aPhase * TWO_PI) * 0.7f + (aPhase * 2.0f - 1.0f) * 0.3f) *
                                std::exp(-float(stepFrac) * 3.8f) * (race ? 0.045f : 0.075f);
                    float pan = (step % 2 == 0) ? 0.75f : 0.25f;

                    float mScale = race ? 0.65f : 0.90f;
                    if (paused.load()) mScale *= 0.35f;
                    sampleL += (kick + bass + hat + arp * pan) * mScale;
                    sampleR += (kick + bass + hat + arp * (1.0f - pan)) * mScale;
                }

                // --- 8. UI / Race cues ---
                if (beepEnv > 0.001f) {
                    beepPhase += curBeepFreq * dt;
                    if (beepPhase >= 1.0) beepPhase -= 1.0;
                    float s = std::sin(float(beepPhase * TWO_PI)) * std::min(1.0f, beepEnv * 10.0f) * 0.20f;
                    sampleL += s; sampleR += s;
                    beepEnv = std::max(0.0f, beepEnv - float(dt));
                }
                if (cashEnv > 0.001f) {
                    float f = cashEnv > 0.24f ? 880.0f : 1318.5f;
                    float s = std::sin(float(cashEnv * f * TWO_PI)) * std::min(1.0f, cashEnv * 5.0f) * 0.16f;
                    sampleL += s; sampleR += s;
                    cashEnv = std::max(0.0f, cashEnv - float(dt));
                }
                if (lapEnv > 0.001f) {
                    float f = lapEnv > 0.36f ? 523.25f : (lapEnv > 0.18f ? 659.25f : 783.99f);
                    float s = std::sin(float(lapEnv * f * TWO_PI)) * std::min(1.0f, lapEnv * 4.0f) * 0.18f;
                    sampleL += s; sampleR += s;
                    lapEnv = std::max(0.0f, lapEnv - float(dt));
                }

                // Soft limiter
                sampleL = std::tanh(sampleL * master);
                sampleR = std::tanh(sampleR * master);

                out[i * 2 + 0] = (int16_t)clampf(sampleL * 32767.0f, -32767.0f, 32767.0f);
                out[i * 2 + 1] = (int16_t)clampf(sampleR * 32767.0f, -32767.0f, 32767.0f);
            }

            hdr.dwFlags &= ~WHDR_DONE;
            waveOutWrite(hwo_, &hdr, sizeof(WAVEHDR));
            curBuf = (curBuf + 1) % NUM_BUFS;
        }
    }
};

} // namespace au
