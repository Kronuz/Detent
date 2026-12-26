// User-path reads through the Rust binding, for benchmarks/user_paths/run.py (the Benchmarks page).
//   user_paths first STORE KNOBS INDEX   one fresh-process read: Reader::open and the first get
//   user_paths warm STORE KNOBS CALLS    steady-state hot and scattered lookups, p50 and p99
// The same cases and corpus as benchmarks/user_paths/read_probe.cc; each sample is Instant around
// the one call, the clock's own cost included. $UP_MAPPING_BYTES, when set, is mapping_bytes.
use std::time::Instant;

fn name(i: u64) -> String {
    format!("n{:03}:k{:07}", i % 100, i)
}

fn scattered(knobs: u64) -> Vec<u64> {
    let mut state = 0x4c4d52u64;
    (0..10_000)
        .map(|_| {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            state % knobs
        })
        .collect()
}

fn uid() -> u32 {
    extern "C" {
        fn getuid() -> u32;
    }
    // SAFETY: getuid has no preconditions.
    unsafe { getuid() }
}

fn open(store: &str) -> detent::Reader {
    let mapping = std::env::var("UP_MAPPING_BYTES").map_or(0, |v| v.parse().expect("UP_MAPPING_BYTES"));
    detent::Reader::open(store, uid(), &[], mapping).expect("FAIL open")
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    // `cargo bench` appends --bench; run.py runs the built executable directly.
    let args: Vec<&str> = args.iter().map(String::as_str).filter(|a| *a != "--bench").collect();
    match args.as_slice() {
        [_, "first", store, _knobs, index] => {
            let index: u64 = index.parse().unwrap();
            let t0 = Instant::now();
            let reader = open(store);
            let t1 = Instant::now();
            let value = reader.get(&name(index), -1, None, None);
            let t2 = Instant::now();
            assert_eq!(value, (3 * index + 1) as i64, "FAIL {}", name(index));
            println!(
                "{{\"open_ns\":{},\"get_ns\":{},\"total_ns\":{}}}",
                (t1 - t0).as_nanos(),
                (t2 - t1).as_nanos(),
                (t2 - t0).as_nanos()
            );
        }
        [_, "warm", store, knobs, calls] => {
            let (knobs, calls): (u64, usize) = (knobs.parse().unwrap(), calls.parse().unwrap());
            let reader = open(store);
            let mut report = Vec::new();
            for (label, indexes) in [("hot", vec![12_345 % knobs]), ("scattered", scattered(knobs))] {
                let names: Vec<String> = indexes.iter().map(|&i| name(i)).collect();
                for (k, key) in names.iter().enumerate() {
                    assert_eq!(reader.get(key, -1, None, None), (3 * indexes[k] + 1) as i64, "FAIL {key}");
                }
                let mut samples = vec![0u32; calls];
                let mut total = 0i64;
                for (n, sample) in samples.iter_mut().enumerate() {
                    let key = &names[n % names.len()];
                    let a = Instant::now();
                    let value = reader.get(key, -1, None, None);
                    let b = Instant::now();
                    *sample = (b - a).as_nanos() as u32;
                    total += value;
                }
                samples.sort_unstable();
                report.push(format!(
                    "\"{label}\":{{\"p50_ns\":{},\"p99_ns\":{},\"calls\":{calls},\"checksum\":{total}}}",
                    samples[calls / 2],
                    samples[calls * 99 / 100]
                ));
            }
            println!("{{{}}}", report.join(","));
        }
        _ => panic!("usage: user_paths first STORE KNOBS INDEX | warm STORE KNOBS CALLS"),
    }
}
