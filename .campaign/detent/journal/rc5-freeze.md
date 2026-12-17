# rc5-freeze: journal

State: working (round 4: probe 261216-175113-f88796 at f160bfa0 prints the A4 golden)
Quest: .campaign/detent/quests/rc5-freeze.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- 2026-12-16 round 4 (a fresh contributor; merged main at 139b3aec for the ruling at 7d1a3bf2):
  - Round 3's results (logs in ~/.scratch/campaign/jobs/ID/a1/log): killed 7ff609 7f1661 db2647
    e6ceaa d46e59 459fdb; no verdict de8b61 c7c11e b045c0 edbf92: ctest's json-v1 listing omits the
    command of an executable not built yet (KeyError 'command'), not a configure gap. 7ff74164:
    mutant.sh then builds the target named TEST. Plain run 5520e0 passed.
  - Probe 4ceecb and CI run 49950788839 (every compiler): release_config_dump did not compile,
    node.hh's `SHA256 hash` hidden by OpenSSL's SHA256 function (sha.h through the relay main.cc's
    TLS includes). 7ff74164: config_dump.cc includes service.hh first (clang -fsyntax-only clean).
  - Ruling 7d1a3bf2 (uncommitted until msg-1350 is answered): src/detent_cli/config.cc refuses as
    `unknown field "x"` / `duplicate field "x"` through detent::internal::quoted_field (prefix
    `config PATH`); config_strict.sh and README accept only that shape. It breaks
    tests/detent_agent/test_agent_cli.cmake:46,47,50 (outside my set): msg-1350 asks the lead to add it.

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

1. Read every job whole when it ends (`campaign job log ID | grep -n 'NO VERDICT\|KILLED\|SURVIVED\|^FAIL'`,
   never tail): the 9 A3 mutants left at 8fd6e41b must say "MUTANT KILLED ... by TEST: FAIL ...";
   459fdb (ctest_mutant fails-without) must kill test_ctest_mutant with "FAIL ctest-mutant: test not
   built" (and fixture setup); probe 4ceecb must build, pass every listed ctest (the round-3 main.cc
   move: daemon, private-config, CLI and release tests; test_ctest_mutant's six PASS lines;
   test_release_config_strict naming x_unknown_field) and print config-effective.
2. A4 golden: copy 4ceecb's lines between "== config-effective" and "== end config-effective" into
   tests/release/fixtures/release-1/config-effective.txt (no run path, port or id may leak: all
   @NAME@; process.runtime_dir reads @ROOT@/run/detent), commit. Then `--for A4 --fails-without`
   `mutant.sh mutants/default_relay_clients_raised.patch test_release_config_effective` (new patch:
   include/detent_relay/configuration.hh `connections = 1024` -> 2048; minimal relay's max_clients
   and process.max_clients show it) and a plain `--for A4` run of test_release_config_effective.
3. CI: run 49948183399 (f59f3280, cancelled by the next push) had linux-x86_64-clang fail
   test_release_peers: voters ready and agreed on 8 knobs, then `before=$(agreed 8)` (peers.sh:153)
   hit "curl: (7) Failed to connect to localhost port 22964": a voter stopped listening right after
   agreeing. Cause unknown; peers.sh now prints each voter's log tail on failure (this commit), so
   read the next CI run's log for it. test_release_config_effective fails there until the golden
   (step 2) is committed. CI: push done at this round's head; `gh run list -R Kronuz/Detent -b quest/detent/rc5-freeze`
   (`GH_TOKEN=$(gh auth token --user Kronuz)`), read failures with `gh run view ID --log-failed`:
   macos-arm64 test_release_peers (the cert fix fa97d5aa is a hypothesis), linux-asan-ubsan
   test_reader_abi link, and the new main.cc code on Linux.
4. A1 verify and A2 cross_version + prev_mutant at the head with consensus-compat's pin.
5. A2 gap: the bindings' tests against HEAD's reader library (only consumer.c runs now).

## Blocked on

- consensus-compat (an `after`): A1 and A2 need a head whose consensus pin includes it.
- A6/A7: D228 (owner): the group feature level and the reader library's install name.
- msg-1350 (to the lead): add tests/detent_agent/test_agent_cli.cmake to the set; the ruling's
  config.cc change breaks its three `unknown field: FIELD` matches.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending (table below) |
| A2 | pending the pin bump. Probe 261216-151645-270ab2 (unversioned, d9ba6b2e): `cross_version.sh . .` passes every case (regenerated set equal; forward; backward "stamps 2 and 2"; round trip; consumer; configuration both ways; strict; CLI both ways; operator; peers). Fails-without: `prev_mutant.sh tests/release/compat/mutants/authority_encoder_order.patch .` |
| A3 | --fails-without, `mutant.sh PATCH TEST` at 8fd6e41b (a kill needs TEST to run and fail with its own FAIL line): authority_encoder_order/test_release_fixtures 261216-170505-7fd0a6; agent_store_field/test_release_fixtures 261216-170530-a4e3d7; relay_layout_order/test_release_fixtures 261216-170555-7ff609; dtdist01_order/test_release_fixtures 261216-170624-7f1661; abi_open_options_offset/test_reader_abi 261216-170655-de8b61; config_key_renamed/test_release_config_corpus 261216-170728-db2647; flag_dropped/test_release_cli_flags 261216-170758-e6ceaa; env_dropped/test_release_operator 261216-170829-d46e59; default_limit_raised/test_peer_profile 261216-170856-c7c11e; revert_relay_rule/test_relay_mirror 261216-170918-b045c0; revert_refusal_text/test_authority_format_refusal 261216-170941-edbf92. Killed so far: 7fd0a6 (by "FAIL check_fixtures: authority: --daemonize exited 1 ... invalid close command"), a4e3d7 (by "FAIL written table: sequence 2 does not follow the fixture's 2"). Unmutated probe of the same tests and test_release_peers 261216-170958-5520e0. ctest_mutant.sh's fix: `mutant.sh mutants/ctest_mutant_not_run_kills.patch test_ctest_mutant` 261216-172451-459fdb (80c30cb1). Superseded: round 1 (45db88d3, ctest "Not Run" counted as a kill) and round 2 at b00b971c (fixture listing gave no verdict; 4 ran, 7 cancelled). |
| A4 | pending: golden from probe 261216-175113-f88796 (f160bfa0; 4ceecb at 80c30cb1 and a3f2bc at 7ff74164 did not print it: the dumper did not compile, then superseded). "Naming it": config_strict.sh requires x_unknown_field in each refusal (d18f86c3), run by 4ceecb and, for PREV, by cross_version.sh (A2 final run). |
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

- ctest_mutant.sh counts a crash (ctest "***Exception") as a kill, unlike mutant.sh: its tests are
  generic (no FAIL-line convention) and a sanitizer or segfault under a mutant is a test that ran
  and failed. A timeout is no verdict in both.
- The process settings stay in each main.cc (the ruling's file set), as a namespace the dumper
  includes with DETENT_PROCESS_SETTINGS_ONLY: a header and source per daemon library would need
  src/CMakeLists.txt. The agent's shutdown default stays ManagedSettings's (the dumper prints
  `shutdown_timeout(...).value_or(ManagedSettings{}.shutdown_timeout)`); the relay's max_clients
  default (HostOptions{}.connections) moved into its parse with a max_clients_explicit flag, as
  the authority's. Relay max_in_flight prints "none" (run_host resolves it from the bound).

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
