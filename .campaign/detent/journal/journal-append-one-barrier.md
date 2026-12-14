# journal-append-one-barrier: journal

State: waiting on jobs 261214-025435-86b50e 261214-025435-0015dd 261214-025435-ed027a 261214-025436-901ab2 261214-025436-900e0d 261214-025436-519f19 261214-025436-0d5871 261214-025444-4011d4 261214-025446-f68308 261214-025447-91103c 261214-025507-48e33c 261214-025510-7c3089 261214-024844-e394fc
Quest: .campaign/detent/quests/journal-append-one-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3 at journal:0b29088: the lead's three items on round 2 (journal:bd74275).
1. `owned_failed_barrier` failed plain and full only on "a same-boot reopen replays the failed
   batch whole: {: t-1}", "the barrier failed" (78092a, 2cac64, iteration f7ee1f). Cause, from
   faultfs (faultlab b3f1388, `file.h` sync, `types.h` fault): a sync that fails before its effect
   without `keep` drops the file's unsynced bytes (`drop_unstaged`), so reads and the reopen see
   `{t-1}`; with `keep` (Linux's writeback error) the pages stay readable, clean, not durable;
   after its effect the bytes are durable. The test now runs all three and checks by value:
   power loss before the reopen {t-1} / {t-1} / {t-1 t-2} (full) or either (plain); the same-boot
   reopen {t-1} / {t-1 t-2} / {t-1 t-2}, truncating nothing; the append after it; and a power
   loss after that append keeps every batch in full mode, a prefix in plain. append.md "A failed
   barrier" states the three. No check loosened: every set is the old one or narrower.
2. 23911b (append-accepts-torn) exit 1 is neither kill nor build failure: mutants.py crashed
   decoding the killed test's stderr (UnicodeDecodeError, a FAIL line printing raw batch bytes).
   mutants.py decodes with `errors="replace"` now; resubmitted.
3. Read whole: 2e62af passed (40 checks, 0 failures). Mutants a81a46 (2 FAIL), 6af4a6 (1), baa133
   (7), ff39a2 (18): KILLED. Fails-without 63b6f1 (288 FAIL), a015e3 (18), 22f7e6 (18): failed
   as they must. 36c087 (A4): numbers in append.md "Cost". da3654 still queued.
- Finding, kept-clean gap (see Blocked on): iteration probe 261214-024844-e394fc runs the test
  with a 10,000-byte failed batch (`.scratch/detent/journal-append-one-barrier/spanning_keep.py`).

## Next

1. Read round 3's jobs whole when they finish (grep FAIL); e394fc's spanning probe: the
   expected FAIL lines are "the recovery after the reopened append's power loss threw ... a
   damaged batch before a later one ... kept clean, 10000-byte batch, full".
2. CI on the pushed branch (journal:0b29088 pushed).

## Blocked on

- Lead, decision (D214 follow-up): with faultfs's `keep` (Linux after a writeback error), a
  same-boot recovery replays the failed batch from clean, never-durable pages; the next append
  makes durable only the pages it rewrites. A replayed batch spanning other pages is then off the
  media while the appends after it are durable: a power loss leaves damage before a whole batch,
  `Corruption`, losing every batch acknowledged after the reopen, not only the unacknowledged
  one D214 accepted. By reading faultfs; probe e394fc measures it. Options: (a) accept and state
  it (append.md does now); (b) the fenced store truncates the data file to its last acknowledged
  offset on a failed barrier (R4's option; one `truncate` on the failure path, no cost on the
  success path; a kill between the failed sync and the truncate leaves the window). Main's
  manifest frontier truncated such a batch, so this is a regression vs main on Linux.
  Recommendation: (b), with `owned_failed_barrier` extended by the spanning batch as its test.
- Lead: ARCHITECTURE.md is outside the file set per round 1's brief; it now lists it. Resolved.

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
| A2 | 261214-025435-86b50e (owned_append, owned_tail, owned_failed_barrier, served_owned at head); fails-without 261214-025444-4011d4 (owned_append full at mutant recover-at-manifest, R6) and 261214-025446-f68308 (owned_tail full at mutant recover-drops-report, R1); mutants 261214-025435-ed027a (append-accepts-torn), 261214-025436-901ab2 (damage-reads-as-tail), 261214-025436-900e0d (header-unbound), 261214-025436-519f19 (recover-skips-barrier), 261214-025436-0d5871 (recover-drops-report) |
| A3 | 261214-025435-0015dd (owned_barrier at head); fails-without 261214-025447-91103c (owned_barrier full at mutant append-second-barrier) |
| A4 | 261214-003100-36c087 (exclusive, before c0e0e75 / after bd74275, three pairs, raw floor; its numbers are append.md's Cost); rerun 261214-025507-48e33c at 0b29088 (`--inputs include, bench, CMakeLists.txt`, `--fresh`): the measured code is identical (`git diff bd74275 0b29088 -- include bench src CMakeLists.txt` is empty) |
| A5 | 261214-025510-7c3089 (suite at 0b29088); CI on the pushed branch (TSan, Linux) |

Other jobs:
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
