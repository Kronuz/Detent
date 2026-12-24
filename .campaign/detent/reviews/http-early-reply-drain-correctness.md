# http-early-reply-drain review: correctness

Commit: http:a398a3d
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Reviewed first at http:9ba985a, then at http:a398a3d when the branch moved (the only change is
test/limits_test.cc's `Client::send`). The mechanism itself is correct on every path I probed. One
question stays open: does the branch cause FreeBSD readahead [D]'s failure? Until a FreeBSD run
answers it, this is a CHANGES, not an APPROVE.

## Evidence I relied on

- 261223-083029-7a3cb2 (limits_test [L] at a398a3d, macOS x86_64): A1 and A2, plain and TLS, pass.
- 261223-083037-8bb197 (suite at a398a3d): 17 of 17.
- 261223-080406-ec7f3d (fails-without, `if (lingers)` -> `if (false)`): it fails as it must, at "[plain]
  max_body 256 KiB: a 1 MiB body is sent whole and its 413 read, 0 of 20". The 413 arrives 20 of 20
  with the drain in place and 0 of 20 without it, so the test kills the drain-removed mutant.
- CI 51356670453 at a398a3d: linux-x86_64-gcc, linux-x86_64-clang, linux-arm64-gcc, linux-asan-ubsan,
  linux-tsan and macos-x86_64 are green. limits [L] passes on Linux plain and TLS, under TSan
  included. FreeBSD fails readahead [D] (F1). macos-arm64 was cancelled with no runner assigned.
- CI 51351158257 at 9ba985a: linux-clang and linux-asan-ubsan failed "[plain] a client sending 256 MiB
  is reset past the 16 MiB cap, after 18/19 MiB (Success, ...)". That was the test's defect (F0),
  fixed by a398a3d and green in CI at a398a3d. On FreeBSD, limits [L] passes at both commits.

## What I checked myself

Scripts are in `.scratch/detent/review-http-early-reply-drain-correctness/`.

- Order of operations, by reading the code. connection.h:443 sets `lingers` and :509 reads it.
  connection_io.h `linger()` runs in this order:
  1. The reply is fully written: `respond`/`send_reply`, or `write_before_deadline` returning Written.
  2. The input's pending read is cancelled and drained.
  3. On TLS, the close_notify is sent. reactor::tls::Stream's BIO is on the socket, so `SSL_shutdown`
     puts the alert on the wire.
  4. `shutdown(SHUT_WR)`.
  5. Bounded discard reads, each read's token linked to `stop`.
  6. `serve_connection` closes the socket.

  `admitted` lives inside the try block, so a refusal releases its gate lease before linger, and the
  streamed path resets it at :441. `has_body` cannot be stale at a refusal: every RequestRejected comes
  at or after the current request's headers callback, and parse_failed throws only for the body cap.
  Keep-alive cannot carry `lingers` forward, because `Fed::Abandoned` forces `keep_alive = false` (:432).
- `run.sh` + `probe.inc`, job 261223-083318-3ada7d (passes), plain and TLS:
  - P1: `stop()` with a connection lingering after its 413 (default limits, the client keeps its
    socket open) takes 0.0002 s plain and 0.0003 s TLS. That matches the baseline with an accepted,
    stalled body, so the linger does not hold a stop.
  - P2: after `stop_accepting()`, `wait_requests()` is not held by a lingering connection.
  - P3: 200 rounds of a 4 MiB body against a 256 KiB cap. The 413 is read 200 of 200, with its body
    bytes checked ("Payload Too Large\n"), and the count returns to idle.
  - P4 (report only): past the 16 MiB cap, a client that sends 24 MiB before reading still reads the
    413 10 of 10 on plain, but 0 of 10 on TLS (N1).
- `readahead_linger_abort.sh`, job 261223-084610-64e85c: with `linger()` trapping at entry,
  readahead_test passes 5 of 5 and limits_test dies with SIGILL. The trap is reachable, and
  readahead_test never enters the linger. The earlier failed job
  261223-083321-ba66ea was this script's perl syntax error (exit 2), not a result.
- `readahead_beside_limits.sh`, job 261223-084837-8f022b: readahead_test looped beside the branch's
  limits_test, beside main's limits_test, and alone. The [D] reset check failed 0 of 7, 0 of 6 and
  0 of 12 runs, so it does not reproduce on macOS.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | FreeBSD readahead "[D] a reset with nothing pipelined cancels the request in flight" fails 2 of 2 on the branch. It passed at main http:2c2e688 on the same FreeBSD 14.3, the same vmactions SHA ce0e1b3 and the same ctest command. The code path cannot reach the change before the check: the GET /hold has no body, and the linger runs only after the handler returns, which happens after the check (connection.h:509; trap job 261223-084610-64e85c). One indirect cause remains open. readahead runs beside limits under `ctest --parallel 2`, starting 9 s after limits in all three runs, so the new [L] load (16+ MiB bursts, plain and TLS, on a 2-vCPU VM) may starve the [D] check's 1000 ms bound. On macOS this does not reproduce (261223-084837-8f022b). FreeBSD has the only evidence, and it points at the branch. | CI 51351158257, 51356670453 (freebsd-x86_64); main 49355663826 (freebsd passed) | Settle with two FreeBSD runs. 1. CI at main 2c2e688 today (workflow_dispatch). If it fails, the cause is main or the environment: a hunt row, and A4 waits on it. 2. CI at a398a3d with readahead alone (`ctest -E limits`, or limits serial). If that passes while the parallel run fails, the [L] load is the cause: isolate [L] (RUN_SERIAL on limits, or a smaller cap burst). If it fails alone, it is a defect to root-cause with a FreeBSD test. | test isolation of the [L] load | "" |
| F0 | no | defect | this branch | At 9ba985a, the cap check misread a Linux short send cut by the reset as errno 0. Fixed in a398a3d: `Client::send` now finishes the short send so the next call reports EPIPE/ECONNRESET. | CI 51351158257 fails it, CI 51356670453 passes it | done | test reads errno of a successful short write | "" |
| N1 | no | nit | this branch | Past the 16 MiB cap, a TLS client that sends everything before reading never reads the 413 (0 of 10; plain reads it 10 of 10). Its own failed SSL_write leaves the SSL unusable. This is outside the quest's bound, which allows closing at the cap. It could go in docs/TRANSPORT.md's linger paragraph. | 261223-083318-3ada7d P4 | optional doc line | | "" |
| N2 | no | nit | this branch | A lingering connection holds a `max_clients` slot until it ends. With `request_timeout` off by default, a trickler sending 1 byte per <60 s holds it until 16 MiB. That is the same exposure as an accepted body read, not a new class. If the owner wants a tighter bound, linger could also be capped by a fixed deadline (for example `header_timeout`). Keeping it as is is also fine. | connection_io.h `linger()` `next()` | owner's call | | "" |
| N3 | no | nit | this branch | limits [L] checks the 413's status and `Connection: close`, but not its body bytes. P3 did check them, 200 of 200. | test/limits_test.cc `lingering()` | `body(r) == "Payload Too Large\n"` | | "" |
| N4 | no | nit | main | macos-arm64 CI was cancelled with no runner at both commits. The local jobs run on macOS x86_64, as does CI macos-x86_64, so arm64 has no evidence yet. A4 needs that job to run. | CI 51351158257, 51356670453 | rerun when a runner exists | | "" |

## Not run

- Any FreeBSD run of my own. F1's two runs above are the next required probes.
- Linux probes of my own (P1-P4 ran only on macOS x86_64). Linux evidence is CI's limits [L] only,
  plain and TLS, TSan included.
- macOS arm64 (no runner, N4).
- A streamed early reply larger than the socket buffers while the client is still sending. That
  case deadlocks until the write's inactivity bound, and it behaved the same before this branch.
