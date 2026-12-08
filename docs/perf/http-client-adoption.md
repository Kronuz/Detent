# HTTP client adoption: measured costs

Detent's three client paths run on `http::client` and `reactor::tls` instead of its private
parser wiring, connection cache and read loops (EX-2, quest `http-client-adoption`). This file
holds the caller costs of those paths against main's private clients (A6, A13).

## Method

`tests/detent_delivery/bench_client_paths.cc` drives one path per process against a server on
another thread that replays canned answers, so the server's CPU is not counted. Per operation it
reports the calling thread's CPU (`CLOCK_THREAD_CPUTIME_ID`), the calling thread's allocations and
bytes (a counting `operator new`), the TCP connections the server accepted, the process's peak
RSS and the session ledger's admitted peak. One warm operation precedes the measured ones.

| Workload | Path | Per operation |
|---|---|---|
| `open` | delivery session open over a pooled, warm TLS connection | one request, a small JSON answer |
| `next-raw`, `next-zstd` | session open plus next, pooled | one namespace's 100K-record full copy as frames (3.9 MB raw, 705 KB zstd) |
| `relay` | relay's blocking upstream `fetch` | a 1 MiB file, a new TLS connection |
| `health-tls`, `health-plain` | CLI health probe | a new connection, a 7-byte answer |

`tests/detent_delivery/bench_client_paths.sh build BASE OUT` builds the same bench source in two
trees: A is Detent main's code (`Detent:e7b40fa`, private clients) and B is this tree. `run OUT
PAIRS WORKLOAD:COUNT...` runs A, B and A again (A', the A/A) per pair, rotating the order each
pair. Per workload and metric, `B/A` is the median of the per-pair ratios and the A/A noise is
the largest `|A'/A - 1|`; a difference counts when `|B/A - 1|` exceeds the noise. Both arms build
Release with Apple clang on the macOS development machine (Intel Core i9-9980HK, x86_64) and run under `exclusive`.

## Screens (light, not the gate)

Light runs share the machine, so they size the exclusive runs and point at causes; they are not
the comparison.

Smoke `261208-005504-d64ac5` (one pair, Detent:71d2c9d), caller CPU per operation:

| Workload | Count | A | A' | B | B/A |
|---|---:|---:|---:|---:|---:|
| open | 200 | 122.5 us | 122.4 us | 151.0 us | 1.233 |
| next-raw | 3 | 115.3 ms | 114.1 ms | 111.0 ms | 0.963 |
| next-zstd | 3 | 93.8 ms | 92.6 ms | 91.6 ms | 0.977 |
| relay | 20 | 9.14 ms | 9.98 ms | 8.94 ms | 0.978 |
| health-tls | 50 | 2.25 ms | 2.07 ms | 2.13 ms | 0.947 |
| health-plain | 200 | 222.7 us | 227.9 us | 223.4 us | 1.003 |

Allocations per operation, same run: `open` 27 (8,068 B) in A against 30 (41,074 B) in B;
`next-raw` and `next-zstd` 33,396 (1.35 MB) against 33,635 (5.30 MB) and 33,441 (2.12 MB); `relay`
97 (5.27 MB) against 110.5 (6.29 MB); `health-tls` 32 (43,165 B) against 32.8 (21,679 B);
`health-plain` 19 (6,551 B) against 22 (18,839 B). Connections per operation are equal in every
workload: 0 for the pooled paths, 1 for the relay and the probes.

### Where B's open spends more

Probe `261208-024337-809606` samples each arm for 4 s of `open` (30,000 operations, `sample` at
1 ms): A 139 us and B 160 us of caller CPU per open. Only B shows `madvise` (78 samples; A has
none). `http::client::exchange` keeps a `std::array<char, 16384>` read buffer in its coroutine
frame, so every exchange allocates and frees a frame above 16 KiB, which the macOS allocator
serves from its small zone and returns by `madvise` on free; main's session read loop keeps a
4 KiB array in its frame. That frame explains about 16 KiB of B's 33 KB more per open; the rest is
not yet attributed. `http:db4e734` keeps one read buffer per connection; the A/B below measures
it.

## Exclusive A/B (A6, A13)

Jobs at Detent:49a1ca3 (http `c483bc0`, which keeps one read buffer per connection since
`http:db4e734`), A at main's code `Detent:83e510c` (http `24d2416`), 9 rotating pairs under
`exclusive`: session paths `261208-125142-9b934e` (`open:2000 next-raw:20 next-zstd:20`), relay
and probes `261208-125145-75f221` (`relay:200 health-tls:500 health-plain:2000`). Medians; `B/A`
is the median of the per-pair ratios and noise the largest `|A'/A - 1|`.

Caller CPU per operation:

| Workload | A | A' | B | B/A | A/A noise | Beyond noise |
|---|---:|---:|---:|---:|---:|---|
| open | 56.2 us | 56.4 us | 65.6 us | 1.234 | 0.160 | yes, slower |
| next-raw | 61.9 ms | 62.2 ms | 56.2 ms | 0.924 | 0.104 | no |
| next-zstd | 49.0 ms | 47.7 ms | 44.6 ms | 0.910 | 0.080 | yes, faster |
| relay | 4.67 ms | 4.77 ms | 4.89 ms | 1.045 | 0.064 | no |
| health-tls | 1.108 ms | 1.134 ms | 1.085 ms | 0.980 | 0.042 | no |
| health-plain | 146.8 us | 139.5 us | 132.9 us | 0.921 | 0.179 | no |

Allocations and bytes per operation (identical in A and A' in every pair), connections per
operation, and the session ledger's admitted peak:

| Workload | Allocations A → B | Bytes A → B | Connections | Ledger peak A → B |
|---|---|---|---|---|
| open | 27 → 30 | 8,068 → 10,402 | 0 → 0 | 1,373 → 1,813 |
| next-raw | 33,396 → 33,652 | 1.35 MB → 5.26 MB | 0 → 0 | 102,677 → 103,117 |
| next-zstd | 33,396 → 33,458 | 1.35 MB → 2.08 MB | 0 → 0 | 212,261 → 212,701 |
| relay | 97 → 128 | 5.27 MB → 6.29 MB | 1 → 1 | 496 → 688 |
| health-tls | 32 → 32 | 44,141 → 9,295 | 1 → 1 | 496 → 688 |
| health-plain | 19 → 22 | 7,263 → 5,191 | 1 → 1 | 496 → 688 |

Peak RSS moves within its A/A spread in every workload (largest B/A 1.058 for next-raw, noise
0.139).

What this says:

1. The 100K-record full copy, the +13.2% of A6, is closed: next-raw and next-zstd take 8-9% less
   caller CPU than main (zstd beyond the noise, raw within it). B allocates 3.9x (raw) and 1.5x
   (zstd) main's bytes there for about the same count of allocations; not yet attributed.
2. The session open, A6's 8-9 microseconds per small request, is not closed: a median 9.4 us
   (+23%) more caller CPU per open, 3 more allocations and 2.3 KB more. Per pair the ratio ranges
   1.00 to 2.02 (four of nine pairs within 4%), so the gap is real but bimodal. The read buffer
   fix took B's open from 41,074 to 10,402 bytes and about 9% of its CPU (the lead's A/B
   `e57d27`), which did not move the ratio to main: round 4's A/B `8ec10a` at `http:fb99151`
   measured 1.224. Of what remains, the pool's two `MSG_PEEK` checks per pooled open account for
   at most about 4% of open (probe `261208-074007-8d3da7`); the rest is not attributed.
3. The relay and the probes are within their A/A noise on CPU, with the same connection counts.
4. The ledger's admitted peak is 192 to 440 bytes higher on every path, a constant that does not
   grow with the payload (440 bytes on both a 1.8 KB open and a 3.9 MB copy).
