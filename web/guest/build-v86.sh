#!/bin/sh
# Builds /out/v86.wasm, v86 with v86-trap-flag.patch (single-stepping, which
# ptrace needs), in the image of v86.Dockerfile. The JavaScript half of v86 is
# the npm package of the same commit (web/package.json).
set -eu
commit=9457e7a2f6890f3133bb6ac0f749e588f63c4c36
git clone --quiet --filter=blob:none https://github.com/copy/v86.git /tmp/v86
cd /tmp/v86
git checkout --quiet "$commit"
git apply /guest/v86-trap-flag.patch
make -s build/softfloat.o build/zstddeclib.o > /dev/null 2>&1
make -s src/rust/gen/jit.rs src/rust/gen/jit0f.rs src/rust/gen/interpreter.rs \
    src/rust/gen/interpreter0f.rs src/rust/gen/analyzer.rs src/rust/gen/analyzer0f.rs > /dev/null
make build/v86.wasm WASM_OPT=true > /tmp/v86.log 2>&1 || { tail -30 /tmp/v86.log; exit 1; }
mkdir -p /out
cp build/v86.wasm bios/seabios.bin bios/vgabios.bin /out/
ls -l /out
