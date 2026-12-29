# hunt-rotate-held-tsan review: correctness

Commit: consensus:99489c662df8f78307797ac61fee4c4f4ded4cb2
Verdict: CHANGES
Date: 2026-12-27

## Evidence I relied on

- 261227-064350-ff75c6: TSan held-caller and held-server 5 of 5 at 99489c6 (12.5-13.0 s each).
  261227-050351-8fc56f: both fail 2 of 2 at the base 97f4b87. A2 stands as a pass/fail result.
- 261227-064352-fa04e8: writer_yields at mutant writer-no-yield (d740010, the one-line revert of the
  yield): `most` 33, 74, 48, 63 against the bound 2, assertion at connection_test.cc:348. The test
  fails without the fix. 261227-064222-60e2fc: 5 of 5 at the head, `most` 1 every run.
- 261227-064355-6260eb: the suite at 99489c6.
- Branch CI run 52110386902 at 99489c6: success on every leg, including linux-tsan, asan-ubsan, the
  release legs and macOS.

## What I checked myself

Scripts are in `.scratch/detent/review-hunt-rotate-held-tsan-correctness/` (home checkout).

- Risk 1, the writer's yield (read only, connection.h:169-211, 339-406). No defect found.
  `writer_wake_` is set only for the idle wait (:387-389), so during the yield a `send()` only
  appends to `out_`. After the yield, `continue` returns to the top of the loop, which swaps `out_`
  into the empty `sending_` before the writer can park, so no wake is lost. Frames go out in order:
  `out_` only appends, and `sending_` is swapped only when it is empty. A `close()` during the
  yield sets `closing_`, the next turn flushes what is queued, and close_notify follows (:384,
  :398-400). `on_drained` is skipped once `closing_` is set. A `fail()` or `abort()` during the
  yield makes the next `flush()` throw at `open_or_throw` (:257), or makes the loop break with
  `end_` not open, which skips close_notify. Both paths reach `writing_done_`.
  `HostTransport::feed` refuses a connection that still has bytes queued
  (host_transport_send.h:277). A feed from another path during the yield fills `out_`, and the
  writer then sends it without calling `on_drained`. The transport still hands over one batch per
  write, and the D1 alternation is unchanged. `Links::run` keeps the link alive in a `shared_ptr`
  until `run()` returns (links.h:611-620), so a yield adds no lifetime case beyond the reader's
  existing yield.
- Risk 2, throughput (job 261227-070749-dcaa8d, exclusive, `fb_build.sh` + `fb_run.sh`). This runs
  the repository's `test/transport/fetch_bench` `gap` mode at 99489c6 and at 97f4b87 (`--ref`),
  interleaved, 3 rounds of 2 runs each. In that mode host 2 uploads 256 MiB of 1 MiB Bulk frames
  beside a 10 ms heartbeat and a 16 MiB fetch. Results, base then head:
  - Upload: 356-393 MB/s (median 380) against 356-397 MB/s (median 387).
  - Heartbeat gap p99: 13.4-14.8 ms against 13.9-15.1 ms. p50 is 9.8-10.1 ms on both.
  - Fetch beside the upload: 681-747 ms against 672-748 ms.
  There is no measurable loss on macOS. Linux was not measured here; the contributor's CI diag
  shows the arm64 stream at 202-232 ms against 218-250 ms. `rate 256` fails on both commits (a
  fetch of -1 ms, every run) because of my parameter, not this branch. Fetch alone at 16 MiB
  (job 261227-072833-83ced0, exclusive, `fb_rate.sh`: 3 interleaved rounds of 10 runs each)
  gives these medians:
  - Head: 255, 285 and 265 MB/s (all runs 232-360).
  - Base: 271, 269 and 283 MB/s (all runs 238-316).
  The head's mean median is about 2% lower, which is inside the spread between rounds. There is
  no measurable loss.
- Risk 3, writer_yields robustness (read only, plus the task library's `yield` = post). The bound
  is structural, not timed. `on_drained` runs only at the top of the writer's loop, which the
  writer reaches only through a yield's post. The ticker posts once per turn. The asio post queue
  is FIFO, so feeds and ticker turns alternate, and the head run shows `most` 1. A loaded runner
  makes the socket wait more, which yields more and never adds a feed to a turn. The mutant fails
  whenever the two sockets hold three 16 KiB records, and every platform's loopback holds more.
  The test checks the value under test (`most`) and the arrival count, but not frame content
  (see N3).
- Risk 4, rotate_test's TSan coverage (jobs 261227-070842-a5f583 and 261227-071004-cec761,
  `race.sh` + `race.cc`). `race.cc` copies `bytes_at` and `wrong_bytes` verbatim, plus 97f4b87's
  per-byte check. A second thread writes the buffer with plain instrumented writes and no
  happens-before, then the main thread checks the buffer. It is built as `.scratch/build.sh tsan`
  builds (`/usr/bin/c++ -O1 -g -fsanitize=thread`). Results under each of the default TSAN_OPTIONS,
  `ignore_noninstrumented_modules=0` and `strict_memcmp=1:intercept_memcmp=1`:
  - The old per-byte check and a plain `buf[5]` control both report the data race (exit 134).
  - The new `wrong_bytes` reports nothing, whether the bytes match (exit 0, "wrong 0") or differ
    (exit 0, "wrong 1"). In the mismatch case even its per-byte loop after the memcmp goes
    unreported.
  - rotate_test's TSan object imports `_memcmp` (not `bcmp`) and still has `___tsan_read1`, so
    the probe matches the real build.
  The other halves of risk 4 hold. Mismatches are still counted exactly: `wrong_bytes` returns 0
  only when memcmp finds the ranges equal, and otherwise counts every differing byte, the same
  count as the old loop. `received` is read once per callback instead of once per byte, but only
  this callback advances it. No check, bound or size changed: the rotate_test diff touches only
  the generator and the compare (rotate_test.cc:56-75, :266), and connection_test only adds a
  case.
- Risk 5, the doc against the code. The reader yields after each `fill()`, one `SSL_read` of at
  most 16 KiB (connection.h:229-246, :361). The writer yields after each `flush()`, which writes
  all of `sending_` (:255-272, :380-381). The new Checks row matches the test's case, its bound
  and the mutant's name. N1 and N2 are wording issues.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| R1 | yes | gap | this branch | The journal's Result says the received bytes "stay covered" by TSan because memcmp is checked as a range. On this Mac that is false. A racing write to the buffer that `wrong_bytes` reads (rotate_test.cc:67-75) goes unreported, while 97f4b87's per-byte check reports it. A2 passes under TSan partly because TSan stops looking at the bytes the held streams deliver. Linux is unknown. | 261227-071004-cec761: old check and control exit 134 with a data race; `wrong_bytes` exits 0 under all three TSAN_OPTIONS sets, both when the bytes match and when they differ. | Keep `bytes_at` uninstrumented, and make the read of `bytes` visible to TSan. Option (a): compare with a plain local loop, `wrong += bytes[i] != expected[i]`, which costs one `__tsan_read1` per byte and no atomics. Option (b): call `__tsan_read_range(bytes.data(), bytes.size())` (`<sanitizer/tsan_interface.h>`) before the memcmp, under `__has_feature(thread_sanitizer)`. The interceptor's own range read stayed silent, so (b) must be proven too. Test: `race.sh` with `race.cc`'s `wrong_bytes` replaced by the fix reports the race (exit 134) on this Mac. Then rerun A2 (TSan held tests 5 of 5) at the fix with every bound unchanged (D152). If neither option passes A2, the journal states the coverage given up and the lead rules. | TSan sees every byte the test reads from the transport | "" |
| N1 | no | nit | this branch | host-connection.md:78-80 says the writer yields "after each write it completes", so the loop is never held "while the socket takes everything". In fact the writer yields after writing all of `sending_`, which is everything queued when `out_` was last swapped (connection.h:374-381). That batch can be several frames of up to `maximum_frame` (4 MiB). The host transport bounds it at `feed` (64 KiB plus one frame, host_transport.h:345). | read | Say that the writer yields after each batch it writes, and that the host transport hands over at most `feed` per batch. | doc matches code | "" |
| N2 | no | nit | this branch | host-connection.md:80-83 tells history: "a writer that refilled ... held a bulk loop about 4 ms ... queued its frames 35-58 ms". A mechanism doc should state the rule in the present tense. | read | Keep the rule and the Linux buffer fact. Move the incident numbers to the journal or the commit message. | doc shape | "" |
| N3 | no | nit | this branch | writer_yields checks that 256 frames arrive (connection_test.cc:343) but not their bytes or order. `frames` covers order, so this adds little. | read | Optionally assert that each `to_acceptor` entry is `std::string(16 * 1024, 'w')`. | values, not counts | "" |

## Not run

- Linux TSan behavior of `wrong_bytes` (gcc or clang libtsan's memcmp interceptor): R1's fix
  should run `race.sh` (or its equivalent) on linux-tsan, or explain why Linux coverage does not
  matter.
- Linux throughput A/B: only the contributor's CI diag numbers above.
