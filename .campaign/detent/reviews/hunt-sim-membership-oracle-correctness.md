# hunt-sim-membership-oracle review: correctness

Commit: consensus:f9f3a195443ed9713575db037098f41ba784c632
Verdict: CHANGES
Date: 2026-12-29

## Evidence I relied on

- 261229-190512-5833f5 (A2 fails-without at mutant consensus:478313f): **failed** (exit 0). The
  log, read whole, ends `simulation: 2000 seeds x 10000 steps ... : ok` with 302 forced installs
  over a non-founding base: mutant install-keeps-base survives the head's check. A2 is not met.
- 261229-190506-37749c (A1/A3 at the head): passed, 2000 x 10000 in 66.4 s against the baseline's
  76 s (261229-190449-1884ac), so A3's 1.2x holds at this head.
- 261229-190518-c06349 (suite at the head): passed, 259 of 259 tests.

## What I checked myself

Scripts in `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-hunt-sim-membership-oracle/`:
`probe.sh FLAG...` patches the job checkout with `patch.py` and runs the simulation at 2000 x 10000.
The flags are `heal-check` (call `check_committed_memberships()` at the end of every `quiet_round`
in membership seeds), `old-check` (remove the quest's new block) and `keep-durable` (mutant 2: an
install that names no membership also writes the node's old base into its durable state, at
core_snapshot.h:123).

- 261229-192540-f03fb7, mutant 2 (keep-durable on 478313f) at the head's check: exit 0, **survives**.
- These ended after the first draft of this file. Each log was read whole:
  1. 261229-192542-2008bd, M1 with heal-check under the head's check: **killed**. It fails at seed 6:
     `node 3 at commit 17: its committed membership is not its durable log's at 17` and `... not the group's at 17`.
  2. 261229-192544-879cb7, M1 with heal-check under main's check only: **killed** at the same seed and
     node, by the old core-against-durable line alone. F1's diagnosis holds: the gap is where the check
     runs, not what it compares.
  3. 261229-192547-7b0d3f, M2 with heal-check under the head's check: **killed**: `node 3 at commit 17:
     its committed membership is not the group's at 17`. Only the new block fires.
  4. 261229-192549-9c8f2a, M2 with heal-check under main's check only: survives (exit 0). The new block
     is what kills M2, once the check runs in heal. 7b0d3f and 9c8f2a together are F2's fails-without
     pair.
  5. 261229-192551-3843a5, the head with heal-check and no mutant (the false-positive run): it was
     cancelled before it ran (it was superseded), so it is still owed.

Reading of the code (test/simulation_test.cc at f9f3a19):

1. Oracle independence (risk 1). `memberships_` is filled from configuration entries as any node
   applies them (simulation_test.cc:685, 1215). It does not come from the checked node's durable log.
   A base is always the index of some node's applied checkpoint, so every configuration at or below it
   is already recorded. "Newest entry at or below the base, else founding" (simulation_test.cc:1156-1157)
   is the configuration that index fixes. A change at the base index itself is found by
   `upper_bound`/`prev`. A change at base+1 in the same batch moves `at` above the base, where the
   existing `memberships_.find` check covers it. The library has no joint configurations: `leaving`
   is a field of the value, and `same` compares it.
2. Coverage (risk 2). `check_committed_memberships` runs only in `run()`'s step loop
   (simulation_test.cc:376). The forced unnamed installs over a demoted base happen in `heal()`, in
   `force_founding_install` (simulation_test.cc:402, 935-977), whose `quiet_round`s run no check. Every
   cycling seed is one with `seed % 6 == 0`, and those propose no change in `run()` (simulation_test.cc:355,
   370). `main` runs nothing after `heal()` (simulation_test.cc:1700). So the stale base the mutant
   leaves is never observed, by the old check or by the new one. Under M1 the durable base is correct
   (`state.membership` is computed by unmutated code) and the core's is stale. The existing first
   check, core against durable (simulation_test.cc:1152), would already catch that once it ran. The
   new block adds detection only where durable and core agree on a stale base, which is mutant 2, and
   M2 survives for the same reason.
3. False positives (risk 3). A node legitimately behind sits at its own base. The group's
   configuration at that index is fixed, so a correct node cannot differ from it. A joiner with no
   base is skipped and holds no membership by design (D5); a stale base needs a base, so the skip
   hides nothing. 37749c passes 2000 seeds. 3843a5 covers heal's rounds.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | A2 fails: mutant install-keeps-base survives the head. The check never runs where the forced unnamed installs happen (heal's `force_founding_install` and its `quiet_round`s), so neither the old check nor the new one observes the stale base. The hunt row's diagnosis ("compares each node with its own durable log") misnames the gap: it is where the check runs. | 261229-190512-5833f5 (failed: exit 0, `ok`, 302 forced); with checks in heal, M1 is killed at seed 6, node 3, index 17, under the head's check (261229-192542-2008bd) and under main's (261229-192544-879cb7); simulation_test.cc:376, 383-394, 397-402, 1700 | Run `check_committed_memberships()` through heal for membership seeds: at the end of every `quiet_round`, or at least after `force_founding_install` and at heal's end. Rerun A2's fails-without at 478313f (it must fail, naming the node and index), and remeasure A3 with the added checks. | committed membership checked at every state a node reaches | "" |
| F2 | yes | gap | this branch | No test fails without the new block. Under M1, main's core-against-durable check (line 1152) implies it at `at == d.base`. Its own value is a stale base held by both core and durable, and mutant 2 of that class survives. | 261229-192540-f03fb7 (M2 survives); with checks in heal, the new block kills M2 (261229-192547-7b0d3f) and main's check does not (261229-192549-9c8f2a); simulation_test.cc:1147-1158 | With F1's fix, add a second fails-without job at a mutant commit carrying core_snapshot.h:123 `keep-durable` (patch.py's text) on top of install-keeps-base. It must fail at the head and pass with the block removed: the queued probes 7b0d3f and 9c8f2a are that pair. | committed membership checked at every state a node reaches | "" |
| F3 | no | nit | main | `same` ignores `Membership::limits`, in this check and in the existing ones, so a base that kept old limits passes. The limits are inherited when absent (core_membership.h:67), so comparing them needs the resolved value. A hunt candidate. | simulation_test.cc:1141 | Compare the resolved limits (`limits_at`) as well. | committed membership by value | "" |
| F4 | no | nit | this branch | The base is checked only when no configuration lies in (base, commit]. A stale base under a newer committed entry stays invisible to `committed_membership()`, though `membership_at(index)` and `limits_at` still read it for indices below that entry. | simulation_test.cc:1155 | Optionally compare `n.core->membership_at(d.base)` with the group's at every check. | committed membership by value | "" |
| F5 | no | nit | this branch | The journal names consensus:83da21e. The branch head is consensus:f9f3a19. | journal "Doing" | Name f9f3a19. | journal | "" |

## Not run

- 261229-192551-3843a5 (the head with heal-check, no mutant) was cancelled. The fix round's own
  passing simulation run, with checks through heal, answers whether those checks raise a false
  positive in heal's rounds.
- The lease and driver simulations' membership paths (not in scope; the quest names simulation_test.cc's
  oracle only).
- Not CI. The quest's CI was still running at f9f3a19.
