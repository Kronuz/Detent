# rc5-freeze: journal history

Doing entries trimmed from the journal, oldest first.

- 2026-12-16 round 1 code committed: ABI test, relay layout rule, refusal text (66e8b6e2); bottles
  dry run through tests/release/tap/push.sh (5bf5f53f); config corpus, strict, CLI and peers
  scripts (7960f5a0, c8c87f4b); upgrade doc (8cf3ec4e); fixtures, transcript, cross_version.sh
  (41dfbb9f, by a fork); operator surfaces, peer profile golden, mutants (1b48a565); detent get
  golden (d9ba6b2e).

- Revision at main 9403a6ec (design review F1-F11), what it changes in my commits:
  - 66e8b6e2 stands (ABI, relay rule, refusal text); the ABI test gains A6's install name once D228 rules.
  - 7960f5a0's cli_flags.sh compared HEAD with itself; 1b48a565 gives it recorded goldens
    (release-1/cli) and adds operator.sh (env vars, locations, precedence, detent get golden).
  - 5393d983's inline tap push became tests/release/tap/push.sh, shared by publish and dry run (5bf5f53f),
    printing the token's expiry.
  - c8c87f4b's peers.sh gains the DTHL0002 and 121-byte hello refusals after consensus-compat's pin bump.
  - New: peer profile golden (test_peer_profile), fixtures/transcript/cross_version (41dfbb9f),
    one mutant per frozen family (1b48a565).


- 2026-12-16 round 2 (resumed by a fresh contributor after the lead read the 11 A3 jobs), 07b97d34,
  fa97d5aa:
  - False kills (f96d45, 60c589, 522d02): mutant.sh's `cmake --target help | grep -q` under pipefail
    never found the test target, ctest said "Not Run" (status 8) and the script called it a kill.
    mutant.sh now builds the executable TEST's ctest command names (ctest --show-only=json-v1) and
    kills only when ctest reports TEST "***Failed" and TEST's own output holds a FAIL line that is
    not a harness `setup:` line; Not Run, a crash, a timeout, no such test or no build exit 126.
  - Class "a verdict needs a test that ran" swept over every runner in tests/release/compat:
    mutant.sh (fixed above); prev_mutant.sh (A2's fails-without): each case's verdict is read from
    its own section, a kill needs its own FAIL line beside "FAIL cross-version: forward|backward",
    and no verdict now exits 126 (was 0); cross_version.sh's cases are verdicts of scripts that run
    (no runner of its own). test_relay_mirror prints "FAIL test_relay_mirror: ..." so a failure is
    named. Outside my file set, same class: tests/ctest_mutant.sh counts "Not Run" as a kill too.
  - Survivor agent_store_field (40c461): the check compared agent.tar with its own recording. Now
    transcript.py decodes `selected` by release 1's layout (digests checked) into state.json's
    agent store section, and check_fixtures.sh has BINDIR's agent write one more publication on
    the fixture's store (generation 2), then `compare_fixtures.py written` checks by value:
    sequence advances, directory/profile/slots/count equal, namespaces and slots equal, each changed
    slot's `change` word advanced, each entry's .image/.live/.lease present, lease bytes empty.
  - No build abi_open_options_order (12423d): swapping fields broke positional brace initializers.
    Now abi_open_options_offset.patch aligns publisher_uid to 16 (offset 40 -> 48), which compiles.
  - CI at 6b843aa7 failed twice, both mine: linux-asan-ubsan could not link test_reader_abi (C
    driver, no C++ UBSan runtime: LINKER_LANGUAGE CXX); macos-arm64 test_release_peers timed out,
    curl "unable to get local issuer certificate" on the voters' certs: peers.sh now makes them as
    lib.sh does (minimal -config, SKI/AKI). Not reproduced locally (both cert sets verify with
    /usr/bin/curl here); CI judges after the push.
  - Round-2 jobs at b00b971c: 301b3a, b365f0, ce49d0, 89fcc2 exited 126 "ctest has no test X":
    a FIXTURES_REQUIRED test's listing also holds test_release_bindir, and mutant.sh wanted one
    test. Fixed (TEST by name); the rest cancelled before they ran, all resubmitted.
  - A4 dumper (24466692): tests/release/compat/config_dump.cc (release_config_dump) links the
    authority, relay, managed and agent loaders and prints key=value per key; config_dump.sh runs it
    on the corpus and on fixtures/config/minimal/ (required keys only: defaults), de-renders the
    run's paths/identity/tokens to @NAME@, and checks a golden (release-1/config-effective.txt,
    recorded from the first job's output). cross_version.sh compares PREV's dumper with HEAD's on
    PREV's corpus; its builds configure tests ON so the target exists.



- 2026-12-16 round 3 (a fresh contributor; merged main twice: the ruling at 707a02ba,
  json-field-errors at 8fbc1506):
  - ctest_mutant.sh (3b5a99a1): killed only by a test that ran and failed (Failed or a crash, unless
    every FAIL line is a harness `setup:` one); Not Run (executable not built, fixture setup failed),
    a timeout, setup-only FAIL lines or no such test give no verdict (126). test_ctest_mutant
    (ctest_mutant_check.sh) checks the six verdicts on a small CMake project of its own (skips, 77,
    without /usr/bin/clang); fails-without mutants/ctest_mutant_not_run_kills.patch (Not Run -> kill).
  - Process settings (839b134a): each main.cc opens with a process namespace
    (detent::authority::process::parse, detent::relay::process::parse, detent_agent::process::load,
    runtime_dir, prepared_reader, shutdown_timeout) holding the schema, flags, environment and
    defaults; the binary calls it; DETENT_PROCESS_SETTINGS_ONLY keeps only it, and config_dump.cc
    includes the three main.cc and prints `process.*` keys (agent: also its reader limits through
    ReaderCapacity). config_dump.sh runs the dumper under `env -i` with HOME/XDG_* under the run root.
  - config_strict.sh (d18f86c3): the refusal must name x_unknown_field (`unknown field "x"` from the
    role loaders, `unknown field: x` from detent_cli's process loader).
- 2026-12-16 round 4 (a fresh contributor; merged main at 139b3aec for the ruling at 7d1a3bf2):
  - Round 3's results (logs ~/.scratch/campaign/jobs/ID/a1/log): killed 7ff609 7f1661 db2647 e6ceaa
    d46e59. No verdict de8b61 c7c11e b045c0 edbf92: ctest's json-v1 omits the command of an
    executable not built yet (KeyError 'command'), not a configure gap. 459fdb's "kill" was
    spurious: ctest_mutant_check.sh ran ../ctest_mutant.sh (no such file, exit 127 for every case).
  - 7ff74164: config_dump.cc includes service.hh first (node.hh's `SHA256 hash` was hidden by
    OpenSSL's SHA256 function through the relay main.cc's TLS includes: probe 4ceecb and CI
    49950788839 on every compiler); mutant.sh builds TEST's own target when ctest lists no command.
  - f160bfa0: mutant.sh builds every word of TEST's command under the build dir that names a target
    (`cmake --build --target help`), so script tests get their tool (release_config_dump);
    mutants/default_relay_clients_raised.patch (HostOptions::connections 1024 -> 2048).
  - 2b2fbd55 peers.sh: CI 49948183399's linux-clang failure was `before=$(agreed 8)` returning 1
    right after wait_until saw agreement (the two curl errors are the readiness poll's, printed
    before "ready"): a second look catches one voter's committed index an entry ahead. settle keeps
    the agreement it observed. CI 49953955203 (7ff74164): test_release_peers passed on all 7 jobs.
  - c00eb022: config-effective.txt golden from probe 261216-175113-f88796 (relay token hash as
    @RELAY_TOKEN_SHA256@: the token is random per run); transcript.jsonl's "read, duplicate field"
    body follows json-field-errors' `duplicate field "cluster"` (the replay's only difference, in the
    probe and on every CI job); ctest_mutant_check.sh runs ../../ctest_mutant.sh (local run: six
    PASS; with the patch, one FAIL).
  - Round-4 results: killed 147333 (offsetof publisher_uid 48, froze 40), baa4c8 (peer profile
    input differs), d64091 (relay mirror table: layout 2), fb47c0 (refusal never suggests deleting),
    155a28 (minimal relay process.max_clients 1024 became 2048); plain 1f546c 15/15 passed.
    e911cd SURVIVED: ctest_mutant.sh's `ctest -N | grep -q` under pipefail fails at random
    (SIGPIPE) as "ctest has no test", and the check only asked for "NO VERDICT". 3708643a: grep
    reads all input; each no-verdict case names its reason. Class (a pipe into grep -q under
    pipefail fails when the writer is still writing) swept: ctest_mutant.sh, peers.sh,
    fixture_roundtrip.sh, services/lib.sh (5), services/lifecycle.sh (3), platform/freebsd_*.sh (3).
    Locally: unmutated 3/3 six PASS; mutated 3/3 FAIL on not-built and fixture-setup.
  - Round-5 results (at e84c2f8e): b2ef08 KILLED by "FAIL ctest-mutant: test not built: exit 1,
    wanted 126" (and fixture setup); plain 4146bf 15/15 passed (release tests, test_ctest_mutant,
    reader ABI, peer profile, relay mirror, format refusal, test_agent_cli).
  - msg-1350 (answered by the lead: test_agent_cli.cmake joined the set). 6befc975 (ruling
    7d1a3bf2): src/detent_cli/config.cc refuses `config PATH: unknown field "x"` / `duplicate field
    "x"` via detent::internal::quoted_field; config_strict.sh accepts only that shape;
    test_agent_cli.cmake expects `unknown field "FIELD"`; mutants/cli_refusal_unquoted.patch
    restores the old text.
  - Round-6 results (at 6849a9fe): 92c688 KILLED by "FAIL config-strict: detent-agent-pool.json: an
    unknown key at 'top' exits 1 without naming x_unknown_field"; plain 955a15 22/22 passed (release,
    agent and CLI tests, test_agent_cli included).


- 2026-12-17 round 7 (a fresh contributor). Merged main at 146fd7be (journal 9e507b4, consensus
  8f4d5e0). 11d36c4b: Peers' DTHL0001 has no version range, so peers.sh drops its version-range
  pass path (a mixed group must agree); it dials voter 2's peer listener as voter 1 with a DTHL0002
  hello and a 121-byte one (each closed, nothing sent back) after a silent control dial (open at
  2 s: the certificate is accepted). test_peer_profile freezes DTHL0001's 120 bytes and checks the
  decoder's texts, `unsupported DTHL0002: this build reads DTHL0001 through DTHL0001` and
  `peer hello: 121 bytes, DTHL0001 is 120`. Probe 261217-020527-989c4a.


- 2026-12-17 round 8 (lead's message on round 7's A2 failures; A1 c1df13 252/252 and A3/A4
  57a3c2 26/26 passed at f7780b8c, code since changed in tests/release/compat only):
  - 7eb168 failed: `'$JOB_REF_PREV'` reached the script unexpanded and cross_version.sh went on
    with an empty PREV. 774cad41: cross_version.sh exits 2 "FAIL cross-version: setup: PREV '...'
    is not a directory" (HEAD too); prev_mutant.sh refuses a missing PATCH/HEAD (126); README and
    the header submit `bash -c '... "$JOB_REF_PREV" .'`.
  - fb0e48 (exit 1, killed): backward did fail (FAIL backward: PREV on HEAD's fixtures, stamps 2
    and 2); the PASS read was the writing step, now named "backward setup:". Both sides failed on
    the only comparison that reads the command encoding, the authority's recovery of voter.tar
    (state.json and the transcript are decoded values the swap leaves equal), but the line named
    a daemon start, not the comparison. Class: a start on a directory another build wrote is a
    comparison and must name its directory. Sites (each through fixture_lib.sh `recovers`):
    check_fixtures.sh voter.tar, relay.tar, agent.tar; fixture_roundtrip.sh swap's authority, relay,
    agent. prev_mutant.sh's verdict no longer counts a bare `FAIL x: authority|relay|agent:` start
    failure as named, so the resubmitted fails-without proves the voter-directory site by name.


- 2026-12-17 round 10 (the round-9 jobs at 2346f601 failed: suite 426073, plain 896fd0, D9 cf90f0;
  CI at 1eb169bd failed the same way). Merged main 6010a6e0 (consensus 514f008, D230). Causes:
  1. R3: `transcript.py files` compared served files with the running directories; HEAD's
     authority and relay rewrite a flipped file, so they matched their own copies (8 PASS). Now
     compared with the committed voter.tar (authority.history/NAME) and relay.tar (mirror files).
  2. R1: PREV's interpreter is cached as `_Python3_EXECUTABLE:INTERNAL` (FindPython3); the sed read
     `Python3_EXECUTABLE`, ran "" ("line 127: : command not found"). Now both, and an empty one fails
     naming the cache.
  3. N3: a follower answers /read with source_not_leader in version 1 (service_runtime.cc:1648), so
     the per-voter values never agreed. Values are read at the leader; the per-voter agreement stays
     committed, revision, knobs.
  4. D230 wired: the authority logs `peer refused: <site>: <why>` (main.cc, PeerOptions::refused);
     peers.sh requires voter 2's line for each refused hello.
  5. A6 (D228): SOVERSION 1, compatibility version 1.0.0; test_reader_soname reads LC_ID_DYLIB and
     the library's compatibility version, test_reader_abi's load command (otool), or SONAME and
     NEEDED (readelf). Local check on the old unversioned build: 3 FAIL lines.
  6. N4: prev_mutant.sh CASES consumer; mutant reader_override_value.patch (an override's value + 1).
  Commits Detent:09362e82 (A6), Detent:cc929b7e (the rest).
- 2026-12-17 round 9 (correctness review CHANGES at 823ee4d7, R1-R4, N1-N4; reviewer's probe
  261217-034751-0187a7 exit 1 on m3, m8, c1, c2, c5, c6, g3). Fix commit 7c532ca3. Class: "a
  release comparison accepts something it should refuse". Sites swept:
  1. compare_fixtures.py `Comparison.same` (every tree/status/written/transcript leaf): `identical`,
     type and value (R2). JSON parse of answers, state, transcript lines: duplicate field and NaN
     refused (`loads`).
  2. compare_consumer: a miss must be `!<status>` of the SDK's `ERR <status>` (R2).
  3. check_fixtures.sh: history files unread; `transcript.py files` fetches every file both layouts
     list, size + SHA-256 + the archive's bytes (R3). Agent refusal grep: exact
     `agent store table: layout` (N1); relay grep already exact.
  4. make_fixtures.sh record guard: `-ef` on OUT and each parent (R4).
  5. cross_version.sh backward refusal: the stamp's exact text with both stamps (N2); consumer case:
     C, Python and Rust consumers built at PREV on HEAD's library, each names its detent_version()
     (must end +HEAD commit) (R1, N4); PREV's binding tests (Python test_detent.py, cargo test) on
     HEAD's library (R1).
  6. peers.sh agreement: each voter's /read of k1..kN equals the written values (N3).
  Checked, no change: compare_status (subset by D5 rule), `synced` (byte equality), learn/map_tables
  (id mapping only; a missed mapping fails the comparison), prev_mutant.sh verdict (round 8),
  test_peer_profile (probe p2 FAIL).
  Tests: test_release_comparators (c1, c2, c5, c6 + duplicate field), test_release_fixtures_mutated
  (m3, m8), test_release_record_guard (g1, g2, g3 + upper-case dir). Local: comparators 8/8 PASS,
  at BASE's compare_fixtures.py 4 FAIL; record guard 4/4 refused.
