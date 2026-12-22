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

