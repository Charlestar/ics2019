# ICS2019 Programming Assignment (x86)

Nanjing University **Introduction to Computer Systems (ICS2019)** Programming Assignment implementation targeting the **x86 (`ISA=x86`)** architecture.

Course guide: <http://nju-ics.gitbooks.io/ics2019-programming-assignment/content/>

## Implemented Scope

On `master`, **PA0 through PA4** are implemented for `x86` (an experimental PA5 fixed-point PAL optimization lives separately on the `pa5` branch; `mips32` and `riscv32` directories remain untouched upstream skeletons):

| Stage | Subprojects | Implemented Functionality |
| --- | --- | --- |
| **PA1** | `nemu/` | Simple Debugger (SDB): `si`, `info r`/`info w`, `x`, recursive-descent expression evaluator (`p`) with decimal/hex literals, register lookup, dereference, unary negation, arithmetic & logical operators, watchpoints (`w`/`d`), and VM snapshot `save`/`load`. |
| **PA2** | `nemu/`, `nexus-am/` | x86 ISA decoding & execution (arithmetic, logic, shifts/rotates, control flow, data movement, I/O ports, EFLAGS/condition codes), DiffTest (`attach`/`detach`), SDL2 VGA/keyboard/timer/serial devices, AM IOE drivers (`nemu-timer`, `nemu-input`, `nemu-video`), and freestanding `klib` (`stdio`, `string`). |
| **PA3** | `nemu/`, `nexus-am/`, `nanos-lite/`, `navy-apps/` | x86 interrupt/exception mechanism (`lidt`, `int`/`int3`, `iret`, `raise_intr`), AM CTE (`cte.c`, `trap.S`), Nanos-lite syscall dispatch (`exit`, `yield`, `open`, `read`, `write`, `close`, `lseek`, `brk`, `execve`), simple file system (`fs.c`), device files (`/dev/events`, `/dev/fb`, `/dev/fbsync`, `/proc/dispinfo`, `/dev/tty`), ELF loader, and `libos` syscall wrappers (`navy-apps/libs/libos/src/nanos.c`). |
| **PA4** | `nemu/`, `nexus-am/`, `nanos-lite/`, `navy-apps/` | 32-bit two-level x86 paging (`CR0`/`CR3`, `mov_r2cr`/`mov_cr2r`, `page_translate` with cross-page access), AM VME (`_vme_init`, `_protect`, `_map`, `_ucontext`, CR3 address-space switching), paged ELF loading & `mm_brk`, hardware timer interrupts (`isa_query_intr`), preemptive scheduling, and `F1`–`F3` foreground process switching (`proc.c` boots `/bin/hello` plus three `/bin/pal` processes). |

## Repository Layout

- `nemu/` — x86 full-system emulator, RTL backend, MMU, devices, DiffTest hooks, SDB debugger, and `tools/gen-expr`
- `nexus-am/` — Abstract Machine runtime (`am/`), freestanding `klib`, CPU/AM tests (`tests/`), and bare-metal apps (`apps/`)
- `nanos-lite/` — Lightweight OS kernel (`HAS_CTE` and `HAS_VME` enabled in `include/common.h`)
- `navy-apps/` — Userland runtime (`libos`, `libndl`, `libfont`, vendored `libc`), tests, and applications (`init`, `pal`, `litenes`, `lua`, `nterm`, `nwm`, `slider`, `am-apps`; compiled with `VME = enable`)
- `oslab0-collection/` — Optional external AM game collection reference (not bundled; automatically skipped by `navy-apps/apps/am-apps/Makefile` when absent)

## Prerequisites (Linux / WSL x86_64)

Building the full x86 stack requires a Linux x86_64 environment with 32-bit multilib support and NEMU's host libraries:

```bash
sudo apt-get install build-essential gcc-multilib g++-multilib \
  libsdl2-dev libreadline-dev
```

Set the subproject environment variables (or run `bash init.sh` on a fresh NJU environment):

```bash
export NEMU_HOME="$(pwd)/nemu"
export AM_HOME="$(pwd)/nexus-am"
export NAVY_HOME="$(pwd)/navy-apps"
```

## Build & Run

> **Note:** Upstream `nemu/Makefile` invokes `nemu/Makefile.git` to create automatic course-tracking git commits on `make` / `make run`. Pass `git_commit=` if you want to build without creating tracer commits.

1. **Build NEMU (x86):**
   ```bash
   make -C nemu ISA=x86 git_commit=
   ```

2. **Run Nexus-AM CPU tests on NEMU:**
   ```bash
   make -C nexus-am/tests/cputest ARCH=x86-nemu ALL=dummy run
   # Or run the full cputest suite:
   make -C nexus-am/tests/cputest ARCH=x86-nemu run
   ```

3. **Build Navy-apps userland filesystem image:**
   ```bash
   make -C navy-apps ISA=x86 fsimg
   ```

4. **Update Nanos-lite ramdisk and boot Nanos-lite on NEMU:**
   ```bash
   make -C nanos-lite ARCH=x86-nemu update
   make -C nanos-lite ARCH=x86-nemu run
   ```
