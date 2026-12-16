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

## Next

1. A3 mutant jobs (--fails-without, one per family plus the two reverts); read each log whole.
2. A1 verify and A2 cross_version + prev_mutant at the head with consensus-compat's pin (they name
   cmake/dependencies.json; running them before the bump would be voided). A4 rides on both.
3. After consensus-compat lands (lead tells me): pin bump, hello refusals in peers.sh, re-record
   peer-profile.hex if it moved, re-run A1/A2 at that head.

## Blocked on

- consensus-compat (an `after`): A1 and A2 need a head whose consensus pin includes it.
- A4 "PREV's loader refuses a HEAD-only key, naming it": detent_cli/config.cc names the key
  ("unknown field: X"); the authority, relay and managed loaders say "unknown or duplicate ...
  field" without it (service_internal.hh, src/detent_relay/configuration.cc,
  src/detent_delivery/configuration.cc, outside my file set). Options: (a) extend the file set by
  those three and name the key in each; (b) accept "unknown" without the name. Recommend (a): a
  one-line change per loader, and config_strict.sh then checks the name.
- A4 "same effective value per key, defaults included": no binary prints its effective
  configuration. Options: (a) a `--print-config` (or `--status` field) on each daemon, a
  user-visible CLI addition for the lead/owner; (b) prove it by behavior per key (served port,
  paths, limits) as config_corpus.sh does for the keys it can observe. Recommend (a), frozen with
  the rest of the CLI; I check by behavior until then.
- A6/A7: D228 (owner): the group feature level and the reader library's install name.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending (table below) |
| A2 | pending |
| A3 | pending |
| A4 | pending |
| A5 | [manual] the lead dispatches bottles.yml on quest/detent/rc5-freeze with tap_dry_run=true (see Result) |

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
  fails the test (ctest_mutant.sh gives no verdict to a mutant that does not build).
