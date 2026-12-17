# rc5-freeze: journal

State: waiting on probes 261217-104510-a31bcb (plain cli_flags) and 261217-104513-9b30f1 (flag_dropped against it) at 25445570; 2a374c survived (cli_flags.sh read --help only)
Quest: .campaign/detent/quests/rc5-freeze.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 11 done: D9 R1 (`-s` for the consumer) and N3 (bash list for /read) fixed at cb87f425;
  probe 7c577c and D9 70bc52 passed; faf14718 fixed the release install manifest (probe a96079).
  The correctness re-review APPROVED faf14718 (reviews/rc5-freeze-correctness.md); the lead accepted.
  Evidence and findings tables rewritten at the head; superseded rows are in git history.

## Next

1. Wait for f34692, 8a75db, 030d5e (a9bf99 passed). Read each whole (grep PASS/FAIL). Then State
   "ready to land" at the head, commit the journal only, and report to the lead.
2. Design acceptance: the command is under "Design review findings" below; the lead runs it.

## cli_flags.sh strengthening (25445570; goes back to the correctness reviewer)

Class: a flag PREV names must be parsed by HEAD, not only documented. Sites, one per binary:
- detent: `detent get k FLAG` (flags follow a command): not "unknown argument: FLAG".
- detent-agent, detent-authority, detent-relay: `FLAG --status` (relay with `--config` of `{}`): not
  "unknown ...: FLAG"; no daemon starts (--status, scratch HOME).
- Value check: a flag whose parser tells `@bogus@` from `1` in PREV (golden `<binary>.parsed`: 2, 7, 12,
  6 flags) must in HEAD. flag_dropped reads the value into nothing, so only this catches it.
Probes: a31bcb (plain, test_release_cli_flags and _removed), 9b30f1 (flag_dropped against it). Locally
the mutant fails: "no longer checks the values of PREV's flags: --idle-timeout-ms".

## Blocked on

- Nothing.

## Messages

- msg-3 (lead, A2's 121-byte hello): accepted and recorded under Rulings. peers.sh already checks
  both exact texts (`unsupported DTHL0002: ...` and `peer listener: invalid peer hello`);
  test_peer_profile names the length at the decoder. No code change.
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
| A1 | suite `campaign verify` 261217-092042-f34692 (rerun at cd0f8063, queued); plain 261217-092104-8a75db; D9 261217-065835-70bc52 (every D3 row in the table below). R4 record guard fails-without 261217-092112-a9bf99 (passed: killed). Peer-listener names: peers.sh in 70bc52 |
| A2 | D9 `cross_version.sh "$JOB_REF_PREV" .` 261217-065835-70bc52 (passed at 7c230385, --inputs cmake/dependencies.json; PREV=7c230385; R1/N3 fixed, probe 7c577c); fails-without storage 261217-060959-da652d, consumer (N4) 261217-065855-f3fa66; install probe 261217-083922-a96079 (faf14718). Peer names (DTHL0002, 121-byte) checked by peers.sh in 70bc52 |
| A3 | plain 261217-092104-8a75db (rerun at the head). Killed mutants (--fails-without, `mutant.sh PATCH TEST`): authority_encoder_order, agent_store_field, relay_layout_order, dtdist01_order, config_key_renamed (rerun at 11fa0e94: 261217-102031-091bc2, 102031-ffa765, 102031-21df9e, 102032-57b8df, 102032-ef2c30; matched to the families by the lead's list order, unverified); env_dropped/test_release_operator 261217-103318-322ffa and flag_dropped/test_release_cli_flags 261217-103322-2a374c (patches regenerated at the head; 0bfcc4 and c77ba1 were no verdict); abi_open_options_offset 261216-183030-147333; default_limit_raised 261216-183034-baa4c8; revert_relay_rule 261216-183037-d64091; revert_refusal_text 261216-183041-fb47c0; ctest_mutant_not_run_kills 261216-184726-b2ef08. R3 files check 261217-092111-030d5e (rerun at faf14718). Older ids: history |
| A4 | plain 261217-092104-8a75db; suite 261217-092042-f34692; golden release-1/config-effective.txt; fails-without default_relay_clients_raised 261216-183048-155a28 KILLED; cli_refusal_unquoted 261216-185742-92c688 KILLED; config_strict.sh checked by D9 70bc52 for PREV |
| A5 | [manual] the lead (2026-12-16) dispatched bottles.yml on quest/detent/rc5-freeze at 14c8f986 with tap_dry_run=true: run 49933203855 passed; tests/release/tap/push.sh printed "HOMEBREW_TAP_TOKEN expires: never (no expiration reported)" and "can push Kronuz/homebrew-tap master (dry run: nothing pushed)". Repeat at D10's candidate step. |
| A6 | test_reader_soname in plain 261217-092104-8a75db and suite 261217-092042-f34692; fails-without `mutant.sh mutants/reader_unversioned.patch test_reader_soname` 261217-061004-0244cc (killed; 29a869 was the cancelled N4 run) |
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
| R1 | 7c532ca3; cc929b7e (`_Python3_EXECUTABLE`); 7c230385 (`-s`) | D9 | 261217-065835-70bc52 | 261217-060959-da652d (storage), 261217-065855-f3fa66 (consumer) |
| R2 | 7c532ca3 compare_fixtures.py `identical`, `loads`, exact miss | test_release_comparators | 261217-092042-f34692, 261217-092104-8a75db | 261217-040942-cae0cc |
| R3 | 7c532ca3; cc929b7e (against voter.tar and relay.tar) | test_release_fixtures_mutated | 261217-092042-f34692, 261217-092104-8a75db | 261217-092111-030d5e (files check at faf14718); 261217-072237-ae0362 |
| R4 | 7c532ca3 make_fixtures.sh `-ef` guard | test_release_record_guard | 261217-092042-f34692, 261217-092104-8a75db | 261217-092112-a9bf99 (killed at faf14718) |
| N1 | 7c532ca3 exact agent refusal grep | test_release_fixtures | 261217-092104-8a75db | none (unreached at release 1) |
| N2 | 7c532ca3 exact stamp refusal text | D9 | 261217-065835-70bc52 | none (unreachable: equal stamps) |
| N3 | cc929b7e values at the leader (followers refuse /read) | test_release_peers, D9 | 261217-092104-8a75db, 261217-065835-70bc52 | none |
| N4 | 7c532ca3 consumers name detent_version(); cc929b7e prev_mutant.sh consumer | D9 | 261217-065835-70bc52 | 261217-065855-f3fa66 (reader_override_value.patch; replaces cancelled 29a869) |
| A6 | test_reader_soname in plain 261217-092104-8a75db and suite 261217-092042-f34692; fails-without `mutant.sh mutants/reader_unversioned.patch test_reader_soname` 261217-061004-0244cc (killed; 29a869 was the cancelled N4 run) |
| D230 | cc929b7e PeerOptions::refused logged | test_release_peers, D9 | 261217-092104-8a75db, 261217-065835-70bc52 | none |

### Design review (462fc142) findings, confirmed at the head

| ID | Criterion | Jobs (passing, or killed for fails-without) |
|---|---|---|
| F1 peer hello and profile | A1, A2, A3 | D9 70bc52 (peers case: 2 HEAD + 1 PREV voters; DTHL0002 and 121-byte refusals by name); f34692 (test_peer_profile golden); baa4c8 (default_limit_raised killed) |
| F2 feature level | A7 | D228: no level in release 1 (decision only; no job) |
| F3 pin | A1, A2 | D9 70bc52 (command names cmake/dependencies.json); f34692 |
| F4 re-recorded fixtures | A1, A2 | D9 70bc52 (PREV's checkout); a9bf99 (record guard killed); da652d (storage mutant) |
| F5 round trip, fails-without | A2 | 70bc52; da652d; f3fa66 |
| F6 backward stamps | A2 | 70bc52 (prints the outcome it took) |
| F7 install name, consumer | A2, A6 | 8a75db (test_reader_soname); 0244cc (reader_unversioned killed); f3fa66; 70bc52 |
| F8 operator surfaces, D3 rows | A1, A4 | f34692; 8a75db; 322ffa (env_dropped killed); 2a374c (flag_dropped killed) |
| F9 one mutant per family | A3 | 091bc2, ffa765, 21df9e, 57b8df, ef2c30, 322ffa, 2a374c, 147333, baa4c8, d64091, fb47c0 |

(All ids carry the prefix 261217-... except the 261216 mutants; the command spells them out.)

Command, once f34692, 8a75db and 030d5e pass:

    campaign accept rc5-freeze design \
      --confirm F1=261217-065835-70bc52,261217-092042-f34692,261216-183034-baa4c8 \
      --confirm F3=261217-065835-70bc52 \
      --confirm F4=261217-065835-70bc52,261217-092112-a9bf99,261217-060959-da652d \
      --confirm F5=261217-065835-70bc52,261217-060959-da652d,261217-065855-f3fa66 \
      --confirm F6=261217-065835-70bc52 \
      --confirm F7=261217-092104-8a75db,261217-061004-0244cc,261217-065855-f3fa66 \
      --confirm F8=261217-092042-f34692,261217-092104-8a75db,261217-103318-322ffa,261217-103322-2a374c \
      --confirm F9=261217-102031-091bc2,261217-102031-ffa765,261217-102031-21df9e,261217-102032-57b8df,261217-102032-ef2c30,261217-103318-322ffa,261217-103322-2a374c,261216-183030-147333,261216-183034-baa4c8,261216-183037-d64091,261216-183041-fb47c0 \
      --deferred F2=D228

F2 is a decision with no job, so it takes `--deferred F2=D228`; if the tool refuses a job for it,
that is the only form. If it refuses a 261216 id as stale at the head, rerun it with `campaign job
rerun` and swap the id.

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
- A2's 121-byte hello (lead's msg-3): a 121-byte DTHL0001 hello is no version's hello; Peers reads
  120 bytes and names it `peer listener: invalid peer hello`; a longer later hello carries its own
  magic (DTHL0002). peers.sh checks both exact texts; the decoder test names the length.
