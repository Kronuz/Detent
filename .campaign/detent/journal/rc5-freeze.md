# rc5-freeze: journal

State: waiting on jobs 261217-060953-51c7a3 261217-060957-d784f1 261217-060959-da652d 261217-061002-29a869 261217-061004-0244cc 261217-061007-428742 261217-060955-dfb537
Quest: .campaign/detent/quests/rc5-freeze.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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

## Next

1. When the round-10 jobs end: read each whole (grep PASS/FAIL), cite them in Evidence and in the
   findings table; then `campaign accept rc5-freeze correctness --confirm R1=<D9> R2=<suite> ...`.
2. A7 cites D228 (no group feature level at release 1): [decision] row in Evidence.

## Blocked on

- Lead: A2's "exact names for the 121-byte hello" at the listener. Peers reads exactly 120 bytes
  (consensus docs/mechanisms/hello.md), so a 121-byte send is judged on its first 120: DTHL0001 with
  node 0, refused as `peer listener: invalid peer hello`, which names neither 121 nor DTHL0001. The
  name `peer hello: 121 bytes, DTHL0001 is 120` exists only at the decoder (test_peer_profile).
  peers.sh checks the DTHL0002 name exactly and the 121-byte send by Peers' actual text. Options:
  (a) accept this split (recommended: it is what Peers can say on the wire); (b) a consensus quest
  to read past 120 bytes before judging, which changes Peers' framing.

## Messages

- msg-2 (lead, D228/D231): done. A6 built: SOVERSION 1 with compatibility version 1.0.0
  (Detent:09362e82), test_reader_soname checks the recorded install name and its fails-without is
  reader_unversioned.patch; A7 cites D228 (no group feature level). N4's fails-without submitted.
  The coordinator's note (the namelink hides an install-name change) is why the test reads otool -D
  and -L / readelf -d, not a consumer run.
- msg-1 (lead, option (b), D230): taken. A2's peer-listener names stay open as "waiting on
  peers-refusal-names"; the rest of A1/A2 runs at this head (round 7's jobs). A6/A7 stay on D228.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending: suite `campaign verify rc5-freeze --for A1` 261217-031303-144424 at 823ee4d7 (c1df13 passed 252/252 at f7780b8c, before 774cad41) (every D3 row in the table below; peer-listener names wait on peers-refusal-names) |
| A2 | pending at 823ee4d7 (pin: journal 9e507b4, consensus 8f4d5e0): `bash -c 'cross_version.sh "$JOB_REF_PREV" .'` --ref PREV=Detent@823ee4d7 --inputs cmake/dependencies.json 261217-031256-f56f8f; fails-without `prev_mutant.sh mutants/authority_encoder_order.patch .` 261217-031259-3e1f0f (superseded: 7eb168, fb0e48, round 8) (forward and backward each fail naming their comparison). Peer-listener names: waiting on peers-refusal-names (D230). Earlier: Probe 261216-151645-270ab2 (unversioned, d9ba6b2e): `cross_version.sh . .` passes every case (regenerated set equal; forward; backward "stamps 2 and 2"; round trip; consumer; configuration both ways; strict; CLI both ways; operator; peers). Fails-without: `prev_mutant.sh tests/release/compat/mutants/authority_encoder_order.patch .` |
| A3 | Plain rerun at 823ee4d7 261217-031307-8a0b96 (also A4; 57a3c2 passed 26/26 at f7780b8c). --fails-without, `mutant.sh PATCH TEST` (a kill needs TEST to run and fail with its own FAIL line). Killed at 8fd6e41b: authority_encoder_order/test_release_fixtures 261216-170505-7fd0a6; agent_store_field/test_release_fixtures 261216-170530-a4e3d7; relay_layout_order/test_release_fixtures 261216-170555-7ff609; dtdist01_order/test_release_fixtures 261216-170624-7f1661; config_key_renamed/test_release_config_corpus 261216-170728-db2647; flag_dropped/test_release_cli_flags 261216-170758-e6ceaa; env_dropped/test_release_operator 261216-170829-d46e59. At 78d85df7 (round 4): killed: abi_open_options_offset/test_reader_abi 261216-183030-147333; default_limit_raised/test_peer_profile 261216-183034-baa4c8; revert_relay_rule/test_relay_mirror 261216-183037-d64091; revert_refusal_text/test_authority_format_refusal 261216-183041-fb47c0; plain run of the same tests 261216-183058-1f546c. At 3708643a (round 5): ctest_mutant_not_run_kills/test_ctest_mutant 261216-184726-b2ef08 KILLED (e911cd survived: the flaky check, fixed); plain run 261216-184734-4146bf passed 15/15. Superseded: rounds 1-3's no-verdict and 459fdb (ran nothing: wrong runner path). |
| A4 | Plain rerun at 823ee4d7 261217-031307-8a0b96. Golden release-1/config-effective.txt (c00eb022, from probe 261216-175113-f88796). Fails-without: `mutant.sh mutants/default_relay_clients_raised.patch test_release_config_effective` 261216-183048-155a28 KILLED ("minimal/detent-relay.json: process.max_clients: 1024 became 2048"); plain runs 261216-183058-1f546c (78d85df7, 15/15) and 261216-184734-4146bf (3708643a, after the grep sweep). "Naming it": config_strict.sh requires x_unknown_field in each refusal (d18f86c3), run by 1f546c and, for PREV, by cross_version.sh (A2 final run); the CLI loader's one shape (6befc975): `mutant.sh mutants/cli_refusal_unquoted.patch test_release_config_strict` 261216-185742-92c688 KILLED (--fails-without); plain run 261216-185807-955a15 passed 22/22 (release, agent and CLI tests). |
| A5 | [manual] the lead (2026-12-16) dispatched bottles.yml on quest/detent/rc5-freeze at 14c8f986 with tap_dry_run=true: run 49933203855 passed; tests/release/tap/push.sh printed "HOMEBREW_TAP_TOKEN expires: never (no expiration reported)" and "can push Kronuz/homebrew-tap master (dry run: nothing pushed)". Repeat at D10's candidate step. |
| A6 | pending: test_reader_soname in 261217-060955-dfb537 and suite 261217-060953-51c7a3 (d894df99); fails-without `mutant.sh mutants/reader_unversioned.patch test_reader_soname` 261217-061002-29a869 |
| A7 | [decision] D228 (PLAN.md, the owner, msg-2): release 1 carries no group feature level, so there is none to freeze or check |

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
| Peers' hello DTHL0001, 120 bytes | test_peer_profile (size, magic; DTHL0002 and 121-byte refusals by name); test_release_peers (wire refusal) |
| configuration and CLI | test_release_config_corpus, test_release_config_strict, test_release_cli_flags(_removed), test_release_operator |
| peer protocol | test_release_peers (2 HEAD + 1 PREV voters commit the same entries); D9 peers case |

### Correctness review (823ee4d7) findings

| ID | Fix | Test | Confirming job | Fails without |
|---|---|---|---|---|
| R1 | 7c532ca3; cc929b7e (`_Python3_EXECUTABLE`) | D9 | 261217-060957-d784f1 (round 9's cf90f0 failed: no interpreter) | 261217-060959-da652d (storage), 261217-061004-0244cc (consumer) |
| R2 | 7c532ca3 compare_fixtures.py `identical`, `loads`, exact miss | test_release_comparators | 261217-060953-51c7a3, 261217-060955-dfb537 | 261217-040942-cae0cc |
| R3 | 7c532ca3; cc929b7e (against voter.tar and relay.tar) | test_release_fixtures_mutated | 261217-060953-51c7a3, 261217-060955-dfb537 | 261217-061007-428742 (round 9's files check, BASE 7c532ca3); 261217-040945-f6b307 (823ee4d7) |
| R4 | 7c532ca3 make_fixtures.sh `-ef` guard | test_release_record_guard | 261217-060953-51c7a3, 261217-060955-dfb537 | 261217-040947-25a181 |
| N1 | 7c532ca3 exact agent refusal grep | test_release_fixtures | 261217-060955-dfb537 | none (unreached at release 1) |
| N2 | 7c532ca3 exact stamp refusal text | D9 | 261217-060957-d784f1 | none (unreachable: equal stamps) |
| N3 | cc929b7e values at the leader (followers refuse /read) | test_release_peers, D9 | 261217-060955-dfb537, 261217-060957-d784f1 | none |
| N4 | 7c532ca3 consumers name detent_version(); cc929b7e prev_mutant.sh consumer | D9 | 261217-060957-d784f1 | 261217-061004-0244cc (reader_override_value.patch) |
| A6 | 09362e82 SOVERSION 1 | test_reader_soname | 261217-060955-dfb537, suite 261217-060953-51c7a3 | 261217-061002-29a869 (reader_unversioned.patch) |
| D230 | cc929b7e PeerOptions::refused logged | test_release_peers, D9 | 261217-060955-dfb537, 261217-060957-d784f1 | none |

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
- A6's assertion is its own ctest, test_reader_soname, registered beside test_reader_abi (D228 says
  "test_reader_abi or clean_install.sh"): it needs otool or readelf on the built files, which a C
  test cannot run portably, and the script lives in tests/release/compat (the file set).
- N3: values are compared at the leader only; version 1 serves /read only there.
