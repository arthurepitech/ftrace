#!/bin/sh
# build.sh CC SOURCES DESTINATION: the samples, without optimization so that every
# function stays a real call. libcalls uses the shared C library; putstr_stripped has
# no symbol table.
set -eu
cc=$1 sources=$2 destination=$3
for source in "$sources"/*.c; do
    name=$(basename "$source" .c)
    [ "$name" = libcalls ] && continue
    $cc -O0 -fno-stack-protector -fno-pie -no-pie -static -o "$destination/$name" "$source"
done
$cc -O0 -fno-stack-protector -o "$destination/libcalls" "$sources/libcalls.c"
i686-linux-gnu-strip -o "$destination/putstr_stripped" "$destination/putstr"
cp "$sources"/*.c "$destination/"
