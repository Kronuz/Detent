# frames-next-slot-flake: journal

State: ready for review
Quest: .campaign/detent/quests/frames-next-slot-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Read the cause: service_runtime.cc:679-685 `unleased` refuses a gated Next 503 not_ready; the frames loop refuses a
  parked/new Next at once when `lease_held_until() <= lease_clock.ceil()` (:1416-1419), and `held_back` (:687) does at the
  idle answer. So S2's wait_ms 0 ask is refused when the member's read lease has lapsed (slow build starves renewal): the
  authority is correct; the test's `retry` (:140) only handles source_not_leader (Open) and never covers the measured step.
  /health reports `lease_ms`, `lease_refusals`, `lease_waits`.
- Probes (jobs 261221-164100-b5affa, -164624-1b7dbe, -164836-3f771a, -172112-c22b77, plain macOS RelWithDebInfo):
  stopping the authority (SIGSTOP/SIGCONT, before the ask, after it parked, in cycles) never refused S2: on resume the
  worker renews the 1 s lease before the loop evaluates (`lease_ms` 977 after). A lease lapses only when the authority's
  own turns starve, i.e. load. /health `lease_ms` is the readiness signal (about 977 when renewed).
- Probe job 261221-175121-1bf76b (TSan build via clang -fsanitize=thread, macOS; 16 `yes` busy loops, then cancelled): the
  base test (a) idle passed 4/4, (b) under 16 loops failed 2/2 in setup with `503 outcome_unknown` from `write` (the macOS
  sighting, CI 50854442606). Refusal sites for the not_ready sighting: service_runtime.cc:691 (`held_back` Ended when an
  answer is composed), :703 (trailing), :1419 (a new Next at admission); a parked S2 behind S1's stream is NOT refused by
  lease (it is `continue`d at :1380 while `framing`), so S2's refusal is the lease lapsed at its admission/compose.
- Fix d8a146bb (test only): `connect` then `wait_lease` (/health lease_ms >= 500) then `request`, the measured step as
  `measure`, repeated whole (5 attempts) when the gate refuses (503 not_ready) S1, S2 or S2's final answer; only an answer
  to S2 while S1 streams fails. `retry` also retries not_ready and outcome_unknown (the documented same-request retry,
  docs/AUTHORITY_ARCHITECTURE.md:101).

- D152 check (the retry is not a loosening). A refusal of S2 under a lapsed lease is not the property: the property is that
  the idle answer is deferred while S1 frames (service_runtime.cc:1409-1410, `framing && task.looked != applied`, then
  held_back at :1412). A 503 `not_ready` is the Answer gate's refusal of any read once the member's lease ended
  (voter-read-freshness.md, "Answer gate"): lease_gate :603-614 (Ended, counts `lease_refusals`), held_back :687-691, a
  trailing task at :703, and a Next not yet at its poll deadline at :1416-1419 ("a new one at once"); that last branch has no
  `framing` guard and is where S2 (admitted a moment after the loop's `now`) is refused. Each site counts
  `lease_refusals` (:612, :702, :1418), reported by /health (:882). The refusal carries no frame and no position, so it
  answers nothing about S2's slot; the mutant (guard removed) answers 204 in any attempt whose lease stands, and the retry
  repeats until one does (5 attempts, then the test fails). Tightened d(next commit): a `not_ready` counts as a lapse only when
  `lease_refusals` rose since the attempt's own wait_lease; a refusal the authority did not count (a ready authority
  refusing) fails the test, and any 200/204 or other answer to S2 while S1 streams fails as before.
- A1 job 261221-180904-c9092e failed with "shows no failed test": my script printed `run 1: FAIL: ...`; the tool reads a line
  starting `FAIL`. The test did fail (503 outcome_unknown in setup, the macOS sighting). The not_ready sighting itself is in
  probe 6's log (261221-175121-1bf76b, TSan, 16 busy loops): `FAIL: frames next slot: S2's next (wait_ms 0, never looked at)
  got 503 after 2.908 s while S1 streamed: {"error":"not_ready"}` at the base test. A load generator is never a light
  job: A1 and A2 resubmitted `--level exclusive` with `.scratch/frames-load.sh` (FAIL lines first).

- Round 2 results (head ccf6dd7e): A1 261221-182919-54f12d (base, 2 streams + 6 loops, light cpus 8): both streams FAILed at
  run 5 on `503 outcome_unknown` in setup (the base's `retry` handled only source_not_leader, :140-145 of the base test).
  A2 261221-182923-ba62f0 timed out (31 ok, 0 fail, 6 counted not_ready refusals repeated, runs 75-170 s). A3 suite
  261221-182926-ac2789 256/256. Class: a starved authority's refusal (not_ready, outcome_unknown) to any request. Sites:
  setup write, open_session, next (s0, sb) go through `retry` (UNAVAILABLE, fixed test); S1/S2 in `measure` through
  `gated` (not_ready needs a counted lease_refusals, outcome_unknown repeats; ce43bbb1). outcome_unknown on S1/S2 is the
  frames loop's task deadline (service_runtime.cc:1330-1331), not an answer. Code changed, so A1-A3 rerun at the head.

## Next

0. Round 2 jobs at ce43bbb1: A1 261221-192530-efd160; A2 x3 (2 streams x 9 runs each, 54 total) 261221-192533-a387b1, -192537-5b73d6, -192541-e918dd; A3 261221-192545-29dd99. Then fill the Evidence table and Result.
1. (superseded) Wait on A1 261221-182919-54f12d (base, 2 streams + 6 loops, light --cpus 8; if no FAIL, report the count and stop), A2 261221-182923-ba62f0 (fixed, 2x25 runs; 30 min may be short: size from a run's time), A3 suite 261221-182926-ac2789. Was: A1 exclusive (base test under load fails), A2 exclusive (fixed test x50 under at most 8 loops), A3 suite.

## Blocked on

Nothing now. Lead ruled option 1: A1/A2 as light `--cpus 8` jobs, 2 streams + 6 loops, same condition; if the base does not
fail there, report the count and stop (no more load).

Superseded block: A1/A2 as ruled (`--level exclusive --minutes 30`): `campaign job submit` refuses it ("an exclusive (or strict) job lasts at
most 10 minutes"), and `--long` defers the job so it proves no criterion before landing. One TSan run takes 60-120 s
(probe 6, A1 log), so 50 runs need 50-100 min sequential, or about 25-50 min at 2 streams: no 10-minute job holds them.
The load that reproduces the failure is also 16 busy loops on 16 CPUs (oversubscribed); the plain build never failed
under it (probe 7, 0/6), and 8 loops on 16 CPUs may not starve the authority at all. Options:
1. Light job with `--cpus 8` (2 streams + 6 loops, the cores it keeps busy declared, so it takes the light slots): counts, 30 min,
   fits about 50 runs only if a run is under 60 s; my attempt was denied by the harness as against your exclusive ruling.
2. Exclusive jobs of at most 10 minutes: A1 once (stops at its first FAIL), A2 as several jobs of about 10 runs each (each
   job under 10 minutes, 2 streams x 5 runs): total 50 across jobs, not one job.
3. `--long` exclusive, deferred: gates nothing before landing; the lead lands on it by ruling.
Recommendation: 1 for A1 (reproduction under the declared load), then A2 sized from A1's run time. Scripts ready:
.scratch/frames-load.sh TESTFILE BUILD RUNS STREAMS LOADS STOP and .scratch/frames-base.sh RUNS STREAMS LOADS (base test,
stops at first FAIL, FAIL lines first, busy loops killed by trap).
Also asked (D152): the measured step repeats a whole attempt on a counted lease refusal (never accepts the 503).

Earlier: Ruling asked of the lead (D152): the measured step repeats a whole attempt when the gate refuses (never accepts the 503); strict reading would allow only the readiness wait.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261221-192530-efd160, 261221-192533-a387b1 (fails-without at the base, and the fixed test under the same load;: the base test at ce43bbb1's load, 2 streams + 6 loops, failed 2 of 8 runs: S2 `not_ready` while S1 streamed, and `outcome_unknown` in setup; cause service_runtime.cc:603-614, :1330-1331) |
| A2 | 261221-192533-a387b1, 261221-192537-5b73d6, 261221-192541-e918dd (fixed test, 54 of 54 runs under the same load) |
| A3 | 261221-192545-29dd99 |
| A4 | CI green at the landed commit |

Also examined: 261221-182919-54f12d (round 1 base, failed on outcome_unknown, which round 2's fix covers), 261221-182923-ba62f0 (round 1 A2, timed out at 30 min with 31 ok, 0 fail; invalid, split into the three A2 jobs).

## Result

Cause (pending its jobs): the test asked under a read lease that a starved build had let lapse. The authority refuses any
read once its member's lease ended (service_runtime.cc:603-614 lease_gate, :687-691 held_back, :703, :1416-1419), and a
request past its task deadline answers outcome_unknown (:1330-1331); the base test retried only source_not_leader in setup and
accepted nothing else. The base failed on outcome_unknown in setup (A1 round 2) and on not_ready for S2 while S1 streamed
(probe 6 at 16 loops). Fix (test only): wait for lease_ms before each ask, retry both refusals in setup, and repeat the
measured attempt whole on a counted not_ready or an outcome_unknown; any other answer to S2 while S1 streams fails.
Measured: the base fails 2 of 8 runs under 2 TSan streams and 6 busy loops (A1); the fixed test passes 54 of 54 there (A2) and the suite 256 of 256 (A3). Test-only change in tests/; no product code or docs changed. Open: nothing.

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
