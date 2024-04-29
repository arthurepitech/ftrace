# Toolchain for v86's WebAssembly core: Rust, clang for wasm32, Node for its code generators.
FROM rust:1.100.1-bookworm@sha256:49b7b30d7c9511319995d1d5f6ad7a1859588064d6d8cb67dac487c548d71d86
# The base image is pinned by digest; Debian stable only ships fixes on top of it.
# hadolint ignore=DL3008
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends clang lld nodejs binaryen python3 git \
 && apt-get clean && rm -rf /var/lib/apt/lists/* \
 && rustup target add wasm32-unknown-unknown
