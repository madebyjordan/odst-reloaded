package main

// dxil_spawn: runs one external tool command line (DXC for dxil.odin, spirv-opt for xenos.odin) and waits for it,
// stopping and rerunning a run that never ends. The per-host start/wait is dxil_spawn_once (dxil_spawn_windows.odin,
// dxil_spawn_posix.odin).

import "core:fmt"
import "core:time"

// One tool run takes well under a second (spirv-opt -O on the largest module: ~0.2 s). A run still going after this
// long is stuck, not slow: spirv-opt from a Vulkan SDK (SPIRV-Tools v2026.1) once spun at full CPU for 15 minutes on a
// module it optimises in 0.2 s every other time, and the launcher's "Building shaders" sat at 79% with it.
// (-define:SHADERPACK_TOOL_TIMEOUT_MS=... shortens it for tests.)
TOOL_RUN_TIMEOUT :: time.Duration(#config(SHADERPACK_TOOL_TIMEOUT_MS, 120_000)) * time.Millisecond
TOOL_RUN_ATTEMPTS :: 3

// Runs cmd and blocks until it ends: whether it exited normally and its exit code. A run past TOOL_RUN_TIMEOUT is
// stopped and started again, up to TOOL_RUN_ATTEMPTS runs; err says so when every one of them got stuck.
dxil_spawn :: proc(cmd: []string) -> (exited: bool, code: int, err: string) {
	for attempt in 1 ..= TOOL_RUN_ATTEMPTS {
		timed_out: bool
		exited, code, err, timed_out = dxil_spawn_once(cmd, TOOL_RUN_TIMEOUT)
		if !timed_out {return}
		fmt.eprintfln("shaderpack: %s did not finish in %v (run %d of %d); stopped it", cmd[0], TOOL_RUN_TIMEOUT, attempt, TOOL_RUN_ATTEMPTS)
	}
	return false, 0, fmt.tprintf("%s did not finish in %v, %d times", cmd[0], TOOL_RUN_TIMEOUT, TOOL_RUN_ATTEMPTS)
}
