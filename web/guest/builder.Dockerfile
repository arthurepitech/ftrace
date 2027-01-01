# Cross toolchain for the i386 guest: Linux, musl, busybox, strace 6.1, the tools and samples.
FROM debian:bookworm-20261218@sha256:b67460dbc208490b4a9bc304fbf64bdbba683ac535343686e2fe5639eeffd9e6
# The base image is pinned by digest; Debian stable only ships fixes on top of it.
# hadolint ignore=DL3008
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends \
    build-essential gcc-i686-linux-gnu libc6-dev-i386-cross linux-libc-dev-i386-cross \
    flex bison bc libelf-dev libssl-dev cpio xz-utils bzip2 python3 perl rsync curl ca-certificates \
 && apt-get clean && rm -rf /var/lib/apt/lists/*
