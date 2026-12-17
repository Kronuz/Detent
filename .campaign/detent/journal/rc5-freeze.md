# rc5-freeze: journal

State: waiting on jobs 261217-031256-f56f8f 261217-031259-3e1f0f 261217-031303-144424 261217-031307-8a0b96
Quest: .campaign/detent/quests/rc5-freeze.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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

## Next

1. When the round's jobs end: read each whole (grep PASS/FAIL), cite them in Evidence.
2. After peers-refusal-names lands and the pin moves: merge main, peers.sh greps voter 2's log
   for the refusal names, rerun A1/A2.
3. A6/A7: blocked on owner (D228); nothing to build until it lands.

## Blocked on

- A6/A7: blocked on owner: D228 (the group feature level; the reader library's install name).
- A2's "refused by name" at the peer listener: waiting on peers-refusal-names (D230; msg-1).
  Proven now: the names at the decoder Detent links (test_peer_profile) and the wire refusal
  (peers.sh). Once Peers names each refused hello and Detent pins it, peers.sh greps voter 2's log.

## Messages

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
