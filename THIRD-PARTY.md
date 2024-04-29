# Third-party software

The web demo ships code written by others. This list is generated from the bundle and
`web/package-lock.json` by `web/scripts/third-party.ts`: the build fails when a component,
a licence or an upstream changes, and `npm run third-party` in `web/` rewrites it. The exact
versions of the npm packages are in `web/package-lock.json` and, with the licence texts, on
the site's "Third-party software" page (`web/third-party.html`).

## Components not from npm

| Component | Version | Licence | Upstream | On the page |
| --- | --- | --- | --- | --- |
| Linux | 6.1.193 | GPL-2.0-only WITH Linux-syscall-note | https://kernel.org | The kernel of the emulated PC (guest/bzImage), built from tinyconfig and guest/kernel.config |
| BusyBox | 1.36.1 | GPL-2.0-only | https://busybox.net | The shell and the commands of the emulated PC, in guest/initrd.img (defconfig without tc, static) |
| musl libc | 1.2.5 | MIT | https://musl.libc.org | The C library of every program in guest/initrd.img, ftrace and the samples included |
| v86 WebAssembly core | 9457e7a | BSD-2-Clause | https://github.com/copy/v86 | The x86 PC emulator compiled to WebAssembly (guest/v86.wasm), with guest/v86-trap-flag.patch for single-stepping |
| Berkeley SoftFloat | Release 3e | BSD-3-Clause | https://github.com/ucb-bar/berkeley-softfloat-3 | Floating-point arithmetic, compiled into v86's WebAssembly |
| Zstandard decompressor | 1.4.5 | BSD-3-Clause | https://github.com/facebook/zstd | zstd's decompressor, compiled into v86's WebAssembly |
| SeaBIOS | 1.16.2 | LGPL-3.0-only | https://www.seabios.org | The BIOS (guest/seabios.bin) and VGA BIOS (guest/vgabios.bin) of the emulated PC, as v86 builds them from SeaBIOS with its bios/seabios.config |
| QEMU floppy controller | in v86 | MIT | https://github.com/copy/v86 | The floppy controller of v86's JavaScript (the npm package v86), ported from QEMU |

## npm packages bundled into the page

| Component | Licence | Upstream | On the page |
| --- | --- | --- | --- |
| @fontsource-variable/inter | OFL-1.1 | https://github.com/fontsource/font-files | Font files and their CSS |
| @fontsource/jetbrains-mono | OFL-1.1 | https://github.com/fontsource/font-files | Font files and their CSS |
| rolldown | MIT | https://github.com/rolldown/rolldown | Code bundled into the page's JavaScript |
| v86 | BSD-2-Clause | https://github.com/copy/v86 | Code bundled into the page's JavaScript |
| vite | MIT | https://github.com/vitejs/vite | Code bundled into the page's JavaScript |

## Corresponding sources

The GPL and LGPL parts the page ships come with their sources. On every push to main, CI
publishes a release of the commit, `site-<commit>` in https://github.com/arthurepitech/ftrace/releases,
holding these archives, each checked against its SHA-256 sum, and `guest-build.tar.gz`:
`web/guest`, the scripts that build the guest from them, the kernel configuration and the
patch of v86. They are listed in `web/guest/sources.txt`.

| Archive | SHA-256 | Upstream |
| --- | --- | --- |
| linux-6.1.193.tar.xz | e47276bbbc8aa191c5421ff2f6e0da87e25073042bc242e4afb1e53ab4ddcd80 | https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.1.193.tar.xz |
| musl-1.2.5.tar.gz | a9a118bbe84d8764da0ea0d28b3ab3fae8477fc7e4085d90102b8596fc7c75e4 | https://musl.libc.org/releases/musl-1.2.5.tar.gz |
| busybox-1.36.1.tar.bz2 | b8cc24c9574d809e7279c3be349795c5d5ceb6fdf19ca709f80cde50e47de314 | https://busybox.net/downloads/busybox-1.36.1.tar.bz2 |
| v86-9457e7a2f6890f3133bb6ac0f749e588f63c4c36.tar.gz | 20ac9c6f45466180b392dbe05ebfe4b676584cf04a8633f2f1d150fc4178a8e0 | https://github.com/copy/v86/archive/9457e7a2f6890f3133bb6ac0f749e588f63c4c36.tar.gz |
| seabios-1.16.2.tar.gz | efa8d529442ad168056f94ac6666b1b3543c62ff7af6d9e020561f4d0e32f959 | https://www.seabios.org/downloads/seabios-1.16.2.tar.gz |
