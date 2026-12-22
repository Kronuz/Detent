# agent-default-source: journal

State: working
Quest: .campaign/detent/quests/agent-default-source.md (the lead's; never edit it)

## Doing

- Round 1 code: D3's gate (`process::load`, main.cc `founded_managed`), the --system generation
  default (B9), D4 in managed_host.cc (`uninitialized`, `DefaultStore` through
  `provision_state_dir`, identity checked when D4 creates), the census, the twin
  `test_agent_default_source` (DETENT_AGENT_HOLD_AT door|store|opened), its local test and the
  container script. Local, with Blocked on 4's line applied uncommitted: 51 agent/release/state
  tests, 47 pass; test_agent_default_source 24/24 PASS. The 4 failures are the blocks: the census
  on the one interim call (1), and test_release_config_effective (and the two selftests that run
  it) on rows agent/--system-config and get/--system-config, `process.generation_dir: none became
  @SYSTEM_AGENT_STATE@`, B9's intended new value, an A4 candidate golden (2).

## Next

1. On the lead's ruling for Blocked on 1: config.cc's location call; then the census passes, then
   the fails-without jobs (census-release1, d4-store-by-path, a2-door-for-existing,
   d4-identity-unchecked).
2. On Blocked on 2: A4's rows (by-value table, field census, config_dump.cc's
   `process.default_store` line, goldens), the door census rerun, docs/mechanisms/agent-store.md.
3. rpm.yml step (below) once authority-founding lands and the lead adds rpm.yml.

## Blocked on

1. The lead (msg-1476): the census forbids `default_agent_state_dir` outside config.cc, and under
   `--system` main.cc has no other name for `/var/lib/detent-agent` (B9). Options: (a, recommended)
   after authority-founding lands, add `src/detent_cli/config.{hh,cc}` to this quest's set;
   config.cc gains `locate_agent_store(host, system)` (never throws; empty when S cannot be
   located) and `default_agent_state_dir` goes, test_reader_capacity moving to it; (b) main.cc
   spells the system path itself (a second copy of config.cc's literal). Interim: main.cc's
   `agent_store` calls `default_agent_state_dir(host, true)` for --system only, so the census fails
   at the head on exactly that call.
2. The lead (msg-1476): A4 needs `tests/release/**` and `docs/mechanisms/operator-input-freeze.md`
   in the set, and a mechanism doc (`docs/mechanisms/agent-store.md`, new). Also: the quest file's
   A4 line reads `- - A4`, so `campaign brief` does not list A4.
3. rpm.yml (authority-founding's now): a job like `state-door`, needs `build`, runs
   `docker run --rm -v "$GITHUB_WORKSPACE:/w:ro" rockylinux:8 bash
   /w/tests/detent_agent/test_agent_default_source_container.sh "/w/dist/$rpm_file"` after
   downloading `rpm-x86_64`; no build step (the held start is a sibling script). Add
   `src/detent_agent/**` and `tests/detent_agent/test_agent_default_source*` to its paths, and the
   job to `release`'s needs.

4. The lead (msg-1477): `src/CMakeLists.txt:94`, `detent_managed_agent` gains `PRIVATE detent_cli`
   (managed_host.cc calls `provision_state_dir`; test_managed_readiness links the library alone
   and fails to link without it). Until then the suite fails to build at this head.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <pending: Blocked on 1> |
| A2 | <pending> |
| A3 | <pending> |
| A4 | <pending: Blocked on 2> |
| A5 | <pending> |

## Result

<pending>

## Rulings I made

1. D4's "empty or absent initializes" applies to every non-root start in ExistingManaged mode: an
   absent or empty directory (by `open(O_NOFOLLOW)` and one `readdir`) opens FreshEmpty; anything
   else, or an open failing otherwise (EACCES, a link), opens as release 1 does, with release 1's
   error. The default user store goes through the door; a named one and the system store are
   provisioned by path (release 1's `provision_directory`).
2. A2: the door and the identity check apply when D4 creates or initializes S/agent; a non-empty
   S/agent is release 1's path whatever S is (the test serves a store under a 0770 S and a linked S).
3. Root's answer with no S is release 1's actual one, `open journal directory: No such file or
   directory`; `managed store is missing` is release 1's answer for an existing empty store (the
   container script pins both). The design's row names only the second.
4. D3's presence test is `fstatat(founded, "managed.json", AT_SYMLINK_NOFOLLOW)` after
   `openat(S, "founded", O_NOFOLLOW | O_DIRECTORY)`: any entry counts, so a bad file is refused by
   the private-file reader by name rather than read as "no source".
5. The census reads objects (`nm -u`, and the bytes for XDG_STATE_HOME), not source text: a
   declaration in config.hh is not a reference, and every spelling of a call links the symbol
   (D242's lesson). It reads `build/src` only; test twins and the dumper are under `build/tests`.
6. The --system checks in test_agent_cli and the local script name `--publisher-user`: the system
   account does not exist on CI hosts; the container script runs them without it.
7. The twin holds on a file (`DETENT_AGENT_HOLD_FILE`), writing its pid to `FILE.held`, and is
   compiled only into `test_agent_default_source` (never installed), like the authority's
   stop-hooked twin.
