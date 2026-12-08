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

- A1 A journal-level crash test: kill (no sync), restart and recover, serve a read of the recovered state, then a power cut (the page cache lost); the reopened group holds every record recovery served, in plain and full modes, over a seed sweep; it fails at journal-record-order's landed commit (a `--fails-without` job, with a passing run tagged A1).
- A2 strata's close-cut and refound sweeps that failed (job 261208-073236-710122, cuts 72, 75, 91, 94) pass with this journal (a job in strata with a `--ref journal=` override).
- A3 The sync is the minimum: a clean reopen (the previous process synced and closed) syncs nothing more; a mutant dropping the segment sync or the table sync fails A1 (one fails-without job per mutant).
- A4 [artifact] The cost: a reopen after a kill, before and after, strict, and that a clean reopen is unchanged, in `docs/mechanisms/` (the recovery mechanism's doc).
- A5 The suite passes.

## Contracts

journal's recovery guarantee: a recovered group serves only records that are durable. No API or
format change.

## Decisions

- Lead: its own quest, not folded into journal-record-order (which is finishing as scoped, D193).
  Lands after journal-record-order.

## May land early

None: a durability change; everything waits for the review.

## Tasks

None: one contributor.
