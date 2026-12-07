# journal-delete-power-atomic: journal

State: ready for review
Quest: .campaign/detent/quests/journal-delete-power-atomic.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 (durability review CHANGES at 226ccee: D1, D2, G1 blocking; N1, N2): journal main
merged (journal:c02e032, turn_log.h only), fix at journal:416c509.

- D1 (lead's ruling, review option 1): `delete_group` flushes the device as its first mutation,
  so no cut of the delete keeps an earlier unflushed commit of its slot torn. Class: an unordered
  table commit of the slot, unflushed, right before step 2. Transitions and tests (host_delete
  `crash`/`crash_plain`/`crash_finish*` kinds): the group's own close (`closed late`), its deferred
  close by `commit_closes` (`closed late deferred`), a slot mate's close (`closed, mate closed
  late`). Each sweeps cuts 1..20 (cut 0 is before the delete's first mutation: the close's own
  cut, see Rulings 7). Local: 0 failures at the fix; at mutant/dpa-d1 (journal:370af35, no flush)
  all three fail at cuts 1-6, 9-11, 17, 19 (114 checks). Reviewer probe close_then_delete
  unflushed at the fix: 0 lost of 210 (was 19 of 200).
- D2: `Host::Order` is `none` or `ordered`; an ordered commit's files' sync and its directory
  sync are both ordering points, so a split node's removal (and step 2's artifact removals)
  never reach the disk ahead of the renames. Class: an ordered commit followed by a removal.
  Transitions: step 2 with artifacts, step 2 without (test `crash_split_plain`, closed and
  released, both split the root: 0 failures), step 4 and the finishing open's commit (Rulings 8).
  mutant/dpa-d2 (journal:9f9dab6): 226ccee's before/around plus the flush.
- G1: group-lifetime.md power table remeasured (store_found power/power_one at the fix: 46/48/55/57
  mutations, torn 0); delete_tear text no longer says it fails. CHANGELOG and host-delete.md Cost
  wait on the A3 benches (docs-only commit).
- N1: host-delete.md Ordering now says the open needs no other order only after a power cut, and
  names the kill-then-power-cut open as open and pre-existing (261207-041454-4cd435 at the parent,
  full mode). No mechanism change. N2: the full-mode directory fsync is stated.
- failed_commit's fault stays the second sync_directory-kind op (the ordering point after the
  rename); the flush is op::flush_device.

Round 1 (226ccee) jobs: cancelled by the lead except 261207-033916-01819e (fails-without at
1c7dab5) and the A3 before benches at 1c7dab5 (0fb335, fbd39b, bdd0c8, e9dc87).

## Next

1. Submit round 2 evidence at journal:416c509; then State "waiting on jobs".
2. When the A3 benches finish: CHANGELOG entry and host-delete.md Cost (docs-only commit).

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. Xapiand's journal-delete-released (journal:cf2bebb) is an ancestor of journal:13f7578, already
   on journal main: no overlap left, no message sent.
2. Scope: order only the delete's commits (steps 2 and 4) and the open's commit finishing a
   recorded delete, not every `Host::commit` (review N5). Ordering every commit orders the close's
   commit too, which is what broke strata two-disk (a9da74, 1b6497).
3. Order enum on `Host::commit`, per call, not per-slot state like `founding_`: only the delete's
   own commits and `mark_lost`'s finishing commit (when it holds a deleted entry) pass it.
   `around` replaces step 2's directory sync with an ordering point only when artifacts follow;
   step 3's or step 4's directory sync makes the rename durable before the delete returns, so
   full mode pays no extra flush.
4. `journal_delete_bench` lives in test/delete_bench.cc: bench/ is outside the file set.
5. failed_commit now fails the second sync_directory-kind op (faultfs counts an ordering point as
   one), which is the one after the rename, as the case describes.
6. Not measured, for the lead: at journal main a plain cut may still keep the close's checkpoint
   record without strata's unflushed index commit at P_b (faultfs drops or keeps unordered pushes
   by coin; strata sweeps one draw, seed 1). If so, strata's D3 needs an index flush before the
   close; that is strata's, not this quest's. A probe needs strata's crash seed varied.
7. D1 is held from the delete's first mutation on. A cut before it, right after an unflushed
   close, is the close's own cut: plain mode promises no unordered commit, and ordering or
   flushing the close is what broke strata two-disk. The late-close kinds sweep cuts 1..total;
   the reviewer's probe still sweeps 0..total and passed at the fix (its seeds). Flushing inside
   step 2's commit (after the .pending sync) would leave cuts 1-4 reading the close's tear
   (seen locally), so the flush comes first and step 2 keeps its ordering point.
8. Step 4 never splits: entries encode fixed-width (host_table.h encode_shard) and step 4
   rewrites the shard step 2 wrote with only `mark` changed. The finishing open's commit splits
   only an oversized stored root; it takes the same `ordered` path as step 2, so it gets the same
   ordering point after its renames. No separate test.
9. The flush runs in every flush mode: Host cannot see the IO's mode (no IO query; completion is
   outside the file set). Full mode pays one more F_FULLFSYNC per delete; measured in A3.
10. Not taken (pre-existing, for the lead): the open's own unordered commits (lost marking,
    `settle_damage`) before the finishing commit can tear a slot under a plain cut, the deleted
    entry with it; and N1's kill-then-power-cut open. Both are documented in host-delete.md.
