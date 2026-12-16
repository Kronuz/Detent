# consensus-compat: journal

State: blocked on lead: msg-1344, file set for test/lazy_noop_test.cc (suite) and retained_state.h (RFTM)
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

## Next

1. On msg-1344's ruling: fix lazy_noop_test's closed_hard (and RFTM via retained_state.h if
   ruled in), with value tests; one more full-suite probe.
2. Commit State "ready for review"; regenerate the A4 mutants at that head
   (test/transport/mutant_commit.py REF NAME, ten names: accept-disjoint-wire, accept-longer-hello,
   accept-reserved-flag, accept-other-version, ignore-write-version, storage-skips-judge,
   core-ignores-write-version, worker-drops-write-version, checkpoint-skips-judge,
   closed-skips-judge); submit each plain test --for A4 (A1/A3 where it is their refusal)
   --fails-without --commit SHA; plain tests --for A1,A2,A3; verify --for A6; push.

## Blocked on

The lead, msg-1344 (sent 2026-12-16), on two file-set questions; the suite waits on 2:

1. **RFTM's version word is still Corruption.** `decode_membership` (membership.h) refuses an
   unknown RFTM version as `Corruption("membership version")`, and RFTM is stored inside RFTBTCH2
   batches, RFTBCKP3 bundles and RFTCLOS1. Turning it into `Unsupported` needs
   `include/consensus/retained_state.h` (its `payload_valid` catches only `Corruption`, on recovery
   and on received appends), outside the file set. Options: (a) add retained_state.h: storage
   refuses an unknown RFTM as Unsupported, a received one stays a refused frame; (b) leave it: a
   newer RFTM only appears under a raised knob, and the containing record's version (RFTBTCH,
   RFTBCKP) is the one judged. Recommend (a) for one shape with the other stored magics.
2. **Tests that flip a stored magic's version digit and catch only Corruption.**
   test/lazy_noop_test.cc:383 (closed_hard: byte 7 of RFTHARD2 flipped is RFTHARD3, now
   `Unsupported`) aborts the suite. Recommend adding it (and any site the full-suite probe
   261216-150314-18d1d8 finds) to the file set: the flip of a version digit is checked as
   `Unsupported`, every other byte as `Corruption`, a value check per byte.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

- msg-1340 (ours to the lead): answered 2026-12-16 in the quest's Decisions; built in
  consensus:a875102 (setter chain, hello_fuzz, RFTBCKP/RFTCLOS).
- Jobs examined: 261216-140553-eaa7f5 failed (compat_test's missing include, fixed in 94250e7);
  261216-142217-c077d2 failed (built nothing, superseded by a875102's probe).

Sweep (msg-1340 (2)), callers catching only Corruption from a hello or stored-magic decode:

| Site | Decodes | Verdict |
|---|---|---|
| fuzz/hello_fuzz.cc:17 | decode_node_hello | fixed: HelloRefused, Unsupported caught |
| fuzz/rpc_fuzz.cc:84 | transport RPC codec | no hello or stored magic reached: unchanged |
| fuzz/fuzz_decoders.cc:125 | case 9 decode_node_hello | catches std::exception: unchanged |
| transport/links.h:234,300,369 | read_hello | catch HelloRefused and Unsupported (round 1) |
| transport/session.h:132 | Peers decode_hello | no catch; reads exactly 120 bytes; caller sees the refusal by name |
| retained_state.h:69 | decode_membership (RFTM) | RFTM stays Corruption: Blocked on 1 |
| snapshot_channel.h:102,130 | RFTXFR01, RFTSNP (wire only) | still Corruption: unchanged |
| worker.h:226,231,247 (recover) | RFTBCKP, RFTHARD | catch std::exception, fail, rethrow: Unsupported reaches the host |
| driver.h:413 (recover) | RFTCLOS | no catch: Unsupported reaches the caller |

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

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
- RFTSNP and RFTXFR01 are wire-only (snapshot transfer frames), governed by the hello's wire
  negotiation, not stored magics.
