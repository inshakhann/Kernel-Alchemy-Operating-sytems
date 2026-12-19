# Kernel Alchemy

An xv6-RISC-V teaching OS extended for an Operating Systems project at Air University Islamabad. The project adds six system calls, syscall tracing, process information and lifecycle logs, a priority scheduler, and focused user-space demos.

The kernel is based on MIT's xv6. See [LICENSE](LICENSE) for license information.

## Run it

### Windows

From PowerShell in the project folder, start xv6 with:

```powershell
.\run-xv6.bat
```

The launcher checks for Ubuntu on WSL, installs missing build tools, builds xv6, and starts QEMU in a terminal. It prefers Windows Terminal so the dashboard's ANSI colors render correctly. First-time WSL setup may request administrator approval and a Windows restart.

At xv6's `$` prompt, start the custom dashboard with:

```text
dashboard
```

Use `1` for the process table, `2` for the process count, `3` for the kernel hello syscall, `4` for the fork demo, or `q` to exit the dashboard. The process table is a snapshot each time you select it. To exit QEMU, press **Ctrl+A**, then **X**.

The `test-xv6.py` script can also be run from PowerShell. It automatically forwards to Ubuntu on WSL, so after WSL and its build tools are set up, use:

```powershell
python test-xv6.py usertests
```

Close any interactive QEMU session before running the automated tests; the test script starts its own QEMU instances.

### Linux or WSL

Install the build tools and emulator, then build and boot xv6:

```sh
sudo apt update
sudo apt install -y build-essential bc perl qemu-system-misc gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf
make qemu
```

At xv6's `$` prompt, run `dashboard` to open the custom menu, or run a demo command directly. QEMU starts with three CPUs. Exit with **Ctrl+A**, then **X**. To run the scheduler demo with one CPU:

```sh
make qemu CPUS=1
```

The build needs `qemu-system-riscv64` version 7.2 or newer. The Makefile accepts common RISC-V toolchain prefixes, including `riscv64-unknown-elf-` and `riscv64-linux-gnu-`.

## Features

| Feature | What it does | Where to look |
| --- | --- | --- |
| Custom syscalls | `hello()` returns 42; `getprocs()` counts active processes; `getprocinfo(buf, max)` copies process records to user memory | `kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c` |
| Syscall tracing | `trace(mask)` prints selected syscall names and return values; children inherit the mask | `kernel/syscall.c`, `kernel/sysproc.c`, `kernel/proc.c`, `user/trace.c` |
| Process information | Adds syscall count, trace mask, and priority to `struct proc`; `ps` displays process details | `kernel/proc.h`, `kernel/procinfo.h`, `user/ps.c` |
| Terminal dashboard | ANSI color menu for process information, syscall demos, and a fork demo | `user/dashboard.c` |
| Lifecycle logging | `klog(flags)` selects lifecycle, scheduler, and process-state messages | `kernel/proc.c`, `kernel/param.h`, `user/klog.c` |
| Priority scheduler | Lower numbers mean higher priority; processes with equal priority take turns | `kernel/proc.c`, `kernel/sysproc.c`, `user/nice.c` |
| Tests and demos | Exercises syscalls, process reporting, tracing, lifecycle logging, and scheduling | `user/*test.c` |

Custom syscall numbers are 23–28: `hello`, `getprocs`, `getprocinfo`, `trace`, `setpriority`, and `klog`.

### Scheduler details

The scheduler first finds the lowest numeric priority among RUNNABLE processes. It then searches from after the last process it ran and dispatches a process at that priority. Equal priorities rotate; lower-priority work can starve because this implementation has no aging.

Priority range: `0` (highest) through `9` (lowest); default is `5`. `schedtest` must run with one CPU for its completion order to demonstrate scheduling priority.

### Kernel log flags

`klog(flags)` returns the previous flag value. Combine flags by adding them:

| Flag | Output |
| --- | --- |
| `1` | Process allocation, fork, exit, and reap (enabled by default) |
| `2` | Scheduler dispatch messages |
| `4` | Yield, sleep, and wakeup state changes |

Examples: `klog 0` disables logs, `klog 1` shows lifecycle messages, and `klog 7` enables all three groups.

## Demo commands

Run these at the xv6 `$` prompt after booting:

```text
hellotest
procstest
tracetest
trace 32 grep hello README.md
lifetest
ps
dashboard
nice <pid> <0-9>
```

`32` selects syscall number 5 (`read`) because `1 << 5` equals 32. For the priority test, start xv6 with `make qemu CPUS=1`, then run:

```text
klog 0
schedtest
```

Expected finish order: `1 5 9`.

To find tagged project changes:

```sh
grep -rn KALCHEMY kernel user Makefile
```

## Debug with GDB

Use two host terminals in the project directory:

```sh
make qemu-gdb
```

In the second terminal:

```sh
gdb-multiarch
```

Useful GDB commands include `b scheduler`, `b sys_getprocinfo`, `c`, `bt`, and `p p->priority`.

## Tests

The feature demos are `hellotest`, `procstest`, `tracetest`, `lifetest`, and `schedtest`. The repository's `test-xv6.py` script runs the upstream xv6 `usertests` and crash recovery tests. From PowerShell (Windows with WSL configured), run:

```powershell
python test-xv6.py usertests
python test-xv6.py -q usertests
python test-xv6.py crash
python test-xv6.py log
```

From Linux or a WSL shell, use `python3` instead:

```sh
python3 test-xv6.py usertests
python3 test-xv6.py -q usertests
python3 test-xv6.py crash
python3 test-xv6.py log
```

The script builds xv6 and starts QEMU for the selected test. The `crash` and `log` tests deliberately terminate QEMU while checking recovery. CI runs the tests on Linux.

## Project layout

- `kernel/`: kernel code, syscall dispatch, process state, and scheduler
- `user/`: xv6 user programs, feature demos, and test programs
- `Makefile`: kernel build, user programs, disk image, and QEMU targets
- `run-xv6.bat`: Windows WSL setup and launch helper
- `.github/workflows/test.yml`: Linux and macOS build/test workflow
