# consensus-close-mode: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-close-mode.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 (durability review CHANGES at consensus:138ee13, .campaign/detent/reviews/consensus-close-mode-durability.md):
fix R1 and R2 at consensus:ba2ab65. Local: every listed case passes; mutant trials in place.
Round 1's jobs at 138ee13 stand where their code is unchanged (close-drops-mode, close-last-mode).

## Next

1. Commit "ready for review", submit round 2's jobs, set State "waiting on jobs".
2. When they pass: Evidence table, Result, `campaign accept consensus-close-mode durability --confirm R1=<job> R2=<job>`.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261206-224723-8911a3 (close_modes, each mode over a created and a checkpointed group); mutants --fails-without 261206-224751-4a412d (close-drops-mode), 261206-224755-7e5258 (close-last-mode) |
| A2 | 261206-224723-8911a3 (lazy_created_close, lazy_created_reopen) |
| A3 | 261206-224737-e6f1cc (closed-founding-ignored, lazy_created_close); 261206-224741-b58b40 (ballot-close-ignores-founding, lazy_created_founding); 261206-224746-08b3da (ballot-close-ignores-log, lazy_created_founding) |
| A4 | 261206-224723-8911a3 (lazy_created_reopens: live(g) empty after each of three reopen+close) |
| A5 | [artifact] consensus docs/mechanisms/lazy-noop.md, sections "A created group closes over its founding record" and "Close modes", crash table rows |
| A6 | suite 261206-224730-455cec; CI on push |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. Recovery's bare closed record is handled in worker.h alone (storage.h is outside the file
   set): the Worker holds the batches the journal replays after the record (the journal calls no
   restore for a bare record, so its hard state is known only when recover returns), then
   replays the options' founding record at 1, `Recovery::supersede(S, closed)`, and the held
   batches. Merging the record after the batches was rejected: a same-term batch's entries
   would fail the Cursor's term check against hard state 0. Cost: a copy of the group's live
   records, only for this case.
2. The predicate is `Worker::options_founding()` (voter configuration, no founding override by
   encoding), shared with `initial_state()`; a joiner keeps the release. A bare closed record the
   options cannot rebuild (joiner), at S = 0, or after a replayed founding record is Corruption.
3. Joined closes: `Close::now` wins while the Store is open; the Driver sets the Worker's mode at
   each close's link, before the retirement turn. `leave` closes now.
4. A2's "parks": the group is in the table, the log holds none of its records, and
   `Host::park(0)` finds nothing of it (status stays closed).
5. `ballot-close-ignores-log` repatterned (the line moved); its killer is now
   `lazy_created_founding`, since a created group with the options' founding now closes.
6. docs/DRIVER.md is outside the file set: the mode is documented in lazy-noop.md (Close modes),
   the header comment and CHANGELOG.
