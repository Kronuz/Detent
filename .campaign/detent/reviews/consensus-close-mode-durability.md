# consensus-close-mode review: durability

Commit: consensus:138ee13
Verdict: CHANGES
Date: 2026-12-06

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

None by result: at review time every job at consensus:138ee13 was still queued (suite
261206-224730-455cec; cases 261206-224723-8911a3; mutants 261206-224737-e6f1cc, -224741-b58b40,
-224746-08b3da, -224751-4a412d, -224755-7e5258). Their commands are the right ones (each mutant
runs the case that names it); they must pass before landing. I read the test bodies for values:
`lazy_created_*` check the elected term, the host's status and `staged_close`, the manifest's
RFTHARD1 bytes and `live(g)`; `close_modes` checks staged versus committed per mode, joined, and
withdrawn by a reopen. They test values, not counts.

## What I checked myself

Probes in `.scratch/detent/review-consensus-close-mode-durability/` (`run.sh REF probe...`
exports REF, adds the probe cases to `driver_close_test.cc`, builds, and runs them). I ran them under
`quiet light` because 87 jobs were queued. Output is in `out-head.txt` and `out-main.txt`.

- `probe_founding_recovered_close` (R1): create with founding limits; the close releases. A
  new process recovers, reads and closes. At main (b2c59c5) the close releases and a third
  process holds the founding membership. At 138ee13 the second close goes into the table and the
  third process recovers without the founding limits: 2 failures.
- `probe_changed_configuration` (R2): close a created lone voter, then recover with another
  configuration id, or with voters {1,2}. At main both recovers are refused ("stored fixed
  configuration does not match"). At 138ee13 both are accepted: term 2 leader, or term 1 with
  voters {1,2}. 2 failures.
- `probe_created_close_cut` (R3): a power cut at each IO of a created group's close, both
  `Close::now` and `Close::deferred` followed by `commit_closes`, using faultfs `sector_cut`.
  Each mode reached the end after 6 cuts. Every recovery elected T + 1 and stayed lazy: 56
  checks, 0 failures. Recovery stays vote-safe at every cut point.

By reading the code:
- Risk 2: the bare-only, closed-only and closed-plus-later-batches paths all go through
  `recover` (worker.h:208-250) and `Recovery::supersede`. Its sequence check rejects batches
  that are out of order. Corruption is raised for a closed record held by a joiner, a closed
  record at S = 0, and a founding record replayed before a closed record. A crash before the
  founding record is durable still bootstraps.
- Risk 3: `closing` sets the Worker's mode each time a close joins (driver.h:515-521).
  `close_store` passes the mode to `store_.close` (worker.h:809). The default stays
  `Close::now`, and `leave` uses `Close::now`.
- Risk 4: `lazy_created_reopens` checks the log size by value: 2 records after each reopen and
  none after each close.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | defect | **A founding override closes instead of releasing once a new process recovers it.** `options_founding()` checks the Worker's `founding_`, which only `create` sets (driver.h:342, 363). `Driver::recover` never calls `found`, and lazy-noop.md says so itself. After a recover, `founding_` is null, `log_sequence_ == 1`, and the frontier is bare, so `closes_over_ballot` holds over an RFTINIT2 record. The close drops that record, and the next process rebuilds RFTINIT1 from the options, losing the founding roles and limits. The A3 mutant `ballot-close-ignores-founding` covers only a group created in the same process. | `probe_founding_recovered_close`: main passes; 138ee13 fails ("CLOSED into the table"; process 3: "membership has limits: no"). Code: worker.h:816-820, 838-841. | Make the decision depend on the founding record the log actually holds, not on the options. For example, Recovery records whether record 1 was byte-equal to `encode_initialization(configuration_)`, and `create` sets the same flag from `options_founding()`. Test: this probe as a case. Its fails-without is the current predicate. |
| R2 | yes | defect | **A closed created group no longer checks its options against the founding record.** The record keeps only term, vote and commit (RFTHARD1). Recovery rebuilds `initial_record()` from whatever options the new process passes. A changed cluster or configuration id, or a changed voter set, used to fail with Corruption because `initialization()` compared it with the stored record. It is now accepted silently with the old hard state. Voters {1,2,3} reopened as {1} would elect alone at T + 1, which breaks the group's quorum. A closed checkpointed group still checks its configuration in `decode_checkpoint`. | `probe_changed_configuration`: main refuses both; 138ee13 accepts both. | Carry a digest of the dropped founding record in the closed bytes (for example RFTHARD2 with 8 more bytes, 44 of journal's 64) and compare it with `encode_initialization(configuration_)` at recovery. The same digest can decide R1. Test: this probe, with both variants refused. Its fails-without is the current RFTHARD1. |
| N1 | no | gap | A close that joins after `close_store` has run cannot raise a staged mode to `Close::now`: the Worker's mode is read once. The docs say "any time before then". I did not probe whether a join can arrive between `close_store` and `finish_close` (when `g.io` or `g.watching` is pending). | driver.h:1216-1224 | Optional: complete such a joined `Close::now` after `commit_closes`, or document that it cannot happen. |
| N2 | no | gap | Pre-existing at main: a group created with a founding override whose founding record never became durable is bootstrapped again by a new process with the options' RFTINIT1 (`initial_record()` reads `founding_`, which is null after a recover). The founding is lost the same way as in R1. This quest did not introduce it, so it is out of scope. | worker.h:236-238, 837 | Separate quest; the same fix as R1 or R2 covers it once the founding is carried by the record or the options. |
| N3 | no | gap | The A3 claim "a founding override keeps the release" rests on `lazy_created_founding`, which closes only in the creating process. R1's test closes that gap. | test/driver_close_test.cc lazy_created_founding | With R1. |

## Not run

The suite, CI, sanitizers, and the contributor's cases and mutants (all queued; rerunning them
belongs to their jobs). Joiner groups (I only read that they keep the release). Multi-voter
created groups. More than one crash seed per cut in R3. Xapiand's consumer of `Driver::close(id, mode)`.
