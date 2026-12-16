# voter-read-freshness review: correctness

Commit: 9b2f14f2
Verdict: APPROVE
Date: 2026-12-16

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Re-review. The round at Detent:00ab3789 (CHANGES, F1 and F2 blocking, F3 a gap) reviewed a
per-request read round, which the read lease (D189) replaced whole. This round reviews the lease
mechanism as it stands at 9b2f14f2. Its code equals Detent:b049007e; the commits after it change
only the journal. Line numbers are for `src/detent_authority/service_runtime.cc` at b049007e.

## Evidence I relied on

- The suite: native 261216-031005-ea872f (250 tests, 249 passed, test_local_trusted_paths
  skipped). The D224 asserts-on gate 261216-043246-56b3f1 (same counts, `--no-tests=error`).
- A2:
  - Soaks: test_relay_service 0/20 (261216-030946-cd81a9), read_lease 0/12 (261216-030946-2d2f87),
    seal_stamp 0/8 (261216-030947-e40ebd), follower_trailing 0/12 (261216-030957-e8ccba).
  - G1's fails-without: trailing-lease-live, 261216-031002-d14827.
  - Seven fails-without at 0472eaa8. I read lease-unchecked's log (261215-223411-24f027): it is
    killed by `stopped`. The code those mutations revert is unchanged since 0472eaa8.
- A5:
  - The forced probe converged 8 of 8 (261216-030947-18dac6).
  - Partition: x50 (261216-030948-065b41) and TSan 25+25 (a32e8e, 76ba53).
  - Failover: x50 (261216-030948-3766d1) and TSan 25+25 (e7acd1, d161bb).
- A3: 261216-030947-911d0f and b5dc2f. These are relevant here only as F2's closure.
- CI run 49782803839 at Detent:8317019e (the head's code): every job passed but
  bindings-macos-15, which no runner ever picked up (infrastructure). That includes linux-tsan,
  linux-asan-ubsan, both macOS legs and the Linux legs.
- Consensus at the pin fbb69f5: I read only what the authority calls. That is
  `Worker::lease_until`, `held`, `runnable`, `steps_held` and `waits`, and
  `Core::lease_until`. The lease's safety argument is consensus-read-lease's.

## What I checked myself

Scripts are in `.scratch/detent/review-voter-read-freshness-correctness/`: `gate-mutants.sh`,
`gate-mutants-build.sh`, `open-unleased.patch` and `idle-unleased.patch`.

1. Probe 261216-050929-d2ba42 at 9b2f14f2 killed both mutants of the gate's Ended branch with
   test_relay_read_lease, each by the intended check:
   - open-unleased skips the Open's `held_back` (:1897). It is killed by `cut off: open answered
     200`.
   - idle-unleased skips the idle or seal 204's `held_back` (:1943). It is killed by
     `cut off: next answered 204`.
   - The unmutated test's other phases passed in both runs.
2. Code reading, by risk.
   1. **Freshness.** One gate, `lease_gate` (:641), runs at every answer site:
      - Open (:1897, before `open()`, which composes no state).
      - A Next's export (:1932, after `answer()` composes it).
      - The idle or seal 204 (:1943).
      - A parked Next at its member's lease end (:1946).
      - Layouts and files (`history_answer`, :2244, after `history_reply`).
      - Close takes no lease (:1887).
      - Errors that `plan_frames` throws map to 503 `source_behind` or
        `distribution_unavailable` (frames_export.cc:24), never to a 200.

      Only Leased answers; Trailing waits and Ended refuses. `lease_until` takes Detent's
      applied index, which is the consensus log index (node.cc:517). Core time, the Tick,
      `Receive::at` and the check all read one clock (`LeaseClock`):
      - BOOTTIME on Linux.
      - MONOTONIC_RAW on macOS, which counts sleep: macOS `clock_gettime(3)` says UPTIME_RAW
        is MONOTONIC_RAW without sleep.
      - MONOTONIC on FreeBSD (consensus-read-lease ruling 9).

      Ticks and frames round down and the check rounds up. Version 1 sessions, `/v2/read`,
      `/v2/result` and `/v2/distribution` refuse `source_not_leader` at a non-leader
      (:1674, :2280) and keep the leader's ReadIndex. Each wait site has a value test and a
      killed mutant:
      - Open, layouts, file, idle Next and frames Next: `trailing()`.
      - Follower Open and layouts at the snapshotted end: test_relay_follower_trailing.
      - The parked Next: `cut_off`, parked-next-unleased and parked-next-trailing.
      - Ended at Open and at the idle Next: this probe.
   2. **Liveness.**
      - A Trailing wait ends at the end it snapshotted (`still_trailing`, :779). A wait
        re-armed after the application moves reads a new end. At a cut-off member that end
        cannot grow, because no grant arrives.
      - An application in the pass sets `rescan` (:2439), and the next pass revisits frames
        tasks and `history_trailing`, so no wake is missed.
      - A refused task is settled and dropped within a pass. `steady()` of a past end is now,
        and is reached only once, so nothing spins.
      - D220 is a counter only (:2475). The sleep counts a held frame through `runnable()`'s
        `steps_held()`. A frame held while the Worker waits on its persist is woken by the
        storage completion. `output_pending` makes the owner yield (:2426), and the frames
        and completions it covers are taken at the top of each pass (:1258, :1280).
   3. **Leadership changes.**
      - The Core's follower lookup returns 0 on any term, leader or role change (core.h:336).
      - The vote guard and transfer rules are consensus's, and A5's partition and failover
        runs pass.
      - `election_min` (1,000 ms) is fixed in service_options.cc:317, so the lease's E is
        never a configuration value.
   4. **Concurrency.**
      - The new state shared across threads is the Peers clock lambda (:1075). It copies a
        `const LeaseClock`, whose `origin_` is immutable, and reads the clock statically.
      - `Task::trailing`, `history_trailing` and the lease counters are touched only on the
        owner. `publish_health` also runs on the owner.
      - TSan in CI and in A5 cover the rest.
   5. **Refusals and documentation.**
      - An Open refuses `source_not_leader`. A Next, layouts and files refuse `not_ready`.
      - A waiting history task answers `outcome_unknown` at its deadline and at the stop
        (:2253, :2625).
      - These names match the authority reference, docs/USAGE.md:203 and its two site copies,
        docs/status/namespace-s8.md and the design's "Answer gate" table.
3. Closure of the previous round's findings.
   - **F1 (blocking): closed.**
     - The round and its end-of-pass submission are gone.
     - test_relay_read_lease's `idle` bounds p50 at 20 ms for layouts, Open and `/v2/read`, at
       a follower, at the leader and at a lone voter. It passes in native 261216-031005-ea872f
       and in soak 2d2f87.
     - The leader ReadIndex's leftover, `output_pending`, has no mutant that can fail (ruling
       49). Probe 261216-003703-ec9dd6 measures its effect at about 1 ms.
   - **F2 (blocking): closed.** read_lease_measure runs, and every answer is 200 or 204
     (261216-030947-911d0f, b5dc2f).
   - **F3 (gap): closed.** The session gate's own Ended branch is killed at the Open and at the
     idle Next by probe 261216-050929-d2ba42. Its Trailing branch is killed by
     trailing-open-refused (261215-223425-4241f2). The lead may tag the probe as A2 evidence.
   - **N1 (nit): closed.** `fresh.waiting` and its 1 ms poll are gone with the round.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|
| F1 | no | gap | Closed: the idle round wait is gone, and the idle p50 bounds are value-tested | 261216-031005-ea872f, 261216-030946-2d2f87 | none | an answer waits for an unrelated wake | round 1 |
| F2 | no | gap | Closed: the A3 measure runs | 261216-030947-911d0f | none | evidence path | round 1 |
| F3 | no | gap | Closed: a mutant per branch of the session gate is killed | 261216-050929-d2ba42, 261215-223425-4241f2 | none | a lease gate site without its own fails-without | "" |
| N2 | no | gap | No test kills removing a trailing wait's sleep bound: `lease_clock.steady(task.trailing->until)` in `frames_until` (:1966) and in the history loop (:2486). In every test some other wake (heartbeats, the 250 ms health pass) reaches the owner first. Without the bound, a cut-off member's refusal can be up to 250 ms late. This is liveness only. | service_runtime.cc:1966, :2486 | Optional: a test of a waiting task at a member with no frames arriving, its refusal bounded below the health interval | trailing wait bounded by its lease end | round 9 (G1) |
| N3 | no | nit | The design says "FreeBSD's equivalent confirmed against its manual in the implementation round", still future tense. The code uses `CLOCK_MONOTONIC` there with no note. | docs/design/voter-read-freshness.md:60; service_runtime.cc:96 | Name `CLOCK_MONOTONIC` and consensus-read-lease ruling 9 in the doc | documentation | "" |
| N4 | no | nit | CI 49782803839's bindings-macos-15 never got a runner (infrastructure). Every other leg is green. | gh run 49782803839 | Rerun it, or land with `--no-ci` and that reason (the lead's call) | CI | "" |

## Not run

- A3's strict measures and their extra runs (261216-050002 through 050034, queued). The stale
  fails-without tags on A3 and A5 (journal Blocked on 3) are campaign records for the lead, not code.
- The consensus side of the lease (grants, vote guard, transfers, the staircase). That is
  consensus-read-lease's, and I took it as reviewed there.
- Linux, FreeBSD and the sanitizers myself: they are CI's. Suspend and resume of a host under a
  live lease: there is no harness for it.
- A membership change that lowers `C_q` below a trailing task's applied index would leave the task
  refusing at its snapshotted end although the member is leased again. I did not chase it: Detent
  runs fixed voters, and `C_q` does not decrease within one membership.
- This review ran as a subagent, not a session titled `detent · reviewer voter-read-freshness correctness`.
