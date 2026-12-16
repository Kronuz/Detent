# rc5-freeze: journal

State: working
Quest: .campaign/detent/quests/rc5-freeze.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- 2026-12-16 round 1 code: test_reader_abi.c + mutant (A1, A3); relay MirrorLayoutRefused rule
  (layout.cc, mirror.cc, test_relay_mirror foreign_codec/foreign_layout, RELAY.md "Layout");
  authority refusal text + byte-identical tree check (service_runtime.cc, test_format_refusal.cc,
  format-refusal.md); bottles.yml tap_dry_run (A5); config corpus + config_corpus.sh,
  config_strict.sh, cli_flags.sh, peers.sh, ctests test_release_* (A4); DEPENDENCY_UPGRADES.md D5.
- A fork builds make_fixtures.sh, check_fixtures.sh, compare_fixtures.py, cross_version.sh and
  tests/release/fixtures/release-1/ (D3 fixtures and transcript, D9).
- Iteration probes (unversioned, worktree build): 261216-144146-4dc264 (build + ABI/relay/format
  tests), 261216-145201-c1e7ce (test_release_*).

## Next

1. Read the iteration probes; fix; land the fork's fixtures; add test_release_fixtures ctest.
2. Commit State "ready for review", then verify --for A1, cross_version --for A2, mutant
   --fails-without --for A3, A4 jobs.
3. After consensus-compat lands (lead tells me): consensus pin bump's bytes, DTHL0003 dial in peers.sh.

## Blocked on

Nothing yet. consensus-compat (an `after`) for the hello bytes and the pin bump.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending |
| A2 | pending |
| A3 | pending |
| A4 | pending |
| A5 | [manual] the lead dispatches bottles.yml on quest/detent/rc5-freeze with tap_dry_run=true (see Result) |

## Result

A5 dispatch for the lead (after the branch is pushed):
`gh workflow run bottles.yml --repo Kronuz/Detent --ref quest/detent/rc5-freeze -f tap_dry_run=true`
(GH_TOKEN of Kronuz). Only job `tap-dry-run` runs (Ubuntu, under a minute); it passes when GitHub
accepts `git push --dry-run` to Kronuz/homebrew-tap master with HOMEBREW_TAP_TOKEN, and prints
"HOMEBREW_TAP_TOKEN can push Kronuz/homebrew-tap master (dry run: nothing pushed)". The token goes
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
