//! A binary in a crate that depends on detent-rust: it writes a generation with the test writer, opens
//! a Reader over it and checks what it reads. run.sh builds and starts it with no library-path
//! variable, so it starts only if the binary itself carries the path to libdetent_reader.
use std::ffi::{c_char, c_int, c_void, CString};
use std::os::unix::ffi::OsStrExt;
use std::path::PathBuf;
use std::process::ExitCode;

#[link(name = "detent_testing")]
extern "C" {
    fn detent_testing_open(store: *const c_char) -> *mut c_void;
    fn detent_testing_publish(writer: *mut c_void, json: *const c_char, length: usize, revision: *mut u64) -> c_int;
    fn detent_testing_close(writer: *mut c_void);
}

const KNOBS: &str = r#"{"schema_version":1,"knobs":{"t:rev":{"default":7}}}"#;

fn main() -> ExitCode {
    for name in ["DYLD_LIBRARY_PATH", "DYLD_FALLBACK_LIBRARY_PATH", "LD_LIBRARY_PATH"] {
        if std::env::var_os(name).is_some() {
            eprintln!("dependent: {name} is set; the run must not depend on it");
            return ExitCode::FAILURE;
        }
    }
    let store = PathBuf::from(std::env::args_os().nth(1).expect("usage: dependent STORE"));
    let path = CString::new(store.as_os_str().as_bytes()).unwrap();
    let writer = unsafe { detent_testing_open(path.as_ptr()) };
    assert!(!writer.is_null(), "the test writer opens {}", store.display());
    let mut revision = 0u64;
    let status = unsafe { detent_testing_publish(writer, KNOBS.as_ptr() as *const c_char, KNOBS.len(), &mut revision) };
    assert_eq!(status, 0, "the test writer publishes");
    let uid = unsafe { getuid() };
    let reader = detent::Reader::open(&store, uid, &[], 0).expect("the reader opens the written store");
    let value = reader.get("t:rev", -1, None, None);
    let at = reader.revision("t");
    unsafe { detent_testing_close(writer) };
    println!("dependent: t:rev = {value}, revision {at:?}");
    if value == 7 && at == Some(1) && revision == 1 {
        ExitCode::SUCCESS
    } else {
        ExitCode::FAILURE
    }
}

extern "C" {
    fn getuid() -> u32;
}
