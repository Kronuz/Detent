# Directory provisioning

`provision_directory` (`src/detent_local/directory.cc`) creates a managed directory and its missing
ancestors and hands its caller the leaf's descriptor. The CLI's state directory and the agent's named
and system stores (`--initialize-managed`) are provisioned through it.

## The walk

The walk starts at `/` (a relative path is taken below the working directory, as the reader core
resolves it) and enters one component at a time: `mkdirat` relative to the descriptor it holds, then
`openat` with `O_NOFOLLOW | O_DIRECTORY` relative to the same descriptor. No name is resolved from
the root again between a check and the next step, so a component swapped after the walk holds its
parent is entered by what it now is and checked, and one swapped after the walk entered it redirects
nothing (the walk continues from the descriptor and checks the name's identity before it moves on).

## The rule

The rule is OpenSSH's StrictModes (D282), and the reader core's trust check applies the same one
(`src/detent_local/directory.hh`), so a store provisioning accepts is one the reader opens. Every
directory the walk enters before the leaf, `/` included, must be:

| Check | Refusal names the component and says |
|---|---|
| owned by the caller or root | `is owned by uid N, not the caller (uid M) or root` |
| writable by no one else, group included, unless sticky | `is group- or other-writable (mode ...)` |
| no access control list grant beyond its mode (deny entries allowed) | `has an access control list that grants beyond its mode` |
| a directory | `is not a directory` |

A group-writable ancestor is refused even when the group is the caller's own: a `0775` `~/.local`
left by umask `002` must be made `0755` first. A sticky ancestor (Linux's `/tmp`) passes: others
may create names in it, but cannot rename or remove the caller's, and whatever they plant there is
refused by the owner checks when the walk reaches it.

A link before the leaf is followed when the caller or root owns it: a symlinked HOME or `~/.local`,
and the system's aliases (macOS's `/var` and `/tmp`, FreeBSD's `/home`). Its directory already
passed the rule, so only the caller or root could have made it there. Another user's link is refused
(`is a symbolic link owned by uid N, not the caller (uid M) or root`), as is a link as the leaf
(`is a symbolic link`). The walk resolves a followed link itself, entering its target component by
component under the same rule (at most 40 links and 256 components; an absolute target restarts at
`/`), so a link leading into a directory others may write in is refused naming that directory.

The leaf's owner, mode and access control list are its caller's to judge, by the caller-only rule:
R2 for the state directory (`docs/mechanisms/state-door.md`), the store's owner check for a managed
store (`docs/mechanisms/agent-store.md`).

## Tests

`tests/detent_local/test_directory.cc`: the caller's link at the first (relative path) and a middle
component provisions and the reader opens the store; a link as the leaf, an other-writable and a
`0775` ancestor, and the caller's link into an other-writable directory are refused; the rule on
another user's link, by value; another user's directory of the system (macOS's `/var/at`) is
refused, and as root a foreign-owned ancestor and link; a compliant tree, a sticky ancestor and the
system temporary directory provision; a component swapped between two walks and during one (at the
barrier after its parent is entered) for a link into an other-writable directory is refused. Each
case prints its own `ok` or `FAIL` line. The door tests hold the callers' side:
`tests/detent_cli/test_state_door.cc` (macOS, an ancestor whose inheritable entry grants everyone
write is refused before S is created), `tests/detent_cli/test_state_door_container.sh` (another
user's ancestor and link are refused, the caller's own link is followed; the caller's own parent
with a default entry provisions) and `tests/detent_authority/test_founding.py` (`linked-home`: a
HOME that is the caller's own link founds; `group-writable`: a `0775` ancestor is refused naming it).
