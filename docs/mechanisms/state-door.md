# The state directory's door

`S` is the state directory: `XDG_STATE_HOME/detent`, else `~/.local/state/detent` (macOS
`~/Library/Application Support/Detent/state`), or under `--system` the package's `/var/lib/detent`
(`/var/db/detent` off Linux). Every program reaches `S` through one door in
`src/detent_cli/config.cc` (design `docs/design/quickstart-zero-config.md`, C3a; rulings D243 R1
and R2). Its rule: `S` is used only when it opens as the caller's own, and root never founds or
creates it.

## Calls

| Call | Does | Answers |
|---|---|---|
| `locate_state_dir(host, system)` | the location from `XDG_STATE_HOME` and `HOME`, or the package's under `host.root` | the path; empty when user mode has neither variable. Never throws |
| `read_state_dir(host, system)` | `open(S, O_RDONLY \| O_DIRECTORY \| O_NOFOLLOW)`, then R2 on that descriptor | `own` with the descriptor; `absent`; `foreign` with the reason. Never throws |
| `provision_state_dir(host, system)` | R1; user mode `provision_directory`, private to its owner, `--system` `open_directory(S)` (creates nothing); then R2 on the returned descriptor | the `ProvisionedDirectory`, whose `descriptor()` the caller creates, opens and renames relative to; else `config_error` naming `S` and the reason |
| `default_state_dir(host, system)` | `locate_state_dir`, throwing release 1's `cannot locate state directory: HOME is unset` | release 1's callers outside the door (C5 moves them in) |

R2, on a descriptor (`fstat`): a directory, `st_uid == host.uid` (the effective user, D4's seam),
and no group or other write, completion's `PosixIO` rule. R1: `host.uid == 0`
is refused before any creation, in both modes, with `kRootRemedy`.

## What each `S` answers

| `S` | Read | Provisioning | Authority start, no main file |
|---|---|---|---|
| cannot be located (`HOME` and `XDG_STATE_HOME` unset) | absent | refused, `cannot locate state directory: HOME is unset` | release 1's 64 |
| absent | absent | user mode: created private to the caller, with its missing ancestors; `--system`: refused, `No such file or directory` | release 1's 64 |
| cannot be opened (no permission bits, or an ancestor not searchable) | absent | refused with the open's error | release 1's 64 |
| a symbolic link, never followed | foreign, `a symbolic link` | refused | 78 naming `S` and the reason |
| not a directory | foreign, `not a directory` | refused | 78 |
| another user's | foreign, `owned by uid N, not M` | refused | 78 |
| group- or other-writable | foreign, `group- or other-writable (mode M)` | refused | 78 |
| the caller's own | own, with its descriptor | the descriptor | release 1's 64 (founding is C3b's) |
| any, the caller root | not reached by the start | refused with R1's line | 64 with R1's line, before any read in `S` |

The reason a link or a file is named comes from `lstat` after the open failed; it only names the
refusal. The decision is the descriptor's, so a name swapped after the check redirects nothing that
is written relative to the descriptor. An ancestor of `S` is not checked (R2 checks the directory
written, D243): `provision_directory` follows existing ancestor links and creates missing ones.

## Tests

`tests/detent_cli/test_state_door.cc` runs every row as one user: another user's `S` is a `Host`
whose `uid` is not the directory's owner, root a `Host` with `uid` 0. Its mutants
(`tests/detent_cli/*.patch`, run by `tests/ctest_mutant.sh`) drop one check each.
`tests/detent_cli/test_state_door_container.sh` runs the installed `detent-authority` and
`test_state_door probe` as root and as a second login user in `rpm.yml`'s rockylinux 8 job.
