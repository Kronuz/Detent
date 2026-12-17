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
