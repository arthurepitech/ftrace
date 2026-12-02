#!/bin/sh
# Builds the i386 guest of the demo, in the image of builder.Dockerfile:
#   /out/bzImage      Linux 6.1 (kernel.config added to tinyconfig)
#   /out/initrd.img   busybox, the tool and the samples (musl)
# /tool holds the tool's src/, include/ and Makefile; /guest this directory.
set -eu
jobs=$(nproc)
work=/tmp/build
mkdir -p "$work" /out
cd "$work"

# One source of sources.txt, checked against its SHA-256 sum. A source server
# can be slow to answer: retry rather than fail the whole build.
fetch() {
    # shellcheck disable=SC2046
    set -- $(grep "^$1 " /guest/sources.txt)
    curl -fsSL --connect-timeout 30 --retry 4 --retry-delay 10 --retry-all-errors -o "$1" "$3"
    echo "$2  $1" | sha256sum -c - > /dev/null
}

fetch linux-6.1.193.tar.xz
fetch musl-1.2.5.tar.gz
fetch busybox-1.36.1.tar.bz2

tar -xf linux-6.1.193.tar.xz && cd linux-6.1.193
make -s ARCH=i386 CROSS_COMPILE=i686-linux-gnu- tinyconfig
./scripts/kconfig/merge_config.sh -m .config /guest/kernel.config > /dev/null
make -s ARCH=i386 CROSS_COMPILE=i686-linux-gnu- olddefconfig
make -s ARCH=i386 CROSS_COMPILE=i686-linux-gnu- -j"$jobs" bzImage
cp arch/x86/boot/bzImage /out/bzImage
cd "$work"

tar -xzf musl-1.2.5.tar.gz && cd musl-1.2.5
./configure --target=i686-linux-gnu CC=i686-linux-gnu-gcc CROSS_COMPILE=i686-linux-gnu- \
    --prefix=/opt/musl32 --syslibdir=/lib > /dev/null
make -s -j"$jobs" > /dev/null 2>&1 && make -s install > /dev/null
cd "$work"
# The kernel's own headers, from the tree built above, for musl's programs.
make -s -C linux-6.1.193 ARCH=i386 INSTALL_HDR_PATH=/opt/musl32 headers_install
export REALGCC=i686-linux-gnu-gcc
cc=/opt/musl32/bin/musl-gcc

tar -xjf busybox-1.36.1.tar.bz2 && cd busybox-1.36.1
make -s defconfig > /dev/null
sed -i 's/^CONFIG_TC=y/# CONFIG_TC is not set/; s/^# CONFIG_STATIC is not set/CONFIG_STATIC=y/' .config
make -s CC="$cc" HOSTCC=gcc STRIP=i686-linux-gnu-strip -j"$jobs" busybox > /dev/null 2>&1
cd "$work"

root=$work/root
mkdir -p "$root/bin" "$root/usr/bin" "$root/root" "$root/proc" "$root/dev" "$root/tmp" "$root/lib"
cp busybox-1.36.1/busybox "$root/bin/busybox"
for applet in $(cd "$root/bin" && ./busybox --list); do
    [ "$applet" = busybox ] || ln -sf busybox "$root/bin/$applet"
done
cp /opt/musl32/lib/libc.so "$root/lib/ld-musl-i386.so.1"
cp /guest/init "$root/init" && chmod 755 "$root/init"

# The bonus build: the PC of the page is 32-bit, and 32-bit programs are a
# bonus of the subject (it names the flags too).
mkdir tool && cp -r /tool/src /tool/include /tool/Makefile /tool/sources.mk /tool/bonus tool/
tool=$(sed -n 's/^NAME[[:space:]]*=[[:space:]]*//p' tool/Makefile)
make -s -C tool/bonus CC="$cc" CFLAGS="-std=c11 -Os -static" "$tool"
i686-linux-gnu-strip -o "$root/root/$tool" "tool/bonus/$tool"
sh /guest/samples/build.sh "$cc" /guest/samples "$root/root"
(cd "$root" && find . | LC_ALL=C sort | cpio -o -H newc --reproducible 2>/dev/null) | gzip -9n > /out/initrd.img
ls -l /out
