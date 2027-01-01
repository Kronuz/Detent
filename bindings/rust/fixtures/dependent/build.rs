// What a dependent of detent-rust adds (bindings/rust/README.md): cargo gives a binary no run-time
// search path from a dependency, so the library directories detent-rust publishes become its rpath.
fn main() {
    for key in ["DEP_DETENT_READER_LIBDIR", "DEP_DETENT_READER_TESTING_LIBDIR"] {
        println!("cargo:rerun-if-env-changed={key}");
        if let Some(dir) = std::env::var_os(key) {
            println!("cargo:rustc-link-arg=-Wl,-rpath,{}", dir.to_string_lossy());
        }
    }
}
