# agent-store-crash-tail: journal

State: ready to land: the six reruns at 7975f0956751 passed (profile 1c0638; A2 p100 base a 337.57 s; fix a-d 156.46 / 159.93 / 139.85 / 157.03 s over 5 runs each, every T7 line 57572 / 948 / 131 / 53 with 0 violations); the land's merge of main at e6d2c301 asks for the same reruns
Quest: .campaign/detent/quests/agent-store-crash-tail.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cause (A1, local profile; idle 28-31 s total, same test spent 765 s in catch-up under load): no sleeps, no
  fsyncs (sync calls are replaced by the model); the test is syscall-bound on the real directory and scales with
  contention. Phases idle (s): first 6.4, first rebuilt 6.2, catch-up 9.2, repair 6.7; loaded (job 261226-004349-923a44): 197.5, 87.1, 480.9.
  Sampled share at base (14.5k samples): Recording::reconcile 47% (a full directory scan with lstat + open/read/close of every file
  at every event, twice per fsync event), restore 18%, after_power_cut 12%, fingerprint (sha256 of every file per case) 4%.
- Fix: reconcile reads through held descriptors (fstat + pread), names inodes from readdir, one scan per sync event;
  restore uses open/write/close and mkdir 0700 (no chmod/ofstream); fingerprint keys by bytes, no sha. Same events and cases.
  Idle one run: 31 s -> 15 s (CPU 15 s). Counts identical at the fix: 57572 cases, 948 distinct, 131 republished, 53 repairs.
- Commits 36355dbd, 8d197b24. A3 suite 261226-025831-607621 passed (269/269).
- Round 2: the first A2 jobs (261226-025842-0ddf9d main, 261226-025845-590fc9 fix) ran to exit 0 but quiet invalidated both (CPU speed limit 66%, exit 124): superseded, their numbers are a hint. Redesigned: tests/support/crash_tail_ab.sh runs five concurrent copies beside a real `ctest -j8` of the suite (minus this test and reader_switch), one round per job, 4 jobs per side (labels a-d, 20 runs per side), strict --behavioral (a correctness run with its own p100 <= 300 s assertion at the fix; main is only recorded, a copy not done in 400 s is logged). Main's test files are swapped in by `git show e33da1f0:...` for the base build. A dry run at the fix (light, beside other agents' suites): p100 186 s, counts identical (57572 cases, 948 distinct, 131 republished, 53 repairs, 0 violations). A1: `profile` mode, one idle run with a stack sample, at both sides.
- Jobs (all strict behavioral, tagged A1,A2 except profile = A1, at c3b80261): profile fix 261226-041120-914a12, base 261226-041124-eec807; A2 fix a-d 261226-041131-8c7517 -041136-44ffdb -041142-e3eac8 -041148-064112; A2 main a-d 261226-041134-918e89 -041139-1df178 -041145-ebe582 -041151-c3b53b.
- Session 3 (resumed): merged main (9db2fc6e). Jobs read: A2 fix 8c7517 p100 337.84 s, main 918e89 342.79 s (same counts, 0 violations); all 5 runs of a job end within 0.3 s and the slow phase ends at ~331 s in both: the test's progress rate under that load is ~1/25-1/35 of idle until the load lifts. Profile 3843d0 sampled the `time` wrapper (fixed). CI failures at 9f174bdc: bindings-macos-15 only, "job was not acquired by Runner" (infrastructure).
- 96251d50: per-phase `spent` lines (wall, user, sys, voluntary/involuntary switches; wall/CPU and calls for restore, scan, recover, record). Local idle at 96251d50 (light, beside other agents): restore 5.4 s x1163, scan 2.6 s x18779, recover 2.5 s x948, record 5.4 s x214 (scan included), in-memory model ~5 s, of 18.5 s. Loaded shares: job 261226-070121-c11444 (strict behavioral, 5 runs beside ctest -j8, at 96251d50; its p100 assertion is expected to fail, it is a measurement).
- fd0c5420: restore keeps names already holding their bytes alone and rewrites/creates/unlinks only the rest (1163 restores: 5.4 s -> 1.6 s locally); fingerprints computed once per cut. Local: 12.9 s, counts identical. test_local_paged_publication_artifacts (other power_cut user) passes locally. Measurements at fd0c5420 (strict behavioral): loaded 261226-072217-bde7cf, idle profile 261226-072218-8b12e3 (both cancelled, superseded by cd2c5c11's).
- Loaded shares at 96251d50, job 261226-070121-c11444 (5 runs beside ctest -j8, p100 336.28 s, counts identical): per run restore ~172 s wall / 10.7 s CPU, record ~94 / 9.1 (scans 4.6 / 3.6 of it), recover ~58 / 4.7, cut (model) small; the repair phase (load gone) 5.2 s. Reads (scans: readdir, fstat, pread) do not stretch; every mutating filesystem call does (restore 120 calls 54 s wall, 1.6 s CPU in `first, rebuilt`). The test waits off the CPU on filesystem changes while the suite syncs, not on CPU, sleeps or its own fsyncs (none: the seam replaces them; the store calls no unseamed fsync).
- 689c075c restore rewrites only differing spans and times reads/unlinks/creates/rewrites; cd2c5c11 times the recorded store's work per primitive label. Local run beside other agents' load: create temporary 12.7 s wall / 0.7 CPU x2483, link 11.0/1.4 x1994, unlink temporary 10.9/0.4 x2377, write temporary 6.5/0.2 x2483, unlink orphan 6.3/0.8 x1077; restore creates 5.5/0.4 x1602, unlinks 1.8/0.1 x335: each change waits 3-5 ms.
- Jobs at cd2c5c11 (strict behavioral): 261226-074319-fc17d3 one copy beside ctest -j8, 261226-074321-39eb69 five copies: both cancelled by the tool when c36b9a6f moved the head (cited under Doing, not Evidence).
- c36b9a6f: Workers runs the matrix's recorded restarts and recoveries on 4 threads, each in its own directory; matrix() decides every case on the calling thread; each distinct recovery opens once (first cut with its key), waiting cuts are checked when it ends. Recording::current is thread_local, the store hook is installed once, timers share a mutex. Local (beside other agents): 8.1 s wall (user 11.8, sys 15.2), counts identical. Probe 261226-075103-226f06 (5 copies beside ctest -j8, strict behavioral). Local TSan build (-fsanitize=thread, test and its libraries) ran clean: no reports, counts identical. test_local_paged_publication_artifacts passes.
- Probe 261226-075103-226f06 at c36b9a6f (5 copies beside ctest -j8, strict behavioral, exit 0): p100 196.21 s over 5 runs (195.8-196.2), counts identical (57572 / 948 / 131 / 53, 0 violations); before at 96251d50 (c11444) p100 336.28 s, main (918e89) 342.79 s. A2 a-d and the A3 suite queued at c6b36631 (same code); branch pushed at b0b88a1b.

## Next

1. Read A2 a-d (261226-080212-470562 -080214-73cd44 -080216-b0035d -080218-9c9de1): p100 over the 20 runs <= 300 s and every T7 line 57572 / 948 / 131 / 53; add their phase walls to the A1 table; read the A3 suite 261226-080220-d25488 and CI at b0b88a1b (linux-tsan runs the threads).

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | before: 261226-070121-c11444 (at 96251d50); after: 261226-075103-226f06 (at c36b9a6f) and the A2 jobs' spent lines; table below |
| A2 | fix a-d at c6b36631 (code of c36b9a6f): 261226-080212-470562, 261226-080214-73cd44, 261226-080216-b0035d, 261226-080218-9c9de1; main: 261226-041134-918e89 (p100 342.79 s, same counts) |
| A3 | suite 261226-080220-d25488 |

Other jobs examined: 261226-041120-914a12 and 261226-041124-eec807 (profile, failed: sampled the `time` wrapper), 261226-041131-8c7517 (A2 at c3b80261, p100 337.84 s > 300, failed by design), 261226-043923-3843d0 (idle profile, wrong pid), 261226-070122-211893, -072217-bde7cf, -072218-8b12e3, -074319-fc17d3, -074321-39eb69 (cancelled: superseded). CI at 9f174bdc failed only bindings-macos-15: runner not acquired.

A1, cause per phase (run 1 of each job; wall s, then the work's wall/CPU s summed over threads; CPU is user+sys):

| Phase | before c11444 (96251d50, 1 thread) | after 226f06 (c36b9a6f, 4 threads) |
|---|---|---|
| first | 37.7: restore 19.0/3.2, recover 7.4/1.5, record 9.9/2.0 (scans 0.9/0.8) | 43.0: restore 64.1/3.4, recover 51.8/3.1, record 53.5/3.0 |
| first, rebuilt | 146.5: restore 54.4/1.6, recover 29.3/1.1, record 61.6/2.7 (scans 1.4/1.0) | 30.4: restore 27.3/0.9, recover 26.2/1.4, record 64.0/3.3 |
| catch-up | 146.2: restore 97.9/4.5, recover 20.7/1.5, record 25.6/2.3 (scans 1.6/1.1) | 99.2: restore 169.7/3.7, recover 105.8/3.0, record 112.7/4.1 |
| repair | 5.2 (load gone) | 21.8: 22.4 + 18.3 + 35.2 of work |
| run | 336 s wall, 30.1 s CPU | 196 s wall, 37.8 s CPU |

What each phase waits on: filesystem changes while the suite syncs. Under load each create, unlink, link and write waits 3-30 ms off the CPU (restore 120 calls 54.4 s wall for 1.6 s CPU); reads (scans: readdir, fstat, pread) and the in-memory model do not stretch. Not a fixed sleep (none), not the test's own fsyncs (the seam replaces every one; the store calls no unseamed fsync), not crash-loop processes (the test is one process), not CPU (9% of wall on the CPU). Cases are unchanged. The fix overlaps the waits: 4 threads carry the restarts and recoveries (work/wall 3.9x in `first`), and restore changes only the names that differ (a local `first`: 446 restores make 3808 creates, 705 unlinks and 1438 span rewrites, where each used to unlink and recreate every file).

## Result

test_agent_store_crash keeps its matrix and checks and finishes in 196 s (p100, 5 copies beside ctest -j8, probe 226f06) from 336-343 s at the earlier fix and main; A2's 20 runs (470562, 73cd44, b0035d, 9c9de1; 5 concurrent runs each beside ctest -j8): p100 188.27, 198.01, 186.61, 178.54 s, all within 300 s; every T7 line 57572 cases / 948 distinct cuts / 131 republished / 53 repairs / 0 violations. The suite d25488 passed. After the merge from main (d4174611) the tool reruns A1/A2 at the merged head. Changes (tests/support/power_cut.hh, tests/detent_agent/test_agent_store_crash.cc, tests/support/crash_tail_ab.sh): round 1's cheaper scans and keyed cases (36355dbd, 8d197b24); restore changes only what differs (fd0c5420, 689c075c); per-phase spent lines and per-primitive times printed by the test (96251d50, c0a9e96a, cd2c5c11); Workers runs restarts and recoveries on 4 threads (c36b9a6f). The file set has no docs path, so the how-it-works note is the Workers comment in the test and this journal. Leaves open: each change still waits under a syncing suite; more threads would overlap more.

## Rulings I made

- A2's load stays the previous contributor's: 5 concurrent copies beside `ctest -j8` of the suite (minus this test and reader_switch), one round per job, 4 jobs; stricter than one copy per suite.
- Workers: 4 threads, fixed (each mostly waits off the CPU; under ctest the test still counts as one slot). Control flow (which cuts, which nested runs, `seen`) stays on the calling thread, so the counts are one thread's; the last check's message is now "a recovery reverted a served table or opened one never published" with its case.
- restore keeps a name that holds its bytes alone (regular, one link, 0644) and rewrites a differing span in place: the directory a store opens holds the same names, bytes and modes; an unchanged name keeps its inode, which no check reads.
- The diagnostics (spent and primitives lines) stay in the test's output: they cost two clock reads per timed call.
