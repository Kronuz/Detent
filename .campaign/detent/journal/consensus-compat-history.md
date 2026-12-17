# consensus-compat: journal history

Doing entries trimmed from the journal, oldest first.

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


