# Kernel Alchemy

An xv6-RISC-V operating systems project at Air University, Islamabad.
Built on [MIT xv6](https://github.com/mit-pdos/xv6-riscv). See [LICENSE](LICENSE).

<!-- KALCHEMY[F9] Boot and launch -->

## Boot

Use a UTF-8 terminal with ANSI 256 colours and at least 80 columns by 24 rows.
The guest opens **ALCHEMY xv6** for 15 ticks, then shows the dashboard.
Press **6** for the xv6 shell. Type **exit** or press **Ctrl-D** to return.
To stop QEMU, press **Ctrl-A**, release it, then press **X**.

### Windows

Open PowerShell in this folder and run one of the following commands.

```powershell
.\run-xv6.bat
.\run-xv6.bat 1
```

Use `.\run-xv6.bat --check` to verify the build without opening a tab.
The default uses three CPUs. Use the second command for the one-CPU
scheduler demos. The launcher checks Ubuntu on WSL, installs missing tools,
builds the image and opens QEMU in Windows Terminal when available.
First-time setup may require a network connection, administrator approval
and a Windows restart.

### Linux or Ubuntu on WSL

```sh
sudo apt update
sudo apt install -y build-essential bc perl qemu-system-misc gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf
make qemu
```

Use QEMU 7.2 or newer. For the scheduling tests run `make qemu CPUS=1`.
The Makefile also detects common RISC-V Linux toolchains.

**Keep a copy of important guest files.** They live in `fs.img`.
`make clean` deletes the image. Rebuilding the image or running
the host test script also replaces it. In xv6 this guide is named `README`.

<!-- KALCHEMY[F10] Dashboard -->

## Dashboard

Use Up/Down and Enter, or press a number directly. Press **q** to leave a
panel. The dashboard shows online CPUs and the kernel limit separately.

| Key | App | Controls |
| --- | --- | --- |
| 1 | Task Manager | Tab cycles Processes, Gantt and Log |
| 2 | Editor | Type a file name, then Enter. Esc cancels the prompt |
| 3 | Files | Enter opens a file or directory. Backspace or `..` goes up |
| 4 | Programs | Select a demo and press Enter. Any key returns after it finishes |
| 5 | System | Read uptime, processes, memory, CPU count and scheduler settings |
| 6 | Shell | Run xv6 commands. `dashboard` opens a nested menu that accepts q |

In Files, **n** opens a name prompt. **d** asks for confirmation and
**y** deletes the selected entry. Any other key cancels. The browser
starts at the root and returns there when closed.

<!-- KALCHEMY[F13] User files -->
Files shows documents and folders created in xv6, including those made
in Shell. The image builder marks bundled files in their inodes, so
programs, the bundled README and links to them stay hidden. Devices are
also hidden. Shell commands such as ls still show the whole directory.

<!-- KALCHEMY[F12] Editor -->

## Editor walkthrough

1. Open Editor and name the file `note`. Write a few lines.
2. Use arrows, Home/End or PgUp/PgDn. Enter splits the line.
   Backspace and Delete can join adjacent lines.
3. Press **Ctrl-S** to write, then **Ctrl-Q** to leave.
   An asterisk marks changes. Press Ctrl-Q twice to discard them.
4. Open Shell and run `cat note`, then `edit note` to reopen it.

`edit` also works without an argument. Files are created on save.
The editor supports plain ASCII text, up to 32 KiB, 1000 rows and
200 characters per row. A final newline is represented by an empty row.
Saving preserves the absence of a final newline. File name components
are limited to 14 characters. Saving truncates the previous file, so a
failed disk write can leave it incomplete.

<!-- KALCHEMY[F7] Logs and scheduling -->
<!-- KALCHEMY[F11] Task Manager -->

## Kernel demos

On one CPU, run these from Shell or Programs.

```text
hellotest
procstest
tracetest
lifetest
schedtest
agingtest
dmesg
```

<!-- KALCHEMY[F14] Three priority queues -->

The scheduler runs the highest nonempty ready queue first. High covers
priorities 0-2, Medium covers 3-6 and Low covers 7-9. Processes in the
same queue take turns in FIFO order, one timer slice per turn. Task
Manager and ps show the current queue. Changing priority across a boundary
moves a waiting process to the tail of its new queue.

- schedtest starts low, medium and high children. On one CPU the expected
  finish order is 1, 5, 9. It also checks that priorities 3 and 6 take turns.
- agingtest keeps a priority-2 parent busy for 75 ticks. Its priority-3
  child should join High around tick 51. Each 51 ticks spent runnable
  lowers the priority number by one, down to zero. After running, the
  process returns to its base priority.
- On multiple CPUs, `schedtest` checks that all three children finish and
  `agingtest` reports the observed delay without asserting a wait time.

<!-- KALCHEMY[F15] Process memory allocation -->

Run `procstest` to measure heap growth. The allocator now grows in 4 KiB
pages. Previously its minimum was 4096 headers, or 64 KiB. Free blocks
merge with their neighbours. Allocating from the low end leaves spare
space next to future pages. Whole free pages at the top of the heap
go back to the kernel. Gaps below live allocations stay available for
reuse. The test keeps one small allocation live while releasing a larger
one, then checks that the heap returns to its starting size.

The kernel zeroes new user pages and page tables in a single pass.
Other kernel allocations keep the original debug fill pattern.

Logging starts disabled. Try the following in Shell.

```text
klog 1
trace 32 grep hello README
klog 0
dmesg
exit
```

`klog` adds flag values 1 for lifecycle, 2 for scheduler dispatch
and 4 for sleep, wake and yield. Zero stops collection.
`trace` sets a per-process mask inherited by children. Here 32 selects
syscall 5, `read`. The ring keeps 128 timestamped records. Ctrl-P in
the shell records a process snapshot. The Log tab filters with **f**.

For a live chart, use the default three CPUs. Run `agingtest &` in Shell,
type `exit`, then open Task Manager. Select the running child or parent
with Up/Down. **+** raises priority by lowering the number, **-** does the
reverse and **k** requests termination. The shell equivalents are
`ps`, `nice PID PRIORITY` and `kill PID`.

The Gantt tab shows the ten most active PIDs over 60 ticks. Each column
is one tick, newest at right. Each block shade maps to a CPU. A timer
sample records the running PID or the last brief dispatch if the CPU
is idle. A blank cell means no sample for that PID. CPU ticks count only
interrupts while running. Switches count dispatches. Memory is virtual size.

<!-- KALCHEMY[F8] Console and syscall reference -->

## Source guide

| Syscall | Number | Purpose |
| --- | --- | --- |
| `hello()` | 23 | Return 42 |
| `getprocs()` | 24 | Count occupied process slots |
| `getprocinfo(buf, n)` | 25 | Copy up to 64 process records |
| `trace(mask)` | 26 | Select calls for the event log |
| `setpriority(pid, prio)` | 27 | Set base priority from 0 to 9 |
| `klog(flags)` | 28 | Change log groups and return the previous flags |
| `consmode(flags)` | 29 | Raw input is 1, nonblocking is 2, cooked is 0 |
| `dmesg(buf, n)` | 30 | Read the newest n events, up to 128 |
| `meminfo(buf)` | 31 | Read free and total physical pages and online CPUs |
| `getsched(buf, n)` | 32 | Read the newest n timer samples, up to 1024 |

The two rings return records in chronological order. Layouts are in
`kernel/procinfo.h`. See `kernel/proc.c` for aging, `kernel/trap.c` for
sampling, `kernel/printk.c` for logging and `kernel/console.c` for input.
Exiting the console owner restores cooked mode even after a kill.
`user/tui.c` decodes ANSI keys and sends only changed cells in one write.
The dashboard uses the alternate screen to keep redraws out of scrollback.
Opening Shell restores the normal terminal buffer.
The interface lives in `user/alchemy.c`, `user/taskman.c` and `user/edit.c`.

```sh
git grep -n KALCHEMY -- kernel user Makefile mkfs
```

## Host tests and debugging

Close interactive QEMU first. In Ubuntu or WSL run the commands below.
From Windows use `python` instead of `python3`. The test script forwards
to Ubuntu, waits for the dashboard and opens Shell automatically.

```sh
python3 test-xv6.py -q usertests
python3 test-xv6.py usertests
python3 test-xv6.py crash
```

The crash suite deliberately stops QEMU and checks recovery via `dmesg`.
Use `python3 test-xv6.py log` for the journal test alone.

For debugging, run `make qemu-gdb` in one terminal and `gdb-multiarch`
in another. Useful commands include `b scheduler`, `b sys_getprocinfo`,
`c`, `bt` and `p p->priority`.
