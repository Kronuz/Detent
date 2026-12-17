# consensus-compat: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-compat.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-16 round 1 started at consensus:fbb69f5. Read R2 (Xapiand:c0ffd7d3e compatibility.md
  "Requests to Detent's lead"), node_hello.h, hello.h (Peers), links.h, storage.h, membership.h,
  journal fa01cde's Format/Unsupported/judge (journal-compat landed it; one shape: reuse it).
- Building the in-file-set parts: hello items 1-3 (judge DTHL family/version apart via
  journal::Format, `HelloRefused` for a longer hello and reserved flags, `negotiate_wire` and
  `Link::wire`), the floor pinned (`wire_floor`/`rpc_floor` = 1), storage item 6 (RFTINIT/RFTJOIN/
  RFTBTCH/RFTHARD judged, unknown version -> journal::Unsupported before any change),
  `encode_membership(m, version)` in membership.h, docs hello.md/admission.md.
- consensus:2d12b22 code (hello/storage/knob encoder/tests), consensus:<docs> hello.md,
  admission.md (N1, N4), six mutants in test/transport/mutant_commit.py. Lead asked by msg-1340
  (file set, item 5's carrier). Probe job 261216-140419-7da711 builds the targeted tests.
- 2026-12-16 resumed (fresh contributor). msg-1340 answered by the lead: (1) setter Driver ->
  Worker -> Core; (2) hello_fuzz.cc treats named refusals as expected, sweep Corruption-only
  catchers; (3) judge RFTBCKP and RFTCLOS1 too. Building those.
- consensus:a875102 round 2: knob setter Driver -> Worker (open_core) -> Core
  (`configuration_version()`), RFTBCKP/RFTCLOS judged, hello_fuzz catches, compat tests
  `core_write_version` (Solo leader) and `stored_versions`, four more mutants, hello.md.
  Probe 261216-143322-28e117 (compat, hello, links, driver, worker, membership, lazy_noop).
  Probes 261216-142217-c077d2, -143322-28e117, -144104-b5e00d built nothing: `cmake --build
  --keep-going` is not a cmake option (usage printed, filtered out); use `-- -k 0`.
- Probe 261216-145445-abe9c0 at a875102: compat, membership, driver, worker, node_hello,
  hello_*, links pass; lazy_noop aborts: its closed_hard() flips each byte of RFTHARD2 and
  catches only Corruption, and byte 7 ('2'->'3') is now RFTHARD3, Unsupported by design (round 1's
  judge). test/lazy_noop_test.cc is outside the file set: Blocked on 2. Full-suite probe
  261216-150314-18d1d8 finds any other such test before asking the lead once.
- Full-suite probe 261216-150314-18d1d8 at a875102: 209/210 pass, only consensus_lazy_noop
  (the RFTHARD3 flip). Asked the lead by msg-1344 (Blocked on 1-2).
- 2026-12-16 resumed (fresh contributor). msg-1344 ruled: an unknown RFTM version is Unsupported
  (retained_state.h joins); lazy_noop's flip expects Unsupported on the version digit, Corruption
  elsewhere, by value.
- consensus:1886e91 round 3: decode_membership refuses another RFTM version as Unsupported
  (Corruption past 32 bits); payload_valid lets it through recovery; the transport codec turns it
  into Corruption naming it (rpc_fuzz and the links catch a frame's refusal as Corruption);
  Core::valid_entry drops it from another transport's append. lazy_noop closed_hard by value.
  compat_test: stored_versions RFTM cases, unknown_storage_versions RFTM3 batch,
  received_membership_versions (follower + codec). Mutants membership-skips-judge,
  core-throws-unknown-membership, codec-passes-unsupported. Probe 261216-155139-1aaa1a.
- 2026-12-16 resumed (fresh contributor). Round 3's 13 mutant jobs ended `ctest ... | tail -60`
  without pipefail, so each exited 0 although its log shows the tests failing: resubmitted at the
  same mutant commits with ctest's exit kept (log to .scratch/ctest.log, tail it, `exit $rc`), the
  command of the lead's plain A1 261216-173821-9f83ec; plain A2,A3 resubmitted in the same form.
  Suite reverified under the 75-minute check. CI's macos-x86_64 failure read (below): not this
  branch; failed leg rerun.
- Results at 1886e91: 12 of 13 mutants killed; core-throws-unknown-membership survived
  (261216-174402-aaa1ce, compat 2/2 passed): with valid_entry catching Corruption, Unsupported
  escapes to Core::step's catch and the Core fences; no Persist, so received_membership_versions
  read the fence as "refused". consensus:33107bd: each outcome names a fence, and the follower that
  refused RFTM3 must persist the next RFTM1 frame. Mutant regenerated at 944de67.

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

## Next

1. When the round-5 jobs end: read each whole (a fails-without "failed" means the mutant
   survived), paste `campaign brief`'s Evidence table, `campaign accept` needs the lead.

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

Round 4 at consensus:33107bd (pushed; only compat_test.cc changed since 1886e91). Plain, exit
kept: A1 261216-185215-a4a886, A2,A3 261216-185212-dd873b; A6 suite 261216-185222-e2e109; CI on
the push. A4 core-throws-unknown-membership at 944de67 (mutant on 33107bd) 261216-185219-a39d06.
The other 12 mutants, exit kept, killed at 1886e91 (their mutated code and tests are unchanged at
33107bd): accept-disjoint-wire 261216-174314-306b20 (3/5 failed), accept-longer-hello
-174317-8c8081, accept-reserved-flag -174320-bd85b8, accept-other-version -174323-29e385 (each
node_hello failed; A1,A4); ignore-write-version -174327-6df4df, core-ignores-write-version
-174330-10ac1a, worker-drops-write-version -174333-b3b077 (compat failed; A2,A4);
storage-skips-judge -174338-3cda98, checkpoint-skips-judge -174342-5aa8dc, closed-skips-judge
-174349-d47c17, membership-skips-judge -174355-f1e9c8 (compat failed; A3,A4);
codec-passes-unsupported -174408-9d28dd (compat failed; A4).

At 1886e91, passed: plain A1 261216-173821-9f83ec (5/5), A2,A3 261216-174305-9e970b (2/2), suite
261216-174417-1113fe (210/210); core-throws-unknown-membership 261216-174402-aaa1ce survived
(fixed in 33107bd).

Superseded, examined: 261216-161523-a10310 through -161646-72aba4 (the 13 mutants piped into
tail: exit 0 with failing tests in the log, recorded "passed without the fix"); plain
261216-161505-f1859b and -161516-9b0ef1 passed (logs: 5/5 and 2/2), same pipe, replaced by the
exit-kept ones; suite 261216-161655-b89eb3 timed out at the old 30-minute check (10 of 210).

CI run 49939808696 at consensus:1886e91: macos-x86_64 failed only consensus_transport_connection,
`slow_reader` (connection_test.cc:993, `(stalled || held) && attempt < 3`): 11 of 64 frames, dialer
failed, process stalled 9 ms, queue held 261 ms of a 300 ms dead_after. Not this branch: the case
uses the hello only to open the link (it completed; frames flowed), and the branch changes nothing
in connection.h or the frame path; every other leg green, main's CI at fbb69f5 green. Failed leg
rerun (`gh run rerun 49939808696 --failed`): attempt 2 success, every leg green at 1886e91.

| Criterion | Evidence |
|---|---|
| A1-A4, A6 | pending: the jobs above (CI green: run 49939808696 attempt 2) |
| A5 | [artifact] consensus:1886e91 `docs/mechanisms/hello.md` (Bytes, Refusals, Versions, The floor never rises, The write-version knob, Stored versions incl. RFTM) and `docs/mechanisms/admission.md` (review N1, N4 of consensus-peers-spki) |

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
- Driver-level wiring has no test of its own (a Driver harness is outside test/compat_*); the
  Worker's (`worker-drops-write-version`) and Core's are tested, the Driver's loop is 3 lines.
- RFTM's version is a 64-bit word: a version that fits 32 bits is Unsupported, named in as
  many digits as it takes (RFTM12 reads RFTM01 through RFTM02); a word past 32 bits is
  Corruption (journal::Unsupported carries a uint32).
- A received frame with an unknown RFTM stays a refused frame (option (a) of msg-1344): the
  transport codec rethrows it as Corruption naming it, so fuzz/rpc_fuzz.cc (outside the file set,
  catches Corruption) and the links' frame handling are unchanged.
- RFTSNP and RFTXFR01 are wire-only (snapshot transfer frames), governed by the hello's wire
  negotiation, not stored magics.
