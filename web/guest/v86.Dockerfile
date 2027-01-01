# Toolchain for v86's WebAssembly core: Rust, clang for wasm32, Node for its code generators.
FROM rust:1.100.1-bookworm@sha256:ee8a3230f0354f37138a93947f3e75893448215e160623e125340aa2da114b1d
# The base image is pinned by digest; Debian stable only ships fixes on top of it.
# hadolint ignore=DL3008
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends clang lld nodejs binaryen python3 git \
 && apt-get clean && rm -rf /var/lib/apt/lists/* \
 && rustup target add wasm32-unknown-unknown
