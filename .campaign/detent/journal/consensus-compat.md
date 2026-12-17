# consensus-compat: journal

State: waiting on jobs 261216-161505-f1859b 261216-161516-9b0ef1 261216-161523-a10310 261216-161531-04d317 261216-161539-518a38 261216-161547-db7985 261216-161554-78aa7f 261216-161601-85fbb4 261216-161607-5824fd 261216-161614-797f21 261216-161620-82e65e 261216-161627-3092d7 261216-161633-66c185 261216-161640-368384 261216-161646-72aba4 261216-161655-b89eb3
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

## Next

1. When the jobs end: paste `campaign brief`'s Evidence table, read each result whole (a
   fails-without "failed" means the mutant survived), write the Result; CI on the pushed branch.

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

Sweep (msg-1340 (2)), callers catching only Corruption from a hello or stored-magic decode:

| Site | Decodes | Verdict |
|---|---|---|
| fuzz/hello_fuzz.cc:17 | decode_node_hello | fixed: HelloRefused, Unsupported caught |
| fuzz/rpc_fuzz.cc:84 | transport RPC codec | no hello or stored magic reached: unchanged |
| fuzz/fuzz_decoders.cc:125 | case 9 decode_node_hello | catches std::exception: unchanged |
| transport/links.h:234,300,369 | read_hello | catch HelloRefused and Unsupported (round 1) |
| transport/session.h:132 | Peers decode_hello | no catch; reads exactly 120 bytes; caller sees the refusal by name |
| retained_state.h:69 | decode_membership (RFTM) | catches Corruption only, so Unsupported reaches recovery (msg-1344) |
| core.h valid_entry | received append's RFTM | catches Unsupported: a refused frame |
| transport/codec.h:219 | received frame's RFTM | Unsupported rethrown as Corruption naming it (rpc_fuzz.cc:84, links catch Corruption) |
| test/lazy_noop_test.cc:383 | RFTHARD2 byte flips | Unsupported for byte 7, Corruption elsewhere, by value |
| snapshot_channel.h:102,130 | RFTXFR01, RFTSNP (wire only) | still Corruption: unchanged |
| worker.h:226,231,247 (recover) | RFTBCKP, RFTHARD | catch std::exception, fail, rethrow: Unsupported reaches the host |
| driver.h:413 (recover) | RFTCLOS | no catch: Unsupported reaches the caller |

Round 3 jobs at consensus:1886e91 (pushed): plain A1 261216-161505-f1859b (node_hello, hello_*);
plain A2,A3 261216-161516-9b0ef1 (compat, lazy_noop); A6 suite 261216-161655-b89eb3. A4
mutants, --fails-without on the plain test of their criterion: accept-disjoint-wire
261216-161523-a10310, accept-longer-hello -161531-04d317, accept-reserved-flag -161539-518a38,
accept-other-version -161547-db7985 (A1,A4); ignore-write-version -161554-78aa7f,
core-ignores-write-version -161601-85fbb4, worker-drops-write-version -161607-5824fd (A2,A4);
storage-skips-judge -161614-797f21, checkpoint-skips-judge -161620-82e65e, closed-skips-judge
-161627-3092d7, membership-skips-judge -161633-66c185 (A3,A4); core-throws-unknown-membership
-161640-368384, codec-passes-unsupported -161646-72aba4 (A4).

| Criterion | Evidence |
|---|---|
| A1-A4, A6 | pending: the jobs above |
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
