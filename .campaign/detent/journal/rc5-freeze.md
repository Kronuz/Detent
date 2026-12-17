# rc5-freeze: journal

State: ready for review
Quest: .campaign/detent/quests/rc5-freeze.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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

## Next

1. Read the round-2b jobs whole (`grep -n 'NO VERDICT\|KILLED\|SURVIVED\|FAIL' a1/log`, never tail):
   each A3 mutant must say "MUTANT KILLED ... by TEST: FAIL ..."; probe 5520e0 must pass every
   ctest. A survivor or no verdict: fix, cancel nothing that still counts, resubmit that one.
2. A4 golden: copy probe 5520e0's lines between "== config-effective" and "== end
   config-effective" into tests/release/fixtures/release-1/config-effective.txt (check no run path,
   port lease or random id leaked: all must read @NAME@), commit. Then the A4 fails-without:
   mutants/default_relay_clients_raised.patch (include/detent_relay/configuration.hh
   `connections = 1024` -> 2048; minimal relay's max_clients shows the default), `--for A4
   --fails-without` by test_release_config_effective, plus a plain run of that ctest.
3. CI at the pushed head (f59f3280): macos-arm64 test_release_peers (cert fix is a hypothesis) and
   linux-asan-ubsan test_reader_abi link; `gh run list --branch quest/detent/rc5-freeze`.
4. A1 verify and A2 cross_version + prev_mutant at the head with consensus-compat's pin (they name
   cmake/dependencies.json; running them before the bump would be voided).
5. A2 gap: the bindings' tests against HEAD's reader library (only consumer.c runs now).
6. After consensus-compat lands: pin bump, hello refusals in peers.sh, re-record peer-profile.hex
   if it moved, re-run A1/A2. After json-field-errors lands: config_strict.sh checks the named key.

## Blocked on

- consensus-compat (an `after`): A1 and A2 need a head whose consensus pin includes it.
- json-field-errors (an `after`): A4's "PREV's loader refuses a HEAD-only key, naming it".
- A6/A7: D228 (owner): the group feature level and the reader library's install name.
- A4 "same effective value for every PREV key" covers what the role loaders parse
  (load_service_options, load_host_options, load_managed_options, the agent's load_config map).
  The process settings each daemon's main.cc reads through detent_cli::load_config with an inline
  schema and its own defaults (log_level, verbosity, color, runtime_dir, port, reactors,
  max_clients, max_in_flight, idle_timeout_ms, shutdown_timeout_ms, upstream_ca; the agent's
  defaults) are out of the dumper's reach: src/detent_authority/main.cc, src/detent_relay/main.cc
  and src/detent_agent/main.cc are outside my file set. Options: (a) extend the file set by those
  three to move each schema and its defaults into a function (authority, relay: a new
  `process_settings(args)` beside load_config; the agent's into config.cc) that main and the dumper
  share; (b) accept behavior checks for them (config_corpus.sh serves on the port and paths;
  cli_flags.sh and operator.sh cover flags, environment and precedence). Recommend (a): a
  mechanical move, and A4 then reads "every key" literally.
- For the lead (same class as A3's false kills, outside my file set): tests/ctest_mutant.sh also
  counts ctest's "Not Run" as a kill (it exits ctest's status 8); `campaign job submit
  --fails-without` excludes only 124/126/127. Fix: the verdict rule of tests/release/compat/mutant.sh.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending (table below) |
| A2 | pending the pin bump. Probe 261216-151645-270ab2 (unversioned, d9ba6b2e): `cross_version.sh . .` passes every case (regenerated set equal; forward; backward "stamps 2 and 2"; round trip; consumer; configuration both ways; strict; CLI both ways; operator; peers). Fails-without: `prev_mutant.sh tests/release/compat/mutants/authority_encoder_order.patch .` |
| A3 | --fails-without, `mutant.sh PATCH TEST` at 8fd6e41b (a kill needs TEST to run and fail with its own FAIL line): authority_encoder_order/test_release_fixtures 261216-170505-7fd0a6; agent_store_field/test_release_fixtures 261216-170530-a4e3d7; relay_layout_order/test_release_fixtures 261216-170555-7ff609; dtdist01_order/test_release_fixtures 261216-170624-7f1661; abi_open_options_offset/test_reader_abi 261216-170655-de8b61; config_key_renamed/test_release_config_corpus 261216-170728-db2647; flag_dropped/test_release_cli_flags 261216-170758-e6ceaa; env_dropped/test_release_operator 261216-170829-d46e59; default_limit_raised/test_peer_profile 261216-170856-c7c11e; revert_relay_rule/test_relay_mirror 261216-170918-b045c0; revert_refusal_text/test_authority_format_refusal 261216-170941-edbf92. Unmutated probe of the same tests, test_release_peers, and the dumper's first output (for release-1/config-effective.txt) 261216-170958-5520e0. Superseded: round 1 (45db88d3, ctest "Not Run" counted as a kill) and round 2 at b00b971c (fixture listing gave no verdict; 4 ran, 7 cancelled). |
| A4 | pending |
| A5 | [manual] the lead (2026-12-16) dispatched bottles.yml on quest/detent/rc5-freeze at 14c8f986 with tap_dry_run=true: run 49933203855 passed; tests/release/tap/push.sh printed "HOMEBREW_TAP_TOKEN expires: never (no expiration reported)" and "can push Kronuz/homebrew-tap master (dry run: nothing pushed)". Repeat at D10's candidate step. |

D3 rows and their proofs (A1):

| D3 row | Proof |
|---|---|
| transcript | test_release_fixtures (check_fixtures.sh replays transcript.jsonl on a fresh authority and relay); D9 cross_version.sh |
| knob JSON corpus | test_release_fixtures (knobs.json published, every read and probe compared); D9 |
| agent store, `change` words, `.lease` files | test_release_fixtures (agent.tar opened by HEAD, state.json by value); R2's refusals cited: test_local_disk_store other_layouts, test_local_table_pages older_layouts |
| relay directory | test_release_fixtures (relay.tar recovered by HEAD's relay); D9 |
| voter directory | test_release_fixtures (voter.tar recovered by HEAD's authority); D9 |
| reader ABI | test_reader_abi |
| relay rule | test_relay_mirror foreign_codec, foreign_layout |
| authority refusal | test_authority_format_refusal |
| peer profile input bytes | test_peer_profile (release-1/peer-profile.hex, 224 bytes) |
| configuration and CLI | test_release_config_corpus, test_release_config_strict, test_release_cli_flags(_removed), test_release_operator |
| peer protocol | test_release_peers; D9 peers case |

## Result

A5 dispatch for the lead (after the branch is pushed), repeated at D10's candidate step:
`gh workflow run bottles.yml --repo Kronuz/Detent --ref quest/detent/rc5-freeze -f tap_dry_run=true`
(GH_TOKEN of Kronuz). Only job `tap-dry-run` runs (Ubuntu, under a minute); it passes when GitHub
accepts `git push --dry-run` to Kronuz/homebrew-tap master with HOMEBREW_TAP_TOKEN, through
tests/release/tap/push.sh, the publish step's own push. It prints "HOMEBREW_TAP_TOKEN expires: <date>"
(record it in the A5 row) and "HOMEBREW_TAP_TOKEN can push Kronuz/homebrew-tap master (dry run: nothing pushed)". The token goes
through a credential helper, never a URL or log. Probed locally: a bad token is refused
("Invalid username or token"), a write-scoped token passes the dry run.

## Rulings I made

- The relay logs the refused layout on stderr (`detent-relay: warning: ...`); stderr is the relay's
  log when daemonized (task's run_daemon dup2s it). The logger library is not linked into
  detent_relay_mirror and mirror.hh is outside the file set, so no accessor like the agent store's.
- The unstamped-replay refusal (format 1) does not claim "the directory is unchanged": that path
  replays the journal. Stamped and unreadable-stamp refusals do, and the test checks every refusal's
  tree byte for byte, the unstamped one included.
- docs/design/release-candidate.md is not on main; my docs point at DEPENDENCY_UPGRADES.md's new
  "Upgrade and rollback" section, which carries D5.
- "Loads" a configuration means the daemon starts and serves on it; a multi-voter file is checked by
  --status's strict parse (main_only), which needs no peers.
- ABI checks run at run time (FAIL lines), not static asserts, so a frozen-byte mutant builds and
  fails the test (mutant.sh gives no verdict to a mutant that does not build).
- state.json's "agent store" section gains `selected` decoded (`transcript.py store` on the
  committed agent.tar; every other field identical, checked): a derived description of unchanged
  bytes, so no re-record. compare_sets' store shape drops the decoded table's sequence, generation
  ids and hashes (the agent's cycle count follows the run's timing).
- A refused-and-rebuilt agent store (allowed for the agent) skips the written-table comparison,
  with a note; it is never a pass of that comparison.
