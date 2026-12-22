# agent-default-source: journal

State: waiting on jobs 261222-173636-d57702 261222-173640-49c12b 261222-173645-35489f 261222-173650-935e17 261222-173657-54a1d1 261222-173713-ad85c3 (round 1 at 68760b01; config.cc, A4 and rpm.yml wait on authority-founding, D248)
Quest: .campaign/detent/quests/agent-default-source.md (the lead's; never edit it)

## Doing

- Round 1 code is in (355dc03d, mutants 79188e90, d2920618: detent_managed_agent links detent_cli,
  census adds the system store's path literal and names the source, docs/mechanisms/agent-store.md).
  Local at d2920618 (.scratch/build): test_agent_cli, test_agent_default_source (24/24),
  test_reader_capacity, test_managed_readiness pass. test_state_census fails on exactly the interim
  call, main.cc:136 `agent_store`'s `default_agent_state_dir(host, true)` (D248 (1), until config.cc
  joins the set), compiled into both programs:
  `FAIL src/detent_agent/main.cc (CMakeFiles/detent-agent.dir/detent_agent/main.cc.o) locates S
  outside the door: default_agent_state_dir`, the same for detent-reader.dir, `2 outside the door`.

## Next

1. After authority-founding lands and config.{hh,cc} join the set: config.cc gains
   `locate_agent_store(host, system)` (never throws; empty when S cannot be located),
   `default_agent_state_dir` goes (test_reader_capacity moves to it), main.cc's `agent_store` calls
   it; the census then passes. Then a mutant `census-system-path-spelled` (main.cc spells
   `var/lib/detent-agent`, option b) and the census fails-without jobs (census-release1, it).
2. A4: rows in the by-value table, field census, config_dump.cc's `process.default_store` line,
   goldens (agent/--system-config and get/--system-config: `process.generation_dir: none` becomes
   `@SYSTEM_AGENT_STATE@`, B9's value), the door census rerun.
3. rpm.yml step (Blocked on 1), the container job.

## Blocked on

1. authority-founding's landing (D248): config.{hh,cc} (Next 1), tests/release/** and
   operator-input-freeze.md (A4, Next 2) and rpm.yml join this set after it lands. The rpm.yml step:
   a job like `state-door`, needs `build`, runs `docker run --rm -v "$GITHUB_WORKSPACE:/w:ro"
   rockylinux:8 bash /w/tests/detent_agent/test_agent_default_source_container.sh
   "/w/dist/$rpm_file"` after downloading `rpm-x86_64`; no build step (the held start is a sibling
   script). Add `src/detent_agent/**` and `tests/detent_agent/test_agent_default_source*` to its
   paths, and the job to `release`'s needs. Until then the suite fails on test_state_census (the
   interim call) and test_release_config_effective with its two selftests (B9's golden rows).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | at 68760b01: test 261222-173636-d57702; fails-without d4-store-by-path (planted S) 261222-173640-49c12b, d4-identity-unchecked 261222-173645-35489f, d3-reads-foreign-state 261222-173650-935e17; suite 261222-173713-ad85c3 (expected to fail on the census's interim call and B9's release rows only); census fails-without after Next 1 |
| A2 | at 68760b01: test 261222-173636-d57702 (A2 rows); fails-without a2-door-for-existing 261222-173657-54a1d1 |
| A3 | <pending: Next 1 and 2> |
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
5. The census reads objects (`nm -u`, and the bytes for XDG_STATE_HOME and the system store's
   path, D248's one spelling), not source text: a
   declaration in config.hh is not a reference, and every spelling of a call links the symbol
   (D242's lesson). It reads `build/src` only; test twins and the dumper are under `build/tests`.
6. The --system checks in test_agent_cli and the local script name `--publisher-user`: the system
   account does not exist on CI hosts; the container script runs them without it.
7. The twin holds on a file (`DETENT_AGENT_HOLD_FILE`), writing its pid to `FILE.held`, and is
   compiled only into `test_agent_default_source` (never installed), like the authority's
   stop-hooked twin.
8. The uncommitted managed_host.cc hunk the last session left was the d4-store-by-path mutant
   applied by hand (identical to .scratch/mh.orig once reverted); reverted, not committed.
