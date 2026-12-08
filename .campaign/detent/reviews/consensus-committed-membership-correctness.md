# consensus-committed-membership review: correctness

Commit: consensus:fd1fd92c42182798079d8533a6cd588161daf059
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

I read each log whole.

- A1, at fd1fd92: 261207-120357-217c8d (`driver_test committed_membership`, 31 checks, 0 failures),
  261207-120403-de0060 (`committed_membership_lone`, 9 and 0), 261207-120410-39d3f8
  (`worker_test --committed-membership`, 22 and 0).
- A1 fails-without, mutant `committed-membership-latest`: each run fails on a value check that
  names the committed membership. It is not a build failure. 261207-120416-fecaec fails 5 of 31
  checks ("m2 appended at 4, commit 2: the committed membership", the truncations, "recovered").
  261207-120422-f23438 fails "the appended change is only the latest". 261207-120429-3a175b fails
  "m1 appended at 2, commit 1", "m3 appended at 5 past the image" and "reopened".
- A2, 261207-120436-0b9bf2: 2000 seeds x 10000 steps pass. The check is not vacuous: the run
  proposed 1752 membership changes, applied 4412 committed memberships, and ran 2473 installs,
  5908 checkpoints, 17243 restarts and 228 replaced configuration entries. The check runs every
  step on the 1000 membership seeds.
- A2 fails-without, 261207-120442-446335 (mutant `core-committed-membership-latest`): it fails
  for the right reason, "seed 2: node 1 at commit 1: its committed membership is not its durable
  log's at 0", which is the new invariant's own message. The job runs in its own slot
  (`detent-consensus-committed-membership-core-mutant`, "not stamped", so fresh).
  `driver_mutants.py` copies `include/` and applies the pattern exactly once, and the job's `cp`
  puts the mutant `core.h` only into that checkout. That is sound evidence for R3: the shared
  quest slot never sees the mutant header.
- CI 47905035796: every job passes, TSan and ASan/UBSan included, except macos-x86_64, which was
  still running when I wrote this.

## What I checked myself

Scripts are in `.scratch/detent/review-consensus-committed-membership-correctness/`.
`run-probe.sh` builds `probe.cc` in place of `test/membership_test.cc` in its own slot.

- Probe job 261207-120904-c18e04 failed: 12 checks, 2 failures.
  - P1 passes. A follower's commit index advances from 0 to 4, past three Configuration entries
    at once. While that commit is only in `hard_` and its Persist is outstanding, `committed()`
    stays at 0 and `committed_membership()` stays the founding membership; they move together
    once the commit is durable. So `GroupState::committed` and `committed_membership` both read
    `durable_.commit_index` and cannot disagree.
  - P2 fails. See F1.
- Code read of `Core::committed()` (core.h:164) and `committed_membership()` (core.h:295). Both
  use `durable_.commit_index`, and `Driver::state` reads both from one Worker on the loop (R2
  holds).
- Code read of `note_truncate` (core.h:663), which erases only entries at or above the
  truncation point, and of `note_base` (core.h:664), whose checkpoint boundary is at or below
  applied, which is at or below commit.
- Code read of the retained-suffix install, which keeps the entries above the boundary and takes
  the base from the node's own log, and of recovery, where `note_append` replays the log and a
  missing base membership means the fixed voters.
- Code read of the lazy NoOp path, which `committed_membership_lone` covers.
- Docs: the DRIVER.md "Membership in GroupState" table matches the code on every row except the
  install row in F1's case.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | A non-retaining snapshot install whose image names no membership keeps the node's old base membership instead of the fixed voters. The type's contract is "absent, the fixed voters" (types.h:224), and recovery follows it, but core.h:795 does `if (operation.membership) { base_membership_ = *operation.membership; }`. The case: voter 5 is demoted and then promoted back, so the group's membership is the founding one again. The leader's image for founding voter 4 then names no membership (`snapshot_membership`). Voter 4 checkpointed while 5 was demoted, and after the install both `committed_membership()` and `membership()` still show 5 as a learner at commit 20. A reopen from the same install shows the founding membership, so the committed membership changes with no change in the commit index. That breaks A1's "a snapshot install restores the committed one" and the docs' install row. Attribution: the line predates the quest (consensus:70de859 core.h:795), and it also skews the latest membership, which the Core uses for quorums. The quest makes it visible as Xapiand's `members`. | Probe 261207-120904-c18e04 (P2): "installed in memory: committed membership {1V 2V 3V 4V 5L next 6}, expected {1V 2V 3V 4V 5V next 6}"; the same probe's reopen gives the founding membership. | In the non-retaining branch, set `base_membership_ = operation.membership ? *operation.membership : fixed_membership(configuration_);`. A joiner never reaches this branch, because `install_rejection` refuses an unnamed install for a joiner. Add a fails-without Core or Worker test shaped like P2, checking both memberships in memory against a reopen from the persisted state. |
| F2 | no | gap | The A4 suite job 261207-115241-07c592 hit its 30-minute light deadline at test 97 of 202 (exit 124, so the result is invalid). There were no failures before the stop. A4 has no local suite evidence at this commit, and the land gate holds it. | Its log: "reached its 30-minute deadline and was stopped". | Rerun the suite split, or with a longer bound. |
| F3 | no | nit | The simulation cannot reach F1: its changes never return the membership to exactly the founding one. No step demotes a founding voter, and every add raises `next_incarnation`. | simulation_test.cc:498-547 | Optionally, let the simulation demote and re-promote a voter so the A2 invariant covers installs that name no membership. |

## Not run

- macos-x86_64 CI, which was still running.
- TSan locally (CI's linux-tsan passed).
- A Driver-level reproduction of F1. The Worker drives the same Core in memory through
  `handle(Persisted)` and rebuilds `core_` only on create, recover and capture (worker.h:167, 239,
  254, 724), so the Core probe stands for the Driver path.
