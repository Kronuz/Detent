# journal-delete-power-atomic: journal

State: working: attributing strata N3 failures at 416c509 against journal main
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

Round 2 jobs (journal at 416c509 unless named; strata at strata:55d559d8, journal ref 416c509):
- A1: 261207-044217-c779fc (crash_plain), -044220-c94271 (crash_finish_plain), -044223-7fc15c
  (crash_split_plain), -044226-3a0d51 (store_found delete_tear).
- A2: -044236-b4be76 (fails-without crash_plain at mutant/dpa-d1, journal:370af35),
  -044240-f9d424 (fails-without crash_split_plain at mutant/dpa-d2, journal:9f9dab6),
  -044243-34fb26 (full crash, crash_finish, refused), -044247-4c6afa (store_found power,
  power_one).
- A3 after (strict, 50 deletes): -044301-486b77 plain 1, -044306-694b0f full 1, -044310-6ecd28
  plain 2, -044313-17455b full 2; before at 1c7dab5: 261207-034053-0fb335, -034055-fbd39b,
  -034058-bdd0c8, -034100-e9dc87.
- A4: suite -044319-a5fdc7; CI on the pushed branch (416c509).
- Probes (strata, not criterion evidence): -044331-78598b plain power equal (A1b), -044335-a08f83
  plain power distinct, -044340-7953c4 plain kill, -044346-3ff6d4 full power, -044353-87bdb5 full
  kill, -044359-7ebfcd seeds 1-41 annotated (N3: count `marker 1`). Reviewer probes from my copy
  (.scratch/dpa/psrc, slot_files renamed): -044403-45d48d close_then_delete unflushed, -044410-b18ced
  split_before.

## Next

Round 2 reading (this session):
- All round 2 journal jobs passed or hold (c779fc c94271 7fc15c 3a0d51 34fb26 4c6afa a5fdc7;
  fails-without b4be76 f9d424); A3 benches read whole (numbers in host-delete.md Cost).
- The five strata probes 78598b a08f83 7953c4 3ff6d4 87bdb5 ran NO case ("refound: 0 cases",
  exit 1): the words were passed as one quoted argument. Void, not failures. Requeued split:
  261207-075410-e6fedc (A1b, plain power equal, 4 cases ok), probes -075657-89e682 (plain power
  distinct, 4 ok), -075659-a85650 (plain kill, 8 ok), -075702-e5ddf9 (full power, 8 ok),
  -075705-a6859e (full kill, 8 ok). d6d638 45c18e cd3563 ffcbcc: void again (zsh kept the
  words one argument), superseded by those.
- Docs-only commit journal:909f158: host-delete.md Cost and CHANGELOG (G1's rest).
- N3: 7ebfcd (416c509, seeds 1-41) has 0 `marker 1` refusals (226ccee 1a83ce: 115; main
  baseline 261207-075511-2caadb at journal a2f10bf: 365). Its 88 `marker 0` refusals are the
  close's tear. Per-cut diff against the main baseline: 363 refusals gone; new at 416c509: 49
  "records equal a replay", 37 "turn log lost", 20 ENOENT, 18 marker-0 refusals, 6 "artifact
  metadata", 2 "durable head below base", mostly at early cuts (before the delete), which run
  a second, uncut re-found after the restart (strata's "Serving old" path). Investigating one
  (seed 3, plain one power equal none, index cut 4) locally in .scratch/detent/
  journal-delete-power-atomic (strata at 55d559d8, journal a2f10bf and 416c509).

- Isolated (one case per process, seeds 1-41 x {two,one} x {none,quorum}, local, scratch
  isolated.sh): strata's crash test is order-dependent across cases in one process (seed 3 one
  none index 4-8 fails at main alone, passes after the other cases). Isolated, main vs fix:
  650 refusals gone; aborts (exit 134) identical, 24 cases at both; every other class identical
  except seed 17 two (none and quorum): index cut 1 replay, 2-5 turn log lost, 14-18 marker-0
  refusal, new at the fix. Traced: at those cuts the delete never ran before the cut (journal
  mutations at shut equal at both, 33 at cut 14, the delete's flush is the 34th). Tracing the
  files after the cut to find why the restart differs.

1. Attribute seed 17's index cuts; fix with a test if the delete's change causes them.
2. Evidence table; State ready for review.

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
