# The agent's default source and store

With nothing named, the agent and `detent get` find their source in the state directory `S`, only
through its door (`docs/mechanisms/state-door.md`), and a start creates its store only relative to
the door's descriptor (design `docs/design/quickstart-zero-config.md`, C5; D3, D4, B9; R1, R2).

## The source

`process::load` (`src/detent_agent/main.cc`) decides, for `detent-agent`, `detent-agent --status`
and `detent get` alike:

| Named | Managed file | Generation directory |
|---|---|---|
| `--managed M` (or its variable or `managed_path`) | `M` | the agent's own store |
| `--generation-dir P` (or its variable or `generation_dir`) | as named, or none | `P` |
| neither, `S` opens as the caller's own and holds `founded/managed.json` (D3) | `S/founded/managed.json` | the agent's own store |
| neither, `--system` (B9) | `S/founded/managed.json` when the system `S` (`/var/lib/detent`) opens as the caller's own and holds it, else none | the system agent's store |
| neither, otherwise | none: release 1's "no source configured" | none |

The agent's own store, `locate_agent_store` (`src/detent_cli/config.cc`, its one spelling), is
`S/agent` in user mode and `/var/lib/detent-agent` (`/var/db/detent-agent` off Linux) under `--system`. D3 reads `S` with `read_state_dir`: an `S` that cannot be located or
opened, or opens as another's, a link or group- or other-writable, gives no managed default, never
an error. `founded` is opened `O_NOFOLLOW | O_DIRECTORY` relative to `S`'s descriptor and any entry
named `managed.json` in it is present; the private-file reader then refuses a bad one by name.

## The store

`run_managed` (`src/detent_agent/managed_host.cc`) opens the store on the configuration worker,
after the managed file is loaded and under the process lock:

| Store directory | Caller | `--initialize-managed` | Opens as |
|---|---|---|---|
| holds any entry | any | no | release 1: served when it holds `owner.lock`, else `managed store is missing`; `S` is not checked (ruling A2) |
| absent or empty | not root | either | created or initialized: FreshEmpty |
| absent or empty | root | no | release 1's answer, nothing created (R1): `open journal directory: No such file or directory`, or `managed store is missing` |
| any | any | yes | FreshEmpty, release 1's refusal of a non-empty one |

A store that is created or initialized is provisioned by its kind:

| Store | Provisioning |
|---|---|
| the default user store `S/agent` | `provision_state_dir` (R1, then R2 on its descriptor), then `agent` created `0700` (`mkdirat`) or opened (`openat`, `O_NOFOLLOW \| O_DIRECTORY`) relative to it |
| a named directory, the system store | release 1's `provision_directory` by path, `0700` (`0755` under `--system`) |

`provision_directory` walks the path one component at a time relative to the descriptor it holds and
refuses, naming it, an ancestor another user owns or that group or others may write in and a link
another user owns, following the caller's own links and the system's aliases (OpenSSH's StrictModes),
so `--initialize-managed` never creates a store where another user could redirect it
(`docs/mechanisms/directory-provisioning.md`).

Either way the descriptor is held while the store opens its directory by name, and the store's
`(st_dev, st_ino)` must equal it, else `managed store differs from provisioned root`. A name swapped
after the door's check therefore redirects nothing.

## Tests

`tests/detent_agent/test_agent_default_source.sh` runs each row as one user, with
`test_agent_default_source`, detent-agent's test-only twin, as `detent`'s sibling: it holds at
`door` (before provisioning), `store` (after it, before the store opens) or `opened` while the test
plants an `S` or swaps `S/agent`. Its mutants (`tests/detent_agent/mutants/`) drop one check each.
`test_agent_default_source_container.sh` runs root's rows and another user's planted `S` in
rpm.yml's rockylinux 8 container. `tests/detent_agent/test_state_census.py` reads the objects built
from `src/`: none but `config.cc`'s references `default_state_dir` or `default_agent_state_dir`, or
holds `XDG_STATE_HOME` or the system agent store's path (`var/lib/detent-agent`,
`var/db/detent-agent`), so the store's location has one spelling (D248). Each failure names the
source file and the object; its mutants restore release 1's interim call
(`census-release1`) and spell the system path in `main.cc` (`census-system-path-spelled`).
