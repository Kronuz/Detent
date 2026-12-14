# journal-append-one-barrier: journal

State: ready for review
Quest: .campaign/detent/quests/journal-append-one-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Code round 1 written (journal: `AppendMutation` one `SyncData`; `recover` reads whole batches,
scans the tail for a later header, truncates, ends with `SyncData`; batch header CRC bound to the
data file header's CRC and the offset). Local suite iterating; then commit, A4 A/B, verify.
A1 design note: journal `docs/mechanisms/append.md` (lead decides on a design review).

## Next

1. Commit the round; State ready for review; submit A2/A3 tests, the fails-without at a mutant
   commit (head with `include/journal/{journal,mutation}.h` from main), the four mutants, A4.
2. `campaign verify --for A5`; push; TSan; CI.
3. Probe: consensus at its main with journal at this head (its `worker.h` sums
   `append_footprint().peak`, which shrinks).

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
