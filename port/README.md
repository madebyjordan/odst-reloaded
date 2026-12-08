# `port/`: Halo 3: ODST Native PC Runtime & Build

`port/` holds the native `x86_64` PC runtime, asset converters, Xenos shader translator, packaging/launchers, and build system for **Halo 3: ODST** (Title ID `4D530877`).

## Layout

```
port/
  sdk/            PC implementation of the Xbox 360 SDK surface
    d3d/          Xenon D3D9 API -> Vulkan 1.3 (GPL fast linking) & Direct3D 12 (Windows)
    audio/        XAudio / XMA2 -> PulseAudio / ALSA / PipeWire (Linux), WASAPI / WinMM (Windows)
    bink/         Native Bink video playback with ODST gamma handling
    input/        Native raw keyboard & mouse + XInput / Linux gamepad
    kernel/       Threads, events, TLS, files, time, memory, Rockall replacement
    online/       System Link (UDP), SlopBox Live HTTP client, invites, lobby codes, profiles
    xhv/          Voice chat capture & playback
    vmx/          VMX128 vector intrinsics on SSE/x86_64
    runtime/      Configuration (`halo3_odst.ini`), Start Menu PC settings, platform glue
  data/           Load-time Xbox 360 -> PC .map byte-swapper, texture untiler/decoder, geometry swapper, HD fonts
  shaders/        Runtime shader pack loader and Xenos SPIR-V ABI header
  probe/          Final x86_64 executable link scripts (`probe64.sh`, `winprobe.sh`) & PC runtime extensions
  packaging/      Linux & Windows GUI launchers, AppImage, Flatpak, Windows NSIS installer & portable ZIP
  build/          CMakeLists.txt, pinned container build (`container/build.sh`), toolchains, linker scripts
  tools/          Setup & build tools (`xiso`, `xex2pe`, `shaderpack`, `xenos_spirv`, `png2ico`, keycaps)
```

## Building

### Container Build (Recommended)
From a Linux `x86_64` host with Podman or Docker:

| Command | Output |
|---|---|
| `port/build/container/build.sh linux` | `build-pc/lin64/probe/odst_probe` |
| `port/build/container/build.sh windows` | `build-pc/win64/probe/odst_probe.exe` |
| `port/build/container/build.sh appimage` | `build-pc/dist/Halo3ODST-x86_64.AppImage` |
| `port/build/container/build.sh flatpak` | `build-pc/dist/Halo3ODST-x86_64.flatpak` |
| `port/build/container/build.sh windows-exe` | `build-pc/dist/Halo3ODST-Setup.exe` |
| `port/build/container/build.sh windows-zip` | `build-pc/dist/Halo3ODST-Windows-Portable.zip` |
| `port/build/container/build.sh release` | All 4 release packages + `.sha256` checksums |

Build `linux` and `windows` sequentially (never concurrently). Both binaries link from source with **0 fillers and 0 stubs**.

### Host Build (Manual Toolchains)
If you have Clang/LLD 22, CMake, Ninja, MinGW-w64, and Odin installed directly on the host:

```bash
# Linux x86_64
cmake -S port/build -B build-pc/lin64 -G Ninja \
  --toolchain port/build/toolchains/x86_64-linux-gnu.cmake
ninja -C build-pc/lin64
PROBE64_OUT="$PWD/build-pc/lin64/probe" bash port/probe/probe64.sh

# Windows x86_64
cmake -S port/build -B build-pc/win64 -G Ninja \
  --toolchain port/build/toolchains/x86_64-windows-msvc.cmake
ninja -C build-pc/win64
bash port/probe/winprobe.sh

# Xenos -> SPIR-V shader pack (from your own retail default.pe + maps/)
odin build port/tools/shaderpack -o:speed -out:build-pc/shaderpack
build-pc/shaderpack --xenos --all --executable /path/to/default.pe \
  --maps-dir /path/to/maps --out odst_shaders_xenos.pack
```

### Direct3D 12 Renderer (Windows)
Windows builds include a Direct3D 12 renderer (Feature Level 11_0, Resource Binding Tier 2) alongside Vulkan. To use it, generate `odst_shaders_dxil.pack` with `--dxil` instead of `--xenos`, place it beside `odst_probe.exe` (or set `[paths] shaders_pack_dxil` / `ODST_SHADER_PACK_DXIL`), and set `[display] renderer = d3d12` or `ODST_RENDERER=d3d12` (`auto` uses Vulkan and falls back to D3D12 if Vulkan is unavailable).

## Running & Configuration

When launched from the desktop (without `ODST_WINDOW` set), the game opens its window with Vulkan and System Link enabled, locates `maps/`, `bink/`, and the shader pack automatically (beside the executable or in `~/.local/share/halo3-odst` / `%LOCALAPPDATA%\halo3-odst`), and reads/writes settings in `halo3_odst.ini` (beside the game folder or in `~/.config/halo3-odst/` / `%APPDATA%\halo3-odst\`).

All PC display, graphics, gameplay/HUD, audio/network, and KBM settings can be adjusted live in-game under **Start Menu → Settings** (and **Start Menu → Settings → Controls → Mouse & Keyboard** for bindings). Any `ODST_*` environment variable overrides the matching INI entry for that launch.

### Keyboard & Mouse Controls

Keyboard and mouse inputs drive game actions directly through their own bindings — your gamepad button preset (Default, Bumper Jumper, etc.) never alters KBM controls, and gamepad + KBM can be used simultaneously.

| Action | Modern (default) | Classic |
|---|---|---|
| Move | `W` / `A` / `S` / `D` | `W` / `A` / `S` / `D` |
| Jump / Crouch | `Space` / `Left Ctrl` | `Space` / `Left Ctrl` |
| Fire / Zoom | `LMB` / `RMB` | `LMB` / `MMB`, `Z` |
| Melee / Throw Grenade | `F` / `G` | `F` / `RMB` |
| Reload / Action (use, pick up, enter vehicle) | `R` / `E` | `R` / `E` |
| Switch Weapon / Switch Grenade | `1`, `Wheel` / `2` | `1`, `Wheel` / `G` |
| VISR Mode (Night Vision) | `V` | `V` |
| VISR Tactical PDA / Scoreboard | `Tab` | `Tab` |
| Vehicle Boost / Pause | `Left Shift` / `Esc` | `Left Shift` / `Esc` |

- **Menus & Lobbies:** `WASD` or Arrow keys navigate, `Enter` / `Space` selects, `Esc` / `Backspace` goes back, `Q` / `E` switches tabs, `Tab` opens roster/PDA, and mouse hover/click/scroll works natively.
- **Theater Mode:** `P` toggles play/pause, hold `F` to fast-forward, `Q`/`E` skips, `C` switches follow/free camera, `Z` toggles 1st/3rd person or free-cam zoom, `H` cycles HUD, `X` opens the Control Pad.
- **Rebinding:** In **Start Menu → Settings → Controls → Mouse & Keyboard**, press `Enter` on any action and then the desired key or mouse button (`Esc` cancels, `Delete` unbinds, assigning a used key swaps). Changes apply immediately and save to `halo3_odst.ini`.

## Third-Party Assets

Retail maps, Bink movies, Xbox 360 XDK headers/libraries, and proprietary binaries are never committed to this repository; runtime assets are provided by the user's own retail *Halo 3: ODST* disc.
