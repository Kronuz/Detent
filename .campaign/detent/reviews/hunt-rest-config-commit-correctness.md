# hunt-rest-config-commit review: correctness

Commit: 9d348e7d240d
Verdict: APPROVE
Date: 2026-12-27

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- A1 261227-145149-528471 (exit 0): `quiescence_test cc` at 9d348e7.
- A2 261227-145152-d5a07e (exit 1, fails-without) at mutant consensus:6ec94b1. `git diff 9d348e7 6ec94b1`
  touches only include/consensus/core_receive.h and is the exact inverse of the fix hunk, so the
  mutant reverts the fix and nothing else. Its log shows FAIL on "no term moves", "holds the change,
  committed" and "the leader places the change" for both changes.
- A3 261227-145154-acf64b (TSan, exit 0). A5 suite 261227-145157-dde3db (exit 0).
- CI run 52169741195 at 9d348e7 was still in progress when I wrote this. Land gates on it.

## What I checked myself

The diff. core_receive.h:176-181 now rests the follower under `membership()` and no longer requires
`committed_membership() == membership()`. The rest needs `request.commit >= verified == last_index()`,
so line 175 sets `hard_.commit_index` to `last_index()`, and `membership_at(hard_.commit_index)`
equals `membership()`. The new condition is therefore the old one taken at the commit this frame
establishes rather than at the durable commit. It adds rests only when a Configuration entry lies
between the durable commit and the last index. It never removes one.

Probe job 261227-152857-9598f1 (head, exit 0) runs `run.sh` with `cases.inc` under
`.scratch/detent/review-hunt-rest-config-commit-correctness/`. The script appends the cases to
quiescence_test.cc and builds them in Debug. Probe job 261227-152858-e736e0 is the same probe at
mutant consensus:6ec94b1: p_promote FAILs there, then the probe harness aborts (`map::at`) because
the group re-elected.

1. Risk 1 (rest while the change is not yet durable, and later frames). These cases ran at the head:
   1. p_held holds three followers' persistence behind the commit frame of a limits change. All
      three rest with committed 3 < last 4. After the release each persists and applies through 4,
      stays at rest, and sends 0 messages in 2 x election_max.
   2. p_promote promotes learner 4 to voter. All four rest with no timer and the term is unchanged.
   3. p_replace promotes 4 with follower 3 `leaving`, the D3 window. The followers rest on the
      window's commit frame. The leader stays awake (leader_at_rest refuses `committed.leaving`,
      core_drive.h:73), removes 3, and every remaining replica holds and rests at the completed
      membership with the term unchanged.
   4. p_replace_leader has the leader leaving. The followers do not rest under a leaving leader
      (core_receive.h:181), the leader hands off, and replica 2 leads at term 2 with everyone at rest.
   5. p_remove removes a follower. The others rest, with 0 messages.

   No frame the follower must act on is missed. A frame that adds entries recomputes `resting_` to
   false, and `deliver()` (core_log.h:139) applies on Persisted whatever the rest state.
2. Risk 2 (the sweep). These sites read `durable_.commit_index` or `committed_membership()` and are
   all leader-side: core_drive.h:71-75, :136-147, core_membership.h:25-31, :54. leader_at_rest runs
   again after every step, Persisted included (core_lifecycle.h:122). The follower's rest and timer
   decisions read `membership()`: next_deadline core_drive.h:13, drive :101, LeaderGone's leader_node
   core_election.h:10. None of them compares against the durable commit any longer. The other
   durable-commit reads (core_lease.h:55, core_reads.h, core_snapshot.h) are leases, reads and
   installs, not rest or timer decisions.
3. Risk 3 (a missing election). In p_promote the leader crashes right after the promotion's commit:
   it is dropped and LeaderGone is raised for its node. Replica 2 elects 900 units later (the
   election timeout is 600-1200), at term 2, and commits with three of four voters. A follower that
   rests on the commit frame is woken the same way as at any other rest. The fix replaces a spurious
   election with the documented rest. It does not lose an election.
4. Risk 4 (the test). `cc` runs at three voters and a learner and checks values: membership,
   committed == last == before + 1, `resting()`, `next_deadline()` at its maximum, the term unchanged
   over 2 x election_max, and 0 sends. The mutant is exact (see Evidence).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | nit | this branch | `cc` checks rest after up to 20 heartbeat ticks, not on the commit frame itself. The mutant is killed by the term and log-position asserts: the spurious election happens inside that loop and the group rests again at the new term. The rest assert alone would not catch it. | 261227-145152-d5a07e log (no FAIL on "rests") | Optional: assert `resting()` at each follower right after `settle()`, before the tick loop. | follower rest under the commit the frame establishes | "" |
| N2 | no | nit | main | A removed member (p_remove's 3, p_replace_leader's old leader 1) is never sent the commit of its own removal. It stays awake at committed < last, with no timer and 0 messages. This is harmless and not from this change. | 261227-152857-9598f1 PROBE lines | None needed. | removed member's end state | "" |

## Not run

- CI at 9d348e7 (run 52169741195) was in progress. Witness followers and snapshot-installed members
  under a membership-change commit frame were not probed. The rest rule is the same code path, with
  no witness-specific branch at core_receive.h:176-181.
