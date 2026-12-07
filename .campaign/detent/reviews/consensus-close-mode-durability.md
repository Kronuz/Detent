# consensus-close-mode review: durability

Commit: consensus:ba2ab65
Verdict: APPROVE
Date: 2026-12-06

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Re-review of consensus:138ee13..ba2ab65 for R1 and R2 of the review at consensus:138ee13 (CHANGES).
I reviewed the whole created-group close lifecycle, not only the fix's diff.

## Evidence I relied on

None by result: at review time every job at ba2ab65 was still queued. That covers the cases job
261206-232701-4754f1, the suite 261206-232734-3ca6e7, and the A3 mutants 261206-232706-94d7f5,
-232711-90974c, -232715-b591ca, -232720-2fd46a, -232725-cd1bc6, -232730-99111b, and
-224741-b58b40. They must pass before landing, which the land gate already enforces. I read the
mutant patches against the source. Each pattern matches ba2ab65's text exactly, and each new
mutant fails the case that names it:

- `founding-from-options` judges the founding by `initial_record()`. Process 3 of
  `lazy_created_founding_recovered` runs without a founding, so it closes into the table.
- `founding-ignores-log` leaves `options_founded_` false. `lazy_created_killed`'s close is then
  released.
- `closed-configuration-unchecked` makes both `refused_configurations` and `closed_hard` fail.

## What I checked myself

The probes are in `.scratch/detent/review-consensus-close-mode-durability/`. `run-all.sh REF`
builds `driver_close_test` with `probe_common.cc`, `probe_commit.cc` and the new
`probe_cycle.cc`, then runs the binary's default case set. I ran it under `quiet light` at
ba2ab65; the output is in `out-ba2ab65.txt`. Every probe passed, and so did the 2789 checks of
the default case set, the contributor's new cases included.

- Risk 1, R1: `probe_founding_recovered_close` passed at ba2ab65 and failed 2 checks at 138ee13.
  Process 2 releases the group, and process 3 holds the founding limits. The new
  `probe_founding_killed` creates with limits and kills the process before any close. Process 2
  recovers without the founding and closes: the group is released, and process 3 holds the
  founding. By reading the code: `options_founded_` is set only from the bytes at sequence 1
  (the append at worker.h:618, the replay at worker.h:213), or set true over a closed bare
  record (worker.h:248). A Worker is built for each open (driver.h:214), so the flag cannot
  carry over from an earlier open.
- Risk 2, R2: `probe_changed_configuration` passed at ba2ab65 and failed 2 checks at 138ee13. A
  changed configuration identity and voters {1,2} are both refused with "stored fixed
  configuration does not match". That is main's text (storage.h:284) and main's outcome
  (`out-main.txt`). `lazy_created_configuration` adds four more cases: another cluster, another
  local voter, a reopened and killed group, and a group closed again.
- Risk 3, format: RFTHARD2 is written only by `encode_closed_hard` (worker.h:811) and read only
  by `decode_closed_hard`, with `configuration_`, on both recovery paths (worker.h:231, 247). It
  is 40 bytes, under journal's `maximum_closed` of 64. The digest is the CRC of
  `encode_initialization(configuration)`. For a checkpointed group, that is the same byte
  comparison `decode_checkpoint` already makes (checkpoint.h:85), so it refuses nothing new
  there. Three cut sweeps used `sector_cut`:
  - `probe_created_close_cut` (R3 rerun), now and deferred: 56 checks, 0 failures.
  - `probe_cut_refusal`: each mode reached its end after 6 cuts. After every cut, a copy of the
    disk recovered with another configuration identity or voters {1,2} was refused, whichever
    record survived (the founding record or RFTHARD2). The group's own options then elected
    T + 1, lazy: 112 checks, 0 failures.
  - `probe_reclose_cut` cut the second close, after a reopen at T + 1. It reached the end after
    6 cuts. Every cut refused the wrong configurations and then elected T + 2, lazy: 59 checks,
    0 failures.
- Risk 4: A1, A2 and A4 still hold. The default set passes `close_modes`, `lazy_created_close`,
  `lazy_created_reopen`, `lazy_created_reopens` (2 log records after each reopen, none after a
  close) and `lazy_created_founding`. For A3, the old mutants' patterns were updated to the new
  text, and they still mutate the same decisions.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | no | defect | Fixed. The close decision now uses the founding record the log holds, so a founding override is released in every process. | `probe_founding_recovered_close` and `probe_founding_killed` pass at ba2ab65. Tests: `lazy_created_founding_recovered` and `lazy_created_killed`. Mutants: `founding-from-options` and `founding-ignores-log` (queued). | Done. |
| R2 | no | defect | Fixed. RFTHARD2's configuration digest refuses another identity, cluster, voter set or local voter with main's error: in the table, after a reopen, after a second close, and at every power cut of either close. | `probe_changed_configuration`, `probe_cut_refusal` and `probe_reclose_cut` pass. Tests: `lazy_created_configuration` and `closed_hard`. Mutant: `closed-configuration-unchecked` (queued). | Done. |
| N1 | no | gap | Closed by documentation. A close that joins after `close_store` keeps the Store's mode; lazy-noop.md and driver.h:492 say so. | docs/mechanisms/lazy-noop.md, Close modes | None. |
| N2 | no | gap | Still open and not introduced by this quest. A founding group whose founding record never became durable is bootstrapped again from the options' RFTINIT1. | worker.h:236-238 | A separate quest. |
| N4 | no | nit | A closed bare record held by a joiner is now refused by the digest alone, because the explicit joiner test is gone. A joiner's `encode_initialization` has 0 voters, so its digest can only collide (2^-32). No code path writes such a record. | worker.h:245-247 | Optional: keep `configuration_.voters.empty()` in the Corruption test. |
| N5 | no | nit | `include/consensus/storage.h` is outside the quest's file set (campaign status warns about it). This is the lead's call. | `campaign status consensus-close-mode` | Widen the file set. |

## Not run

- The suite, CI, sanitizers, and the contributor's case and mutant jobs: they were queued, and
  they belong to their own jobs. My local run of the default case set is not that evidence.
- Multi-voter created groups.
- More than one crash seed per cut.
- Xapiand's consumer of `Driver::close(id, mode)`.
- A cut during a founding group's released close. The released path is unchanged.
