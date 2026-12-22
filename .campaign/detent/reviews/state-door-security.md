# state-door review: security

Commit: b91a7000b14685e6e92d2fe9f42ae2c97bf115ec
Verdict: CHANGES
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Code reviewed at Detent:0f47e5fb (b91a7000 and e9cb3f41 change only the journal).

## Evidence I relied on

- Suite 261222-134249-39cefd and plain test 261222-134258-1422a7 at e9cb3f41 (same code): passed.
- The 9 fails-without jobs at 23c4e361 (config.cc, main.cc and the test unchanged since). I read each
  log: every one ends `MUTANT KILLED` on FAIL lines of the check it names. no_fstat
  (261222-124459-7f9573) fails `other 0777`, `other 0755`, `writable 0770/0702`; no_owner
  (261222-124502-4bb385) the owner reasons and `system other`; no_mode (261222-124504-05ccfb) the
  writable cases and `system writable`; follow (261222-124506-9c92b1) `link: read/start`;
  no_directory (261222-124508-d1850b) `file: read/start`; system_unchecked (261222-124510-7f8b77)
  `system other/writable: provisioning`; provision_root (261222-124512-fae204) `root: provisioning`
  and `created nothing` (it made `detent;`); throwing_locate (261222-124515-7c0dbd) an uncaught
  exception; root_line (261222-124517-7f05d5) the three root starts.
- RPM run 51152400864 at b91a7000, job `State door (rocky-8, root and a second user)` 157997323870:
  success. Its log (kept at `.scratch/detent/review-state-door-security/ci-state-door.log`) shows 36
  PASS lines and no FAIL. `docker run` has no `--user`, so the script runs as root. The R1 cases run
  as root; the R2, B10 and N36 cases run as `bob` through `runuser`, beside `alice`'s S.
- CI run 51152401765 fails only on `macos-arm64` and `bindings-macos-15` being cancelled, as at
  main's 39ef3502. That is the lead's A4 question, not this lens's.

## What I checked myself

- Probe 261222-143626-e9a036 (`.scratch/detent/review-state-door-security/probe_acl_umask.sh`; it
  builds test_state_door at b91a7000 and drives `probe read|provision`). Cases A and B are F1. Case
  C, under umasks 0022, 0077 and 0277, created S and both missing ancestors at 0700; under 0477 and
  0777 provisioning fails and leaves a residue (F2).
- Risk 1, TOCTOU. Every R2 decision is made on a descriptor: `not_own` uses `fstat`
  (config.cc:98-107). The read opens with `O_NOFOLLOW|O_DIRECTORY` (config.cc:140). Provisioning
  walks with `mkdirat`/`openat` relative to the parent and puts `O_NOFOLLOW` on the final
  component (directory.cc:86-90); `open_directory` does the same (directory.cc:140). The
  path-based calls after an open are these:
  1. `lstat` in `entry_reason` (config.cc:115), reached from config.cc:142 and config.cc:161. At
     config.cc:142 its answer decides absent against foreign (config.cc:143), not only the message
     (F3).
  2. `verify_name` reopens by path (directory.cc:59), only to compare identity.

  `ProvisionedDirectory` exposes no path, so the door hands on nothing a consumer could reuse by
  name. No write redirects.
- Risk 2, ancestors. The hunt row is not closed by this quest. Journal ruling 7 says so, and the
  design, R2's last sentence, rules that no ancestor enters the argument. What remains reachable:
  1. Release 1's `--initialize-managed` walk (managed_host.cc:237). That is C5's.
  2. Through the door, a hostile parent cannot get a link or another user's S accepted: the
     container and unit cases cover both.
  3. A hostile parent can make the S the caller creates writable by others through an inherited
     ACL (F1, case A). That is the one way an ancestor defeats a check made on the descriptor.
- Risk 3, R1. Root is refused before any read of S at main.cc:140. Provisioning refuses root after
  locate and before any creation (config.cc:156); the unit test shows `<absent>`, and the container
  checks `root provisioning, HOME alice's` and `beside a root-owned S`. `read_state_dir` and
  `provision_state_dir` have no other caller (grep of src). `default_agent_state_dir` and
  `provision_directory` at agent main.cc:134 and managed_host.cc:237 are release 1's D4 path
  (C5's).
- Risk 4, modes. A pre-existing S owned by another user that the caller can open reads foreign,
  naming the owner. One the caller cannot open (another user's 0700, or 0000) reads absent, and
  provisioning refuses it naming S with the open's error (container `bob's provisioning --system ...
  0700`; unit `0000`). An S with group or other write is refused, naming its mode. Under --system
  nothing is created and the package's mode is kept.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | R2's "no group or other write" checks mode bits only (config.cc:102). On macOS an extended ACL grants write without touching them. Two cases show it. A: the door's provisioning creates S inside a parent whose inheritable ACE grants `everyone` `add_file,add_subdirectory,delete_child`. S inherits the ACE at mode 0700, and both provisioning and the read answer `own`. B: the caller's S at 0700 with an explicit ACE of that kind reads `own`, although the door refuses the same caller's 0770 S. Case A is the hostile-ancestor case D243 relies on R2 to defeat: another user who owns or pre-creates S's parent (for example `XDG_STATE_HOME=/srv/states/x`) gets write inside the caller's S, and so into what founding (C3b) will write there. On Linux, POSIX ACLs are covered: the mask is the group bits, and provisioning's 0700 masks inherited named entries. That is from acl(5), not run. FreeBSD NFSv4 ACLs behave like macOS (not run). | probe 261222-143626-e9a036: `OBSERVE A provision: own`; `A S: drwx------+ ... group:everyone inherited allow list,add_file,search,add_subdirectory,delete_child,...`; `OBSERVE B read: own` | In `not_own`, on the descriptor (`acl_get_fd_np(fd, ACL_TYPE_EXTENDED)` on macOS, the NFSv4 type on FreeBSD), read an allow ACE granting any write right (add_file, add_subdirectory, delete_child, write_data/append, writesecurity, chown) to anyone but the owner as foreign, naming S (`... access control list grants write`). Leave deny ACEs such as macOS's default `everyone deny delete` alone. Alternatively, strip inherited ACEs from an S that provisioning created, before the check (the owner's call). Test: cases A and B in test_state_door on macOS, refused naming S, each failing without the ACL check (a mutant that drops it). | R2: S writable only by its owner | "" |
| F2 | no | defect | main | Provisioning under a umask that clears owner read (0477, 0777) fails with `open managed directory component: Permission denied`. It leaves the first missing ancestor at `d-wx------` or `d---------`, so later reads find S absent until someone fixes it by hand. This happens because `openat` (directory.cc:89) runs before `fchmod` (directory.cc:111). It fails closed, and umasks 0022, 0077 and 0277 give 0700 everywhere. It belongs to release 1's `provision_directory`: a hunt candidate. | probe 261222-143626-e9a036, cases C0477 and C0777 | `fchmodat` or `fchmod` through an `O_PATH`/search-only open before the read open, or a `umask(0)` window around `mkdirat` | provisioning modes independent of umask | "" |
| F3 | no | nit | this branch | After a failed open, `entry_reason`'s path `lstat` (config.cc:115) decides absent against foreign (config.cc:143), although its comment (config.cc:110-112) says it decides nothing. If the link or file is swapped between the open and the `lstat`, a start can exit 64 instead of 78. It writes nothing either way, and provisioning re-checks on its descriptor. | config.cc:140-145 | Correct the comment, or decide foreign from the open's errno (ELOOP/EMLINK on the final component, ENOTDIR from `O_DIRECTORY`) and use `lstat` only for the message | R2 decided on the descriptor | "" |

Non-blocking notes:

- The `no_fstat` mutant drops the whole of `not_own`, which covers "the first failing without R2's
  fstat". There is no separate mutant for dropping only provisioning's call to it (config.cc:166),
  but the `other 0777: provisioning` assertion would catch that.
- The hunt row on `provision_directory`'s unchecked walk stays open (C5's); F2 is a second row for
  the same function.
- `Host::uid == 0` is the only root test. A non-root process holding CAP_DAC_OVERRIDE or
  CAP_FOWNER passes R1. That is outside D243's words; I note it only.

## Not run

- Linux POSIX default-ACL inheritance into a door-created S. I argued from acl(5) that the mask is
  bounded by mode 0700 and the fchmod; a rockylinux container case with `setfacl -d -m u:alice:rwx`
  on S's parent would show it.
- FreeBSD NFSv4 ACLs (no host; CI's freebsd job is skipped).
- A race harness for F3's window.
