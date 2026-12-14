# journal-append-one-barrier: journal

State: waiting on jobs 261214-003007-78092a 261214-003012-2e62af 261214-003020-23911b 261214-003024-a81a46 261214-003029-6af4a6 261214-003034-baa133 261214-003038-ff39a2 261214-003043-63b6f1 261214-003048-a015e3 261214-003100-36c087 261214-003104-da3654 261214-003108-2cac64 261214-003253-22f7e6 261213-235452-f7ee1f
Quest: .campaign/detent/quests/journal-append-one-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 at journal:bd74275 (pushed): the durability review's fixes
(`.campaign/detent/reviews/journal-append-one-barrier-durability.md`).
- R1 (D213): `Frontier::truncated` (`Truncation{bytes, batches}`), set by the owned recover
  before it truncates; tests by value in owned_tail (every image, the reviewer's 2,048-byte case,
  the clean reopen's zero) and journal_test `corruption` (per flip, per truncation, damaged batch
  before a lost header). Mutant `recover-drops-report`.
- D214: already held at d2f0907 (AppendMutation sets `owner_->failed`; append_failures checks
  "failure prevents subsequent acknowledgement" for every operation, the sync included). Added
  `owned_failed_barrier` (faultfs EIO on the barrier, before and after it ran) by value, and
  append.md "A failed barrier".
- R2, R3, R5: append.md, CHANGELOG, ARCHITECTURE reworded. R6: mutant `recover-at-manifest`
  (recovery rule reverted) for a fails-without on owned_append full.
- Iteration probe 261213-235452-f7ee1f (unversioned, own slot): owned_tail, owned_failed_barrier,
  journal_test at bd74275's tree.

## Next

1. Read each round-2 job whole when it finishes (grep FAIL; fails-without must show FAIL lines
   that name the report or the recovered state), and f7ee1f, da3654 (each window placement must be
   `Corruption`).
2. Write A4's numbers into append.md "Cost" (Xapiand reference 261207-143746-fbaa2b), a docs-only
   commit after the measurement is cited.
3. CI on the pushed branch (bd74275 pushed).

## Blocked on

- Lead: none of the quest's jobs has run since 21:34. A4's exclusive 261213-213422-96e016
  (d2f0907) is claimed and built, waiting for its hold, while `pmset -g therm` shows
  CPU_Speed_Limit at 30 (briefly 100 at 00:20; `quiet check`: "strict and exclusive holds wait for
  100"). It holds the quest's build slot, so every light job of the quest queues behind it. The
  permission classifier refused me `campaign job cancel` on it. Recommendation: cancel 96e016 and
  the reviewer's stuck 261213-220503-b42d25 (both superseded at bd74275 by 36c087 and da3654),
  and let round 2's light jobs run before 36c087's exclusive hold.
- Lead: ARCHITECTURE.md is outside the file set (`campaign brief` flags it, from round 1); R3 edits
  it at your instruction. Add it to the file set or rule.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] journal `docs/mechanisms/append.md` (barriers before/after, recovery rule, record-order rows O1, O3, O4), first at journal:827c4a8; the truncation report, the failed barrier and the sector assumption at journal:bd74275 |
| A2 | 261214-003007-78092a (owned_append, owned_tail, owned_failed_barrier, served_owned at head); fails-without 261214-003043-63b6f1 (owned_append full at mutant recover-at-manifest, the recovery rule reverted, R6) and 261214-003048-a015e3 (owned_tail full at mutant recover-drops-report, R1); mutants 261214-003020-23911b (append-accepts-torn), 261214-003024-a81a46 (damage-reads-as-tail), 261214-003029-6af4a6 (header-unbound), 261214-003034-baa133 (recover-skips-barrier), 261214-003038-ff39a2 (recover-drops-report) |
| A3 | 261214-003012-2e62af (owned_barrier at head); fails-without 261214-003253-22f7e6 (owned_barrier full with the append's second barrier restored, mutant append-second-barrier) |
| A4 | 261214-003100-36c087 (exclusive, before c0e0e75 / after, plain and full, three pairs, raw floor) |
| A5 | 261214-003108-2cac64 (suite at bd74275); CI on the pushed branch (TSan, Linux) |

Other jobs:
- Round 1 at journal:d2f0907, still pending when round 2 was submitted (none has run: the
  exclusive A4 96e016 held the quest's slot under a CPU speed limit of 30): 00b4c9 (sweeps),
  4895ca (fails-without at 08f8234), 66a3dd, b40365, 83944b, 312fe1 (mutants), 96e016 (A4).
  Superseded by round 2's jobs above; read whole if they finish.
- 261213-213325-f93dc6: A3's round-1 fails-without at journal:08f8234 (18 FAIL lines, read whole
  by the durability reviewer); no longer holds at bd74275 (journal.h changed), replaced by 22f7e6.
- 261213-213445-9d6c8e: suite at d2f0907, 191/191 (round 1). 261213-213311-f537c0: owned_barrier
  at d2f0907, passed. 261213-215426-9cdbc4: the reviewer's recrash and damage probes, passed.
- 261214-003104-da3654: the reviewer's `review_scan_windows` probe at head (review "Not run");
  261213-220503-b42d25 is the reviewer's at d2f0907, stuck with an empty log.
- 261213-235452-f7ee1f: iteration probe (unversioned) of bd74275's tree; 261213-235216-4b6882
  cancelled (moved to its own slot).
- 261213-213504-579dc4: probe, consensus main with journal at d2f0907 (pin bump preview).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Pin bumps downstream (the lead's, `campaign pin --push`)

- consensus `CMakeLists.txt:17` journal `c0e0e75` -> this quest's landed commit. consensus
  `include/consensus/worker.h:140-141` sums `Journal::append_footprint().peak`: it drops the
  pending manifest's 336 bytes and one name per append.
- Detent `cmake/dependencies.json` journal (line 166) and consensus (line 184) -> the same
  journal commit and the consensus commit that pins it.
- Xapiand (msg-913's consumer) pins journal at `fc5c59b`; its cluster takes this through its own
  pin (not this campaign's step).

## Rulings I made

1. **The header CRC covers the data file header's CRC and the batch's offset** (no bytes added,
   24-byte header): a header verifies only where its append wrote it. Recovery scans the rest of
   the file past the first non-whole batch; a header verifying at its own offset there is
   `Corruption` (the turn log's rule 6). Without the binding a payload holding journal bytes
   could fake damage; `header-unbound` and `owned_tail`'s nested image show it.
2. **A verified header with the wrong sequence or a length past the bound is `Corruption`**, not
   the tail: only damage or a foreign writer leaves it (keeps journal_test's two checks as written).
3. **Contract change the outcome implies:** damage confined to the last batch, or a data file cut
   short, reads as the torn tail (truncated), where the manifest's frontier made it `Corruption`.
   Nothing written after it can testify; the turn log pays the same for its last turn. Damage
   before the last batch, header or payload, still fails closed. Tests restated by value, never
   dropped: journal_test `corruption` now runs two batches (every byte of the manifest, file header
   and first batch throws; every byte of the last batch and every truncation recovers the whole
   batches before it, truncated, checked by value); crc_fixture's flip at the generation's last
   byte checks the first two batches recover; `checkpoint_corruption` likewise for the
   generation's one batch. Lead: confirm, or rule a design review.
9. `store_limits_and_pins` restated: the append's peak no longer holds a pending manifest, so
   the hard-bytes case pins the exact boundary (1,644 refused, 1,645 admitted) and the entry case
   checks the append is admitted (it adds no name). `durable_staging_ownership` takes its
   directory barrier from an explicit `sync_directory`, which the append no longer makes.
4. The owned manifest must name its generation's start (`offset` = file header, `sequence` =
   base), else `Corruption`: no older layout (D43).
5. Recovery always ends with the data file's `SyncData` (append.md step 5, recovery-sync O3/O4).
6. Mutant `footprint-counts-closed` removed: the append footprint counts no manifest now, so its
   code is gone; `footprint_plans` asserts the exact new peak {29, 0}.
7. crc fixture: manifest, generation and artifacts regenerated by this code; the byte-table
   `journal-0000000000000001` kept and still CRC-checked in its own layout (superseded, never
   recovered).
8. sync-mode.md's turn-barrier cells said plain `fsync`; D198 made them `F_BARRIERFSYNC`: fixed
   beside the new append row.
10. The truncation report rides on `Frontier` (what recovery returns, the lead's wording) as
   `truncated`, not a recover() return type change (consensus and Xapiand call recover; an added
   field keeps them compiling). The session's later frontiers keep it unchanged: no code clears
   it, and the doc says so. `batches` counts the verifying headers in the cut bytes: at most one,
   since a later verifying header is `Corruption`.
11. R6's fails-without uses a mutants.py mutant (`recover-at-manifest`, run through `--build`)
   rather than a main-header mutant commit: the tests now name `Frontier::truncated`, which main's
   `journal.h` lacks, so a main-header commit no longer compiles them.
12. A3's fails-without at bd74275 builds its mutant from
   `Detent/.scratch/detent/journal-append-one-barrier/second_barrier.py` (the append keeps the
   directory sync that published the manifest), not from `test/mutants.py`: adding it there moves
   the head and unseats every mutant job queued at bd74275, whose read set includes mutants.py.
   Fold it into mutants.py with the next code commit.
