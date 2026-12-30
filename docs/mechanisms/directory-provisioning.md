# Directory provisioning

`provision_directory` (`src/detent_local/directory.cc`) creates a managed directory and its missing
ancestors and hands its caller the leaf's descriptor. The CLI's state directory and the agent's named
and system stores (`--initialize-managed`) are provisioned through it.

## The walk

The walk starts at `/` (or the working directory, for a relative path) and enters one component at a
time: `mkdirat` relative to the descriptor it holds, then `openat` with `O_NOFOLLOW | O_DIRECTORY`
relative to the same descriptor. No name is resolved from the root again between a check and the next
step, so a component swapped for a link after the walk holds its parent is refused, and one swapped
after the walk entered it redirects nothing (the walk continues from the descriptor and checks the
name's identity before it moves on).

Every directory the walk enters before the leaf, the starting one included, must be:

| Check | Refusal names the component and says |
|---|---|
| owned by the caller or root | `is owned by uid N, not the caller (uid M) or root` |
| writable by no one else, unless sticky | `is group- or other-writable (mode ...)` |
| no access control list grant beyond its mode (deny entries allowed) | `has an access control list that grants beyond its mode` |
| a directory | `is not a directory` |

A sticky ancestor (Linux's `/tmp`) passes: others may create names in it, but cannot rename or remove
the caller's, and whatever they plant there is refused by the owner check when the walk enters it.

A link is refused (`is a symbolic link`) at any position, the leaf included, unless it is a root-owned
link in a root-owned directory before the leaf: the system's own aliases, macOS's `/var` and `/tmp`,
FreeBSD's `/home`. The walk resolves such a link itself, component by component under the same
checks (at most 40 links; an absolute target restarts at `/`). These are the publisher directory
walk's rules (`generation_file_access.hh`).

The leaf's owner, mode and access control list are its caller's to judge, by the caller-only rule:
R2 for the state directory (`docs/mechanisms/state-door.md`), the store's owner check for a managed
store (`docs/mechanisms/agent-store.md`).

## Tests

`tests/detent_local/test_directory.cc`: a link at the first (relative path), a middle and the last
component; an other-writable and a group-writable ancestor; a foreign-owned ancestor (as root); a
compliant tree, a sticky ancestor and the system temporary directory provision; a component swapped
for a link between two walks and during one (at the barrier after its parent is entered). Each case
prints its own `ok` or `FAIL` line; the mutant `refs/mutants/hunt-provision-directory-walk/walk-unchecked`
(the walk before this rule) fails every refusal case. The door tests hold the callers' side:
`tests/detent_cli/test_state_door.cc` (macOS, an ancestor whose inheritable entry grants everyone
write is refused before S is created), `tests/detent_cli/test_state_door_container.sh` (an ancestor
of another user's is refused; the caller's own with a default entry provisions) and
`tests/detent_authority/test_founding.py` `check_retargeted` (a HOME that is the caller's own link
is refused naming it, D280).
