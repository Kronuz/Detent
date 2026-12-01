# journal-clean-close: journal

State: working
Quest: .campaign/detent/quests/journal-clean-close.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Implementing in journal (worktree journal-wt/detent/journal-clean-close, branch quest/detent/journal-clean-close):
`Frontier::closed` (opaque closed hard state, <= 64 bytes) encoded in every manifest (new magics
KRNZJMC1/KRNZJMC2, field required, old KRNZJMF1/2 refused); `Store::close(closed, Close::now|deferred)`;
`Host::close_group(..., deferred)` stages on the host; `Host::commit_closes()`; the five window rules in
hold/park/delete_group/lose; restore accepts sequence > base only with a closed state.

## Next

1. Code + docs/mechanisms/clean-close.md, then host_test cases (A1-A3), sync_seam case (A4), mutants in test/mutants.py.
2. Jobs: A1-A4 targeted, mutants --fails-without, campaign verify --for A6.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. The closed hard state is opaque bytes (bound 64): the journal cannot read the bundle's hard state, so the
   later-wins merge is the consumer's (consensus); the journal's part is that every recovery path (table,
   restaged log record, new process, kill after reopen) hands the record's closed state back in `Frontier::closed`.
2. The frontier's `base_sequence` is unchanged by a superseding close (consensus's bundle checks its storage
   sequence against it); the record says `sequence > base_sequence` with a closed state, and the table entry's
   base (the host's record sequence) moves to the last record, so the log forgets the superseded batches.
3. `Frontier::closed` travels: a reopen restages it, later checkpoints carry it (harmless under later-wins).
   A close with no closed state still needs a checkpoint covering every batch.
