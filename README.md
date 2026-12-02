# Neon Virus

A simple Cyberpunk + Tron Snake game written in C++17 with SFML 2.6.

**[Play directly in your browser](https://gr33nops.github.io/neon-virus/)**

![Neon Virus gameplay](.github/media/gameplay.png)

## Controls

| Key | Action |
|---|---|
| `Arrow Keys` / `W A S D` | Move |
| `Enter` / `Space` | Start / Play Again / Menu |
| `Esc` / `P` | Pause / Resume |
| `M` | Mute / Unmute |
| `Q` | Quit from menu |

- **Energy Particles**: `+10` points, `+1` cell
- **Mutating DNA** (timed special food): `+50` points, `+2` cells

![Neon Virus menu](.github/media/menu.png)

## Building from source (Windows)

Requires Visual Studio 2022+ (Desktop C++ workload) and [SFML 2.6.1](https://www.sfml-dev.org/download/sfml/2.6.1/) for Visual C++ 17 (2022), **32-bit (`Win32`)**.

1. Unzip SFML 2.6.1 into `SFML-2.6.1/` at the repo root (or set `SFML_DIR`).
2. Open `NeonVirus.sln`, select `Release` and `Win32`, and build.
3. Run `bin/Release/NeonVirus.exe` (SFML DLLs are copied next to the exe automatically).

```powershell
msbuild NeonVirus.sln /p:Configuration=Release /p:Platform=Win32
```

## Project layout

```text
src/
  Config.h          constants, grid bounds, palette, path helper
  Assets.h          loads sprites, font, and sound effects
  Snake.h / .cpp    virus movement, turn buffer, growth, rendering
  Food.h / .cpp     energy particles and timed mutating DNA
  Game.h / .cpp     main loop, input, HUD, menus, high score
  main.cpp          entry point
assets/
  sprites/          virus, cells, energy particles, DNA, backgrounds
  audio/            WAV sound effects
  fonts/            Square.ttf
NeonVirus.sln       Visual Studio solution & project
```
