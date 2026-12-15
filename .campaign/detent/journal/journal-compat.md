# journal-compat: journal

State: waiting on jobs 261214-164706-e17ea4 261214-165420-2932b3 261214-165422-25bab2 261214-165424-b3e4e2 261214-165426-09ae7d 261214-165428-292299 261214-165430-1d8c79 261214-165432-424b79 261214-165433-4c9fb8 261214-165436-1fa7dd 261214-165438-cf060c 261214-165439-351927 261214-165441-b746c2 261214-165443-5f5e80 261214-165445-1238cb 261214-165447-d59e40 261214-165448-6d8187 261214-165454-edab44 261214-165456-4c3777
Quest: .campaign/detent/quests/journal-compat.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 fixes (journal:6687fb5, journal:1676516): the two compat failures of
261214-162149-ed7e63 root-caused and fixed, fuzz harnesses accept Unsupported. Head journal:1676516,
pushed for CI. Iteration 261214-164706-e17ea4 (whole build; host_*, framing, turn_log, journal, fuzz
replays) and every criterion's evidence queued at the head (Evidence below); next: read each result
whole, fix what fails.

Root causes (no check loosened):
- compat_framing, scan: the case resealed block 2's header with a CRC over the file from 0, not over
  the header, so the header failed its own check and was never judged. Test fix: `reseal_end` takes
  the sealed range's start.
- compat_framing, record reader (and journal_fuzz_framing_replay, 261214-164418-71c4f7):
  `RecordReader::enter_block` kept the header's fixed part as a view into the chunk buffer its
  manifest/CRC reads reuse, then judged and matched it after they overwrote it. Code fix: its own
  buffer.
- compat_shared_admit: the case closed its store before the inventory scan completed, which close
  refuses (`ready()`). Test fix: complete the scan first.
- Exit 0 with FAIL lines (lead's note): host_test exits nonzero on a failed check; the iteration
  command's `|| echo "FAIL case"` loop swallowed it. Every later iteration exits nonzero on any FAIL.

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
| A1 | fails-without at each `<format>-unjudged` mutant (test/mutants.py): rftw 261214-165420-2932b3, manifest 261214-165422-25bab2, data file 261214-165424-b3e4e2, batch 261214-165426-09ae7d, layout 261214-165428-292299, table 261214-165430-1d8c79, framing 261214-165432-424b79; mutant host-loops-not-deferred killed 261214-165433-4c9fb8; every compat case passes at head 261214-165454-edab44 |
| A2 | mutants killed: admit-after-rewrite 261214-165436-1fa7dd, shared-admit-after-reopen 261214-165438-cf060c, later-header-unjudged 261214-165439-351927; compat_admit, compat_shared_admit, compat_later_header pass at head 261214-165454-edab44 |
| A3 | mutants killed: fragment-type-gap 261214-165441-b746c2, fragment-reserved-gap 261214-165443-5f5e80, fragment-end-gap 261214-165445-1238cb, turn-log-writes-older 261214-165447-d59e40, append-under-newer 261214-165448-6d8187; compat_fragment_*, compat_framing_fragment, compat_writers pass at head 261214-165454-edab44 |
| A4 | `docs/mechanisms/compatibility.md` (journal:867e2f9): each format's family, digits, window and frozen envelope, and where each reader judges; CHANGELOG.md entry |
| A5 | suite 261214-165456-4c3777 (campaign verify --for A5); CI on the pushed branch at journal:1676516 |

Other jobs examined: 261214-162149-ed7e63 (passed by exit code, but compat_framing and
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
