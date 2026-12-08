# journal-recovery-sync: journal

State: waiting on jobs 261208-085030-5d2ead 261208-085034-63676c
Quest: .campaign/detent/quests/journal-recovery-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Resubmitting A1's two fails-without jobs at journal:2446cb0 (no code change): the earlier ones
(261208-083223-d4c0fa, 261208-083228-7e4f82) ran `test/mutants.py NAME`, which exits 0 when the
mutant is killed, so campaign read a kill as "passed without the fix". The new jobs build the
mutant in `--build` (`.scratch/detent/journal-recovery-sync/build-mutant.sh` in the home: applies
the mutants.py entry, builds the test in Release, restores the source) and run the plain test.

## Next

1. Fold the fails-without results into Evidence; answer the correctness review's findings.

## Blocked on

Nothing.

## Rulings I made

- The plain-mode sweep flushes the device after the restart serves, as a consumer that needs a
  power-loss promise does: plain mode promises no acknowledged record over a power cut without it
  (sync-mode.md), so recovered records get the same promise as acknowledged ones, no more.
- A group the restart cannot recover (a found killed before its publication) counts as unserved
  and is not checked.
- No CHANGELOG entry: no behavior changes.
- The mutant runs use mutants.py with `-DCMAKE_BUILD_TYPE=Release` (the sweep in Debug may pass
  its 180 s bound).
- The fails-without jobs apply the mutant from a script outside the checkout, not a `--build` mode
  in test/mutants.py: a commit there (tried as 195575d, dropped unpushed) made the suite and
  strata results "ran other code", which the lead ruled stand. A3's doc says "two kinds" of
  unsynced state over a three-row table; kept: the owned manifest rename is a namespace change
  of the owned journal's directory, the second kind.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | suite 261208-083221-4e6295 (passed at 2446cb0; its served_* entries, both modes); fails-without 261208-085030-5d2ead (L7 mutant, served_append full) and 261208-085034-63676c (O3 mutant, served_owned full), pending |
| A2 | strata 261208-083246-3b15c5 (passed; 411c5956, --ref journal@2446cb0; the four sweeps) |
| A3 | `docs/mechanisms/recovery-sync.md` (journal:d842da3): what a kill leaves unsynced, the existing syncs that make it durable, "The minimum" (no sync added; a clean reopen makes the same calls) |
| A4 | suite 261208-083221-4e6295 (passed at 2446cb0) |

Examined: 261208-083223-d4c0fa and 261208-083228-7e4f82 (mutants.py at L7 and O3,
"failed": mutants.py exits 0 on a kill, so the fails-without read it as a pass; the L7 log shows
76 FAIL lines; superseded by 5d2ead and 63676c), 261208-082834-a66363 (suite at d842da3, passed; superseded by the merge),
261208-082835-6708ed and 261208-082839-811061 (mutants at d842da3, cancelled: superseded).
Lead's message (merge 804b671 before evidence): done, journal:2446cb0; jobs at d842da3 cancelled
and resubmitted at the merge.
Lead's message (option (a), re-scoped criteria): done; the queued jobs all still prove a
criterion (suite retagged A1,A4 by `campaign verify --for A1,A4`, reused), none cancelled.

## Result

No journal code changes. d842da3 adds the served_* cases to test/record_order_test.cc
(CTest `journal_record_order_served_<case>_<mode>`: checkpoint, append, close, found, owned),
two mutants in test/mutants.py, and docs/mechanisms/recovery-sync.md (linked from
record-order.md, order 3). Local mutant runs: L7 removed fails checkpoint/append/found; O3 (owned
recover's sync_directory) removed fails served_owned (kills 8, 32); T13 (the open's first ordering
point) removed, or the new segment's preallocation sync_directory removed: every served case
passes, the names reach the medium through another sync of the same open.
