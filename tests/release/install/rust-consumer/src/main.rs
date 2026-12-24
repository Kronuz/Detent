//! consumer.c through the Rust binding: the loaded library's detent_version(), then one line per
//! probe, "KEY[ hash=H][ switch=S]\tVALUE" or "KEY...\t!STATUS".
//!   detent-consumer STORE PUBLISHER_UID KEY[,hash=H][,switch=S]...
use std::ffi::{c_char, CStr};

extern "C" {
    fn detent_version() -> *const c_char;
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    // SAFETY: detent_version returns a static NUL-terminated string.
    println!("{}", unsafe { CStr::from_ptr(detent_version()) }.to_string_lossy());
    let uid: u32 = args[2].parse().expect("PUBLISHER_UID");
    let reader = detent::Reader::open(&args[1], uid, &[], 0).expect("detent_open");
    for spec in &args[3..] {
        let mut parts = spec.split(',');
        let key = parts.next().unwrap();
        let (mut hash, mut switch) = (None, None);
        for option in parts {
            if let Some(h) = option.strip_prefix("hash=") {
                hash = Some(h);
            } else if let Some(s) = option.strip_prefix("switch=") {
                switch = Some(s);
            }
        }
        let label = format!(
            "{key}{}{}",
            hash.map(|h| format!(" hash={h}")).unwrap_or_default(),
            switch.map(|s| format!(" switch={s}")).unwrap_or_default()
        );
        match reader.lookup(key, 0, hash, switch) {
            Ok(value) => println!("{label}\t{value}"),
            Err(status) => println!("{label}\t!{}", status.name()),
        }
    }
}
