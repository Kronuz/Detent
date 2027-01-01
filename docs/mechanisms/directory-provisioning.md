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

A group-writable ancestor is refused even when the group is the caller's own: a `~/.local` that a
group-writable umask left group-writable must lose its group write first. A sticky ancestor (Linux's `/tmp`) passes: others
may create names in it, but cannot rename or remove the caller's, and whatever they plant there is
refused by the owner checks when the walk reaches it.

A link before the leaf is followed when the caller or root owns it: a symlinked HOME or `~/.local`,
and the system's aliases (macOS's `/var` and `/tmp`, FreeBSD's `/home`). Its directory already
passed the rule, so only the caller or root could have made it there. Another user's link is refused
(`is a symbolic link owned by uid N, not the caller (uid M) or root`), as is a link as the leaf
(`is a symbolic link`). The walk resolves a followed link itself, entering its target component by
component under the same rule (an absolute target restarts at `/`), so a link leading into a directory
others may write in is refused naming that directory, as the reader names it (a link's `..` names the
directory it reaches).

Both walks take their components from one queue, `WalkComponents` (`src/detent_local/directory.hh`),
under one limit: at most 256 components taken in all, a followed link's target, `.` and `..`
included, and at most 40 links. Past it, provisioning refuses `managed directory path has too many
components` and the reader `publisher directory has too many components`, so a path through the
caller's own links that provisions is one the reader opens.

The leaf's owner, mode and access control list are its caller's to judge, by the caller-only rule:
R2 for the state directory (`docs/mechanisms/state-door.md`), the store's owner check for a managed
store (`docs/mechanisms/agent-store.md`).

## The reader's walk

The reader core and the prepared reader open a store with `open_publisher_directory`
(`src/detent_local/generation_file_access.hh`), the same walk from `/` under the same two checks
(`directory_refusal`, `link_refusal`), with the store's publisher as the owner. It differs only at
the leaf, which is the store itself: it must be the publisher's and writable by no one else, sticky
or not (`publisher directory has an unexpected owner`, `publisher directory is group- or
other-writable`), and a link there is followed by the rule, since the reader hands back the
descriptor, not a name. So a sticky ancestor such as Linux's `/tmp`, the caller's own link and a
relative path below a trusted working directory open, as they provision. Because the reader follows
the caller's own link naming the store, provisioning does too when the path is spelled through it
(`L/.` provisions `L`'s target, where `L` is refused as a link at the leaf): the target is walked under
the same rule and handed to the caller's leaf check. A refusal names the
component: `publisher directory has untrusted ancestry: <component> <reason>` for a directory and
`publisher directory has an untrusted alias: <component> <reason>` for a link.

## Tests

`tests/detent_local/test_directory.cc`: the caller's link at the first (relative path) and a middle
component provisions and the reader opens the store; a link as the leaf, an other-writable and a
group-writable ancestor, and the caller's link into an other-writable directory are refused, and the
reader refuses the group-writable ancestor; the caller's link climbing with `..` into an other-writable
directory is refused by both walks naming that directory; at each depth of a caller's link crossing
the component limit both walks agree, and 302 components through one are refused by both; `L/.`
provisions through the caller's leaf link, which the reader opens; a relative path below an other-writable working directory's ancestor is
refused by both walks; the rule on another user's link, by value; another user's directory of the
system (macOS's `/var/at`) is refused, and as root a foreign-owned ancestor and link; without root,
the caller's link in the system's sticky `/tmp`, walked as another uid (`DirectoryProvisioning::run`'s
`caller`), is refused by both walks as a link that user does not own; a compliant tree, a sticky
ancestor and the system temporary directory provision, the reader opens the store below the sticky
ancestor and refuses the sticky directory as a store; a component swapped between two walks and during one (at the
barrier after its parent is entered) for a link into an other-writable directory is refused. Each
case prints its own `ok` or `FAIL` line. The door tests hold the callers' side:
`tests/detent_cli/test_state_door.cc` (macOS, an ancestor whose inheritable entry grants everyone
write is refused before S is created), `tests/detent_cli/test_state_door_container.sh` (another
user's ancestor and link are refused, the caller's own link is followed; the caller's own parent
with a default entry provisions) and `tests/detent_authority/test_founding.py` (`linked-home`: a
HOME that is the caller's own link founds; `group-writable`: a group-writable ancestor is refused naming it).
`tests/detent_local/test_trusted_paths.cc` (as root) holds the reader's: the publisher's own link and a
root alias in a sticky directory open, another user's link is refused.
