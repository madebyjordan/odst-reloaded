#+build windows
package main

// dxil_spawn_once for Windows hosts (dxil_spawn.odin): runs one tool command line and waits for it, up to a time limit.

import "core:fmt"
import "core:os"
import "core:time"

// Runs cmd and blocks until it ends or timeout passes: whether it exited normally and its exit code, or timed_out
// when it was still running (it is then killed and reaped). CreateProcess: no fork, so none of the POSIX version's
// page-table cost.
dxil_spawn_once :: proc(cmd: []string, timeout: time.Duration) -> (exited: bool, code: int, err: string, timed_out: bool) {
	process, perr := os.process_start(os.Process_Desc{command = cmd})
	if perr != nil {return false, 0, fmt.tprintf("cannot run %s: %v", cmd[0], perr), false}
	state, werr := os.process_wait(process, timeout)
	if werr == os.General_Error.Timeout {
		_ = os.process_kill(process)
		_, _ = os.process_wait(process) // reaps it and closes its handle
		return false, 0, "", true
	}
	if werr != nil {return false, 0, fmt.tprintf("waiting for %s: %v", cmd[0], werr), false}
	return state.exited, state.exit_code, "", false
}
