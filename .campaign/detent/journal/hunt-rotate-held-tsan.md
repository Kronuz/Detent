# hunt-rotate-held-tsan: journal

State: working: fix round 2, diagnosing on CI whether the new link's echoes wait on the old link or on CPU
Quest: .campaign/detent/quests/hunt-rotate-held-tsan.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Baseline at consensus:808386f (diagnostic print only), light jobs 261227-045858-b80082 (rel, 2 runs each case) and 261227-045859-ec2dc8 (TSan held-caller): outside 64 MiB stream rel 1.36-1.45 s, p99 echo 23-27 ms, all pass; TSan 24.1 s (17x), p99 echo 427 ms (17x), then the held stream (62 MiB after the rotation, drain_by 30 s) ends connection_aborted at 56.2 of 64 MiB, rotate_aborted 1. No race report in any run. So far: pure ~17x slowdown against fixed 30 s `by`; D152 forbids raising it.
- H1 (running): the callback checks every byte with 2 instrumented atomics (rotate_test.cc Stream::events) and the generator writes every byte instrumented, on the host loop thread. Fix attempt consensus:dc75b8b: uninstrumented generator, memcmp compare (TSan checks the transport buffer as a range). Jobs: build 261227-050124-44b87c, run 261227-050131-8cc005: CONFIRMED. Outside 64 MiB stream under TSan 3.7-4.1 s (was 24.1 s; rel 1.4 s), p99 echo 107-127 ms (was 427 ms), the held stream ends ok, rotate_aborted 0, 4 of 4 runs pass (2 each case) with 0 echoes not ok.
- Round 2 diag consensus:03bbc6e (DIAG, reverted before landing): per window (outside burst, drain idle, drain burst) each bulk loop's lag (no-op posted every 1 ms), each loop thread's exec and run-queue wait (/proc schedstat), each echo's legs (caller loop, request, answer); ROTATE_DIAG_PIN pins the bulk loops to cpus 0 and 1. Workflow .github/workflows/diag.yml runs held tests alone, pinned, beside nproc-1 burners on x86_64-gcc/clang and arm64-gcc; ci.yml skips this branch meanwhile (both reverted at the end). Diag run 52108392154; Mac compile/run probe job 261227-062705-61843b.
- Diag run 52108392154 at consensus:03bbc6e (logs in the worktree's .scratch/diag1). Release, 3 runs per case per mode. FAIL rate of the ratio: arm64-gcc (Neoverse-N2, 4 cpus) alone 6/6, pinned (each bulk loop alone on cpu 0/1, all else on 2-3) 6/6, burners 4/6, burners+pinned 6/6; x86_64-gcc (EPYC 9V74) alone 6/6, pinned 4/6; x86_64-clang (EPYC 7763) alone 0/6, pinned 0/6, burners 1/6. So pinning does not remove it: NOT CPU scheduling. Both bulk loops stay responsive in the drain burst (lag p99 1.2-4.8 ms, max 4.9 ms; run-queue wait 0.0-0.3 ms = 0%; exec 77-99%), same as outside. The legs split it: the slow echoes are all in ONE direction of the new link, host 1 to host 2 (held-caller, arm64 pinned: 1to2 request p99 35.0 ms vs answer 4.0; 2to1 answer p99 37.5 vs request 4.1; x86-gcc: 1to2 request 57.7, 2to1 answer 55.5), and they cluster in one ~30 ms span, all finishing together: a stall of the new link's host1->host2 direction for 35-58 ms while both loops run. Outside, legs p99 6-10 ms. Mac: the shared link is the slow one (burst p50 7.7 ms), the new link fast (0.8 ms).
- Diag 2 consensus:0dada9c: connection.h DIAG event log (queued frames, SSL writes/reads, socket waits, writer idle, FIONREAD/SIOCOUTQ) around the slowest echo.
- Diag 2 run 52109272232 at consensus:0dada9c (.scratch/diag2): the ratio fails 6/6 on arm64-gcc and on BOTH x86_64 legs, which ran on EPYC 9V74 this time (clang passed only on the EPYC 7763 runner before: machine, not compiler). Kernel 7.0.0-1020-azure, tcp_wmem max 4 MiB, autocorking 1. Conn log (arm64 held-caller, slowest echo 60.1 ms): host 2's end of the new link (c0) reads ONE record (~1 KiB) per ~4 ms while FIONREAD shows its unread bytes growing 6564 -> 13128 over 40 ms; no read wait in between (data was there). Host 2's old link (c3) sends ~1.4 MB per 2 ms with 0 write waits and one writer idle per ~4 ms. CAUSE (connection.h writer(), :375 at main): `co_await flush(); continue;` never suspends while the socket accepts and on_drained refills, so a bulk stream's writer holds its loop ~4 ms per burst (Linux loopback 4 MiB buffers rarely EAGAIN; macOS's small ones do, hence Mac passes), and the reader of another link on that loop gets one record per such turn: echoes arrive at ~1.6 records per turn, so they queue. A head-of-line wait on the shared bulk loop, a defect in connection.h, not CPU scheduling.
- Fix test consensus:a75ec53 (on top of the diag): the writer yields after each flush (`co_await task::yield()`), as the reader does after each read. Diag run pending.
- Fix-test run 52109798994 at consensus:a75ec53 (diag + yield, .scratch/diag3): ratio passes 36 of 36 (3 legs x 2 cases x 3 runs x alone/pinned). arm64-gcc p99 outside 3.5-4.4 ms, during 1.7-2.3 ms (was 8.9-9.9 vs 35-43); x86_64-gcc (EPYC 7763) 7.2-12.9 vs 2.6-4.6; x86_64-clang (Xeon 6975P) 1.4-3.2 vs 1.1-1.6. Throughput unchanged: arm64 outside stream 202-232 ms (was 218-250). The outside p99 also halves (9 -> 4 ms on arm64): the shared link waited on the same unyielding writer.
- Final tree: consensus:237bedf removes every diagnostic (rotate_test.cc = main + dc75b8b's TSan fix; connection.h = main + the yield; ci.yml as main; diag workflow and script gone). consensus:99489c6 adds connection_test writer_yields (256 feeds of 16 KiB via on_drained, a coroutine counting loop turns: at most 2 feeds between two turns), mutant writer-no-yield (mutant_commit.py), and the rule in docs/mechanisms/host-connection.md. Probes: 261227-064222-60e2fc (writer_yields x5 at head), 261227-064229-1a6165 (at the mutant d740010).

## Next

1. Round 2 (lead ruled option 1 refused): CI diagnostic of the echo legs, bulk-loop lag, per-thread schedstat, pinned vs unpinned.
2. Then the fix where the cause is; then the A2, fails-without and suite jobs rerun at the new head (not rerun at 6b2c2ba: its test code is the diagnostic, the check unchanged).

## Blocked on

Fix round 1. CI run 52103348039 at consensus:6b2c2ba (= dc75b8b + diagnostics printing the 8 slowest echoes of each window) on linux. What the logs show, in us (slowest during vs outside, ms into the window):
- arm64-gcc held-caller: p99 10247 outside (498 probes) vs 41493 during (500); held-server 9810 vs 42713. Slowest outside 13468@1118 ...; slowest during 49904@1211 45092@1213 44884@1216 ... (a cluster of ~40-50 ms in the stream's burst phase, 0.23-0.26 s long).
- x86_64-gcc held-server: 5425 vs 17650; slowest during 19280@1119 ... 15740@1109, outside 5962@1095.
- x86_64-clang passed this run (it failed at dc75b8b: 7.2 vs 33.0 ms), linux-tsan held-caller and held-server pass (13.6 s, 13.7 s; main failed them at 44 s). Other tsan failures: consensus_transport_peers (aborts, main's too: hunt-peers-retried-read) and rotate_stream-both once ("old link closed gracefully": Bulk links host 1 4, host 2 3); stream-both passed at dc75b8b's CI and 25 of 25 under TSan on this Mac at both 97f4b87 (job 261227-060852-8c1d75) and 6b2c2ba (261227-060851-481252): a CI flake, not attributed.

Mechanism (confirmed in the logs, one hypothesis tested on CI): it is not the rotation handshake (the slow echoes sit 160-220 ms into the window, in the stream's burst, not at 0-60 ms). The stream, now 64 MiB in 0.14-0.26 s on CI (it was seconds, because the per-byte atomics and the byte checker paced it), saturates the CPU for a burst. Outside the rotation the echoes share the stream's link and see 5-10 ms; after the rotation the echoes run on the new link while the stream holds the old one, and see 18-50 ms in the same burst. The windows hold ~490 echoes, so the burst's ~25 echoes decide the p99 (1% = 5). On main the long, slow stream spread the load over ~7000 echoes at lower intensity. The Mac release numbers (outside 9-13 ms, during 3-5 ms) pass.

Options, my recommendation first (all keep the ratio and factor 2):
1. Pace the stream in the held tests (write it in rounds with a short wait, as the stream-paced cases do) so the load is a sustained one, not a burst that oversubscribes a 2-4 core runner: the check measures the drain, as intended. A design change of the held tests' load; test-only (rotate_test.cc).
2. Find out whether the new link really waits on the old link's loop (connection.h, a real cross-link head-of-line wait) with a Linux profile; then fix it there. Needs a Linux machine and the lead's call; I have none and made no hypothesis test beyond the CI logs.
3. Leave the check red on CI and accept the TSan fix alone (held tests now pass on TSan, fail the ratio on release CI: worse than main there).
Not done: rerunning A2, its fails-without and the suite (they would run the same code as now).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | Cause: slowdown, not an ordering defect; it is the test's own per-byte work. See Result: consensus rotate_test.cc:254 and :57-62 at 97f4b87, numbers from the probes below; after the fix 261227-050131-8cc005 and 261227-050348-cd2a7f |
| A2 | 261227-050348-cd2a7f (5 of 5 at dc75b8b); fails without: 261227-050351-8fc56f (2 of 2 fail at base 97f4b87) |
| A3 | 261227-050353-f882f6 |

Probes at 808386f (before the fix, not evidence at head; they are A1's numbers): 261227-045858-b80082 (release, held-caller and held-server x2), 261227-045859-ec2dc8 (TSan held-caller); builds 261227-044617-90670b, 261227-044618-7e800c, 261227-050124-44b87c; cancelled 261227-044730-0956c2 (strict, queued 15 min).

## Result

Cause (A1): no race report in any TSan run, and the transport is not the cost. The test's callback
checked each of the 64 MiB with two instrumented atomic operations (`self->mismatched += bytes[i] !=
byte_at(self->received + i)`, rotate_test.cc:254 at 97f4b87) and bytes_at (rotate_test.cc:57-62)
wrote each generated byte instrumented, on the host loop thread: 128 MiB per run each way. Outside
64 MiB echo: release 1.36-1.45 s, p99 echo 23-27 ms; TSan at 808386f 24.1 s (17x), p99 427 ms; the
held stream, with `by` 30 s, then hit drain_by (outcome 4, rotate_aborted 1, 56.2 of 64 MiB). Under
CI's load the outside stream alone exceeded 30 s (p99 3.1-5.1 s, up to 66 echoes past their 5 s
deadline). Fix (consensus:dc75b8b, test/transport/rotate_test.cc only): bytes_at is
`no_sanitize("thread")` (it fills a private buffer); the answer is compared with one memcmp
(TSan checks it as a range, so the transport's buffer stays covered) and the per-byte loop runs only
on a mismatch. No check, bound or size changed. At the fix TSan: outside stream 3.7-4.1 s, p99 echo
107-127 ms, held stream ok, rotate_aborted 0, 0 echoes not ok; 5 of 5 runs of both tests pass
(job cd2a7f, each ~13 s instead of 66-70 s). consensus:808386f also prints the outside stream's
elapsed ms. At base 97f4b87 both tests fail 2 of 2 (job 8fc56f). Docs: none needed (test-only).
Open: none; connection.h untouched. The linux-tsan CI of the pushed branch (compiler may be GCC:
`no_sanitize("thread")` needs GCC 8+) is the check on the other platform.

## Rulings I made

- Ran the baseline and fix timings as light jobs (strict stayed queued 15 min behind a light hold); the numbers are 17x and 6x apart, far above the noise.
- Cut the test's own per-byte cost instead of widening `by`: D152 forbids loosening a check, and this keeps every check and bound as written.
