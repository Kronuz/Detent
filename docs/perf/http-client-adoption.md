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
not yet attributed. The fix is in http: one read buffer per connection
(`fix/client-exchange-buffer`, from `http:fb99151`).

## Exclusive A/B (A6, A13)

Jobs at Detent:3162c0e, 9 pairs: session paths `261208-032323-8ec10a` (`open:2000 next-raw:20
next-zstd:20`), relay and probes `261208-032326-ec92f4` (`relay:200 health-tls:500
health-plain:2000`). Their results go here when they end.
