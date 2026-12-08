# journal-recovery-sync: A recovered group serves only what recovery made durable: recovery syncs what it read

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-recovery-sync`.

## Outcome

Release scope, no lost data (D193). A process kill, then a restart whose recovery serves the group,
then a power cut, loses nothing recovery served: before a recovered group serves, journal's recovery
makes durable what it read (the log segments and the table it recovered from), as a database syncs
its files after a crash. Every journal consumer gets this without its own flush.

Found by xapiand's strata-refound-build fix round (msg-944; Xapiand:ad698aa9e, strata:411c5956):
strata job 261208-073236-710122 at journal a2f10bf loses the recovered target in plain and full
modes, with or without the consumer's own flush (cuts 72, 75, 91, 94). Recovery reads segments and
the table from the page cache the killed process left unsynced, serves them, and the cut drops them.

## Acceptance criteria

The contributor found (journal Blocked on, 2026-12-08) that journal-record-order's L7 fix
(journal:08893ef, the TurnLog constructor's ordering point over the killed process's last segment)
already makes what a restart serves durable: strata's `crash full/plain kill later` pass at journal
10168c3 (0 FAIL) and fail with L7 removed at job 261208-073236-710122's counts. The quest lands the
journal-level guard that was missing (record-order's killed_* cases accept either state).

- A1 The served_* sweep (kill, restart and recover, serve, power cut; plain and full) passes: every record a restart served survives the cut; it fails at the L7 mutant and at the O3 mutant (one `--fails-without` job each, with a passing run tagged A1).
- A2 strata's kill-then-power cuts that failed at journal a2f10bf (job 261208-073236-710122, cuts 72, 75, 91, 94) pass with this journal (a job in strata with a `--ref journal=` override).
- A3 [artifact] `docs/mechanisms/recovery-sync.md` names what a kill leaves unsynced and which existing syncs make it durable before a recovered group serves, and that a clean reopen makes no added calls (no sync is added).
- A4 The suite passes.

## Contracts

journal's recovery guarantee: a recovered group serves only records that are durable. No API or
format change.

## Decisions

- Lead: its own quest, not folded into journal-record-order (which is finishing as scoped, D193).
  Lands after journal-record-order.
- Lead, 2026-12-08: re-scoped to the regression guard (option (a) of the journal's Blocked on): the
  hazard is fixed by journal-record-order's L7; the old A1 (fails at 10168c3) and A4 (the sync's
  cost) cannot hold, since no sync is added.

## May land early

None: a durability change; everything waits for the review.

## Tasks

None: one contributor.
