# 2. The web demo runs Linux in v86, with a trap flag patch

## Context

The demo must run the real tool, client side, under the site's Content Security Policy
(`script-src 'self' 'wasm-unsafe-eval'`, no other origin). ptrace needs a real Linux kernel,
and ftrace single-steps the traced program: the emulated processor must honour the trap
flag. Measured on 2024-04-29, headless browsers on an Apple Silicon Mac under heavy load:

| | v86 + Linux 6.1 i386 (this demo) | QEMU compiled to Wasm, x86-64 (what container2wasm uses) |
|---|---|---|
| Download | 3.2 MB compressed, 4.6 MB without compression (v86 0.5 MB, Linux 1.2 MB, guest 1.3 MB) | 87 to 97 MB compressed (prebuilt Alpine demo) |
| Page load to a shell | 1.2 s (WebKit), 2.4 s (Chromium), 4.7 s (Firefox) | 86 to 95 s (Chromium) |
| Single steps per second | 4,600 (Chromium, WebKit), 570 (Firefox, first run) | 306 to 769 (Chromium) |
| `ftrace` of a hello world | 0.2 s (Chromium, WebKit), 0.4 s (Firefox) | not measured |
| Memory | 109 MB of Wasm memory | 580 MB renderer, 745 MB in all |
| Headers | none beyond the current policy | COOP and COEP (SharedArrayBuffer for threads) |

container2wasm itself could not be built on this machine (its Docker disk was full, then two
network failures); the QEMU figures come from the prebuilt QEMU Wasm demo, the same engine.
Bochs (container2wasm's WASI path) is an interpreter and was not measured.

## Decision

The demo runs v86 0.5.476 (commit 9457e7a) with Linux 6.1 for i386, busybox, and the i386
build of the tool, built with musl. Two changes make it work:

- v86 cleared the trap flag ("Not supported: trap flag"). `web/guest/v86-trap-flag.patch` keeps
  it: an instruction that starts with TF set runs alone in the interpreter, then the debug
  exception is raised with DR6.BS set, unless the instruction raised an exception or an
  interrupt itself. Without it, `PTRACE_SINGLESTEP` let the program run freely.
- v86 creates a Blob worker to pace its main loop, which the policy refuses. The page provides
  the same timer on the main thread (`web/src/core/v86-timer.ts`).

## Consequences

- No change to the Content Security Policy, and no extra header.
- The page runs the bonus build compiled for i386 (docs/adr/0003-bonus-build.md), not the
  x86-64 binary: 32-bit programs are a bonus of the subject. The page says so.
- Everything in the guest is built from pinned, checksummed sources (`web/guest/sources.txt`)
  with musl: Linux, its headers for musl's programs, BusyBox. The guest holds no
  other C library, so its GPL and LGPL parts have their corresponding sources in one release.
- The v86 build is reproducible: its commit is pinned and the patch is applied in CI.
- The guest kernel is `tinyconfig` plus `web/guest/kernel.config`. Two choices there matter:
  two serial lines, so that the programs' output and the trace (their error output) reach the
  page apart and never cut each other's lines; and `CONFIG_COMPAT_32BIT_TIME`, since musl on
  i386 makes the 32-bit time calls (`nanosleep`, `ppoll`, futex timeouts) when the values fit,
  and without it they fail with ENOSYS.
- The guest needs 96 MB of memory: v86 loads the initrd above the first 64 MB.
