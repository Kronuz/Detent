# agent-default-source: journal

State: waiting on jobs 261222-231457-26767b 261222-231502-beaff9 261222-231507-3fb684 261222-231512-b66811 261222-231516-f469f8 261222-231521-67246e 261222-231526-69668c 261222-231530-e743f6 261222-231535-cdc4fd 261222-231551-0d6aa1 261222-231556-43acbc 261222-231601-3a1681 (baseline 261222-230111-f30128); round 2 at 714dc224
Quest: .campaign/detent/quests/agent-default-source.md (the lead's; never edit it)

## Doing

- Round 2 (after authority-founding's landing, Detent:3619946a):
  1. config.cc `locate_agent_store(host, system)` (never throws; empty where S is not located);
     `default_agent_state_dir` gone; main.cc's `agent_store` calls it; `kStateUnlocated` the one
     spelling of "cannot locate state directory: HOME is unset" (config.cc's two sites, main.cc);
     `kFoundedManaged` beside kFounded/kFoundedMain, main.cc's D3 uses both. test_reader_capacity
     moved to the call and checks the user store (S/agent, empty with HOME and XDG_STATE_HOME unset).
  2. Census: passes at the head. Mutants: census-release1 (the interim call restored, with
     default_agent_state_dir back in config.{hh,cc}) and census-system-path-spelled (D248 option b).
  3. A4: config_dump.cc prints `process.default_store` (agent, get) and
     `process.managed_run.default_store`; inputs.txt KEYS of agent/--system-config and
     get/--system-config gain process.generation_dir (B9); the hold hooks excluded by name
     (inputs.txt, operator.sh); golden re-recorded: 16 added lines, none changed or dropped
     (default_store per set, B9's two generation_dir rows); freeze doc: census of fields, consumers
     (D3, D4), door census rows (D3 openat/fstatat, D4 open/readdir and mkdirat/openat, hold getenv).
  4. rpm.yml: job agent-default-source (installed RPM only, no build, so no static flags), paths,
     release's needs.
  5. Hang fix (class below): d3-reads-foreign-state gave no verdict (261222-173650-935e17: killed,
     then ctest's 300 s timeout).
  6. Regenerated at the moved lines: d3-reads-foreign-state, and release compat mutants dumper_starts,
     launch_child_stderr, launch_child_umask, managed_run_{default_settings,ignores_initialize,
     ignores_system,other_directory}, start_scrubs_environment.

## Class swept (V5)

Invariant: a check that can start an agent stops it and bounds its wait; its output goes to files.
Sites: test_agent_default_source.sh `expect` (every call: bounded 60 s, files, not `$(...)`), the
three no-source shapes and the --generation-dir check (`release` the held twin), `cleanup` (every
`hold-*.held` pid); the container script's `as` (timeout 60) and its five captures (`check`, files),
and its backgrounded held start. The d3 mutant job is the value test of the first site.

## Next

1. Read the jobs whole; then the correctness review (the lead's), CI.

## Blocked on

1. The lead: tests/detent_cli/test_state_door_mutant_provision_root.patch (state-door's, outside this
   set) no longer applies: its context line is now `throw config_error(kStateUnlocated);`. The
   regenerated patch is .scratch/detent/agent-default-source/regen/test_state_door_mutant_provision_root.patch
   in this worktree; recommendation: add the file to the set or apply it. Also pre-existing at main
   (not this branch's): tests/detent_agent/mutants/n6-rename-before-fsync.patch and
   tests/release/compat/mutants/scratch_root_logical.patch do not apply at main either.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | at 714dc224: test 261222-231457-26767b; census 261222-231521-67246e; fails-without d4-store-by-path (planted S) 261222-231502-beaff9, d4-identity-unchecked 261222-231507-3fb684, d3-reads-foreign-state 261222-231512-b66811, census-release1 261222-231526-69668c, census-system-path-spelled 261222-231530-e743f6, state-door provision_root (regenerated) 261222-231535-cdc4fd. Round 1 at 68760b01: d57702 passed; 49c12b, 35489f, 54a1d1 killed; 935e17 no verdict (the hang, fixed) |
| A2 | at 714dc224: test 261222-231457-26767b (A2 rows); fails-without a2-door-for-existing 261222-231516-f469f8 |
| A3 | suite 261222-231601-3a1681 (local: 20 targeted agent, release and door tests pass) |
| A4 | release goldens 261222-231551-0d6aa1; door census vs main 261222-231556-43acbc (baseline at 9ae88823: 261222-230111-f30128) |
| A5 | CI on the pushed branch (rpm.yml's agent-default-source job included) |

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
