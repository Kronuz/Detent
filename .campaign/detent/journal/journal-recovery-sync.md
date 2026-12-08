# journal-recovery-sync: journal

State: waiting on jobs 261208-083221-4e6295 261208-083223-d4c0fa 261208-083228-7e4f82 261208-083246-3b15c5
Quest: .campaign/detent/quests/journal-recovery-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Waiting on the round's jobs at journal:2446cb0 (d842da3 plus main's 804b671): suite
261208-083221-4e6295 (A1 passing run, A4), fails-without at mutants 261208-083223-d4c0fa
(served-turn-unordered, L7) and 261208-083228-7e4f82 (served-manifest-unsealed, O3), strata A2
261208-083246-3b15c5. Branch pushed.

## Next

1. Fold the jobs' results into Evidence; answer the durability review's findings.

## Blocked on

Nothing. The lead ruled option (a): the quest is re-scoped to the regression guard (A1 the served_*
sweep with the L7 and O3 mutants, A2 strata, A3 the doc, A4 the suite). Previous finding: journal
main 10168c3 already passes; journal-record-order's L7 (journal:08893ef) fixed strata's failure:
strata `crash full|plain kill later` at 10168c3 0 FAIL, 0 BLOCKED; with L7 removed full 16 FAIL,
plain 14 FAIL + 6 BLOCKED, job 261208-073236-710122's counts at a2f10bf.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | suite 261208-083221-4e6295 (the served_* entries, pending); fails-without 261208-083223-d4c0fa (L7), 261208-083228-7e4f82 (O3), pending |
| A2 | strata 261208-083246-3b15c5 (411c5956, --ref journal@2446cb0; the four sweeps), pending |
| A3 | `docs/mechanisms/recovery-sync.md` (journal:d842da3): what a kill leaves unsynced, the existing syncs that make it durable, "The minimum" (no sync added; a clean reopen makes the same calls) |
| A4 | suite 261208-083221-4e6295, pending |

Examined: 261208-082834-a66363 (suite at d842da3, passed; superseded by the merge),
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

## Rulings I made

- The plain-mode sweep flushes the device after the restart serves, as a consumer that needs a
  power-loss promise does: plain mode promises no acknowledged record over a power cut without it
  (sync-mode.md), so recovered records get the same promise as acknowledged ones, no more.
- A group the restart cannot recover (a found killed before its publication) counts as unserved
  and is not checked.
- No CHANGELOG entry: no behavior changes.
- The mutant runs use mutants.py with `-DCMAKE_BUILD_TYPE=Release` (the sweep in Debug may pass
  its 180 s bound).
