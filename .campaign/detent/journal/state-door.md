# state-door: journal

State: working
Quest: .campaign/detent/quests/state-door.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part stays under about 150 lines.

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
## Next

1. Write the door (config.{hh,cc}), `ProvisionedDirectory::descriptor()` and `open_directory`, R1 in
   main.cc, test_state_door and its mutants; then the container script and rpm.yml's job.

## Blocked on

msg-1466 (lead): extend the file set by src/CMakeLists.txt and src/detent_local/CMakeLists.txt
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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
