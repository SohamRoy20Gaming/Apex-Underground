# Apex Underground

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![OpenGL](https://img.shields.io/badge/OpenGL-3.3%20Core-5586A4?style=for-the-badge&logo=opengl&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-0078D6?style=for-the-badge&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0id2hpdGUiPjxwYXRoIGQ9Ik0wIDMuNDQ5TDkuNzUgMi4xdjkuNDUxSDBtMTAuOTQ5LTkuNjAyTDI0IDB2MTEuNEgxMC45NDlNMCAxMi42aDkuNzV2OS40NTFMMCAyMC42OTlNMTAuOTQ5IDEyLjZIMjRWMjRsLTEyLjktMS44MDEiLz48L3N2Zz4%3D)
![GLSL](https://img.shields.io/badge/Shaders-GLSL%20330-FF2E88?style=for-the-badge)
![Audio](https://img.shields.io/badge/Audio-Win32%20waveOut-00D8FF?style=for-the-badge)
![Build](https://img.shields.io/badge/Build-MinGW--w64%20%7C%20CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white)
![Dependencies](https://img.shields.io/badge/Dependencies-None-22C55E?style=for-the-badge)

A 3D night street-racing game built in **C++17** with **Win32 + OpenGL 3.3 Core**, inspired by *Need for Speed: Underground*. Compiles to a standalone Windows executable with zero external runtime DLLs.

---

## Features

- **Underground Career Mode (15 Events, 3 Tiers)**
  - **Event Types:** Circuit, Sprint, Lap Knockout (last place eliminated each lap), Drift Attack (hit target score w/ live 4-car leaderboard), **Drag Race** (manual shifting, launch rev, overrev/blown engine), and 1v1 Boss Duels (`KORA`, `REX`, and final boss `EDDIE` in a gold/orange GT-R).
  - **REP & Ranks:** Climb from `STREET ROOKIE` → `NIGHT RUNNER` → `DRIFT PRO` → `UNDERGROUND ACE` → `OLYMPIC LEGEND`.
  - **Style Rating & Bonuses:** Visual mods (including Roof Scoop) raise your car's star rating (`1.0`–`5.0`), awarding up to a **+40% bonus** on Career win payouts, plus tier-clear cash bonuses. Live **Style Points** accumulate during every race.
  - **Persistent Saves:** Progress, cash, Style Points, unlocked cars, upgrades, and best lap times are saved to `save.dat` (with automatic v1/v2 → v3 save migration).

- **4 Night Circuits & Olympic Drag Strip**
  - **Bayview Loop** — downtown skyline sweepers with concrete rail tunnel section
  - **Neon Docks** — technical harbor drift circuit with stacked shipping containers
  - **Canyon Express** — fast elevated highway with elevation changes
  - **Olympic Drag** — 900m 4-lane straightaway under neon overpasses & tunnel arches toward a lit Art Deco skyline spire

- **Underground Garage & Tuning**
  - 4 unlockable tuner cars: **Vortex GT-R**, **Kaze RX-S**, **Apex Supr-X**, **Strike Evo-9**.
  - Live rotating 3D garage turntable with wet floor reflections and neon lighting.
  - Customize paint (10 colors), neon underglow (8 colors), rim colors, spoilers, vinyls, widebody kits, and **roof scoops** (plus glowing `UNDRGND` rear license plate).
  - Upgrade **Engine**, **Turbo**, **Tires**, and **Nitrous** (Levels 0–3).

- **Graphics & Effects**
  - Custom GLSL 3.30 wet asphalt shader with puddle reflections, rain ripples, and dynamic point lights (streetlamps, headlights, neon underglow).
  - Half-res Gaussian bloom, ACES filmic tone mapping, NOS chromatic aberration kick, and radial speed lines.
  - Drift smoke, tire skidmarks, guardrail scrape sparks, exhaust/backfire flames, and toggleable falling rain.
  - GDI-baked TrueType font atlas for crisp HUD/UI rendering and DPI-aware scaling.

- **Procedural Audio (`waveOut`)**
  - Real-time synthesized engine harmonics, turbo spool & blow-off valve flutter on shifts, tire drift screech, NOS roar, impact thuds, race cues, and a toggleable underground synthwave beat.

---

## Controls

| Action | Key |
| --- | --- |
| Drive / Steer | `WASD` or `Arrow Keys` |
| Handbrake / Drift (Shift Up in Drag) | `Space` |
| Manual Shift Up / Down (Drag) | `E` / `Q` |
| Nitrous (NOS) | `Shift` or `N` |
| Camera Mode (Far / Close / Hood) | `C` |
| Reset Car to Track | `R` |
| Toggle Music | `M` |
| Toggle Rain | `V` |
| Open Garage (from Career / Results) | `G` |
| Toggle Fullscreen | `F11` or `Alt + Enter` |
| Pause / Back | `Esc` or `P` |
| Select / Confirm / Buy | `Enter` |

---

## Building & Running

### Requirements
- Windows 10/11
- GPU with OpenGL 3.3 Core support
- MinGW-w64 `g++` (e.g., [WinLibs](https://winlibs.com/)) or CMake

### Option 1: Build Script (Recommended)
```bat
build.bat
```
Then run:
```bat
build\ApexUnderground.exe
```

### Option 2: CMake
```bat
cmake -B build -G Ninja
cmake --build build
```

---

## Project Structure

```text
Apex Underground/
├── build.bat            # Direct g++ build script (auto-locates WinLibs)
├── CMakeLists.txt       # Optional CMake build configuration
└── src/
    ├── main.cpp         # Win32 window, OpenGL 3.3 context, input & main loop
    ├── game.hpp         # State machine, menus, Career flow, HUD & save system
    ├── career.hpp       # 12-event Career ladder, ranks & Style Star rating
    ├── car.hpp          # Car specs, customization, mesh builder & drift physics
    ├── track.hpp        # Spline-based closed circuits, skyline & track props
    ├── renderer.hpp     # HDR bloom pipeline, shaders, particles, garage scene
    ├── ui.hpp           # 2D UI/HUD batcher with GDI-baked font atlas
    ├── audio.hpp        # Real-time Win32 waveOut procedural audio engine
    ├── textures.hpp     # Procedural wet asphalt, windows, billboards & glow sprites
    ├── mesh.hpp         # VAO/VBO/EBO mesh primitives & builder
    ├── shader.hpp       # GLSL shader compiler & uniform helpers
    ├── gl_loader.hpp    # Minimal OpenGL 3.3 Core loader for Windows
    └── math.hpp         # Vec2/3/4, Mat4, spline & RNG utilities
```

---

## Notes
- `save.dat` is created in the working directory when you run the game and is safe to delete to reset progress.
- No external assets, DLLs, or third-party runtime libraries are required.
