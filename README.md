# ftrace

A function call tracer in C11, for Linux on x86-64 (and i386, as a bonus). It runs a program and prints
each function it enters and leaves, its own and those of the shared libraries, with the
system calls and the signals in between, nested as they happen. The same code also runs in
the browser, on a Linux kernel inside an emulated PC:
**[ftrace.adsdevelopment.site](https://ftrace.adsdevelopment.site)**.

## What it does

```
$ ./ftrace ./putstr_static >&-
...
Entering function main at 0x401671
Entering function my_putstr at 0x40163b
Entering function my_putchar at 0x401615
Entering function write at 0x430720
Syscall write (0x1, 0x7fffffffeb7c, 0x1) = 0x1
Leaving function write
Leaving function my_putchar
...
Leaving function my_putstr
Leaving function main
...
+++ exited with 0 +++
```

The addresses are those `nm` lists for the program.

- **Functions**: every `call` and `ret`, named from the ELF symbol tables of the program and of
  every library mapped in the process (`.symtab`, else `.dynsym`, and the vDSO). A call through
  the PLT is followed to the library function and named after what the program asked for.
  Without a symbol: `func_0x401136@a.out` (link-time address and file), as the subject asks.
- **System calls**: `Syscall write (0x1, 0x7fffffffeb7c, 0x1) = 0x1`, `?` when the call never
  returns.
- **Signals**: `Received signal SIGUSR1`; a signal handler is entered like a function.
- The trace goes to the error output, so `>&-` hides only the program's own output.

## Build and run

Requirements: a C11 compiler and `make`, on Linux x86-64.

```bash
make                # ftrace: the subject's program, for x86-64 programs
make -C bonus       # bonus/ftrace: 32-bit programs too
./ftrace /bin/true
```

Tracing 32-bit programs is a bonus of the subject: it is in `bonus/`, with its own Makefile,
which builds `bonus/ftrace`. The bonus build also builds for i386
(`make -C bonus CC="gcc -m32"`), as on the web page.

## The subject's rules

The Epitech subject (B-PSU-400 ftrace, edition 3) allows the libraries libc, libelf and libm.
Errors end with exit status 84. The public copy in
[Studio-17/Epitech-Subjects](https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-4/B-PSU-402/Ftrace/Ftrace/ftrace.pdf)
is edition 2.0, with the same rules.

`make subject` checks both delivered binaries, `ftrace` and `bonus/ftrace`
(`ci/check_subject.py`): `all` must build each, `clean` keep it, `fclean` remove it, `re` rebuild it; `readelf -d` must list only libraries
of `subject/allowed-libraries.txt` (libc alone: the ELF files are read by ftrace's own
reader, without libelf), and every function `nm -u` lists must come from one of them.
CI writes the result to `functions.json`; the site embeds it and shows it for that
commit only.

There is no standard ftrace to compare with: the subject sets the format, and the tests check
every name and address against `nm`. 32-bit programs, one of the bonuses, are in `bonus/`. The
call tree of the web page is drawn by the page from the trace: ftrace prints none, since a call
graph is another bonus.

## Architecture

```
src/  ftrace          the loop: single-step, note calls, returns, jumps and system calls
      calls, frames   entered functions, PLT stubs followed to the library function
      modules         files mapped in the process (/proc/PID/maps), read once each
      symbols         functions and PLT stubs of one ELF file
      elf_*           bounds checked ELF reader, from the nm-objdump project
      report          the lines ftrace prints
      syscall_table   generated from Linux 6.1: names and argument counts (tools/)
      arch, regs_*    registers, and the kind of instruction about to run
      abi             the program's side of the process conventions: x86-64
bonus/src/            the bonus side: i386 (abi, regs_i386, its system call table)
web/  the browser demo (see web/README.md)
```

The two builds share every other file (`sources.mk`) and differ only by which files implement
the process conventions: see [docs/adr/0003-bonus-build.md](docs/adr/0003-bonus-build.md).

How calls and returns are followed: [docs/adr/0001-calls-seen-one-instruction-at-a-time.md](docs/adr/0001-calls-seen-one-instruction-at-a-time.md).

## Tests

```bash
make tests_run          # all of them, both builds, then the subject check
make unit                # Criterion unit tests, with 2,000 damaged ELF files
make golden              # 5 golden cases (a trace, the command line), 9 traces checked against nm
make sanitized           # unit tests and traces again, under AddressSanitizer and UBSan
make -C bonus tests_run  # the same for the bonus build, with a 32-bit trace too
make coverage            # lines and branches run by the suites of both builds, 80% at least
make subject             # the subject's rules, checked on both binaries
```

- **Trace checks** (`tests/check_traces.py`): static, position independent and stripped
  programs, and a 32-bit one for the bonus build; recursion, a call through a pointer, printf through the PLT into libc, a signal
  handler, longjmp. Every trace must nest, give each function of the program the address `nm`
  lists, and hold the expected calls in order.
- **Golden cases** (`tests/golden/`): a program without libc, whose trace is the same on every
  x86-64 Linux, and the command line: `--help`, no command, a missing program, a bad option
  (exit status 84).
- **Coverage** of the suites of both builds together: 93% of the lines,
  82% of the branches; the CI fails under 80% of either.

## Third-party software

The web demo ships software by others: the emulated PC (v86, SeaBIOS), Linux, BusyBox, musl,
fonts and some JavaScript. [THIRD-PARTY.md](THIRD-PARTY.md), generated by the build, lists them
with their licences; the site's "Third-party software" page adds the licence texts. The GPL and
LGPL parts have their corresponding sources in the release of each published commit: CI
downloads every archive of `web/guest/sources.txt`, checks its SHA-256 sum, and publishes it
with the scripts that build the guest.

## Deployment

Each push to `main` that passes every check publishes the web demo as a signed image holding
only its files (`web/site.Dockerfile`), with a build provenance attestation. The server installs
it after checking that the signature comes from this repository's workflow on `main`.

## About

Epitech project (Unix system programming module, 2024), written alone: the tool, its bonus build, the tests
against nm, and the web demo.
