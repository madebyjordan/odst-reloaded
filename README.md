# ODST Reloaded

Play **Halo 3: ODST** (Xbox 360 Campaign Disc 1, Title ID `4D530877`) natively on your PC (**Windows** and **Linux**), with online Firefight and Campaign matchmaking on **Halo 3 Online**, the same network as [Halo 3 Reloaded](https://github.com/madebyjordan/halo-3-reloaded).

ODST Reloaded is built on [summers-aaron/halo-3-odst](https://github.com/summers-aaron/halo-3-odst). Players on that port can matchmake with ODST Reloaded players too: see [haloreloaded.net/connect](https://haloreloaded.net/connect).

News, downloads and service records are on **[haloreloaded.net](https://haloreloaded.net)**. Chat with other players, find games and get help on our **[Discord](https://discord.gg/DdydM9xSZB)**, shared with Halo 3 Reloaded.

<p align="center">
  <a href="https://discord.gg/DdydM9xSZB"><img src="https://img.shields.io/discord/1576359673190154441?label=Discord&amp;logo=discord&amp;logoColor=white&amp;color=5865F2" alt="Discord: people online"></a>
  <a href="https://haloreloaded.net"><img src="https://img.shields.io/badge/website-haloreloaded.net-608cac" alt="Website: haloreloaded.net"></a>
</p>

> **Assets required:** This repository contains **no copyrighted game assets**, retail maps, Bink videos, shaders, or Xbox SDK files. You must supply your own legal retail Xbox 360 copy of *Halo 3: ODST* (Campaign Disc 1 ISO or extracted disc directory).

---

## Quick Start

### Standalone Downloads
Download the latest release package for your platform:
- **Linux:** `Halo3ODST-x86_64.AppImage`, `Halo3ODST-vX.Y.Z-Linux-x86_64.tar.gz`, or `Halo3ODST-x86_64.flatpak`
- **Windows:** `Halo3ODST-Setup.exe` (per-user installer, no admin required) or `Halo3ODST-Windows-Portable.zip`

Launch the app and select (or drag and drop) your retail *Halo 3: ODST* Disc 1 ISO or extracted folder to complete one-time setup.

Once setup is complete, opening the ODST copy listed in Halo Reloaded starts the game with your selected profile. You can close Halo Reloaded first. Switch profiles there before your next launch.

On a fresh standalone Linux setup, ODST can use the named player saved in the standard Halo 3 launcher preferences. Existing ODST choices take priority. For managed games, update Halo Reloaded and both games, select the same named player, and sign in first in the game that already shows the correct online name. Close it before starting the other game. The games keep their saves separate. There is no need to move account files.

In standalone releases with **Upgrade to Halo Reloaded**, choose it and confirm to use [one launcher for ODST and Halo 3](https://github.com/madebyjordan/halo-reloaded-launcher). Existing games stay linked to their original profiles, settings and saves. The installed launcher updates itself on exit. Use **Menu → General → Automatic Updates** to change that setting or **Menu → Help → Launcher updates** to check manually. If you skip the standalone launcher, hold **Shift** on Windows or use `--setup` on Linux to reopen it.

### Repair game files

Select **Repair game files** in the launcher. On Windows, hold **Shift** while opening the game if you normally skip the launcher. Repair checks the Campaign Disc 1 maps and rebuilds damaged setup files. Older installations may need a one-time rebuild. If prompted, select your ODST Disc 1 ISO. Your saves, profiles, settings and original disc folder are preserved.

Windows release packages can also restore damaged program files by downloading the same version. On Linux or with an externally managed installation, reinstall the application through your usual installer if program files are missing.

---

## What's New on PC

Everything from the original Xbox 360 release is included. On top of the original game, the PC port adds:

- **Online Matchmaking for Firefight & Campaign:** Dedicated **Firefight** and **Campaign** matchmaking playlists with independent difficulty selection and automatic same-playlist difficulty fallback matching over Halo 3 Online, plus zero-port-forwarding NAT relay and shareable `ODST-` lobby invite codes.
- **High Frame Rates & Frame Interpolation:** Play at `30`, `60`, `120`, `144`, `240`, or **uncapped** FPS with smooth high-Hz motion interpolation between simulation ticks.
- **Modern Display & Graphics Upgrades:**
  - Native **Vulkan 1.3** renderer on Linux and Windows with `VK_EXT_graphics_pipeline_library` (GPL) fast pipeline linking.
  - Arbitrary render resolutions up to **4K** and **ultrawide** aspect ratios (`16:9`, `16:10`, `21:9`), plus fullscreen, borderless, and windowed modes.
  - Post-process anti-aliasing (**FXAA** and **SMAA**), up to **16×** anisotropic filtering, extended draw distance (`High`/`Ultra`), higher shadow resolutions (`1024`/`2048`), and single-player graphics quality in split-screen.
  - **HD Assets:** Crisp high-resolution fonts, menu logos, and on-screen keyboard & mouse prompts up to 4K.
- **Native Keyboard & Mouse + Simultaneous Gamepad:**
  - Raw mouse input with separate look, zoom, and vehicle sensitivity controls, **Modern** and **Classic** presets, full live key rebinding (`Start Menu → Settings → Controls → Mouse & Keyboard`), and native menu mouse support.
  - Simultaneous gamepad support with configurable controller rumble (controller layouts never conflict with KBM bindings).
- **In-Game PC Settings & Launcher Integration:**
  - Live PC graphics, audio, input, and network settings edited directly in the Start Menu and persisted atomically to `halo3_odst.ini`.
  - First-class **RecompLauncher** support (`recomplauncher.json`, windowless `--prepare` / `--play`) alongside native Linux & Windows setup launchers and automatic updates.

---

## Requirements

- **OS:** Linux (`x86_64`, glibc 2.31+) or Windows 10/11 (`x86_64`)
- **GPU:** Vulkan 1.3-capable GPU
- **Game Data:** Your own retail Xbox 360 *Halo 3: ODST* Campaign Disc 1 `.iso` or extracted `default.xex` + `maps/` + `bink/`
- **Building from source:** Podman (preferred) or Docker on a Linux `x86_64` host

---

## Building from Source

All Linux and Windows binaries and release packages are built reproducibly inside the pinned container defined in [`port/build/container/Containerfile`](port/build/container/Containerfile) (Debian 11 + LLVM/Clang/LLD 22 + MinGW-w64 + Odin + AppImage/Flatpak/NSIS):

```bash
# Playable 64-bit Linux binary -> build-pc/lin64/probe/odst_probe
port/build/container/build.sh linux

# Playable 64-bit Windows binary -> build-pc/win64/probe/odst_probe.exe
port/build/container/build.sh windows

# Release packages -> build-pc/dist/
port/build/container/build.sh appimage      # Halo3ODST-x86_64.AppImage + Linux .tar.gz
port/build/container/build.sh flatpak       # Halo3ODST-x86_64.flatpak
port/build/container/build.sh windows-exe   # Halo3ODST-Setup.exe
port/build/container/build.sh windows-zip   # Halo3ODST-Windows-Portable.zip
port/build/container/build.sh release       # All release packages + SHA-256 checksums
```

> Build `linux` and `windows` sequentially rather than concurrently. Source builds translate the retail Xbox 360 Xenos shaders locally on first setup via `port/tools/shaderpack`. See [`port/README.md`](port/README.md) for host-toolchain build steps.

---

## Configuration & Default KBM Controls

Settings live in `halo3_odst.ini` (alongside a portable install, inside RecompLauncher's data directory, or in `~/.config/halo3-odst/` on Linux / `%APPDATA%\halo3-odst\` on Windows) and can be edited live via **Start Menu → Settings**. Any `ODST_*` environment variable overrides the matching INI setting for that launch.

| Action | Modern Preset Default |
|---|---|
| Move | `W` / `A` / `S` / `D` |
| Jump / Crouch | `Space` / `Left Ctrl` |
| Fire / Zoom | `LMB` / `RMB` |
| Melee / Throw Grenade | `F` / `G` |
| Reload / Action (use, pick up, enter vehicle) | `R` / `E` |
| Switch Weapon / Switch Grenade | `1`, `Mouse Wheel` / `2` |
| VISR Mode (Night Vision) | `V` |
| VISR Tactical PDA / Scoreboard | `Tab` |
| Vehicle Boost | `Left Shift` |
| Pause / Start Menu | `Esc` |

---

## Repository Layout

| Path | Description |
|---|---|
| `recomplauncher.json` | RecompLauncher integration manifest |
| `src/` | Game engine translation units compiled natively for `x86_64` |
| `include/` | Shared engine headers |
| `port/sdk/` | Native PC implementation of the Xbox 360 SDK surface (Vulkan, audio, Bink, input, kernel, System Link/Halo 3 Online, voice, VMX128) |
| `port/data/` | Load-time Xbox 360 → PC `.map` byte-swapping, texture untiling/transcoding, geometry conversion, and HD fonts |
| `port/shaders/` | Runtime shader pack loader and Xenos SPIR-V ABI definitions |
| `port/probe/` | Final `x86_64` executable link scripts and PC runtime extensions (high-Hz interpolation, Guide/mouse UI, ODST loading screen) |
| `port/packaging/` | Linux & Windows GUI launchers, RecompLauncher `--prepare`/`--play`, AppImage/Flatpak/NSIS packaging, icons, and desktop metadata |
| `port/build/` | CMake build definitions, container build script, toolchains, and linker scripts |
| `port/tools/` | Asset & packaging tools (`xiso`, `xex2pe`, `shaderpack`, `xenos_spirv`, `png2ico`, keycap generator) |
| `metadata/judge-inputs/` | Generated header inputs used by the CMake build |

---

## Licence and attribution

ODST Reloaded builds on [Aaron Summers's Halo 3: ODST port](https://github.com/summers-aaron/halo-3-odst). The upstream code keeps its original amended MIT licence.

You're welcome to reuse our fixes. If you redistribute all or a substantial part of any Reloaded contribution covered by [LICENSE](LICENSE), keep the applicable notices and include this credit with your distribution.

> [ODST Reloaded by Jordan (@madebyjordan)](https://github.com/madebyjordan/odst-reloaded)

For a source repository, put the credit in the root README, CREDITS or NOTICE file. For a standalone patch, include it in the patch or commit message. For a binary, use the accompanying documentation, licence file or in-app credits.

## Legal Notice

This project is an independent clean-room PC port and is not affiliated with or endorsed by Bungie, Halo Studios, or Microsoft. No retail game assets, XDK headers/libraries, or proprietary binaries are distributed in this repository.
