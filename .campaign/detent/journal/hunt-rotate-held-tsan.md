# hunt-rotate-held-tsan: journal

State: ready for review (R1, N1, N2 fixed at consensus:639aef0; jobs done: race probe 261227-075927-471f6d, A2 261227-080007-313370, A3 261227-080009-5eabc5; CI run 52119386076 pending)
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
- Diag run 52108392154 at consensus:03bbc6e. Release, 3 runs per case per mode. FAIL rate of the ratio: arm64-gcc (Neoverse-N2, 4 cpus) alone 6/6, pinned (each bulk loop alone on cpu 0/1, all else on 2-3) 6/6, burners 4/6, burners+pinned 6/6; x86_64-gcc (EPYC 9V74) alone 6/6, pinned 4/6; x86_64-clang (EPYC 7763) alone 0/6, pinned 0/6, burners 1/6. So pinning does not remove it: NOT CPU scheduling. Both bulk loops stay responsive in the drain burst (lag p99 1.2-4.8 ms, max 4.9 ms; run-queue wait 0.0-0.3 ms = 0%; exec 77-99%), same as outside. The legs split it: the slow echoes are all in ONE direction of the new link, host 1 to host 2 (held-caller, arm64 pinned: 1to2 request p99 35.0 ms vs answer 4.0; 2to1 answer p99 37.5 vs request 4.1; x86-gcc: 1to2 request 57.7, 2to1 answer 55.5), and they cluster in one ~30 ms span, all finishing together: a stall of the new link's host1->host2 direction for 35-58 ms while both loops run. Outside, legs p99 6-10 ms. Mac: the shared link is the slow one (burst p50 7.7 ms), the new link fast (0.8 ms).
- Diag 2 consensus:0dada9c: connection.h DIAG event log (queued frames, SSL writes/reads, socket waits, writer idle, FIONREAD/SIOCOUTQ) around the slowest echo.
- Diag 2 run 52109272232 at consensus:0dada9c: the ratio fails 6/6 on arm64-gcc and on BOTH x86_64 legs, which ran on EPYC 9V74 this time (clang passed only on the EPYC 7763 runner before: machine, not compiler). Kernel 7.0.0-1020-azure, tcp_wmem max 4 MiB, autocorking 1. Conn log (arm64 held-caller, slowest echo 60.1 ms): host 2's end of the new link (c0) reads ONE record (~1 KiB) per ~4 ms while FIONREAD shows its unread bytes growing 6564 -> 13128 over 40 ms; no read wait in between (data was there). Host 2's old link (c3) sends ~1.4 MB per 2 ms with 0 write waits and one writer idle per ~4 ms. CAUSE (connection.h writer(), :380 at main): `co_await flush(); continue;` never suspends while the socket accepts and on_drained refills, so a bulk stream's writer holds its loop ~4 ms per burst (Linux loopback 4 MiB buffers rarely EAGAIN; macOS's small ones do, hence Mac passes), and the reader of another link on that loop gets one record per such turn: echoes arrive at ~1.6 records per turn, so they queue. A head-of-line wait on the shared bulk loop, a defect in connection.h, not CPU scheduling.
- Fix test consensus:a75ec53 (on top of the diag): the writer yields after each flush (`co_await task::yield()`), as the reader does after each read. Diag run pending.
- Fix-test run 52109798994 at consensus:a75ec53 (diag + yield): ratio passes 36 of 36 (3 legs x 2 cases x 3 runs x alone/pinned). arm64-gcc p99 outside 3.5-4.4 ms, during 1.7-2.3 ms (was 8.9-9.9 vs 35-43); x86_64-gcc (EPYC 7763) 7.2-12.9 vs 2.6-4.6; x86_64-clang (Xeon 6975P) 1.4-3.2 vs 1.1-1.6. Throughput unchanged: arm64 outside stream 202-232 ms (was 218-250). The outside p99 also halves (9 -> 4 ms on arm64): the shared link waited on the same unyielding writer.
- Final tree: consensus:237bedf removes every diagnostic (rotate_test.cc = main + dc75b8b's TSan fix; connection.h = main + the yield; ci.yml as main; diag workflow and script gone). consensus:99489c6 adds connection_test writer_yields (256 feeds of 16 KiB via on_drained, a coroutine counting loop turns: at most 2 feeds between two turns), mutant writer-no-yield (mutant_commit.py), and the rule in docs/mechanisms/host-connection.md. Probes: 261227-064222-60e2fc (writer_yields x5 at head), 261227-064229-1a6165 (at the mutant d740010).

- Review round 1 (R1, N1, N2) at consensus:639aef0. R1 cause: not memcmp alone. On this Mac, a heap allocation made after the racing write and before the read (the old `expected` string) hides the race from TSan: exp.cc variants (job 261227-075842-10c48e): old per-byte check reports, expected allocated before the writer starts reports, expected allocated after it (instrumented or not generator) reports nothing. Fix: `wrong_bytes` generates each 4 KiB chunk of the expected bytes on the stack (`fill_bytes`, `no_sanitize("thread")`), reads the received bytes with plain instrumented 8-byte loads (memcpy into uint64_t), and counts bytewise from the first differing word. No atomics, no allocation. Probe 261227-075927-471f6d (race.sh: rotate_test.cc's own generator and wrong_bytes extracted at the commit, a racing plain writer): data race reported, exit 134, with the bytes equal and with one differing byte. N1/N2: doc says the writer yields after each batch (everything queued at the last swap, at most `feed` from the host transport), present tense, incident numbers only here and in Result.

## Next

1. Confirm R1, N1, N2 at consensus:639aef0 with the jobs in Evidence; then correctness re-review.
2. Lead: raise the risk (connection.h changed) and acknowledge the three files outside the file set (Rulings).

## Blocked on

Nothing. Round 2 settled the lead's question: a head-of-line wait in connection.h (defect), not scheduling.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | Cause in Result (round 1: rotate_test.cc:254, :57-62 at 97f4b87; round 2: connection.h writer() :380 at main, CI diag runs 52108392154, 52109272232, 52109798994); the fix's test fails without it: 261227-064352-fa04e8 (writer_yields at mutant writer-no-yield d740010: 33 feeds between two turns) |
| A2 | 261227-080007-313370 (TSan held-caller and held-server, 5 of 5 at 639aef0, 11.5-12.0 s each, 0 of 5 runs failed); R1 race probe 261227-075927-471f6d (reports the race, exit 134, bytes equal and one differing); fails without: 261227-050351-8fc56f (2 of 2 fail at base 97f4b87) |
| A3 | 261227-080009-5eabc5 (suite at 639aef0, exit 0 in 907 s) |

R1 diagnosis probes at 639aef0/c215375 (not evidence): 261227-075727-290d05 (word compare after an allocated `expected`: no race, exit 1), 261227-075800-a00a28 (variants), 261227-075842-10c48e (allocation after the write hides the race). Superseded at the previous head 99489c6: 261227-064350-ff75c6, 261227-064355-6260eb; its branch CI 52110386902. Branch CI at 639aef0: run 52119386076.

Probes, not evidence: 261227-064222-60e2fc (writer_yields 5 of 5 at 99489c6, at most 1 feed per turn), 261227-064229-1a6165 (mutant: 50-76), 261227-062705-61843b (Mac diag at 03bbc6e). Superseded at older heads: 261227-050131-8cc005, 261227-050348-cd2a7f, 261227-050353-f882f6. Branch CI at 99489c6: run 52110386902, every leg green (linux-arm64-gcc, x86_64-gcc, x86_64-clang 248 of 248; linux-tsan 231 of 231, held-caller 8.5 s, held-server 8.6 s; asan-ubsan, macos-arm64, macos-x86_64, freebsd).

Round-1 probes at 808386f (A1's round-1 numbers): 261227-045858-b80082, 261227-045859-ec2dc8; builds 261227-044617-90670b, 261227-044618-7e800c, 261227-050124-44b87c; cancelled 261227-044730-0956c2.

## Result

Cause (A1): no race report in any TSan run, and the transport is not the cost. The test's callback
checked each of the 64 MiB with two instrumented atomic operations (`self->mismatched += bytes[i] !=
byte_at(self->received + i)`, rotate_test.cc:254 at 97f4b87) and bytes_at (rotate_test.cc:57-62)
wrote each generated byte instrumented, on the host loop thread: 128 MiB per run each way. Outside
64 MiB echo: release 1.36-1.45 s, p99 echo 23-27 ms; TSan at 808386f 24.1 s (17x), p99 427 ms; the
held stream, with `by` 30 s, then hit drain_by (outcome 4, rotate_aborted 1, 56.2 of 64 MiB). Under
CI's load the outside stream alone exceeded 30 s (p99 3.1-5.1 s, up to 66 echoes past their 5 s
deadline). Fix (consensus:dc75b8b, test/transport/rotate_test.cc only): bytes_at is
`no_sanitize("thread")` (it fills a private buffer); the expected bytes are generated per 4 KiB chunk on
the stack and the received bytes are read with plain instrumented 8-byte loads (no atomics), byte by
byte only from the first differing word, so TSan sees every received byte (review R1: a memcmp, and
a heap allocation between the racing write and the read, each hid a race from TSan on macOS). No check, bound or size changed. At the fix TSan: outside stream 3.7-4.1 s, p99 echo
107-127 ms, held stream ok, rotate_aborted 0, 0 echoes not ok; 5 of 5 runs of both tests pass
(job cd2a7f, each ~13 s instead of 66-70 s). consensus:808386f also prints the outside stream's
elapsed ms. At base 97f4b87 both tests fail 2 of 2 (job 8fc56f). Docs: none needed (test-only).
Round 2 (release CI's ratio failure once the stream ran at full speed): a head-of-line wait on
the shared bulk loop, a defect in include/consensus/transport/connection.h writer() (`co_await
flush(); continue;`, :380 at main), not CPU scheduling. Numbers: pinning each bulk loop to its own
CPU leaves it (arm64 6 of 6 fail pinned); run-queue wait 0.0-0.3 ms (0%) in both windows; the
stall is one direction of the new link (host 1 to host 2, 35-58 ms) while host 2's end of it reads
one ~1 KiB record per ~4 ms with 6.5-13 KB unread (FIONREAD), because host 2's old-link writer
sent ~1.4 MB per 2 ms with 0 socket waits, refilling from on_drained without a loop turn. Linux
loopback's 4 MiB buffers rarely make a write wait (macOS's small ones do: Mac passes). Fix: the
writer yields after each write, as the reader does after each read (connection.h, one line).
CI diag at the fix, 36 of 36 pass: arm64 p99 outside 3.5-4.4 ms, during 1.7-2.3 ms (was 8.9-9.9
vs 35-43); stream time unchanged (202-232 ms vs 218-250). Test: connection_test writer_yields, at
most 1 feed between two loop turns at the fix (5 of 5), 50-76 at mutant writer-no-yield (probes
261227-064222-60e2fc, 261227-064229-1a6165). Doc: docs/mechanisms/host-connection.md, The
connection, and its Checks row.

## Rulings I made

- Round 2: used a diag workflow on the quest branch (3 Linux legs building only rotate_test, 3-4 min) and skipped ci.yml on this branch meanwhile, instead of a full CI per diagnostic push (~50 min, all legs): 3 diag runs cost ~10 runner-minutes each. Both reverted in consensus:237bedf.
- The fix's test, its mutant and the rule's doc are outside the quest's file set: test/transport/connection_test.cc (writer_yields, beside connection.h's own cases), test/transport/mutant_commit.py (writer-no-yield, the repo's mutant convention), docs/mechanisms/host-connection.md (the rule). They are the fix's own test and doc; the lead may move them or extend the file set.
- connection.h changed (one line): the lead raises the quest's risk per the round-2 ruling.
- Class swept (invariant: no coroutine on a connection's loop runs an unbounded unit of work without suspending). Sites: reader (yields per record, unchanged), writer (now yields per write), handshake and hellos (each waits on the socket, bounded by one hello), the host transport's feed (bounded by `feed`, 64 KiB, per on_drained). Only the writer broke it.
- Kept round 1's print of the outside stream's ms (808386f) out of the final diff with the other diagnostics: rotate_test.cc is main + dc75b8b's fix.

- Ran the baseline and fix timings as light jobs (strict stayed queued 15 min behind a light hold); the numbers are 17x and 6x apart, far above the noise.
- Cut the test's own per-byte cost instead of widening `by`: D152 forbids loosening a check, and this keeps every check and bound as written.
