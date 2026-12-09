# Agent & Contributor Technical Guide

Short technical ruleset for coding agents and developers working in this repository.

## Project Philosophy
- **Retail Halo 3: ODST behavior is always the default.**
- Any PC quality-of-life feature must be an **opt-in setting** wired through:
  1. `port/sdk/runtime/port_config.h` (`enum port_setting` + `PORT_MS_ABI` getter)
  2. `port/sdk/runtime/port_config.c` (`k_settings[]`, `exported()`, getter; per-frame settings go through `g_config_cache`)
  3. `port/sdk/runtime/start_menu_settings.c` (Start Menu -> Settings category row)
  4. A small wrapper header in `include/` if consumed by `src/` (see `include/camera/camera_field_of_view_setting.h` for the reference pattern)
- **Cleanroom boundary:** Never add or commit `.iso`, `.xex`, `.pe`, `.map`, `.pack`, `.bik`, retail shaders, XDK headers, or MCC files.

## Compilation & ABI Boundaries
- `src/*.cpp` and `port/sdk/*/*.cpp` (excluding `port/sdk/d3d/{vulkan,gpu,xenos,d3d12}_*.cpp`) compile with **MS C++ ABI** (`x86_64-pc-windows-msvc-elf` on Linux, `x86_64-pc-windows-msvc` on Windows).
- `port/sdk/*/*.c`, `port/data/*.cpp`, `port/shaders/*.cpp`, and renderer files compile with **native host ABI**.
- Every host C/C++ function called from `src/` or MS-ABI SDK code **must** have `PORT_MS_ABI` on both declaration and definition, and `extern "C" ... __cdecl` in headers included by `src/`.

## Editing `src/`
- Keep diffs in `src/` minimal and isolated.
- Guard PC-only code in `src/` with `#if !defined(_XBOX) || defined(__clang__)` so the retail Xbox 360 PPC build stays byte-matching.
- Do not change retail struct sizes or `typedef char ..._offset[...]` static assertions.

## Simulation & Networking
- Never mutate simulation state from input generation or render hooks.
- Preserve Campaign/Firefight determinism and compatibility with Halo 3 Online and other ODST ports.

## Verification
- Compile the modified targets (and `halo3_runtime`, `halo3_data`, `halo3_gpu`, `halo3_sdk`) with CMake + Ninja, and verify behavior in-game before submitting a PR.
