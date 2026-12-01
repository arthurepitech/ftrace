# Cross toolchain for the i386 guest: Linux, musl, busybox, strace 6.1, the tools and samples.
FROM debian:bookworm-20251117@sha256:3d957cd5e0693cf44cbb65aa43033fb701443df6b0afa4dcc9293c9bb7a258f9
# The base image is pinned by digest; Debian stable only ships fixes on top of it.
# hadolint ignore=DL3008
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends \
    build-essential gcc-i686-linux-gnu libc6-dev-i386-cross linux-libc-dev-i386-cross \
    flex bison bc libelf-dev libssl-dev cpio xz-utils bzip2 python3 perl rsync curl ca-certificates \
 && apt-get clean && rm -rf /var/lib/apt/lists/*
