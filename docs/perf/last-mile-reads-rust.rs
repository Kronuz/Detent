// Last-mile reads through the Rust binding (docs/perf/last-mile-reads.md); last-mile-reads.sh builds it
// as a crate depending on bindings/rust by path.
//   lmr_rust first STORE NAME LOW HIGH     C1: Reader::open and the first get, one JSON line
//   lmr_rust warm STORE SHAPE CALLS OUT    W: hot and scattered loops, one sample per call, to OUT.<case>
use std::io::Write;
use std::time::Instant;

const KNOBS: u64 = 100_000;

fn name(shape: &str, i: u64) -> String {
    match shape {
        "S4" => format!("load{}:k{:07}", i % 4, i),
        "S1000" => format!("n{:03}:k{:07}", i % 1000, i),
        _ => panic!("shape must be S4 or S1000"),
    }
}

fn uid() -> u32 {
    extern "C" {
        fn getuid() -> u32;
    }
    // SAFETY: getuid has no preconditions.
    unsafe { getuid() }
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    match args[1].as_str() {
        "first" => {
            let (low, high): (i64, i64) = (args[4].parse().unwrap(), args[5].parse().unwrap());
            let t0 = Instant::now();
            let reader = detent::Reader::open(&args[2], uid(), &[], 0).expect("open");
            let t1 = Instant::now();
            let value = reader.get(&args[3], -1, None, None);
            let t2 = Instant::now();
            assert!(low <= value && value <= high, "first value differs: {value}");
            println!(
                "{{\"open_ns\":{},\"get_ns\":{},\"total_ns\":{}}}",
                (t1 - t0).as_nanos(),
                (t2 - t1).as_nanos(),
                (t2 - t0).as_nanos()
            );
        }
        "warm" => {
            let (store, shape, calls, out) = (&args[2], &args[3], args[4].parse::<usize>().unwrap(), &args[5]);
            let reader = detent::Reader::open(store, uid(), &[], 0).expect("open");
            // The same seeded draw as the C probe's would need its generator; any uniform draw serves.
            let mut state = 0x4c4d52u64;
            let mut next = || {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                state
            };
            let scattered: Vec<u64> = (0..10_000).map(|_| next() % KNOBS).collect();
            for &i in &scattered {
                assert_eq!(reader.get(&name(shape, i), -1, None, None), (3 * i + 1) as i64);
            }
            let mut report = Vec::new();
            for (label, keys) in [("hot", vec![12_345u64]), ("scattered", scattered.clone())] {
                let names: Vec<String> = keys.iter().map(|&i| name(shape, i)).collect();
                let mut samples = vec![0u32; calls];
                let start = Instant::now();
                for n in 0..calls {
                    let k = n % names.len();
                    let a = Instant::now();
                    let value = reader.get(&names[k], -1, None, None);
                    let b = Instant::now();
                    samples[n] = (b - a).as_nanos() as u32;
                    assert_eq!(value, (3 * keys[k] + 1) as i64);
                }
                report.push(format!("\"{}_loop_ns\":{}", label, start.elapsed().as_nanos()));
                let bytes: Vec<u8> = samples.iter().flat_map(|s| s.to_ne_bytes()).collect();
                std::fs::File::create(format!("{out}.{label}")).unwrap().write_all(&bytes).unwrap();
            }
            println!("{{{}}}", report.join(","));
        }
        _ => panic!("usage: first STORE NAME LOW HIGH | warm STORE SHAPE CALLS OUT"),
    }
}
