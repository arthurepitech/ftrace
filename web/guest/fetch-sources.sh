#!/bin/sh
# fetch-sources.sh DIR: the corresponding sources of what the page ships, for
# the release of a commit. Every file of sources.txt, checked against its
# SHA-256 sum, then this folder (the build scripts, the kernel configuration,
# the patch of v86, the samples) as guest-build.tar.gz.
set -eu
out=$1
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$out"
grep -v '^#' "$here/sources.txt" | while read -r file sum url; do
    curl -fsSL --connect-timeout 30 --retry 4 --retry-delay 10 --retry-all-errors -o "$out/$file" "$url"
    echo "$sum  $out/$file" | sha256sum -c -
done
tar -czf "$out/guest-build.tar.gz" -C "$here/.." --exclude guest/samples/bin guest
