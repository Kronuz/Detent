#!/bin/sh
# Builds the dependent crate against the CMake build directory ($DETENT_BUILD_DIR) and starts its binary
# with no library-path variable and no RUSTFLAGS: the binary finds libdetent_reader by its own rpath.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
build=$(cd "${DETENT_BUILD_DIR:?set DETENT_BUILD_DIR to the CMake build directory}" && pwd)
target=$build/bindings/rust/dependent
unset DYLD_LIBRARY_PATH DYLD_FALLBACK_LIBRARY_PATH LD_LIBRARY_PATH RUSTFLAGS CARGO_ENCODED_RUSTFLAGS
export DETENT_BUILD_DIR=$build CARGO_TARGET_DIR=$target
cargo build --manifest-path "$here/Cargo.toml"
rm -rf "$target/store"
"$target/debug/detent-dependent" "$target/store"
