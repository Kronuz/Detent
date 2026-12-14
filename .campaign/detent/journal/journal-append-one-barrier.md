# journal-append-one-barrier: journal

State: waiting on jobs 261213-213304-00b4c9 261213-213311-f537c0 261213-213319-4895ca 261213-213325-f93dc6 261213-213342-66a3dd 261213-213348-b40365 261213-213355-83944b 261213-213407-312fe1 261213-213422-96e016 261213-213445-9d6c8e
Quest: .campaign/detent/quests/journal-append-one-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at journal:d2f0907 (pushed); evidence queued. Local suite 191/191 at that tree.
Mutant commit journal:08f8234 (`mutant/journal-append-one-barrier`): head with
`include/journal/{journal,mutation}.h` from main.

## Next

1. When the jobs finish: read each log whole (grep FAIL), fill the Evidence table, write A4's
   numbers into journal `docs/mechanisms/append.md` "Cost" (Xapiand reference
   261207-143746-fbaa2b: append_batch 0.535 ms plain).
2. CI on the pushed branch (TSan and the Linux matrix are CI's).
3. Read the consensus probe 261213-213504-579dc4 for the pin bump.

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
| A1 | [artifact] journal `docs/mechanisms/append.md` (barriers before/after, recovery rule, record-order rows O1, O3, O4), first at journal:827c4a8 |
| A2 | 261213-213304-00b4c9 (owned_append, owned_tail, served_owned at head); fails-without 261213-213319-4895ca (owned_append full at mutant journal:08f8234); mutants 261213-213342-66a3dd (append-accepts-torn), 261213-213348-b40365 (damage-reads-as-tail), 261213-213355-83944b (header-unbound), 261213-213407-312fe1 (recover-skips-barrier) |
| A3 | 261213-213311-f537c0 (owned_barrier at head); fails-without 261213-213325-f93dc6 (owned_barrier full at mutant) |
| A4 | 261213-213422-96e016 (exclusive, before c0e0e75 / after, plain and full, three pairs, raw floor) |
| A5 | 261213-213445-9d6c8e (suite); CI on the pushed branch (TSan, Linux) |

Other jobs: 261213-213504-579dc4, probe, consensus main with journal at d2f0907 (pin bump
preview; not evidence).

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
