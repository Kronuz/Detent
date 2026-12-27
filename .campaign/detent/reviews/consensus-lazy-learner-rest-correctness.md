# consensus-lazy-learner-rest review: correctness

Commit: consensus:dde8c7ea980b
Verdict: APPROVE
Date: 2026-12-26

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- A1 261226-153609-248d29 (learner_rest passes at the head) and fails-without 261226-163039-924eeb
  (core.h at db609b5: 1000 wakes, 2000 frames, exit 1). Read its log.
- A2 261226-153623-81d31b; fails-without 261226-163044-c19346 (db609b5) and 261226-163048-bf880a
  (core.h at 3feda9a, no AppendNoOp wake). A3 69ec8e / 4b71e7. Suite 261226-163025-8de2a0.
- The "2 of 3 failed" probes at main: 9789c7 failed on `AssertionError` in the contributor's
  `phase1_probe.py`, efba1b on a `SyntaxError` in it; neither ran the test. 1109ae (the same test
  at 1a96d84's core) printed the same 1000 wakes / 2000 frames as 924eeb. Not a flake.
- CI 52012276383 attempt 1: linux-tsan fails only consensus_transport_rotate_stream-both, with the
  same two assertions ("the old link closed gracefully: no link failed or dead", "each end
  established the next") as main 9093b49's job 160622796093; both runs show 0 ThreadSanitizer
  reports and consensus_lazy_noop passing. Pre-existing, shown. Logs:
  `.scratch/detent/review-consensus-lazy-learner-rest-correctness/tsan-*.log`.

## What I checked myself

Scripts in `.scratch/detent/review-consensus-lazy-learner-rest-correctness/` (probe_cases.py +
probes.sh, without.sh, probe_loss.py + loss.sh), Debug builds.

1. Safety (risk 1). The rest predicate is one function, `leader_at_rest` (core.h:720-731), evaluated
   once per step (core.h:512). The change only widens core.h:722 with `!noop_deferred_`. Rest still
   requires commit == last, every peer (learners included; `peers_.size() == replicas().size()`)
   `matched == last_index()` and `told == commit`, a committed settled membership, and nothing
   staged or in flight, so a learner that is behind blocks rest. Given commit == last, the widened
   clause is the same as `reads_at_commit()` (core.h:1303-1307). `noop_deferred_` holds only under
   `defers_noop` (lone voter, core.h:887, 1957) or a reopen whose record passed `defers_noop`
   (core.h:412, 870). Every Event type (types.h:277) that can grow a resting lazy leader's log wakes
   it: Propose, ChangeMembership and Repair through `wakes()` (core.h:681-692) before the handler;
   AppendNoOp inside its handler after placing (core.h:1447). Staged proposals come only from
   Propose; the Tick paths at rest return `maximum` (core.h:436) except retirement and staged work.
2. One predicate (risk 2). Rest is decided at one site (core.h:512 calling core.h:720). Waking is
   `wakes()` plus in-handler wakes. Both forward (core.h:1457) and RequestInstall (core.h:1101) already
   use the in-handler shape, so AppendNoOp follows an existing pattern rather than adding a second
   mechanism, and a rejected AppendNoOp (Current, Busy, LogFull) leaves the rest alone. Probe
   r_noop_current: AppendNoOp at a resting non-lazy leader is Current, 0 frames, still at rest.
3. Membership liveness (risk 3), probe job 261226-165932-1e6efd:
   - r_promote: promoting the learner at rest answers NotReady, places at 4, both commit 4, then
     0 wakes, 0 frames and no term change over 100 timeouts.
   - r_remove: removing the learner at rest answers NotReady and places; then 0 leader wakes.
   - r_reelect_twice: a second lazy re-election over the resting learner rests again, idle.
   - r_read: a Read at rest is answered at 2 and the group rests again (1 wake, 2 frames).
4. Determinism (risk 4), same job and 261226-165932-79f309: learner_rest, learner_behind,
   new_learner and noop_at_rest each pass 200 of 200 runs at the head. learner_rest at db609b5's
   core.h fails 50 of 50, every run "1000 wakes, 2000 frames". Cluster runs on a synthetic deadline
   clock with no RNG (Tick carries a fixed `election_delay`).
5. Thread safety (risk 5): no new member state. `resting_` and `noop_deferred_` are pre-existing and
   read off-Core only through Worker accessors (worker.h:283, 298) as before. TSan CI attempt 1
   reported no race.
6. A stale learner (risk 3, the last part). r_learner_loss failed at first, so I probed further
   (261226-170412-12f969): a learner restarted with its journal cut below what it acknowledged, then
   the host's Wake. At the head and at db609b5's core.h alike, a non-lazy leader at rest (write=1,
   cut 1 or 2) heartbeats forever, about 100 frames per 10 timeouts, and the learner stays behind.
   The cause is pre-existing: the leader does not lower `matched` for a replica that lost
   acknowledged records, which Raft's storage model excludes anyway. A learner that restarts with
   its whole log (cut 0) catches up and rests at both commits. It is not introduced here (F3).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | gap | this branch | CI attempt 2 (linux-tsan, macos-arm64, macos-x86_64) was still running at review time. TSan's failure is shown pre-existing above. The macOS x86 abort (groups_test.cc:3172) runs with `quiesce` off (groups_test.cc:1194 default, core.h:721 returns false), so the changed clause and AppendNoOp's `resting_` branch cannot run there. Attempt 2 settles it, and `land`'s CI gate holds the quest until then. | CI 52012276383 | none if green | CI gate | "" |
| F2 | no | nit | this branch | quiescence.md:16-18 still says a leader rests once "its term's entry is committed", and its wake list (quiescence.md:25-26) omits AppendNoOp. The file is outside the quest's file set; lazy-noop.md and core.h:718-719 carry the exception. | quiescence.md:16-26 | Add "(a lazy leader holds none: lazy-noop.md)" and AppendNoOp, in this quest with the file set extended, or a follow-up | rest spec in one place | "" |
| F3 | no | defect | main | A replica that lost acknowledged log records is never repaired by a leader at rest after Wake: the leader keeps `matched` and heartbeats forever. Identical at db609b5's core.h for a non-lazy resting leader. Outside Raft's fault model; hunt candidate at most. | 261226-170412-12f969 | hunt row, if wanted | stale match index | "" |
| F4 | no | nit | this branch | lazy-noop.md says every event that grows the log "wakes it first", but AppendNoOp wakes after placing (correctly, so a rejection does not wake). | docs/mechanisms/lazy-noop.md:70-71 | "wakes it" | docs | "" |

Non-blocking notes:
- F-pre (the contributor's): confirmed in spirit. new_learner's learner stays awake with no timer. r_promote's promoted voter rested, so I did not reproduce a voter election in this path.
- A Read at a resting lone voter costs one heartbeat round to its learners (r_read: 2 frames). This was already so for a non-lazy resting leader, since `wakes()` includes Read.

## Not run

- CI attempt 2's three jobs (in progress).
- A Driver-level (`Driver::change_membership` -> AppendNoOp at rest) run with quiesce on: covered at
  Core level by noop_at_rest and by `wakes()` including ChangeMembership; no driver test with a
  resting lazy leader exists.
- A local TSan build (CI's).
