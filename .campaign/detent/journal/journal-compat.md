# journal-compat: journal

State: waiting on jobs 261214-171424-69e8a2 261214-171426-bd6ed6 261214-171427-a063d6 261214-171429-7a9e59 261214-171430-cc52ad 261214-171432-fea4a7 261214-171434-b21ff3 261214-171436-1bb193 261214-171437-88318a 261214-171439-5ac828 261214-171441-f70521 261214-171442-9c583f 261214-171444-8142b8 261214-171446-90a709 261214-171448-5c0ff7 261214-171449-6cbb95 261214-171451-280391 261214-171453-048656 261214-171455-5fc508 261214-171456-e0e42c 261214-171458-21fbf2 261214-171459-9201e9
Quest: .campaign/detent/quests/journal-compat.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Review round 1 (reviews/journal-compat-correctness.md, CHANGES at journal:16765166) fixed at
journal:496f8be, pushed for CI. Every criterion's evidence, the reviewer's probes (run.sh, fresh
checkout) and the suite are queued at it; next: read each result whole.

- F1 (class: a fragment-rule judgment on bytes one write may not have produced). Rule narrowed per
  the lead's ruling: `judge_fragment` runs only for a header wholly inside one current sector
  (`within_sector`); a header spanning two sectors parses as before (a tear ends the data). R1
  item 1's "on a current sector" holds: a split header lies on two sectors, so no escalation. The
  class's other transitions: the zero-length end (ruling 4) and the reserved byte go through the
  same call, so one gate covers all three. Tests: compat_fragment_split (splits 1/3, 2/2, 3/1,
  each recovering the turn before it), the suite's journal_turn_log and journal_turn_log_power;
  mutant fragment-split-judged (fails-without).
- F2 (class: a removal in Host::open before every stored version is judged). Open now judges the
  layout, every shard and every loop's log of the stored generation (deferred driver recovery, or
  a re-partition's whole read moved from repartition() into open) before `remove_leftovers`, which
  does all three removals: pending files, stale shards, other generations' logs; the fresh
  layout is written after it. Tests: compat_host_leftovers (RFTW0003 beside layout.pending,
  another generation's log, a stale shard; directory byte-identical), compat_rftw_host_loops;
  mutant leftovers-before-judge (fails-without).
- F3 (class: a version-1 rule applied before the version is judged). `parse_header` and
  `RecordReader::enter_block` place the CRC from the count, verify, judge, then apply
  `header_shape`. Tests: compat_framing_shape (byte 44, byte 52, a manifest count; scan and record
  reader); mutant framing-shape-first (fails-without).
- N1: no separate iteration; the suite at the head runs journal_turn_log and journal_turn_log_power.
- N2: compatibility.md states the 64 KiB bound. N3: compat_shared_manifest (the reviewer's P5).
  N4: not taken (A1 does not name artifacts; compat_artifacts runs in the suite).

Round 0 (journal:6687fb5, journal:1676516): the test reseal over the wrong range, the
RecordReader buffer reuse, the shared-admit inventory scan, and the iteration loop that swallowed
exit codes.

## Next

1. Read each queued job's log whole (grep -a FAIL); fix any failure by root cause, resubmit.
2. CI on the pushed branch (Kronuz/journal, quest/detent/journal-compat) green; then a correctness
   review by the lead.

## Blocked on

Nothing blocking. Asks for the lead: (1) done: the lead added fuzz/** and both harnesses accept
Unsupported (journal:6687fb5). (2) CMakeLists.txt is outside the file set, so the compat cases run
as `host_test compat_*` (registered by host_test.cc's case list) instead of their own target.
(3) Pre-existing at main: 16 of test/mutants.py's mutants no longer apply (their text occurs 0
times at journal:bef285c), e.g. open-skips-mark, reopen-from-log, wake-ignores-claim.

## Format table (before code)

Mechanism: R1 (Xapiand:c0ffd7d3e, docs/design/compatibility.md, "Requests to Detent's lead").
A magic is a family, then its version in a fixed count of ASCII digits, read apart. Outcomes:
**read**; **unsupported** = `Unsupported` (a `std::runtime_error`, never a `Corruption`) naming the
magic found and the window ("unsupported KTB2: this build reads KTB1 through KTB1"), thrown before
any byte of the directory changes; **corrupt** = `Corruption` (or the framing's `Tail::damage`).

Windows at release 1 (oldest..newest read; every version in a window is one this build writes,
except KRNZART1, read and never written):

| Format | Family, digits | Window | Check that guards the version (frozen with it) |
|---|---|---|---|
| turn log block | `RFTW`, 4 | 2..2 | sector trailer CRC (current sector), identity, segment, block at 8-35 |
| manifest | `KRNZJMC`, 1 | 1..2 | CRC-32C over the file (record) at its end |
| data file | `KNZJDTA`, 1 | 1..2 | none version-independent: the magic at 0 alone |
| batch | `KTB`, 1 | 1..1 | the 24-byte header's CRC at 20 (seal, offset, bytes 0-19) |
| artifact | `KRNZART`, 1 | 1..2 | none version-independent: the magic at 0 alone |
| seal | `KNZSEAL`, 1 | 1..1 | inside a KRNZART2 artifact at 44: the magic alone |
| layout | `RJHL`, 4 | 1..1 | CRC-32C over the file at its end |
| group table shard | `RJGT`, 4 | 1..1 | CRC-32C over the file at its end |
| framing block (`STRLOG01`) | the stream magic's trailing digits are its version | the stream's own | header CRC-32C at its end, found by the count at 56; identity, segment, block at 8-35 |

Cells: reader x (current version | newer or older version, checks passing | unknown fragment type
or nonzero reserved byte under the current version).

| Format | Reader | Current | Outside the window | Unknown fragment / reserved |
|---|---|---|---|---|
| RFTW | recover: `TurnLog` open, `TurnLog::read` (scan_segment) | read | unsupported, before the open record or any write (today: a gap) | corrupt (today: a gap, the data's end) |
| RFTW | open: `Host::open` | read | unsupported before any loop writes: every loop recovers before any loop starts | corrupt |
| RFTW | replay: `RecordReader` (live, peek, forward copies) | read | unsupported (today: Corruption) | corrupt (today) |
| RFTW | rollover: `Host::repartition` | read | unsupported before a target log is written: every old loop is read first | corrupt |
| KRNZJMC | recover: `Journal::recover` (manifest file) | read | unsupported before the data file is opened | n/a (no fragments) |
| KRNZJMC | open: shared `recover` (checkpoint record, table entry) | read | unsupported before reopen, restore or replay | n/a |
| KRNZJMC | rollover: reclamation of `manifest.pending-*` | kept unless owned | kept (never removed as an orphan) | n/a |
| KNZJDTA | recover | read | unsupported before restore, replay, rewrite or sync | n/a |
| KTB | recover/replay: batch loop | read | unsupported where met, before the rewrite, sync, or cut (today: torn tail, cut by the first append) | n/a |
| KTB | recover: later-header scan past a torn batch | Corruption (damage before a later batch) | unsupported | n/a |
| KRNZART, seal | recover: restore; open: artifact open and verification | read | unsupported (today: Corruption) | n/a |
| KRNZART | rollover: reclamation | owned check | kept | n/a |
| RJHL | open: `Host::open` | read | unsupported before any pending file is removed | n/a |
| RJHL | rollover: repartition | writes own version | never reached: open refused | n/a |
| RJGT | open: `Host::open` load_table | read | unsupported before any stale shard is removed; never read as a damaged shard | corrupt state byte (today) |
| framing | recover/open: `framing::scan` | read | unsupported before the tail rule, at block 0 or mid-log, and at any later block when the scan stops early (today: damage or torn) | `Tail::damage` (today: the fragment CRC covers type and reserved) |
| framing | replay: `framing::RecordReader` | read | unsupported (today: Corruption) | corrupt (today) |

Writers (R1 item 5): each writes only its own versions, and every reader above refuses a newer
version before a writer runs. The older branch has no case at release 1 (each window's oldest is
written, KRNZART1 is immutable): the turn log rolls over at its own version at every open (a new
segment, never a block an earlier open wrote); the Journal appends KTB1 under the frontier's declared
KRNZJMC1/2, both its own, and a checkpoint writes KRNZJMC2, KNZJDTA2, KRNZART2 and KNZSEAL1 even over
KRNZART1 artifacts; the Host rewrites whole files at its own version.

Design check against the table: every "unsupported" cell throws from a read that precedes the
format's first mutation in that path; `Unsupported` does not derive from `Corruption`, so the
damage catches (host shards, reclamation, faultfs recovery) never absorb it.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | fails-without at each mutant: rftw-unjudged 261214-171424-69e8a2, manifest-unjudged 261214-171426-bd6ed6, data-file-unjudged 261214-171427-a063d6, batch-unjudged 261214-171429-7a9e59, layout-unjudged 261214-171430-cc52ad, table-unjudged 261214-171432-fea4a7, framing-unjudged 261214-171434-b21ff3, leftovers-before-judge 261214-171436-1bb193, framing-shape-first 261214-171437-88318a; host-loops-not-deferred killed 261214-171441-f70521; every compat case at head 261214-171456-e0e42c |
| A2 | mutants killed: admit-after-rewrite 261214-171442-9c583f, shared-admit-after-reopen 261214-171444-8142b8, later-header-unjudged 261214-171446-90a709; compat cases at head 261214-171456-e0e42c |
| A3 | fails-without: fragment-split-judged 261214-171439-5ac828; mutants killed: fragment-type-gap 261214-171448-5c0ff7, fragment-reserved-gap 261214-171449-6cbb95, fragment-end-gap 261214-171451-280391, turn-log-writes-older 261214-171453-048656, append-under-newer 261214-171455-5fc508; compat cases at head 261214-171456-e0e42c |
| A4 | `docs/mechanisms/compatibility.md` (journal:496f8be): each format's family, digits, window and frozen envelope, where each reader judges, the 64 KiB judge bound; CHANGELOG.md entry |
| A5 | suite 261214-171459-9201e9 (campaign verify --for A5); CI on the pushed branch at journal:496f8be |

Reviewer probes at the fixed head: 261214-171458-21fbf2 (run.sh P1-P5, fresh checkout).

Other jobs examined: suite 261214-165456-4c3777 failed at journal:16765166 (F1; fixed);
reviewer probes 261214-165937-a7028a (F2, F3) and 261214-170443-b31f36 (F1); round 1 fails-without
261214-165420-2932b3, 261214-165422-25bab2, 261214-165424-b3e4e2, 261214-165426-09ae7d,
261214-165428-292299 passed at journal:1676516 and are resubmitted at the head; the other round 1
evidence jobs were cancelled as superseded. 261214-162149-ed7e63 (passed by exit code, but compat_framing and
compat_shared_admit printed FAIL: the iteration loop swallowed the exit, see Doing);
261214-164418-71c4f7 failed (compat_framing at the record reader, journal_fuzz_framing_replay:
the RecordReader buffer bug, fixed in journal:1676516).

## Result

<When the round's jobs pass.>

## Rulings I made

1. Version digits: a magic's version is its last `digits` bytes as ASCII decimal; a non-digit there
   is not the family (damage), never unsupported.
2. Framing envelope: D1 freezes "the check that covers [the version], and everything a reader uses
   to find" it. The framing header's check is its CRC at the header's end, found by the count at
   56, so those join the 36 bytes the design's table names; a block is unsupported only when that
   CRC verifies (else the tail rule, as today).
3. KNZJDTA, KRNZART and the seal have no check at a version-independent place (the header CRC moves
   with the version), so their magic alone decides; a damaged digit reads as unsupported, which
   refuses and changes nothing.
4. Turn-log record kinds (inside a whole record) stay as today (an unrecognized one is a gap):
   R1 item 1 closes fragment types and the reserved byte; a record-kind change raises the version
   under R1 item 6. A zero-length fragment header with a nonzero type or reserved byte is corrupt
   too: the closed set on a current sector is all zeros (the data's end) or a fragment.
5. Batches are judged where recovery meets them; replay callbacks before a refusal build unpublished
   state, as the Journal's contract already requires (a later batch can fail).
6. Reclamation keeps a file of an unsupported version: it is not provably this journal's orphan.
7. (Lead's ruling on F1, applied) R1 item 1's "an unknown one on a current sector" reads as a
   fragment header wholly inside one current sector: one write wrote it. A header spanning two
   sectors may hold two writes (a power-cut tear), so it is not judged; it parses as before.
8. Host::open's re-partition judge pass moved from repartition() into open, ahead of
   remove_leftovers: one whole read per old log before any removal, as before (no extra read).
