# journal-append-one-barrier: journal

State: waiting on jobs 261214-072439-6fa7a0 261214-072441-3d845f 261214-072448-9a7eaa 261214-072450-1c5982 261214-072451-225dc2 261214-072453-740cd9 261214-072455-61866b 261214-072457-87f579 261214-072458-a922f1 261214-072501-8edd43 261214-072503-282a01 261214-072506-80c6ec 261214-072509-6789df 261214-072518-c92d7c 261214-072521-8978a4
Quest: .campaign/detent/quests/journal-append-one-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 4 (D215, the lead's ruling on round 3's Blocked on; V5: third round in this mechanism).
Pieces: (1) `Journal::fence_storage` discards an unacknowledged owned append once none of its
primitives is in flight: truncate the data file to `frontier_.offset`, `SyncData` (best effort);
(2) the owned `recover` rewrites its last whole batch (header and payload, at its offset) before
its one `SyncData`. Docs: append.md "A failed barrier" (the two pieces, the table), step 5, O3,
Cost, Tests, mutants; recovery-sync.md's O3/O4 row; CHANGELOG; ARCHITECTURE.

### The table (V5): barrier outcome x crash point x page state

t-1 acknowledged (durable), t-2 the batch whose barrier ran, t-3 the next append after a reopen.
"Kill" = process dies, page cache stays (faultfs `power_on`); "power" = power loss (12 draws).
Full mode and Linux; macOS plain keeps a prefix of what it ordered, so every power cell may also
be a prefix, or a state the kill left (the test allows exactly that set in plain mode).

| Barrier | t-2's pages after it | Point | Same-boot recovery returns | Power loss returns | Acknowledged |
|---|---|---|---|---|---|
| any | dirty, t-2 torn | kill during the writes (before the barrier's call) | {t-1} (torn tail truncated, reported) | {t-1} | t-1 |
| any | dirty, t-2 whole | kill after the writes, barrier not called | {t-1, t-2} (replayed, rewritten, synced) | {t-1} or {t-1, t-2} | t-1 |
| succeeded | durable | after the barrier (no fence) | {t-1, t-2} | {t-1, t-2} | t-1, t-2 |
| failed, dropped (faultfs default) | reads see the durable bytes | kill before the fence's truncate | {t-1} | {t-1} | t-1 |
| failed, dropped | as above | after the truncate, before its sync | {t-1} | {t-1} | t-1 |
| failed, dropped | as above | after the fence | {t-1} | {t-1} | t-1 |
| failed, kept clean (`keep`, Linux) | readable, clean, not durable | kill before the fence's truncate | {t-1, t-2}: replayed from cache, rewritten (dirty again), synced | {t-1} | t-1 |
| failed, kept clean | truncated in cache; t-1's page dirty | after the truncate, before its sync | {t-1} | {t-1} | t-1 |
| failed, kept clean | gone, size durable | after the fence | {t-1} | {t-1} | t-1 |
| ran, then failed | durable | kill before the fence's truncate | {t-1, t-2} | {t-1, t-2} | t-1 |
| ran, then failed | durable, truncated in cache | after the truncate, before its sync | {t-1} | {t-1} or {t-1, t-2} (size draws) | t-1 |
| ran, then failed | truncated, durable | after the fence | {t-1} | {t-1} | t-1 |
| each row above | the reopen's rewrite cut (power) | during recovery's rewrite or barrier | n/a | the row's power-loss set, or what the recovery returns (rewrite = same bytes: each sector old or new) | t-1 |
| each row above | the reopen killed after any mutation | during recovery | the second reopen returns the row's same-boot set | after its t-3: same-boot set + t-3 | + t-3 |
| each row above | after the reopen returned | after the next acknowledged append t-3 | n/a | same-boot set + t-3 (cut before t-3's barrier: the set, or the set + t-3) | same-boot set's t-1, + t-3 |

Rules the table yields (append.md "A failed barrier"): an unacknowledged owned append's bytes leave
the file at the fence (no same-boot replay of a failed batch once the fence ran); a recovery never
accepts an append while a batch it replayed may sit on pages no barrier will write; only the last
batch can (a failed barrier fences, a failed recovery barrier fails the recovery).

Tests by row (test/record_order_test.cc): `owned_failed_barrier` (each barrier outcome x each kill
point of the append and its fence: power loss; the same-boot reopen + t-3 swept by power cut at
each mutation under 12 draws; the reopen killed at each mutation, a second reopen + t-3 + power
loss), for a 3-byte t-2 and probe e394fc's 10,000-byte batch spanning pages. Class sweep (every
way an owned append ends unacknowledged): `owned_fence_paths` (Store::append, Store::begin_append,
Journal::append_batch, begin_append + finish_append, a fence with a write in flight, an append
dropped unsettled), each by value. Mutants: `fence-keeps-tail`, `recover-skips-rewrite`
(owned_failed_barrier), `fence-cuts-in-flight` (owned_fence_paths).

## Next

1. Round 4's evidence at journal:eb19943 queued (Evidence rows); branch pushed (CI). Read each
   result whole (grep FAIL) when they finish; the lead launches the whole-mechanism re-review (V5).

## Blocked on

- Nothing. Round 3's kept-clean gap: ruled by D215 (option b and the recovery rewrite), done in
  round 4.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] journal `docs/mechanisms/append.md` (barriers before/after, recovery rule, record-order rows O1, O3, O4), first at journal:827c4a8; the truncation report, the failed barrier and the sector assumption at journal:bd74275; the failed barrier's three outcomes and the Cost at journal:0b29088 |
| A2 | 261214-072439-6fa7a0 (owned_append, owned_tail, owned_failed_barrier, owned_fence_paths, served_owned at head); fails-without 261214-072448-9a7eaa (owned_append full at mutant recover-at-manifest, R6) and 261214-072450-1c5982 (owned_tail full at mutant recover-drops-report, R1); mutants 261214-072453-740cd9 (append-accepts-torn), 261214-072455-61866b (damage-reads-as-tail), 261214-072457-87f579 (header-unbound), 261214-072458-a922f1 (recover-skips-barrier), 261214-072501-8edd43 (recover-drops-report), 261214-072503-282a01 (fence-keeps-tail), 261214-072506-80c6ec (recover-skips-rewrite), 261214-072509-6789df (fence-cuts-in-flight) |
| A3 | 261214-072441-3d845f (owned_barrier at head); fails-without 261214-072451-225dc2 (owned_barrier full at mutant append-second-barrier) |
| A4 | 261214-003100-36c087 (exclusive, before c0e0e75 / after bd74275, three pairs, raw floor; its numbers are append.md's Cost); rerun 261214-072518-c92d7c at eb19943 (`--inputs include/**, bench/**, CMakeLists.txt`) since include/ changed at 44c805b |
| A5 | 261214-072521-8978a4 (suite at eb19943); CI on the pushed branch (TSan, Linux) |

Other jobs:
- Round 3 at journal:0b29088, all passed or failed-as-they-must (86b50e, 0015dd, ed027a, 0d5871,
  519f19, 900e0d, 901ab2, 4011d4, f68308, 91103c, 48e33c, suite 7c3089): superseded by round 4's.
- 261214-032022-837e3a: iteration at journal:408a93d (own slot), exit 0 but read whole: 21 FAIL
  lines, two checks. (1) journal_test `append_failures` expected a barrier that ran and then
  reported failure to keep its batch ("completed directory barrier preserves new frontier", 16
  lines, every configuration): D215 cuts it at the fence (table row "ran, then failed, after the
  fence"). (2) owned_fence_paths read EIO from `finish_append`, which (as on main) throws "journal
  unavailable" on a fenced journal. Both fixed at journal:eb19943 (ruling 16); every other case
  passed (owned_failed_barrier 27,594 checks a mode, owned_append, owned_tail, owned_barrier,
  served_owned, owned_checkpoint, owned_reclaim, owned_create, sync_seam, crc_fixture).
- Round 2 at journal:bd74275, read whole: 78092a and suite 2cac64 failed only owned_failed_barrier's
  "the barrier failed" reopen checks (the test's expectation, fixed in round 3); 23911b crashed in
  mutants.py's decode (fixed); 2e62af passed; a81a46, 6af4a6, baa133, ff39a2 KILLED; 63b6f1,
  a015e3, 22f7e6 failed without the fix as they must; 36c087 measured (A4). All superseded at
  0b29088 by the round-3 jobs above.
- 261214-024844-e394fc: iteration (unversioned, worktree = journal:0b29088's tree): the new test,
  and the 10,000-byte kept-clean probe (Blocked on).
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
13. `owned_failed_barrier` checks each faultfs outcome of a failed sync by value (dropped, kept
   clean with `fault::keep`, ran then failed), not one indeterminate set: faultfs makes each
   deterministic, so the narrower check is the true one. The registered case keeps the 3-byte
   `t-2`; the spanning batch is a probe until the lead rules on the kept-clean gap.
14. mutants.py decodes the killed test's output with `errors="replace"`: a FAIL line may print
   raw batch bytes, which crashed 23911b. Ruling 12 is done: `append-second-barrier` is in
   mutants.py; `second_barrier.py` in the home's .scratch is no longer used.
15. A4's rerun carries `--inputs include/**,bench/**,CMakeLists.txt` and `--fresh`, so a
   docs- or test-only commit no longer unseats it and its exclusive hold does not take the
   quest's build slot. The Cost section keeps 36c087's numbers (identical measured code).
16. Round 4's iteration (837e3a) fixes, tests only (journal:eb19943): journal_test
   `append_failures` now checks every injected failure recovers exactly {first} after a power loss
   (narrower than the old {first} or {first, second}: the fence cuts the batch, D215's table); its
   "completed barrier keeps the batch" check was main's design, which D215 reverses.
   owned_fence_paths's begin/finish path checks the operation's result is EIO and `finish_append`
   refuses with `std::logic_error` ("journal unavailable", main's contract, kept: no API change).
