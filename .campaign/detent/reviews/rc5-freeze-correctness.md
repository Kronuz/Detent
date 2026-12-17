# rc5-freeze review: correctness

Commit: Detent:823ee4d7
Verdict: CHANGES
Date: 2026-12-17

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The mechanism is sound: PREV's fixtures, transcript, comparator and scripts come from PREV's
checkout, a missing PREV is refused, backward with equal stamps requires the same state, and the
fails-without kills forward and backward by name. Four things block. A2's consumer clause runs no
binding test (R1). The comparator equates `2`, `2.0` and `true`, so a changed JSON byte passes the
transcript and the state (R2). test_release_fixtures never reads the history files in voter.tar and
relay.tar, so a changed byte there passes (R3). make_fixtures.sh's guard is bypassed by a path in
another letter case on macOS and rewrote the committed set (R4).

## Evidence I relied on

- Suite 261217-031303-144424 at 823ee4d7 (252/252): every D3 row's ctest passes on the committed set.
- D9 261217-031256-f56f8f at 823ee4d7 (`--ref PREV=Detent@823ee4d7`, `--inputs
  cmake/dependencies.json` in its spec): read whole. PREV is `jobs/.../ref-PREV`, a separate
  checkout; every case passed, backward "stamps 2 and 2", the written-table comparison ran (no agent
  "layout" skip), 31 consumer probes.
- Fails-without 261217-031259-3e1f0f: read whole. PREV is a committed mutant clone (two builds);
  forward and backward each fail naming "voter directory: the authority recovers voter.tar" with
  stamps 2 and 2, so the equal-stamp rule rejected a refusal; round trip and peers fail too.
- Plain release tests 261217-031307-8a0b96 (26/26) and the A3/A4 kills `campaign status` lists.
- Consensus pin: `cmake/dependencies.json` at 823ee4d7 holds consensus 8f4d5e08d765, consensus-compat's
  landing (`campaign status consensus-compat`).

## What I checked myself

Scripts under `.scratch/detent/review-rc5-freeze-correctness/` (`probe.sh`, `mutate.py`); rerun with
`campaign job submit --quest rc5-freeze --commit <head> --level light --minutes 90 -- bash
<dir>/probe.sh <dir>`.

- Job 261217-034751-0187a7 (exit 1: five probes contradict the claims). A copy of release-1 with one
  byte changed, under the commit's own check_fixtures.sh (test_release_fixtures's command):

  | Probe | Change | Result |
  |---|---|---|
  | m0 | none | PASS (control) |
  | m1 | transcript, `read app` answer, `namespace_revision` 2 to 3 | FAIL, names the exchange |
  | m2 | voter.tar journal byte 3840 | FAIL, "a damaged batch before a later one" |
  | m3 | voter.tar `authority.history/base-a172...-1` byte 192 | **PASS** (R3) |
  | m4 | agent.tar `change` byte 12 | FAIL, agent store comparison |
  | m5 | agent.tar `.image` byte 256 | FAIL, SDK `source_failure` |
  | m6 | agent.tar `.lease` given one byte | FAIL, lease bytes and size |
  | m7 | relay.tar `mirror/mirror` byte 435 | FAIL, "relay mirror table: digest" |
  | m8 | relay.tar `mirror/m-da707...` byte 192 | **PASS** (R3) |

  The comparator alone, committed copy against a mutated copy: c1 `"namespace_revision":2.0` and c2
  `"app:batch":true` in the `read app` answer, and c5 `authority read` `key_revisions.app:batch` 1.0
  in state.json, all **PASS** (R2); c3 (a history file byte) and c4 (a DTDIST01 payload byte) FAIL;
  c6, every expected miss as `!corrupt` in the consumer output, **PASS** (R2). test_peer_profile:
  committed golden PASS, one hex digit changed FAIL. make_fixtures.sh without `--record`: the
  committed directory and a symlink to it refused; `<src>/Tests/Release/Fixtures/release-1`
  **written** (git status: all six archives and files modified) (R4).
- Job 261217-034823-30a378 (level none): `cross_version.sh "$JOB_REF_PREV" .` with no `--ref`, and with
  `/nonexistent/prev`, each exit 2 "FAIL cross-version: setup: PREV '...' is not a directory";
  `prev_mutant.sh /nonexistent.patch .` exits 126.
- Read: cross_version.sh (every PREV path is `$prev/...`; HEAD's tree only where intended: HEAD's
  corpus for the restricted and strict cases), check_fixtures.sh, fixture_lib.sh, make_fixtures.sh,
  prev_mutant.sh, fixture_roundtrip.sh, peers.sh, compare_fixtures.py (VOLATILE has three rows, each
  needed: /health values, a history file's digest, a fragment's update id; ids are mapped, not
  masked), transcript.py's replay (sends the recorded request bytes), the relay rule and the refusal
  text in src/, test_peer_profile.cc, test_reader_abi.c, tests/CMakeLists.txt.

Answers to the named risks:

1. Rows compare committed bytes and fail on one byte for the transcript, the journal, the agent store
   (`change`, `.lease`, images), the relay table, and the peer profile golden; the reader ABI, the
   relay rule and the refusal text are proven by A3's kills. Not for the history files the voter and
   relay directories hold (R3), and JSON leaves compare by Python `==` (R2).
2. Yes for every case, and a missing or unexpanded PREV is refused (exit 2). VOLATILE is minimal; the
   equality under it is wider than the bytes (R2).
3. Equal stamps require the same state (cross_version.sh:105-113), shown by 3e1f0f. No vacuous pass at
   this head; two narrow ones are notes N2 and N3.
4. consumer.c is built at PREV (PREV's headers and source) and run with HEAD's library first on the
   path, on PREV's agent.tar, values compared; the bindings' tests are not run (R1); misses compare
   loosely (R2).
5. No in the plain case (g1, g2); yes through a letter-case path on macOS (R4). The ctests read only
   committed files.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| R1 | yes | gap | this branch | A2's consumer clause names "the bindings' tests", built at PREV and run against HEAD's reader library on PREV's store. The job runs only `consumer.c`; the README says the Python and Rust bindings' tests are not run. D3's API row also names "the binding scenarios at the head against PREV's headers". | `tests/release/compat/README.md:77-79`; `cross_version.sh:120-139`; quest A2; design (91ab11c0) D3 row "Installed C++ API ... and the Python and Rust binding APIs". | Add the case: build the Rust crate and the Python extension at PREV, run their tests (the scenarios) with HEAD's `libdetent_reader` first on the library path and PREV's store, values compared; the D9 job prints its PASS lines. Or the lead records a decision narrowing A2 (for example, that `consumer.c` stands for the C ABI the bindings link). | cross-version consumer coverage | |
| R2 | yes | defect | this branch | The comparator is wider than the bytes it freezes. `Comparison.same` and `tree` compare JSON leaves with Python `==`, so `2 == 2.0 == true`-style changes pass: a transcript answer whose integer becomes a float or a boolean passes the replay (c1, c2), and a state.json integer as a float passes compare_state (c5). A strict client (serde, a C parser reading an integer) refuses those answers. Second site: `compare_consumer` passes any `!status` for an expected `ERR missing` (c6), so a HEAD library answering a missing key with another status passes. The README says "Everything is compared exactly except the fields VOLATILE names". | Probe 0187a7 c1, c2, c5, c6; `compare_fixtures.py:224-246` (same, tree), `:470-484` (consumer). | Leaves compare type and value (for example `type(a) is type(b) and a == b`, bool before int), and a miss compares its status name with the SDK's (`ERR missing` against `!missing`). Test: a ctest running compare_fixtures.py on the committed transcript, state and a consumer output against copies with one integer as a float, one as a boolean, and one miss as `!corrupt`, each required to FAIL; it fails at 823ee4d7 (the fails-without). | comparison wider than the frozen bytes | |
| R3 | yes | gap | this branch | test_release_fixtures never reads the history files the voter and relay directories hold. A byte flipped in voter.tar's `authority.history/base-...` (m3) or in relay.tar's `mirror/m-...` (m8) passes check_fixtures.sh whole (76 PASS lines). The recovered state compares layouts, whose digests come from the stored layout and table, not from the files; the transcript reads history files only from a fresh authority and relay; the agent is already current. So the voter-directory and relay-directory rows prove the journal, the layout and the table, not that HEAD serves PREV's files. | Probe 0187a7 m3, m8; `check_fixtures.sh:40-58`; `fixture_lib.sh:191-200`. | check_fixtures.sh fetches every file the recovered authority's and relay's layouts list (`/history/file`) and requires its SHA-256 to equal the layout's digest and its bytes the archive's. Test: check_fixtures.sh on a copy of release-1 with one history-file byte flipped in voter.tar and one in relay.tar, each required to FAIL; both pass at 823ee4d7 (the fails-without). | frozen directory not read whole | |
| R4 | yes | defect | this branch | make_fixtures.sh's record guard matches the path's text with a case-sensitive glob, and `pwd -P` keeps the case the caller typed. On macOS (case-insensitive APFS, where the jobs run) `make_fixtures.sh BINDIR <checkout>/Tests/Release/Fixtures/release-1` passed and rewrote agent.tar, identity.env, relay.tar, state.json, transcript.jsonl and voter.tar without `--record`. A1: "writes outside tests/release/fixtures/ unless told to record". | Probe 0187a7 g3; `make_fixtures.sh:17-20`. | Refuse when OUT or any parent is the same directory as the checkout's `tests/release/fixtures` (`[ "$dir" -ef "$here/../fixtures" ]` up the parents), not by text. Test: make_fixtures.sh without `--record` on the letter-case path must refuse and leave `git status -- tests/release/fixtures` empty; it writes at 823ee4d7. | record guard by path text | |
| N1 | no | nit | this branch | The agent refusal check greps the whole agent log for `layout` case-insensitively and then skips the written-table comparison; the refusal's text is `agent store table: layout`. Not reached at this head (f56f8f ran the comparison). | `check_fixtures.sh:51-55`; `src/detent_local/store_table.cc:254`. | Match `agent store table: layout`, as the relay check matches its text. | | |
| N2 | no | gap | this branch | The backward refusal passes on any `authority storage format error: ` line, the unreadable-stamp refusal included; A2 asks for the stamp's text. When PREV refuses, check_fixtures.sh stops at the authority, so the relay, agent and transcript backward checks never run. Unreachable at release 1 (equal stamps). | `cross_version.sh:107-109`; `check_fixtures.sh:40`. | Require `is in storage format $head_stamp`; consider running the transcript replay after a refusal. | | |
| N3 | no | gap | this branch | peers.sh's agreement compares each voter's committed index, revision and knob count, not values. Forward and backward compare the decoded state by value, so a divergent application is caught there. | `peers.sh:108-118`. | Optionally compare each voter's `/read` answers. | | |
| N4 | no | gap | this branch | The consumer case cannot fail at release 1 (one build), has no fails-without, and does not show which library it loaded. | `cross_version.sh:74-76,131`; `consumer.c:39`. | Compare `detent_version()`'s commit with HEAD's in the case. | | |

## Not run

- The design review's F1-F11: F1, F3, F4, F5, F6, F8, F9, F10 and F11 are addressed by the code and
  the revised criteria (the D3 table, the PREV-sourced job, the regenerated set, the guard, the
  round trip, the equal-stamp rule, the operator surfaces, A3's mutant list, A5's row). F7 is
  addressed for `consumer.c` only (R1). F2 and F7's install name wait on D228 (A6/A7), and A2's peer
  listener names on peers-refusal-names (D230); peers.sh checks only that the listener closes with
  nothing sent back. Risk for A6: with a versioned install name the build tree keeps an unversioned
  namelink, so the consumer case would not notice an install-name change; A6's assertion must.
- I did not rerun the suite, D9, the fails-without or A3's mutants: their jobs at this commit pass.
- The three daemons' process-settings refactor (main.cc) only through A4's golden and the plain jobs;
  docs and the tap workflow not reviewed.
- Nothing on Linux or FreeBSD.
- I ran as a subagent of the lead, not as a session titled `detent · reviewer rc5-freeze correctness`.
