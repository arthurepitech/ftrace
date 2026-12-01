# 3. The bonus builds from bonus/, by swapping a few files at link time

## Context

The subject lists bonuses, "32-bit (x86) compatibility" among them, and asks for every bonus
file, with its own Makefile, in a `bonus/` directory. The mandatory program is then ftrace for
x86-64 programs; the bonus build also traces 32-bit ones. Both must share everything else.

## Decision

The two builds differ only by which files implement the process conventions, chosen by their
Makefiles; no `#ifdef` selects a feature.

| Interface | `src/` (the program) | `bonus/src/` (the bonus build) |
|---|---|---|
| `include/arch.h`, `include/syscall_table.h`: the process conventions | `abi.c`: x86-64 only | `abi.c`: i386 too (its table, arguments, `int $0x80` and `sysenter`) |
| Registers of the build itself | `regs_x86_64.c` | `regs_x86_64.c` from `src/`, or `regs_i386.c` when ftrace is built for i386 |

`sources.mk` lists the shared files, the classifier of calls, returns and jumps included;
`Makefile` adds the program's, `bonus/Makefile` the bonus ones. The system call table is
generated in two files, x86-64 in `src/`, i386 in `bonus/src/`. The ELF reader reads both
classes in either build: reading an ELF file is the program's job, whatever its class.

## Consequences

- `tests/` holds the program's tests and those that hold for both builds; `bonus/tests/` the
  others. The 32-bit trace check runs on the bonus build only.
- The web demo runs the bonus build: its emulated PC is 32-bit. Its call tree is drawn by the
  page from the trace; ftrace prints none (a call graph is another bonus).
