// Links the already-built shared libdetent_reader. This crate compiles no C++ and does not re-run CMake:
// it expects `cmake -B build -DDETENT_BUILD_RUST=ON && cmake --build build` first, the same build
// directory the rest of the project uses.
//
// Override with DETENT_BUILD_DIR when that directory is not <repo-root>/build.
//
// Cargo applies a build script's link arguments to this crate's own targets only, so a crate that
// depends on this one adds the run-time search path itself: the directories below reach its build
// script as DEP_DETENT_READER_LIBDIR (the reader) and DEP_DETENT_READER_TESTING_LIBDIR (the test
// writer, for tests only), and its build.rs emits an rpath for them (bindings/rust/README.md).
use std::path::PathBuf;

fn main() {
    let manifest_dir = PathBuf::from(std::env::var("CARGO_MANIFEST_DIR").unwrap());
    let build_dir = std::env::var("DETENT_BUILD_DIR")
        .map(PathBuf::from)
        .unwrap_or_else(|_| manifest_dir.join("../../build"));
    let build_dir = build_dir.canonicalize().unwrap_or(build_dir);
    println!("cargo:rerun-if-env-changed=DETENT_BUILD_DIR");

    // The reader is linked into the library; the test writer only into the tests, which declare it.
    for (key, dir) in [("libdir", "src/detent_reader"), ("testing_libdir", "src/detent_testing")] {
        let dir = build_dir.join(dir);
        println!("cargo:rustc-link-search=native={}", dir.display());
        println!("cargo:rustc-link-arg=-Wl,-rpath,{}", dir.display());
        println!("cargo:{key}={}", dir.display());
    }
    println!("cargo:rustc-link-lib=dylib=detent_reader");
}
