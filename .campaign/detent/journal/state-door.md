# state-door: journal

State: waiting on jobs 261222-145605-d84dbf 261222-145609-514b07 261222-145613-375162 261222-145617-7eb2ec 261222-145621-a20401 261222-145656-c4e411 261222-145701-03518d
Quest: .campaign/detent/quests/state-door.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part stays under about 150 lines.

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
- Fix-round jobs at e9cb3f41: suite 261222-134249-39cefd, plain test 261222-134258-1422a7, census
  261222-134300-b7bde5, release goldens 261222-134309-213eb3; the 9 fails-without hold (config.cc and
  main.cc unchanged). Pushed for CI.
- Security fix round (review Detent:15d5a9dc, CHANGES) at Detent:04a507dd, merged main (3940d259):
  F1: `not_own` adds `acceptable_acl(fd, DenialsAllowed)` on the descriptor (config.cc), the
  store directories' rule; F2: `provision_directory` sets a new component's mode by entry
  (`fchmodat`, no follow) and reopens it after EACCES (directory.cc); F3: `entry_reason`'s
  comment states what its lstat decides. Tests in test_state_door: ACL A (inherited from the
  parent), B (explicit), inherit-only, owner's allow, deny-only (own), system S; umask
  0022/0077/0277/0477/0777; Linux setfacl cases when present. Container: setfacl cases (masked
  named entry, a parent's default entry; alice cannot write) and umask 0777. Mutants no_acl and
  umask_open (new), no_fstat regenerated (context moved). Local iteration: all pass; no_acl,
  umask_open, no_fstat each killed.
  The door's "own" decisions, each tested (macOS ACL cases name each):
  1. `read_state_dir`: `not_own` on the read descriptor (acl A/B/inherit-only/owner/system: read).
  2. `provision_state_dir`, user mode: `not_own` on `provision_directory`'s descriptor (acl A, B,
     inherit-only, owner: provisioning; umask cases).
  3. `provision_state_dir`, `--system`: `not_own` on `open_directory`'s descriptor (acl system:
     provisioning).
  4. `process::parse` start refusal, through `read_state_dir` (acl A/B/owner: start; acl system:
     `--system` start).

- Security fix round jobs at e16324d6: A2 suite 261222-145605-d84dbf; A1 plain test
  261222-145609-514b07; A1 fails-without no_acl 261222-145613-375162, umask_open
  261222-145617-7eb2ec, no_fstat (patch regenerated) 261222-145621-a20401; A3 census
  261222-145656-c4e411, release goldens 261222-145701-03518d. Pushed for CI (rpm.yml state-door:
  the setfacl and umask container cases).

## Next

1. The lead: security review; A4 waits on CI's macOS jobs (see Result). Done below this line:
   when the file set is extended: commit the code (worktree, uncommitted), State "ready for
   review", then jobs: `campaign verify state-door --for A2`; `--for A1` the plain test
   (`tests/ctest_mutant.sh - test_state_door`) and one `--for A1 --fails-without` per mutant
   (`tests/ctest_mutant.sh tests/detent_cli/test_state_door_mutant_<m>.patch test_state_door`);
   A3: census (imports.sh, doors.sh) at main and at the head, compared by file and count; push for
   rpm.yml's state-door job (A1's container half, A4).

## Blocked on

Nothing. msg-1469 answered: descriptors.hh joined the set; code committed (e3cd6ebf).
Done (msg-1466, msg-1467): extend the file set by src/CMakeLists.txt and src/detent_local/CMakeLists.txt
(directory.cc into a small library detent_cli can link: today it is only in
detent_local_publication, which needs completion), tests/CMakeLists.txt (add_subdirectory), and
A3's files: tests/release/** and docs/mechanisms/operator-input-freeze.md, plus
docs/mechanisms/state-door.md. Recommendation: extend. Code inside the set goes on meanwhile.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261222-134258-1422a7; fails without: 261222-124459-7f9573, 261222-124502-4bb385, 261222-124504-05ccfb, 261222-124506-9c92b1, 261222-124508-d1850b, 261222-124510-7f8b77, 261222-124512-fae204, 261222-124515-7c0dbd, 261222-124517-7f05d5 |
| A2 | 261222-134249-39cefd |
| A3 | 261222-134300-b7bde5, 261222-134309-213eb3 |
| A4 | <CI at b91a7000b146: failed: CI (failure)>: only macos-arm64 and bindings-macos-15, cancelled, as at main's 39ef3502 (run 51126699585); RPM run 51152400864 green, its state-door job 34 PASS, 0 FAIL |

Examined beside the table: round 1's A1 plain 261222-124447-609f57, census 261222-124519-264c7f,
release 261222-124521-513e93 and suite 261222-124444-b49d31 (passed at e3cd6ebf, superseded by
the fix round); census baselines at main 261222-122015-0f7799 and 261222-122016-fe1be6 (the latter
fails at main: doors.sh's line-number expectation is stale, msg-1467); iteration jobs
261222-120426-7e37df, 261222-120848-6dead7 (sweep script bug, no verdict), 261222-121318-6db5b3,
261222-121459-52b458 (sdk configure fails at main's tests/detent_relay:131). Messages: msg-1466,
msg-1467, msg-1469 answered by the lead's file-set extensions (Detent:a54b1bd0 and after).

## Result

The state directory's door (C3a), at e9cb3f41 (merged with main at c0016aad):
- src/detent_cli/config.{hh,cc}: `locate_state_dir` (never throws), `read_state_dir` (own with a
  descriptor, absent, or foreign with the reason, decided on the O_NOFOLLOW|O_DIRECTORY descriptor:
  owner `Host::uid`, no group or other write), `provision_state_dir` (R1, then
  `provision_directory` in user mode or `open_directory` under --system, then R2 on the returned
  descriptor; `config_error` naming S), `kRootRemedy`; `config_error` moved here from descriptors.hh.
- include/detent_local/directory.hh, directory.cc: `descriptor()`, `open_directory`; directory.cc
  now its own library `detent_local_directory`.
- src/detent_authority/main.cc: the no-file start refusal gives root 64 plus R1's line, and an S
  that opens and is not the caller's own 78 naming it; otherwise release 1's 64.
- Tests: tests/detent_cli/test_state_door (checks 1-13, 9 mutants each killed), 
  test_state_door_container.sh in rpm.yml's new state-door job (34 checks as root and as a second
  login user, green in run 51152400864). Suite 260/260, release goldens 15/15, census equal to
  main's (imports per object; own env reads per file).
- Docs: docs/mechanisms/state-door.md (new); operator-input-freeze.md gains the door's rows.
- Open: CI's macOS jobs cancel at main too (lead's); doors.sh's stale expectation (msg-1467);
  the tests-on sdk configure failure at main (msg-1467); the hunt row stays open for C5 (ruling 7).

## Rulings I made

1. The door compares with `Host::uid` (the effective UID main built, D4's seam), not a new
   `geteuid` call: no new census door, and tests stand in another user by a `Host` uid.
2. R2's start refusal sits at release 1's refusal site in `process::parse` (main.cc:128), after
   R1; C3b moves D1's rows into `run` with founding. The dumper never reaches it (no no-file
   authority row; its uid 60123 is not root).
3. `--system` provisioning opens the package's `S` with the new `open_directory` (creates nothing)
   so both modes hand back one type, `ProvisionedDirectory`.
4. An `S` that exists and cannot be opened (`0000`, EACCES) reads absent (B10's row 4) and its
   provisioning is refused with the open's error; a link or a file is named from `lstat` after the
   open failed (names the refusal only; the descriptor decides).
5. R1 also guards the provisioning call, both modes: a root-owned package `S` passes R2 for root.
6. `not_own` checks owner and mode only: both opens are `O_DIRECTORY`, so `S_ISDIR` is dead code.
7. Hunt row `provision_directory` unchecked walk: the door's R2 on the returned descriptor covers
   `S`; the ancestor walk is unchanged by D243 ("no ancestor enters the argument"); release 1's
   `S/agent` by full path is C5's to move behind the door. Not closed here.
8. A3: the quest adds no operator input with a dump line (the authority reads the state location
   only on its no-file refusal; every dumper authority row has a file), so inputs.txt is
   unchanged; the two new exits are rows of the freeze doc's census of consumers and door census,
   held by test_state_door and rpm.yml's state-door job. Release 1's goldens are frozen; no
   "candidate golden" file exists in tests/release, so none is written (msg-1466 asked).
9. C3a's `symlink_status(p, ec)` presence inside `S` has no caller here; C3b's candidate lookup
   owns it.
10. F1's ACL rule is the store directories' predicate, `acceptable_acl(fd, DenialsAllowed)`
    (config_trust_internal.hh, used by generation.cc and the publisher walk), not a new
    write-rights list: one ACL rule in Detent. It is stricter than the review's list, never
    looser: on macOS any allow entry is refused (the owner's own and read-only ones included),
    on FreeBSD any non-trivial ACL (NFSv4 or POSIX.1e). Deny entries pass on macOS. Message:
    `an access control list grants beyond its mode`.
11. Provisioning refuses an S that inherits such an entry (naming S); it does not strip it. The
    door decides and never repairs: stripping needs provisioning to report which S it created,
    and hides a parent another user can write in. The refused S stays on disk.
12. Linux: the mode check covers POSIX ACLs (the kernel masks named entries by the group bits);
    shown in the container (a named rwx entry reads 0770 and is refused; under a mask without
    write, alice cannot write; a parent's default entry is inherited under an empty mask).
    Linux NFSv4 ACLs on a directory are not read, as for the store's directories.
13. FreeBSD: covered by the shared predicate, compiled and run by release-services.yml's FreeBSD
    job for the store; not run here (no host).
14. F2 is fixed only where `fchmodat` supports AT_SYMLINK_NOFOLLOW (macOS, FreeBSD, glibc 2.32 and
    later, the static probe); glibc before 2.32 (rocky 8's own) answers ENOTSUP and fails closed
    as before. The normal path is unchanged: the retry runs only after EACCES on a component it
    created.
15. The doc avoids the docs check's permission spellings (it allows them only in the
    configuration reference or rule_exceptions.txt, outside the file set).
