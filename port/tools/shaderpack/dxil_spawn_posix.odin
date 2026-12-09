#+build !windows
package main

// dxil_spawn_once for POSIX hosts (dxil_spawn.odin): runs one tool command line and waits for it, up to a time limit.

import "core:c"
import "core:fmt"
import "core:os"
import "core:strings"
import "core:sys/posix"
import "core:time"

// Runs cmd (cmd[0] searched in PATH, this process's environment) and blocks until it ends or timeout passes: whether
// it exited normally and its exit code, or timed_out when it was still running (it is then killed and reaped).
// posix_spawnp, not os.process_start: glibc's posix_spawn is clone(CLONE_VM | CLONE_VFORK) + exec, a cost independent
// of the size of this process, where os.process_start forks and so copies the page tables of every map the tool has
// read (gigabytes) once per compile, with the workers serialised on the address-space lock: 3,430 compiles took 5x as
// long as DXC needs for them.
dxil_spawn_once :: proc(cmd: []string, timeout: time.Duration) -> (exited: bool, code: int, err: string, timed_out: bool) {
	argv := make([]cstring, len(cmd) + 1, context.temp_allocator)
	for a, i in cmd {argv[i] = strings.clone_to_cstring(a, context.temp_allocator)}
	env, eerr := os.environ(context.temp_allocator)
	if eerr != nil {return false, 0, fmt.tprintf("cannot read the environment: %v", eerr), false}
	envp := make([]cstring, len(env) + 1, context.temp_allocator)
	for e, i in env {envp[i] = strings.clone_to_cstring(e, context.temp_allocator)}
	pid: posix.pid_t
	if e := posix.posix_spawnp(&pid, argv[0], nil, nil, raw_data(argv), raw_data(envp)); e != .NONE {
		return false, 0, fmt.tprintf("cannot run %s: %v", cmd[0], e), false
	}
	// Polls rather than blocks, so the time limit can be kept; the nap grows from 1 ms to 20 ms, a delay of a few
	// milliseconds at most on runs that take hundreds.
	status: c.int
	start := time.tick_now()
	nap := time.Millisecond
	for {
		r := posix.waitpid(pid, &status, {.NOHANG})
		if r == pid {break}
		if r == -1 {
			if e := posix.errno(); e != .EINTR {return false, 0, fmt.tprintf("waiting for %s: %v", cmd[0], e), false}
			continue
		}
		if time.tick_since(start) >= timeout {
			posix.kill(pid, .SIGKILL)
			for posix.waitpid(pid, &status, {}) != pid {
				if posix.errno() != .EINTR {break}
			}
			return false, 0, "", true
		}
		time.sleep(nap)
		nap = min(nap * 2, 20 * time.Millisecond)
	}
	if posix.WIFEXITED(status) {return true, int(posix.WEXITSTATUS(status)), "", false}
	return false, 0, "", false
}
