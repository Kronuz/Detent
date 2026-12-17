# consensus-compat: journal

State: waiting on jobs 261216-233021-010a9b 261216-233025-79f96b 261216-233030-7a2ca8
Quest: .campaign/detent/quests/consensus-compat.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-16 round 5 (review fix round, fresh contributor). consensus:a3607bd code + tests:
  F1 `received()` in membership.h (codec, RFTSNP descriptor and its RFTM, RFTXFR frame and
  prefix; is_transfer takes any RFTXFR version); F3 Worker passes `admit` judging
  `frontier.closed` (RFTHARD); N1 Links refuses raised floors / wire_max (CONSENSUS_SPOOF_VERSIONS
  in hello_test). Tests: worker_test hostile_transfer_frames, driver_test write_version_knob,
  driver_close_test closed_unknown_hard, links_test version_floor. consensus:8ce8c18 hello.md
  (Received versions, shared-Host order, floor refusal) and 6 mutants. Probe 261216-191749-eed354.
- consensus:fee72cb DTFT fetch frames named the same way (is_fetch_frame any version; codec_test,
  hello_test is_transfer). Probe -191749-eed354 at a3607bd: worker, compat, lazy_noop, codec,
  hello_*, links passed; driver (Sink hears the next range only after apply) and driver_close
  (raw Store needs its inventory ready) failed: fixed in consensus:9cffd3c. Probe
  261216-192153-b49a89 at 9cffd3c: driver, driver_close, codec, hello_*, links 8/8 passed.

- 2026-12-16 round 5 result (lead): all green at consensus:9cffd3c: suite 261216-192540-f42ecd;
  plain -192419-b7648a, -192423-a2652a; the 13 mutants -192438-c502eb .. -192534-01eeaa each
  killed by a real check.
- consensus:116b373 merges main (consensus:0b4995f pins journal 9e507b4, journal-reopen-after-restore:
  restore/judge before the reopen). consensus:7aa2bf1 adds driver_close_test
  closed_unknown_checkpoint (F3's RFTBCKP half) and mutant journal-reopens-before-restore.
  Probe 261216-221958-c8ec28 at 7aa2bf1: closed_unknown_hard 19/0; closed_unknown_checkpoint 1 FAIL
  "restores this build's RFTBCKP3 checkpoint: RFTBCKP1". Probe -221959-4d2bc6 (old journal order):
  that FAIL plus the 3 expected RFTBCKP4 table checks.
- 2026-12-16 round 6 (fresh contributor). Cause: the test's expectation, not the knob. The
  encoder picks RFTBCKP by content (checkpoint_encoder.h: v3 only with a membership, v2 only with
  an application format, else v1); the write-version knob governs RFTM only (encode_membership
  writes the lowest version carrying it, capped by the knob). The case's lone group has a fixed
  configuration and no application format, so RFTBCKP1 is exact. consensus:c7b919a checks
  RFTBCKP1 exactly (no loosening, D152). Not an F4-class defect: no stored-version writer reads the
  knob except RFTM (Core's Configuration entries, tested by write_version_knob and compat).

- Round 6 red (lead): suite 261216-223933-a2acf3 and plain -224336-e1b5c5 failed only
  closed_unknown_checkpoint's compound check (RFTBCKP1 magic matched). Passed at c7b919a:
  -224334-2a0309, -224335-e955f7, -224335-f70315, -224337-87dc4c; F3 mutant -223939-153f90 killed
  on the 3 expected RFTBCKP4 checks. consensus:8f4d5e0 splits the check per value (restores,
  magic, closed, dependency count, application). Hypothesis: `closed` is empty by design
  (Worker::close_store records no closed hard state when the checkpoint covers every batch), so
  the case checks `closed.empty()`. Probe 261216-232808-e4d161.
- Probe -232808-e4d161 at 8f4d5e0 passed (closed_unknown_hard 19/0, closed_unknown_checkpoint
  21/0, ctest driver_close passed): the failing part was `!closed.empty()`, a wrong expectation,
  not a restore defect. Gates at 8f4d5e0: suite 261216-233021-010a9b, F3/F4 driver plain
  -233025-79f96b, F3 fails-without -233030-7a2ca8 (mutant consensus:e369991). Plain runs that passed
  at c7b919a (2a0309, e955f7, f70315, 87dc4c) ran code unchanged by 8f4d5e0 (test/driver_close only).

## Next

1. When round 6's jobs end: read each whole; the fails-without must show the 3 RFTBCKP4 table
   checks failing (the RFTBCKP1 check now passes there). Paste `campaign brief`'s table.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

- msg-1344 (ours to the lead): answered 2026-12-16 in the quest's Decisions; built in
  consensus:1886e91 (RFTM Unsupported, lazy_noop by value).
- msg-1340 (ours to the lead): answered 2026-12-16 in the quest's Decisions; built in
  consensus:a875102 (setter chain, hello_fuzz, RFTBCKP/RFTCLOS).
- Jobs examined: 261216-140553-eaa7f5 failed (compat_test's missing include, fixed in 94250e7);
  261216-142217-c077d2 failed (built nothing, superseded by a875102's probe).

Class (F1, F2, lead's ruling): a version this build does not know, received from a peer or read
from storage, is a refusal by name at the receiving boundary, never a throw that escapes into a
fence or a crash. Received sites (re-judged; round 5 at consensus:fee72cb), each with its
value-checking test (hello.md "Received versions" has the same table):

| Site | Decodes | Verdict | Test |
|---|---|---|---|
| transport/codec.h control entry | append's RFTM | `received()`: Corruption `control entry: unsupported RFTM3: ...` | compat received_membership_versions (codec-passes-unsupported) |
| core.h valid_entry | another transport's append RFTM | dropped, follower persists the next RFTM1 | compat received_membership_versions (core-throws-unknown-membership, F2) |
| snapshot.h decode_snapshot (was "unchanged": F1) | Begin's RFTSNP02 embedded RFTM | `snapshot membership: unsupported RFTM3: ...`; session Closed, Worker unfenced | worker_test hostile_transfer_frames (snapshot-passes-unsupported) |
| snapshot.h decode_snapshot (was "unchanged") | RFTSNP version | `snapshot descriptor: unsupported RFTSNP03: ...` (was unnamed framing) | worker_test hostile_transfer_frames, by value |
| snapshot_channel.h frame_length, snapshot_transfer.h decode_transfer (was "unchanged") | RFTXFR version (Begin/Chunk/all) | `transfer frame: unsupported RFTXFR02: ...` (was "invalid frame magic") | worker_test hostile_transfer_frames, by value |
| transport/host_transport.h is_transfer | RFTXFR family | any version is a transfer, so the channel names it (was RPC codec drop) | hello_test version |
| transport/fetch.h decode_fetch, is_fetch_frame | Peers DTFT version | `fetch frame: unsupported DTFT0002: ...` (was unnamed) | codec_test fetch_frames, by value |
| transport/peers.h:761 | Peers bulk transfer frames | same SnapshotChannel::receive | worker_test (Peers test file outside the set: ruling) |
| links.h read_hello, session.h, hello_fuzz.cc | DTHL (node, Peers) | HelloRefused / Unsupported by name (round 1-2) | node_hello_test, hello_test (A1) |
| rpc_fuzz.cc:84, fuzz_decoders.cc:125 | RPC codec, case 9 | catch Corruption / std::exception: unchanged, `received()` keeps them right | fuzz corpus in suite |
| admission_join.h:564 | DTJN | JoinFault::version (admission.md): unchanged | admission tests |

Stored sites (A3): RFTINIT/RFTJOIN/RFTBTCH/RFTHARD/RFTBCKP/RFTCLOS/RFTM judged first (compat
stored_versions, unknown_storage_versions; retained_state.h:69 lets Unsupported through). Shared
Host: worker.h recover now judges RFTHARD in `admit` before the reopen (F3, driver_close_test
closed_unknown_hard, worker-skips-admit); RFTBCKP before the reopen is journal-reopen-after-restore's.
driver.h:413 RFTCLOS: judged before open, Unsupported reaches the caller (compat stored_versions).

Round 5 at consensus:9cffd3c (pushed; CI on the push). Plain, exit kept: A1 261216-192408-a52aa4
(node_hello, hello_*), A2,A3 -192412-f39c8c (compat, lazy_noop), worker -192416-9f88a0 (F1),
driver+driver_close -192419-b7648a (F3, F4), links+codec -192423-a2652a (N1, DTFT); A6 suite
-192540-f42ecd. Fails-without at mutants of 9cffd3c (test/transport/mutant_commit.py), each with its
plain command: snapshot-passes-unsupported -192438-c502eb (worker), codec-passes-unsupported
-192442-acab89 (compat; text regenerated for received()), worker-skips-admit -192447-b636b8,
driver-drops-write-version -192452-b1e338, driver-skips-open-groups -192457-98024e (driver,
driver_close), links-accepts-raised-range -192502-39ebc5 (links); rerun since their tests or files
changed: accept-disjoint-wire -192508-8471b6, accept-longer-hello -192516-1a5da4,
accept-reserved-flag -192520-2713b8, accept-other-version -192524-efce32 (hello_test changed),
ignore-write-version -192527-4ce07d, membership-skips-judge -192531-671b27 (membership.h
changed), worker-drops-write-version -192534-01eeaa (worker.h changed).
Kept from round 3/4 (mutated file and test unchanged since): core-ignores-write-version
261216-174330-10ac1a, storage-skips-judge -174338-3cda98, checkpoint-skips-judge -174342-5aa8dc,
closed-skips-judge -174349-d47c17 (compat failed each); F2: core-throws-unknown-membership at
944de67, 261216-185219-a39d06 exit 8, read whole: compat failed 2 checks ("got: fenced"): killed,
F2 closed (plain 261216-185212-dd873b passed at 33107bd).

Round 6 at consensus:c7b919a (pushed). Since 9cffd3c the branch changed only CMakeLists.txt (journal
pin 9e507b4, from main), test/driver_close_test.cc, test/transport/mutant_commit.py and
docs/mechanisms/hello.md (shared-Host order): no file the review saw as code changed except the
journal pin, and the only test change (closed_unknown_checkpoint) is new, outside F1/F2/F4.
- F1: stands on worker plain 261216-192416-9f88a0 and mutant snapshot-passes-unsupported
  -192438-c502eb (worker.h, snapshot*.h, membership.h, worker_test unchanged since); suite
  261216-223933-a2acf3 reruns the plain at c7b919a.
- F2: stands on fails-without 261216-185219-a39d06 (core-throws-unknown-membership) and
  codec-passes-unsupported -192442-acab89 (core.h, codec.h, compat_test unchanged).
- F3: RFTHARD half stands on worker-skips-admit -192447-b636b8 (worker.h unchanged); RFTBCKP half
  (closed_unknown_checkpoint, new): fails-without 261216-223939-153f90 at mutant
  journal-reopens-before-restore (consensus:e707747, journal fa01cde), plain in suite -223933-a2acf3.
- F4: stands on driver-drops-write-version -192452-b1e338 and driver-skips-open-groups
  -192457-98024e (driver.h, driver_test unchanged).
- A6: suite 261216-223933-a2acf3 at c7b919a (campaign verify).
- Plain reruns at c7b919a (the journal pin changed, so brief counts round 5's plain jobs as other
  code): A1 261216-224334-2a0309 (node_hello, hello_*), A2,A3 -224335-e955f7 (compat, lazy_noop),
  F1 worker -224335-f70315, F3,F4 driver+driver_close -224336-e1b5c5, N1 links+codec -224337-87dc4c.
Examined: probes 261216-221958-c8ec28 (at 7aa2bf1, 1 FAIL: the RFTBCKP3 expectation, fixed in
c7b919a) and -221959-4d2bc6 (the same FAIL plus the 3 expected RFTBCKP4 checks at mutant f2678e3).

Superseded, examined: round 4 plain A1 261216-185215-a4a886 and suite -185222-e2e109 at 33107bd
both passed (exit 0), code since changed. Probe 261216-191749-eed354 at a3607bd failed (driver,
driver_close: test bugs, fixed in 9cffd3c); probe -192153-b49a89 at 9cffd3c passed 8/8.
Earlier rounds' superseded jobs: journal history.

| Criterion | Evidence |
|---|---|
| A1 | 261216-224334-2a0309, 261216-224337-87dc4c (c7b919a, passed) |
| A2 | 261216-224335-e955f7 (c7b919a, passed) |
| A3 | 261216-224335-e955f7 (c7b919a, passed); pending at 8f4d5e0: 261216-233025-79f96b, fails-without 261216-233030-7a2ca8 (F3 RFTBCKP) |
| A4 | 261216-224335-f70315, 261216-224337-87dc4c (c7b919a, passed); pending: 261216-233025-79f96b; round-5 mutants above stand |
| A5 | [artifact] consensus:1886e91 `docs/mechanisms/hello.md` (Bytes, Refusals, Versions, The floor never rises, The write-version knob, Stored versions incl. RFTM) and `docs/mechanisms/admission.md` (review N1, N4 of consensus-peers-spki) |
| A6 | pending: suite 261216-233021-010a9b at consensus:8f4d5e0; CI on its push (suite -223933-a2acf3 at c7b919a failed: the closed check, fixed) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The knob is a ceiling, not a target: `encode_membership` writes the lowest RFTM version that
  carries the membership, so at knob 1 and 2 a limitless membership has the same bytes; the knob
  bites only on limits (round 1's encoder, kept).
- Core writes Configuration entries at `max(knob, version of the committed configuration)`: a
  removal keeps the committed limits, and every member holding the committed entry already read
  its version, so a lowered or lagging knob never stalls or throws in a removal. Requested changes
  above that are rejected as InvalidMembership.
- (round 5, F4) Superseded: driver_test `write_version_knob` tests the Driver's knob (test/driver_*
  joined the set).
- RFTM's version is a 64-bit word: a version that fits 32 bits is Unsupported, named in as
  many digits as it takes (RFTM12 reads RFTM01 through RFTM02); a word past 32 bits is
  Corruption (journal::Unsupported carries a uint32).
- A received frame with an unknown RFTM stays a refused frame (option (a) of msg-1344): the
  transport codec rethrows it as Corruption naming it, so fuzz/rpc_fuzz.cc (outside the file set,
  catches Corruption) and the links' frame handling are unchanged.
- RFTSNP and RFTXFR01 are wire-only (snapshot transfer frames), governed by the hello's wire
  negotiation, not stored magics.
- (round 5) One helper, `received(what, decode)` in membership.h, is the received-frame refusal
  for every site (codec, RFTSNP and its RFTM, RFTXFR, DTFT): the class's sites name the version as
  Corruption, never a second mechanism. RFTSNP03, RFTXFR02 and DTFT0002 were already refused
  (closed sessions) but unnamed; they now name it (sweep table), since the class says "by name".
- (round 5) is_transfer and is_fetch_frame take their family at any version, so an unknown version
  reaches the decoder that names it rather than another path's generic drop.
- (round 5) The Peers-level Begin frame test (test/peers_wake_test.cc) is outside the file set;
  peers.h:761 calls the same SnapshotChannel::receive that worker_test drives.
- (round 5, N1) The test-build switch is `CONSENSUS_SPOOF_VERSIONS`, defined by hello_test.cc before
  its includes: consensus and its transport are header-only INTERFACE targets, so no translation
  unit of another definition links into that executable; CMakeLists.txt stays untouched (outside
  the set).
- (round 5, F3) closed_unknown_hard writes the newer build's record through a raw journal Store
  on the same Host (`Store::close` takes the closed bytes as given). The RFTBCKP half of P2 needs
  journal-reopen-after-restore; its test belongs with the lead's journal pin bump.
