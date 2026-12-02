# Web demo

ftrace follows real programs on Linux, on a PC emulated in the browser tab, with
explanations next to each line. Live at
[ftrace.adsdevelopment.site](https://ftrace.adsdevelopment.site).

```bash
make build   # the guest and v86 (in Docker), npm install, then vite build into dist/
make test    # typecheck, Vitest, Playwright (desktop and mobile)
npm run dev  # local server with hot reload (after make guest v86)
```

## How it runs

ptrace needs a real kernel, so the page runs one: [v86](https://github.com/copy/v86), an x86
PC compiled to WebAssembly, boots Linux 6.1 for i386 from `public/guest/`. v86 emulates a
32-bit processor, so the page runs the bonus build of the tool (32-bit programs are a bonus
of the subject), compiled for i386 with musl.
Next to it in the guest: busybox and the samples, built without optimization so that every
function stays a call (`libcalls` uses the shared C library, `putstr_stripped` has no symbols).

| File | Built by | Content |
|---|---|---|
| `guest/bzImage` | `guest/build.sh` | Linux 6.1.193, `tinyconfig` plus `guest/kernel.config` |
| `guest/initrd.img` | `guest/build.sh` | busybox 1.36.1, musl 1.2.5, the bonus build of the tool, `guest/samples/` |
| `guest/v86.wasm` | `guest/build-v86.sh` | v86 at the commit of its npm package, with `guest/v86-trap-flag.patch` |
| `guest/seabios.bin`, `vgabios.bin` | `guest/build-v86.sh` | the BIOS images of the same v86 commit |

Every download is checked against a SHA-256 sum. Two details make it work:

- **The trap flag.** v86 did not implement it: single-stepping, which ftrace relies on, ran the
  program freely. The patch runs one instruction in the interpreter when the flag is set, then
  raises the debug exception with DR6.BS set, as the processor does.
- **No Blob worker.** v86 paces its main loop with a Blob worker, which the site's Content
  Security Policy refuses. `src/core/v86-timer.ts` gives it the same timer on the main thread,
  so the policy stays as it is: `script-src 'self' 'wasm-unsafe-eval'`, nothing else.

The page talks to the guest over two serial lines (`guest/init`): commands and the programs'
output on the first, their error output, where the tracer writes, on the second. Each command
ends with a `\036` byte on both, followed by its exit status on the first. The trace and the
program's output thus never cut each other's lines, and the explanations read the trace alone.
Nothing is sent to a server.

| Folder | Content |
|---|---|
| `src/core/` | The guest (download, v86, serial protocol), the page's own commands |
| `src/explain/` | Reads ftrace's output back: nesting, callers, the call tree |
| `src/subject/` | Reads `functions.json`, the subject check recorded by CI, and decides what the page may claim |
| `src/ui/` | Guided steps, terminal, explanations, samples, subject check; DOM built with `textContent` only |
| `src/styles/` | One mobile first stylesheet: tokens, breakpoints at 600, 900 and 1100 px |
| `tests/` | `unit/` (Vitest), `e2e/` (Playwright, desktop and mobile, no horizontal scroll at 360 px, no CSP violation) |

CI writes the subject check of the run into `src/generated/functions.json` and sets
`VITE_COMMIT` for the build: the page shows the check as verified only when the recording is
of that very commit. A local build has neither, and says so. The Subject button of the header
is the block every demo site copies from nm-objdump, as it is.

`scripts/third-party.ts` fills `third-party.html` with what the build ships: npm packages read
from the bundle, with their version and licence from `package-lock.json`, and the components of
`third-party/components.json`, listed when the bundle or `public/guest` holds their files (the
emulated PC, its BIOS, Linux and the programs it boots). It checks `../THIRD-PARTY.md` against
it, row by row: the npm packages are listed there without versions, so only a new or removed
component, a licence or an upstream fails the build. `npm run third-party` rewrites the file.
The page also offers the corresponding sources of the GPL and LGPL parts: the archives of
`guest/sources.txt`, which CI publishes, checked, in the release of each commit on main
(`guest/fetch-sources.sh`). It has no script, so the plugin gives it the home page's
stylesheet links, fonts included, as the build named them.
