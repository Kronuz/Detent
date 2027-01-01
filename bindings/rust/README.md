# detent-rust

The Rust binding over `libdetent_reader`'s C ABI: `detent::Reader` opens an agent's store and reads
its generation in memory. The crate compiles no C++; it links the shared library the CMake build
produces (`cmake -B build -DDETENT_BUILD_RUST=ON && cmake --build build`). `DETENT_BUILD_DIR` names
the build directory when it is not `<repo-root>/build`. The API is in
[Rust API](../../site/src/content/docs/reference/bindings/rust.md).

## A crate that depends on detent-rust

Cargo applies a build script's link arguments to that crate's own targets only, so a binary in a
dependent crate gets the link path to `libdetent_reader` (`-L`) but no run-time search path: started
as is, it fails at launch with `Library not loaded: @rpath/libdetent_reader.1.dylib` (macOS) or
`error while loading shared libraries: libdetent_reader.so.1` (Linux).

`Cargo.toml` declares `links = "detent_reader"`, so cargo hands the library directory to the build
script of every crate that depends on it directly, as `DEP_DETENT_READER_LIBDIR`. The dependent's `build.rs`
turns it into an rpath:

```rust
fn main() {
    if let Some(dir) = std::env::var_os("DEP_DETENT_READER_LIBDIR") {
        println!("cargo:rustc-link-arg=-Wl,-rpath,{}", dir.to_string_lossy());
    }
}
```

The binary then loads the library from the build directory with no `DYLD_LIBRARY_PATH`,
`LD_LIBRARY_PATH` or `RUSTFLAGS`. A crate that also links the test writer (`libdetent_testing`, in
tests only) does the same with `DEP_DETENT_READER_TESTING_LIBDIR`. The installed library keeps its
install name (`@rpath/libdetent_reader.1.dylib`) and soname (`libdetent_reader.so.1`); a packaged
application finds it through its own rpath as for any shared library.

`fixtures/dependent/` is such a crate. `fixtures/dependent/run.sh` builds it and starts its binary
with the library-path variables and `RUSTFLAGS` unset; it is the CTest `detent_rust_test_dependent`.
