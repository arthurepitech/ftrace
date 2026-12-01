# Cross toolchain for the i386 guest: Linux, musl, busybox, strace 6.1, the tools and samples.
FROM debian:bookworm-20261123@sha256:1d04200c2ece1d4d75a2a6f8e11ebce7d86a2ae28b34bb2c9cbb3ee9f4953e75
# The base image is pinned by digest; Debian stable only ships fixes on top of it.
# hadolint ignore=DL3008
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends \
    build-essential gcc-i686-linux-gnu libc6-dev-i386-cross linux-libc-dev-i386-cross \
    flex bison bc libelf-dev libssl-dev cpio xz-utils bzip2 python3 perl rsync curl ca-certificates \
 && apt-get clean && rm -rf /var/lib/apt/lists/*
