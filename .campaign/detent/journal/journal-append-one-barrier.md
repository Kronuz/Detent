# journal-append-one-barrier: journal

State: waiting on jobs 261214-143503-23ee5c .. 261214-143603-f429ea (24), gate 261214-143605-96ac89 and CI at journal:bef285c
Quest: .campaign/detent/quests/journal-append-one-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 8 (durability re-review at journal:8ceaeac, CHANGES; review
`.campaign/detent/reviews/journal-append-one-barrier-durability.md`, probes in
`.scratch/detent/review-journal-append-one-barrier-durability-r4/`). A fresh contributor resumed
after the previous one stopped.
- R17 (blocking): fixed by the lead at journal:a9ee454 (`MemoryIO::flush_device` a crash point that
  changes nothing). Its fails-without is the gate at 8ceaeac, 261214-133747-dbc632 (journal_journal
  48 checks, 1 failure "unused"). journal_journal must run its full count (167,123 per the review's
  83e4d5) at the head: read the log's count.
- R19: `owned_returned_durable` checks R2 == R1, batches and report (was: R1's a prefix of R2's).
- R20: `owned_first_append`'s power cells pin the report to the bytes past R1's batches (their size,
  a batch if a header verifies there; nothing with t-3, and t-3's bytes exactly), and at the point
  the cut is synced and t-3 unwritten expect nothing past them (plain: or X's tail).
- R21: `owned_first_append`'s cut-failure block is the review's `review5_cut_fails_paths`: four paths
  (Store::append, Store::begin_append, Journal::append_batch, Journal::begin_append) x five rules
  (the truncate before or after its effect; its sync dropped, kept clean, ran then failed); plus a
  refused later append, a power loss right after, R2's report kept across a power loss.
- R18: append.md step 4 and CHANGELOG name both exceptions to "the same tail until the first
  append" (a checkpoint before any append; R16's kept-clean tail across a power cut).
- R14 (faultlab, hunt list) and R22 (the lead keeps it): no work here.
- Code at journal:bef285c (tests and docs only; src and include unchanged since 8ceaeac). Iterations
  261214-143010-b71d63 (owned_returned_durable 4,508 checks, 0 failures; owned_first_append 104
  FAIL, all plain at "cut after 2 of 5": X's sectors at 457, 969 and 1,024 bytes, ruling 30) and
  261214-143240-d6a773 (owned_first_append 87,292 checks, 0 failures, 4,800 power cuts a mode).

Round 7 (D218, the durability re-review at journal:3f38098: R12 blocking, R13-R16). V5: the
table first, the design checked against it, then the code and a class sweep.

### The table (V5): recovery outcome x t-3's relation x crash point x mode

R1 returned B = {t-1, t-2} (whole, durable) and reported X, the torn third batch (1,024 bytes, its
header and first 500 payload bytes durable, the rest zeros), or no tail. The first append writes
t-3 (10,000 bytes) that extends X's payload ('3's, as X's) or does not ('4's). With a tail the
append is five mutations: the cut (truncate), the cut's `SyncData`, t-3's header, its payload,
its barrier; without one, three. "Killed" = the page cache kept; "power" = power loss, every
seed (240 per point, the twelve draws in turn). Required in every cell: every batch of B returns
(D218: R1's barrier is a full barrier in both modes), X never returns whole, and an append after
the recovery recovers in place.

| R1 | t-3 vs X | Crash point | Killed: returns / reports | Power, full | Power, plain |
|---|---|---|---|---|---|
| tail | either | before the cut | B / {1024, 1} | B / {1024, 1} | B / {1024, 1} |
| tail | either | after the cut, before its sync | B / {0, 0} | B; past B each sector X's or zeros (the cut at a size between) | the same |
| tail | either | after the cut's sync, before t-3's write | B / {0, 0} | B / {0, 0} | B; past B nothing, or X's sectors or zeros at a size between (the cut ordered, not persisted; ruling 30) |
| tail | either | mid write (t-3's header written, its payload not; or a write torn) | B / {24, 1} | B; past B only t-3's sectors or zeros | B; past B t-3's sectors or zeros, or (the cut's epoch lost) X's sectors or zeros and nothing of t-3 |
| tail | either | after t-3's writes, before its barrier | B + t-3 / {0, 0} | B or B + t-3, never X whole | the same |
| tail | either | after the barrier returned | B + t-3 / {0, 0} | B + t-3 | B or B + t-3 (plain persists no append) |
| none | n/a | before t-3's write | B / {0, 0} | B / {0, 0} | B / {0, 0} |
| none | n/a | mid write | B / {24, 1} | B | B |
| none | n/a | before the barrier | B + t-3 / {0, 0} | B or B + t-3 | B or B + t-3 |
| none | n/a | after the barrier returned | B + t-3 / {0, 0} | B + t-3 | B or B + t-3 |

R13's class (a recovery's barrier that only orders, plain): after any recovery R returned, a
power loss keeps R's batches and a prefix of the appends acknowledged after it, in both modes;
never a batch a fence cut before R (the failed barrier that ran). The suite's plain-mode
allowances that accepted "a state the kill left" after R returned (`owned_failed_barrier`'s reopen
sweep and second reopen, `owned_recovery_fails`, `owned_fence_paths`, `owned_returned_durable`)
narrow to the full-mode sets, append-acknowledgement aside.

Design check against the table: (1) B in every cell: R1's `SyncData` then `IO::flush_device`
persists the recovery's rewrite and the tail in plain mode too (D218). (2) Before the cut's sync
nothing is written over X, so X stays torn whatever size survives. (3) From the cut's sync on,
full mode and Linux hold the cut durable: past B, a crash reads t-3's sectors or zeros (past the
durable size), never X's header; plain mode orders the cut ahead of t-3's writes, so a crash keeps
t-3's bytes only with the cut. (4) Without the cut's sync (D217), t-3's sectors over X's durable
header complete X: the extends rows fail (probe ac9b6d's 62 of 600 full, 18 of 600 plain).
Holds; the code follows.

Round 6 (D217, the lead's message after round 5b): **the case's result first.** New case
`owned_returned_durable` (for every recovery R1 that succeeds, a power cut before any append, then
R2: every batch R1 returned is in R2), run at journal:90e035f's code (D216), iteration
261214-115546-e0f8ec, log read whole: **fails in full mode, 48 of 1,344 power cuts** (2,878
checks); plain passes (2,878 checks, 0 failures). Every failure is the same row: t-2's barrier
failed with its pages kept clean and the process was killed after the barrier's call, before the
fence's truncate (creating session: kill 3 of 5; reopened: 6 of 8), for both t-2 sizes; R1
returned {t-1, t-2} from the page cache, and R2 returned {t-1} on all 12 draws (the 3-byte
creating-session row on 12 of 12 too). So D216 can lose a batch a recovery returned, though its
append was never acknowledged.

The fix, as the lead specified (D217, the lead records it): recovery writes the last batch it
kept again in place (header, payload) before its `SyncData`, cuts nothing; the tail stays for the
first append, whose cut is now its only extra step (no rewrite phases: `mutation.h` back to
journal:eb19943's, `first_append_` is `cut_tail_`). Every append, the session's first included,
is one barrier again. Same bytes in place cannot tear into other bytes under the whole-sector
assumption (append.md, Recovery step 6); `owned_killed_report` now also cuts the recovery by power
at each of its 4 mutations. R10 returns: on a full CoW disk the open fails with ENOSPC, closed
(append.md, Cost; CHANGELOG). Mutant `recover-skips-rewrite` (D217's fails-without, at
`owned_returned_durable`) replaces `append-skips-rewrite`, `rewrite-skips-barrier` and
`recover-rewrites` (their code is gone). Rulings 19, 20, 21 and 24's D216 parts are superseded
(ruling 25).

Round 5 (D216, the lead's ruling on the re-review's R7, review at journal:eb19943): recovery
writes nothing (no write, no truncate; its `SyncData` and directory sync stay, O3) and reports the
torn tail; the session's first owned append cuts it (`File::truncate` in `start_append`,
synchronous) and writes the last batch recovery kept again under a `SyncData` of its own
(`AppendMutation` phases RewriteHeader, RewritePayload, Settle) before its batch's writes and
barrier. A checkpoint before any append clears both (new generation). R8 (record-order.md's case
table), R9 (mutants.py: whole output, a hang exits 2), R10 and R11 as notes below.

### The table, D216 rows (the first append; t-1, t-2 whole, a torn tail past them)

"Kill" = process dies, page cache kept; "power" = power loss under 12 draws.

| Point | Next recovery returns | It reports |
|---|---|---|
| a reader-only open (recover, no append): no write, no truncate; 2 mutations (its syncs) | {t-1, t-2} | the tail {1024, 1} |
| that recovery killed after either of its 2 mutations | {t-1, t-2} | the same tail |
| first append killed before its cut | {t-1, t-2} | the same tail |
| killed after the cut, the rewrite's 2 writes, or its barrier (4 points) | {t-1, t-2} | {0, 0}: the report already returned is lost (D216 accepts) |
| killed after t-3's header | {t-1, t-2} | {24, 1} |
| killed after t-3's payload, before its barrier | {t-1, t-2, t-3} | {0, 0} |
| power cut at any of those 8 points (0..7) | {t-1, t-2} or + t-3 (full: + t-3 only once acknowledged) | what reached the disk; an append after recovers in place |
| failed-barrier rows (round 4's table), kept clean, after the reopen returned, before the first append's rewrite barrier | power: {t-1} or {t-1, t-2} (D216: a replayed clean t-2 is not durable until then) | - |
| same, after the rewrite's barrier returned | power: {t-1, t-2}, + t-3 once acknowledged | - |

Tests: `owned_killed_report` (rows 1-7, by value per point; fails-without at mutant
`cut-at-recovery`), `owned_failed_barrier` (rows 8-9: t-2 is appended in the session that created
the journal, so nothing is rewritten before it; the same-boot reopen's first append carries the
rewrite and its barrier, cut by power at each), `owned_tail` (each image: the file
unchanged by recovery, a second recovery reports the same, the first append cuts it).

### Round 4 (D215, the lead's ruling on round 3's Blocked on; V5: third round in this mechanism).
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

1. Round 8 at journal:bef285c, pushed for CI: read every log whole (grep -a FAIL). Sweeps
   23ee5c; journal_journal whole e05d8d (R17: its count must be the full ~167,123, not 48); A3
   443926; fails-without 0063f5 (cut-skips-sync, owned_first_append, R12), 8d633e
   (recover-skips-flush, owned_failed_barrier plain, R13), 552edf (recover-skips-rewrite, D217),
   589fb7 (cut-at-recovery, D216), 022968 (recover-at-manifest, R6), 6c8673
   (recover-drops-report, R1), 8c2573 (append-second-barrier, A3); mutants b51f13
   (append-accepts-torn), dea2f4 (damage-reads-as-tail), bf0cc7 (header-unbound), cce7ac
   (recover-skips-barrier), c3c09e (recover-drops-report), 5af4ff (fence-keeps-tail), 7dcfc1
   (recover-skips-rewrite), b00392 (fence-cuts-in-flight), 3bdb64 (cut-at-recovery), 03abe9
   (append-skips-cut), 6696e6 (served-manifest-unsealed), d57fc9 (cut-skips-sync), 387cf2
   (recover-skips-flush); suite f429ea, gate 96ac89; CI. Then Evidence rows, ready for review.
   R17's fails-without: the gate at 8ceaeac, 261214-133747-dbc632. A4: 36eeb7 stands (the lead).
   Read so far: A3 443926 done, 118 checks, 0 FAIL; gate 96ac89 done, 203/203, 0 FAIL lines,
   journal_journal passed in 8.26 s (its count comes from e05d8d). CI run 49410399823 queued
   (49408695243 at a9ee454 cancelled by the push). The rest were still queued after one 600 s wait.
1. Round 7 at journal:8ceaeac (docs journal:3bec07c, code journal:8ceaeac), pushed for CI: read
   whole (grep -a FAIL) sweeps aa9403; A3 edcf33 (done: 118 checks, 0 FAIL lines); fails-without 6fe99c (cut-skips-sync at
   owned_first_append, both modes: count the "never returns the reported batch X whole" lines,
   R12's value), 0d9e95 (recover-skips-flush, owned_failed_barrier plain, R13), 0015f2, 8cfb3e,
   d786c2, d9bc56, 99286c (A3); mutants c36283, adb50c, adbde7, 902645, a590a1, 79db07, 86285f,
   1a3c65, a8321d, 0b3a2f, 18bc6b, 763c46 (cut-skips-sync), 327dc2 (recover-skips-flush); suite
   43f1c3, gate dbc632. Then Evidence rows, ready for review. Iterations
   261214-132913-48b99c (every owned case but owned_first_append passed; that one's 9,960 FAIL
   lines were the test's: an owner lock held by an unscoped `Owned`, and the cut's partial
   sector read as zeros, which the table now names) and 261214-133515-02f10f (owned_first_append
   75,328 checks, 0 failures, 4,800 power cuts a mode).
2. Round 6 (D217) at journal:3f38098: read whole (grep -a FAIL), all as they must: sweeps
   122036-3143cb 0 failures (owned_returned_durable 88 images, 1,056 cuts a mode; failed_barrier
   55,052 checks; killed_report: recovery 4 mutations, first append 4); fails-without a93e78 (48),
   30cfca (56), f08a65 (288), 090243 (27), befd21 (18) failed as they must; 11 mutants KILLED;
   A3 9162f2 0 failures; suites fa633c and gate 66206f 201/201; probes 60037a 0 failures
   (killed report 0 of 4 unreported, fence fails 280, recrash 270,302). Pending: A4 36eeb7, CI.
   Then a durability re-review (whole mechanism) is the lead's.

## Review findings (journal:3f38098, durability re-review, round 7)

- R12 (blocking): D218 (a): `start_append` syncs its cut before it writes (two barriers for the
  first append after a reported tail). Test `owned_first_append` (the table, cell by cell; the
  probe's review4 rows by value); fails-without at mutant `cut-skips-sync`. Class: every write
  that can land over bytes a recovery reported torn; only the first append does (a checkpoint
  starts a new generation; the fence and recovery write no new bytes there), through four paths,
  each counted in `owned_barrier`.
- R13: D218 (b): the owned recovery ends on `IO::flush_device` in every mode (ruling 26). Class:
  every check that let plain mode keep less than a recovery returned; `owned_failed_barrier`
  (reopen sweep, second reopen), `owned_recovery_fails`, `owned_fence_paths`,
  `owned_returned_durable` narrowed to it. Mutant `recover-skips-flush`. Statements fixed:
  append.md (step 5, the cut table's plain row, "A failed barrier"'s preamble and closing
  sentence, O3/O4, Cost), ARCHITECTURE.md:22, CHANGELOG.md:14.
- R14: faultlab is outside this quest's file set (journal's include, src, test, docs): for the
  hunt list, via the lead. Finding: faultlab b3f1388 `types.h:173-177` `lose_unsynced` and
  `flushed()` (`:132-137`) measure `keep`'s lost pages against `durable`; in plain mode they should
  measure against the newest staged bytes (`staged.back()`, else `durable`), as `drop_unstaged`
  does (`:204`); fails-without: the review's `review3_plain_staged_keep` (2001f0: 9 of 24 power
  losses per row throw). Suite unaffected: it makes t-1 durable before every `keep`.
- R15: append.md step 4 and "The first append", CHANGELOG.md:24: "until the session's first
  append starts".
- R16: named in append.md "The first append" (the last paragraph): a tail on kept-clean pages
  never reaches the disk; the report can change across a power cut, the batches do not (ruling
  29).

## Review findings (journal:eb19943, durability re-review)

- R7 (blocking): fixed by D216 at journal:0b78ffa (test journal:b160cf1); fails-without and
  confirming jobs in Evidence.
- R8: journal:0b78ffa, record-order.md's case table gains `owned_killed_report`,
  `owned_failed_barrier`, `owned_fence_paths` (O4; O3 for the first).
- R9: journal:69e6008, `mutants.py` prints the run's whole stdout and stderr, and a run past
  180 s prints "TIMED OUT" and exits 2 (the harness fails; never counted as killed).
- R10 (note): D216 removes the open's write: recovery makes no write or truncate
  (`owned_killed_report` checks the faultfs write and truncate counts and the file's bytes by
  value). The rewrite moved to the session's first append: on a full copy-on-write disk that
  append fails with ENOSPC and fences, after an open that succeeded and serves reads; append.md's
  Cost says so.
- R11 (note): kept, failure path only; append.md's Cost names the fence's synchronous truncate and
  `SyncData` (one blocking F_FULLFSYNC in full mode).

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
| A1 | [artifact] journal `docs/mechanisms/append.md` (barriers before/after, recovery rule, record-order rows O1, O3, O4), first at journal:827c4a8; the truncation report, the failed barrier and the sector assumption at journal:bd74275; the failed barrier's three outcomes and the Cost at journal:0b29088; "The first append" (D216: recovery writes nothing, the first append's cut and rewrite, its crash table) and the Cost's first-append, R10 and R11 notes at journal:0b78ffa; a recovery whose own barrier fails at journal:90e035f; D217 (Recovery step 6: the last batch rewritten in place before recovery's barrier, the cut alone at the first append, the whole-sector argument, ENOSPC at open on CoW) at journal:a4bf4f1 |
| A2 | 261214-122036-3143cb (owned_append, owned_tail, owned_killed_report, owned_failed_barrier, owned_recovery_fails, owned_returned_durable, owned_fence_paths, served_owned at journal:3f38098); fails-without 261214-122038-a93e78 (owned_returned_durable full at mutant recover-skips-rewrite, D217), 261214-122039-30cfca (owned_killed_report full at cut-at-recovery, R7/D216), 261214-122041-f08a65 (owned_append full at recover-at-manifest, R6), 261214-122042-090243 (owned_tail full at recover-drops-report, R1); mutants 261214-122044-743921 (append-accepts-torn), 261214-122046-d79602 (damage-reads-as-tail), 261214-122048-2e8a56 (header-unbound), 261214-122049-bf930c (recover-skips-barrier), 261214-122051-8aadbd (recover-drops-report), 261214-122052-cb7afb (fence-keeps-tail), 261214-122054-dc82b4 (recover-skips-rewrite), 261214-122056-4a98f7 (fence-cuts-in-flight), 261214-122057-fc5919 (cut-at-recovery), 261214-122059-93132b (append-skips-cut), 261214-122101-30bcf8 (served-manifest-unsealed) |
| A3 | 261214-122102-9162f2 (owned_barrier at journal:3f38098: one barrier per append, the session's first included, D217); fails-without 261214-122104-befd21 (owned_barrier full at mutant append-second-barrier) |
| A4 | 261214-003100-36c087 (exclusive, before c0e0e75 / after bd74275, three pairs, raw floor; its numbers are append.md's Cost); 261214-083957-5290f4 at journal:69e6008 (passed); rerun 261214-122113-36eeb7 at journal:3f38098 (`--inputs include/**, bench/**, CMakeLists.txt`; the bench appends after a create, so recovery's rewrite is not in it), read whole, 0 FAIL lines, exit 0: one 256-byte put p50 plain 1.215 before / 0.271 after (runs 1.232, 0.880, 1.215 / 0.271, 0.290, 0.254), full 62.83 / 20.16 (62.83, 62.14, 80.93 / 20.04, 20.83, 20.16): the same as 36c087's |
| A5 | 261214-122107-fa633c and gate suite 261214-122110-66206f (suite at journal:3f38098); CI on the pushed branch (TSan, Linux) |

Confirmations for the re-review's findings (the lead's `accept --confirm`):
- R7: fixed at journal:0b78ffa (+ test journal:b160cf1), kept by D217 (journal:a4bf4f1: the cut
  stays deferred); fails-without 261214-122039-30cfca; mutant 261214-122057-fc5919; the reviewer's
  probes adapted to D217 261214-122108-60037a (review2_killed_report by value, fence truncate/sync
  failing, review_recrash; review2_recovery_barrier_fails is now the suite's owned_recovery_fails).
- Lead's R1/R2 message (D217): owned_returned_durable failed at journal:90e035f (iteration
  261214-115546-e0f8ec: 48 of 1,344 full-mode cuts); fixed at journal:a4bf4f1; fails-without
  261214-122038-a93e78; mutant 261214-122054-dc82b4; sweeps 261214-122036-3143cb.
- R8: journal:0b78ffa (docs; no job).
- R9: journal:69e6008; every mutant job above runs the new harness (whole output, hang = exit 2).

Other jobs:
- CI at journal:3f38098 (run 49383781859): superseded by round 7's head.
- Round 6 at journal:a4bf4f1, read whole (grep -a FAIL), superseded by 3f38098 (mutants.py's
  anchor): fails-without 120744-a33844 (48 FAIL, D217), 120749-f2d74a (56), 120753-b549f4 (288),
  120755-223600 (27), 120827-2c9ab2 (18), each failing as it must; mutants 120758-6ee0d3,
  120800-7c41eb, 120803-11da0c, 120805-aa4b88, 120808-a7bff5, 120810-196636, 120813-79ff22,
  120815-d82323, 120817-9bf116, 120822-b43b6f KILLED; 120820-dfaad2 failed: the harness refused
  `append-skips-cut` ("the original text occurs 0 times": D217 renamed `first_append_.cut` to
  `cut_tail_`), fixed at 3f38098; A3 120824-d4b5e7 (40 checks, 0 failures); gate suite
  120834-f212ae 201/201. Cancelled: sweeps ae4e7c, suite 8f2df2, probes e4490d, A4 56e4bc.
- Pre-existing, not this quest's (lead's): mutants.py's `reopen-from-log` and
  `recover-twice-from-table` anchors occur 0 times in journal.h on main too (a static count of
  main's and head's text); neither is in this quest's mutant set.
- Round 5b at journal:90e035f, superseded by D217 and cancelled (queued) or done: 38fe1b, 64834c,
  c7e3cc, 2afa33, c23d9d, 378c9c, 5d87b7, ca491c, 04c52a, fefa63, 922461, cfefaf, 6fdcac, fb15fe
  cancelled; A4 113046-d5e65e cancelled while running (include/ changes); done: f06517 (failed as
  it must), f5ac89, dd65c7, 87c217, 8cb3d0, c05f48, 53af96 (40 checks, 0 failures), gate suite
  113043-5ab73a (199/199). Not cited: they ran 90e035f's code.
- 261214-115546-e0f8ec: iteration (unversioned) of owned_returned_durable at 90e035f's code: the
  lead's case's result (Doing, round 6). 261214-120031-41de33: iteration of D217 (27/27, mutant
  KILLED).
- Round 5 at journal:69e6008 (20 passed, superseded by round 5b's at 90e035f): d6089a, ae7edb,
  5ee507, ca3561, 13110a, 35779b, 1aec8f, 573233, ad9a36, 1f7469, d2246c, 8203b3, 4e0a62, 8ba6ae,
  9c2915, 10d221, 56dc22, de7229, suite cbd8e7, A4 5290f4. 261214-083956-5bf10f failed, read
  whole: 4 FAIL lines, all review2_recovery_barrier_fails "the recovery's barrier runs, then
  fails" (the probe's expectation, ruling 24); review2_killed_report (12 checks), review2_fence_fails
  (280) and review_recrash (346,502) passed.
- 261214-112958-40c67c .. 261214-113032-c29910 (21 jobs): misissued (`--quest` passed as one word
  by a zsh function, so each ran its words as a command at Detent:788bca1, exit 127); cancelled or
  failed, never evidence; resubmitted as the round 5b ids above.
- 261214-104737-85adf4: iteration (unversioned) of owned_recovery_fails and mutant
  recover-rewrites: full passed; plain failed the report check only ({0, 0}, not t-2's extent:
  plain's barrier persists no size), fixed at 90e035f; the mutant KILLED.
- Round 4 at journal:eb19943 (passed, superseded by round 5's): 6fa7a0, 3d845f, 9a7eaa, 1c5982,
  225dc2, 740cd9, 61866b, 87f579, a922f1, 8edd43, 282a01, 80c6ec, 6789df, suite 8978a4; A4
  c92d7c cancelled (include/ changed). The reviewer's 261214-075937-c25527 (probes) and -e9c6c4
  (mutant precision) at eb19943.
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
17. **The first append's cut runs synchronously in `start_append`** (`File::truncate`): completion
   has no truncate primitive, it changes only the size, and it runs once per session only after a
   torn tail. A failed cut fences.
18. **The rewrite keeps the last batch's bytes from recovery** (`detail::BatchRewrite`, up to the
   batch bound, held until the first append or a checkpoint) instead of reading them again: a
   re-read after the kernel evicted kept-clean pages would read the disk's bytes and rewrite them.
19. **The rewrite has its own barrier (Settle) before the batch's writes.** Under one barrier with
   the batch, a power cut could keep the batch and lose the rewrite: damage before a whole batch,
   `Corruption` (mutant `rewrite-skips-barrier`). So the session's first append after a recovery
   that kept a batch costs two barriers, once; every other append one. D216 names the
   "rewrite and sync"; `owned_barrier` checks 2 for that append and 1 for the rest. Lead: A3's
   "one per append" holds per append after the first of a session; say if A3 needs rewording.
20. **Recovery keeps its `SyncData` and directory sync** (O3; main had the directory sync, ruling 5
   the data sync): "writes nothing" means no write and no truncate, checked by faultfs's counts
   and the bytes; the syncs make what a killed process left dirty durable before the consumer acts.
21. A t-2 replayed from pages a failed barrier kept clean is not durable until the first append's
   rewrite reaches its barrier (D216's consequence); `owned_failed_barrier` allows {t-1} for a
   power cut in that window, for that row only (`replayed_clean`). Its t-2 is appended in the
   session that created the journal (no rewrite before it), so the fault rules keep sync 1 and a
   mutant of the rewrite fails only where its hazard shows, in the reopen's first append.
23. Never commit in the worktree while `mutants.py` runs there: it rewrites `include/` while it
   builds. journal:2f42988 captured `append-skips-rewrite`'s edit of `journal.h`; amended (never
   pushed) to journal:0b78ffa, whose `journal.h` is the intended one.
22. The reviewer's probes are rerun from an adapted copy
   (`Detent/.scratch/detent/journal-append-one-barrier/probe-r5/`, changes marked "D216:"):
   `review2_killed_report`'s count is a by-value check, the rewrite failure moved to the first
   append (plus the rewrite's barrier failing), and the sync indices shift by one (the first
   append's rewrite barrier is the session's first sync).
24. **261214-083956-5bf10f's one failure is the adapted probe's expectation, not a defect.**
   `review2_recovery_barrier_fails`, "the recovery's barrier runs, then fails", expected {t-1, t-2}
   and got {t-1} (3- and 10,000-byte t-2, plain and full). The case by value (faultfs, 3-byte t-2;
   the 10,000-byte one the same with 10,024 bytes): (1) t-1 acknowledged and durable, file ends at
   t-1. (2) A reopened session's first append rewrites t-1 (sync 1 ok), writes t-2 (27 bytes);
   sync 2 fails with `keep`: t-2's pages clean, not durable; the append throws EIO, so **t-2 is
   never acknowledged**; killed before the fence: the cache holds t-2, the disk t-1. (3) The
   same-boot recovery replays {t-1, t-2} from the cache, writes nothing (D216); its `SyncData`
   runs, persisting the cache with the clean pages at their durable bytes (full: t-1 + 27 zero
   bytes; plain's barrier persists no size), then fails: the cache drops to the disk's bytes and
   recovery throws EIO, returning nothing. (4) The next recovery returns {t-1}, reports {27, 0}
   full ({10024, 0}; {0, 0} plain); its append of t-3 survives every power-loss draw ({t-1, t-3}
   full). Every acknowledged batch (t-1, t-3) is kept; t-2's loss is D214's indeterminate outcome.
   At eb19943 recovery rewrote t-2 (dirtying its pages) before that sync, so the run made it
   durable; D216 moved the rewrite to the first append. Fixed the probe copy (a "D216:" note) and
   added the case to the suite by value, `owned_recovery_fails` (journal:90e035f); mutant
   `recover-rewrites` (recovery rewrites before its barrier) returns {t-1, t-2} and {0, 0} there:
   killed (iteration 261214-104737-85adf4, which also showed plain's {0, 0}).
25. **D217 supersedes rulings 18, 19, 21 and the D216 reading of 24.** The rewrite is
   recovery's again (no `BatchRewrite`, no Settle barrier), so A3's exception no longer occurs:
   `owned_barrier` checks one barrier for every append, the session's first included. Lead: A3's
   second sentence (D216's exception) can be dropped; the check is stricter, not looser.
   `owned_recovery_fails` rows by D217's value: the recovery's barrier kept clean -> {t-1, t-2};
   dropped -> {t-1}; ran then failed -> {t-1, t-2} (the rewrite dirtied the pages, the run wrote
   them); the recovery's rewrite write failing -> {t-1, t-2} from the cache; the first append's
   write or barrier failing -> {t-1, t-2}; every report empty. `owned_failed_barrier` loses
   ruling 21's `replayed_clean` allowance: once the reopen returned, a power cut keeps it.
   `owned_fence_paths` fails t-2's barrier at sync 1 (no rewrite barrier before it).
26. **The owned recovery's device flush is `IO::flush_device`, in every mode** (D218 names
   plain mode). completion's `IO` does not expose its flush mode, so the journal cannot skip it
   where `SyncData` already persists: full mode and Linux pay a second flush per open
   (`F_FULLFSYNC` on `owner.lock`; Linux `syncfs`), not measured; the steady-state append is
   unchanged. Precedent: `Store::found` flushes in every mode. A mode query is completion's API
   (another repository); lead: say if the per-open cost needs it.
27. **The cut's `SyncData` runs synchronously in `start_append`**, with the truncate (ruling 17),
   on the asynchronous path too: once per session, only after a crash left a tail. A failed cut
   or sync marks the store failed before any write.
28. **A4 not rerun:** the steady-state append path is unchanged (the diff touches the
   `cut_tail_` branch, taken once after a reported tail, and the recovery's end); the bench
   appends after a create, with neither. 36eeb7 at journal:3f38098 stands.
30. **Plain mode, the cut synced and t-3 unwritten: X's sectors or zeros at a size between**, not
   "X's tail or nothing" (the review's summary of its report histogram). Iteration
   261214-143010-b71d63 found 104 of 480 plain cells there with 457, 969 or 1,024 bytes of X's
   sectors and zeros; the plain barrier orders the truncate, it does not persist it, so a power cut
   draws the size as at kill 1. Nothing of t-3 exists yet and X is never whole (its payload's end
   was zeros on disk), so the cell's safety holds; append.md's table row and the test say so. The
   report is pinned to those bytes in every cell (R20).
29. R16 is documented (the review's first option), not fixed by rewriting the tail's bytes: the
   batches are unaffected, and a rewrite of bytes recovery does not accept would write a torn
   batch's pages durable for no reader.
16. Round 4's iteration (837e3a) fixes, tests only (journal:eb19943): journal_test
   `append_failures` now checks every injected failure recovers exactly {first} after a power loss
   (narrower than the old {first} or {first, second}: the fence cuts the batch, D215's table); its
   "completed barrier keeps the batch" check was main's design, which D215 reverses.
   owned_fence_paths's begin/finish path checks the operation's result is EIO and `finish_append`
   refuses with `std::logic_error` ("journal unavailable", main's contract, kept: no API change).
