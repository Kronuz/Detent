# state-door: journal history

Doing entries trimmed from the journal, oldest first.

- 2026-12-22 round 1: read the design (C3a, D1's rows, R1, R2, "Readers and creators"), the
  architecture review section 4 and the hunt row. Branch current with main (2827590a).
  msg-1466 to the lead: file set lacks the CMake wiring and A3's row files (see Blocked on).

- C3a's checks, each a test before code (site, test, the mutant it kills). `T` is
  tests/detent_cli/test_state_door (ctest, any user: "another user's" is a `Host` whose uid is not
  the directory's owner); `C` is tests/detent_cli/test_state_door_container.sh in rpm.yml's
  rockylinux 8 job, as root and as second login user `bob` beside `alice`.

| # | Check | Site | Test | Mutant it kills |
|---|---|---|---|---|
| 1 | root start, `HOME` a login user's, no `S`: 64, release 1's line + R1's line, entries as before | main.cc parse's refusal | T `root_refused`; C `root-home` | `r1_root_line` (drop the root branch) |
| 2 | root start, `XDG_STATE_HOME` a login user's, no `S`: same | same | C `root-xdg` | `r1_root_line` |
| 3 | root `--system` start beside the account's `S`: same | same | C `root-system-account` | `r1_root_line` |
| 4 | root `--system` start beside a root-owned `S`: same | same | C `root-system-root` | `r1_root_line` |
| 5 | `S` another user's at 0777: start 78 naming `S` (owner), read absent, provisioning refused, nothing inside | config.cc `own()` on the fstat | T `foreign_owner`; C `bob-alice-0777` | `r2_no_owner` (drop owner compare) |
| 6 | `S` the caller's at 0770: same, reason group/other write | `own()` mode | T `group_writable`; C `bob-0770` | `r2_no_mode` |
| 7 | `S` a link (to the caller's own 0700 dir): same, reason link | open `O_NOFOLLOW` | T `link`; C `bob-link` | `r2_follow` (drop O_NOFOLLOW) |
| 8 | `S` a file: same, reason not a directory | open `O_DIRECTORY` + `S_ISDIR` | T `file`; C `bob-file` | `r2_no_directory` |
| 9 | B10: start with the caller's `S` at 0000, and with `XDG_CONFIG_HOME` set, `HOME` and `XDG_STATE_HOME` unset: 64 release 1's line, nothing written | `locate_state_dir`, open's EACCES as absent | T `b10_*`; C `bob-0000`, `bob-nohome` | `b10_throwing_locate` (the start uses `default_state_dir`) |
| 10 | B10: `--status` in the same two: release 1's output and exit | parse (`--status` reads no `S`) | C `bob-status-*` | none: no new code on the path (pins release 1) |
| 11 | `--status --system` as a login user and as root: release 1's | same | C `status-system-*` | none (pins) |
| 12 | N36: provisioning `--system` as a login user, the package's `S` the account's: refused naming `S`, nothing created | config.cc provisioning, system branch | T `system_foreign`; C `bob-system` | `r2_system_unchecked` (system branch skips `own()`) |
| 13 | provisioning in user mode, `S` absent: created 0700, descriptor handed back, `S` own; as root: refused with R1's line, nothing created | provisioning | T `provision_creates`, `provision_root`; C `root-provision` | `r1_provision_root` |

- Code written, in the worktree (uncommitted: it needs the out-of-set CMake and descriptors.hh
  edits). The door in src/detent_cli/config.{hh,cc}: `locate_state_dir`, `read_state_dir`
  (`StateDirectory`: own, absent, foreign + reason), `provision_state_dir`; `kRootRemedy`;
  `config_error` moved into config.hh. directory.hh: `descriptor()`, `open_directory`. main.cc
  parse: R1 then R2 at release 1's refusal. tests/detent_cli/test_state_door.cc (checks 1-13 with
  a `Host` uid standing in for another user, root as uid 0), 9 mutant patches,
  test_state_door_container.sh, rpm.yml job `state-door` (probe built static on the runner).
  docs/mechanisms/state-door.md. Iteration jobs (unversioned, not evidence): 261222-120426-7e37df
  test passes; 261222-121318-6db5b3 and the sweep: all 9 mutants killed, unmutated passes. The
  sdk configure (tests on, managed/authority/relay off) fails at main's tests/detent_relay:131
  (pre-existing; msg-1467), so the rpm.yml probe builds with ci.yml's agent configuration.


- msg-1466, msg-1467: answered by the lead (Detent:a54b1bd0): the set gains src/CMakeLists.txt,
  src/detent_local/CMakeLists.txt, tests/CMakeLists.txt, tests/release/**, the freeze doc and
  docs/mechanisms/state-door.md. Missing still: src/detent_cli/descriptors.hh (config_error's
  move), asked in msg-1469. Merged main (80beb695). Freeze doc: the door's rows added (census of
  consumers, door census). test_state_door skips as root (77, stated): root's cases are the
  container's.


- Round 1 jobs at e3cd6ebf: A2 suite 261222-124444-b49d31; A1 plain test 261222-124447-609f57;
  A1 fails-without, one per mutant: no_fstat 261222-124459-7f9573, no_owner 261222-124502-4bb385,
  no_mode 261222-124504-05ccfb, follow 261222-124506-9c92b1, no_directory 261222-124508-d1850b,
  system_unchecked 261222-124510-7f8b77, provision_root 261222-124512-fae204, throwing_locate
  261222-124515-7c0dbd, root_line 261222-124517-7f05d5; A3 census against main's
  (261222-122015-0f7799, 261222-122016-fe1be6 at c1794e45) 261222-124519-264c7f; A3 release
  goldens 261222-124521-513e93. Branch pushed for CI (rpm.yml state-door job: A1's container half, A4).


- Round 1 results at e3cd6ebf (all read whole): suite 260/260 passed (1 skip, test_local_trusted_paths);
  plain test passed; all 9 fails-without `MUTANT KILLED`; census PASS (imports equal main's, own env
  reads 1 agent main, 3 authority main, 6 config.cc as main's, no other probe unexpected); release
  goldens 15/15. CI at 2de7ea99: rpm.yml state-door job ran every start case green (R1 four, R2 four
  with 78, B10, N36 starts) but each probe call failed: the closed env's PATH lacks /usr/local/bin;
  check-docs refused mode digits in state-door.md. Fixed at 0f47e5fb (absolute probe path; doc
  reworded, check_docs clean locally). CI's macos-arm64 and bindings-macos-15 cancelled, the same at
  main's 39ef3502 (run 51126699585): pre-existing, the lead's.

