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
and no one but its owner may write in it. By mode: no group or other write, completion's `PosixIO`
rule. Beyond the mode, the descriptor passes the rule the store's directories pass
(`include/detent/config_trust_internal.hh`, deny-only entries allowed): on macOS no extended allow
entry, whoever it names, the owner and inherit-only entries included, since those reach what is
written inside `S`; deny entries pass, as macOS puts `everyone deny delete` on home directories. On
FreeBSD nothing beyond the trivial list the mode implies. On Linux the mode check bounds the POSIX
entries already: the kernel masks a named entry's rights by the group bits. R1: `host.uid == 0` is
refused before any creation, in both modes, with `kRootRemedy`.

## What each `S` answers

| `S` | Read | Provisioning | Authority start, no main file |
|---|---|---|---|
| cannot be located (`HOME` and `XDG_STATE_HOME` unset) | absent | refused, `cannot locate state directory: HOME is unset` | release 1's 64 |
| absent | absent | user mode: created private to the caller, with its missing ancestors; `--system`: refused, `No such file or directory` | user mode: founds (`authority-founding.md`); `--system`: 78 naming `S` |
| cannot be opened (no permission bits, or an ancestor not searchable) | absent | refused with the open's error | release 1's 64 |
| a symbolic link, never followed | foreign, `a symbolic link` | refused | 78 naming `S` and the reason |
| not a directory | foreign, `not a directory` | refused | 78 |
| another user's | foreign, `owned by uid N, not M` | refused | 78 |
| group- or other-writable | foreign, `group- or other-writable (mode M)` | refused | 78 |
| an entry beyond its mode (macOS, FreeBSD) | foreign, its reason saying the entries grant beyond the mode | refused | 78 |
| the caller's own | own, with its descriptor | the descriptor | runs from `S/founded`, founds, or 78 naming the entry (`authority-founding.md`) |
| any, the caller root | not reached by the start | refused with R1's line | 64 with R1's line, before any read in `S` |

After the open failed, `lstat` of the name tells a link or a file (foreign) from a missing path
(absent). That answer opens nothing: a name swapped between the open and the `lstat` changes which
refusal a start reports, never what is used. Own is decided on the descriptor, so a name swapped
after the check redirects nothing written relative to it. An ancestor of `S` is not checked (R2
checks the directory written, D243): `provision_directory` follows existing ancestor links and
creates missing ones.

An `S` that provisioning creates inside a parent whose inheritable entry grants another user write
inherits that entry and is refused like any other, naming `S`; the door does not strip it. The door
decides and never repairs: stripping would need provisioning to report which `S` it created, and it
would hide from the operator a parent that someone else can write in. On Linux the same parent's
default entry is inherited under the mask provisioning sets, which grants nothing.

`provision_directory` gives each component it creates its mode whatever the umask: a umask that
clears the owner's read or search bit leaves the new component unopenable, so it sets the mode on
the entry itself, never through a link, opens it again, and sets the mode once more on the
descriptor.

## Tests

`tests/detent_cli/test_state_door.cc` runs every row as one user: another user's `S` is a `Host`
whose `uid` is not the directory's owner, root a `Host` with `uid` 0. It adds extended
entries on macOS, and POSIX ones on Linux when the tool is present, and provisions under each umask. Its mutants
(`tests/detent_cli/*.patch`, run by `tests/ctest_mutant.sh`) drop one check each.
`tests/detent_cli/test_state_door_container.sh` runs the installed `detent-authority` and
`test_state_door probe` as root and as a second login user in `rpm.yml`'s rockylinux 8 job, where a
masked or inherited named entry is shown to give the second user no write in `S`.
