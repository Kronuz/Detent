# agent-default-source review: correctness

Commit: 1eeb7578
Verdict: APPROVE
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

The code is 714dc224's: 1eeb7578 changes only `tests/detent_agent/test_agent_default_source_container.sh`
(not run by ctest) and `tests/docs/rule_exceptions.txt`. Jobs at cc0b03f8 (714dc224's code), read
whole:

- Suite 261222-231601-3a1681 (264 of 264), release goldens 261222-231551-0d6aa1, test
  261222-231457-26767b, census 261222-231521-67246e.
- Fails-without, each killed: d4-store-by-path 261222-231502-beaff9, d4-identity-unchecked
  261222-231507-3fb684, d3-reads-foreign-state 261222-231512-b66811, a2-door-for-existing
  261222-231516-f469f8, census-system-path-spelled 261222-231530-e743f6, state-door provision_root
  261222-231535-cdc4fd. census-release1 261222-231526-69668c fails for the right reason: `FAIL
  src/detent_agent/main.cc` in both detent-agent's and detent-reader's objects, `default_agent_state_dir`.
- Door census 261222-231556-43acbc: differs from main's only by managed_host.cc's hold getenv, which
  operator-input-freeze.md lists.

## What I checked myself

Scripts are under `.scratch/detent/review-agent-default-source-correctness/`.

- Risk 1, D4 through the door: `DefaultStore` (managed_host.cc:254-297) makes S/agent with
  `mkdirat`/`openat(O_NOFOLLOW)` relative to `provision_state_dir`'s descriptor. The store then
  reopens S/agent by path (`make_disk_store`, managed_host.cc:350) and compares identities afterwards
  (:353-355). AgentStore's own startup check runs first (agent_store.cc:250-252: owner is the euid, no
  group or other write), so a swapped-in directory must be the caller's own. Probe
  261223-001939-376737 (store_race.sh P1, swap held at `store`): the start is refused with `managed
  store differs from provisioned root`, but `owner.lock` and `change` were written in the swapped-in
  directory (N2). I traced the planted and linked S/agent shapes: a link fails `ELOOP` in
  `uninitialized` and opens as release 1 does (A2), and a planted link after the decision fails
  `open managed store`.
- Risk 2, D248: `git grep` over src/ and packaging/ finds `var/lib/detent-agent` and
  `var/db/detent-agent` only at config.cc:190,192. `locate_agent_store(host, true)` has no user branch.
  `founded_managed(host, true)` reads only the system S. `agent_store` never returns empty under
  `--system`, so no --system run falls back to a user path. The census literal check holds this
  (e743f6).
- Risk 3, create versus open: probe 261222-232445-74fa8d. Two starts on one absent S, held together
  at `door` and at `store` and then released: in each, exactly one serves and the other exits (`create
  journal file: File exists`, `fresh storage directory contains existing entries`), and a later start
  serves the store. A start held past the decision while another initializes and serves exits with
  `fresh storage directory contains existing entries`, the serving one keeps serving, and a later
  start serves. The probe prints exit 127 because it waits from a subshell; the stderr lines are the
  evidence. A2's refused half is pinned by value (exit, the exact stderr, S entry for entry). Its served
  half is pinned only by reaching `opened` (N5).
- Risk 4, census: probe 261222-232447-52bf63 runs synthetic objects in the census's layout. The control
  (`XDG_STATE_HOME`) fails. The census passes `/.local/state/detent/agent`, `Library/Application
  Support/Detent/state` and a `locate_state_dir` call in main.cc (N1).
- Risk 5, A4: the freeze doc rows, inputs.txt and config-effective.txt add 16 lines, none changed. The
  `none:*` "no source" lines and detent-get.txt are unchanged. rpm.yml's job downloads the build job's
  `rpm-x86_64` artifact and builds nothing, as its comment says. N6 lists the exits without rows.
- The lead's 1eeb7578:
  1. `HOME=/home/alice` on the held start hides nothing. `XDG_STATE_HOME` still decides S (config.cc:75).
     The refusal at 714dc224 (RPM run 51253763005: `cannot locate user config directory: HOME is
     unset`) is release 1's `user_config_dir` (config.cc:46), and that start never reached the hold.
  2. With the four rule_exceptions lines, `check_docs.py` exits 0 at c310ffe4 (1eeb7578 plus a
     journal line). Without them it exited 1 at 714dc224 (Docs run 51253486488). Each line is a store's
     or S's own mode, not a main, secrets or key file's (N8).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | gap | this branch | The census pins named symbols and literals, not "no object but config.cc's locates S" as its docstring says. It passes a user-S spelling (`.local/state`, macOS `Application Support/Detent/state`) and a new `locate_state_dir` caller outside config.cc. founding.cc:349 already calls `locate_state_dir`. | 261222-232447-52bf63 | Narrow the docstring to what it checks, or add the two HOME spellings to `LITERALS` | state census coverage | |
| N2 | no | defect | this branch | agent-store.md says "A name swapped after the door's check therefore redirects nothing". The store writes `owner.lock` and `change` into the swapped-in directory before the identity check refuses. Only a directory the caller owns passes agent_store.cc:250-252. | 261223-001939-376737; managed_host.cc:350-355 | Reword the sentence (refused after the store opened the name), or open the store from DefaultStore's descriptor (disk_store.cc is in the set): owner's call | D4 store opened by name | |
| N3 | no | nit | main | DefaultStore copies DirectoryProvisioning's per-component step (directory.cc:84-100), which is a second shape of one mechanism. The copy includes `fchmodat(..., AT_SYMLINK_NOFOLLOW)`, which glibc before 2.32 (rocky 8's 2.28) refuses with ENOTSUP under a umask that clears the owner's bits. Not probed. | managed_host.cc:270-274; directory.cc:91-95 | One `provision_at(parent, name, mode)` in directory.cc; hunt row for the glibc case | one provisioning shape | |
| N4 | no | nit | this branch | Two gates for a founded file: D3's `founded_managed` (main.cc:122-133: descriptor, any entry, root admitted) and D1's `founded_main` (config.cc:199-209: path `symlink_status`, regular file, never root). | file:line | One door helper in config.cc for both names | one founded-file gate | |
| N5 | no | nit | this branch | A2's served half checks only that `opened` is reached, not exit, stderr or the store's entries. census-release1 restores a system-only call rather than release 1's two-mode line; the symbol and the detection are the same. | test_agent_default_source.sh A2 loop; census-release1.patch | Snapshot the served store before and after | A2 by value | |
| N6 | no | gap | this branch | The freeze doc's D4 row names two exits. DefaultStore's step errors (`create`, `open`, `set ... permissions`, `provision`, `inspect managed store`) have no row. The agent exits 1 on the door's `config_error`, where the authority and relay exit 78 (authority main.cc:532-534), and the design names no exit for D4. | managed_host.cc:251-253,265-283; operator-input-freeze.md D4 row | List them, or "or the failing step's system error"; the exit code is the owner's call | A4 exits by value | |
| N7 | no | nit | this branch | The container's planted-S hold is a script that runs before the agent starts, not a hold inside the agent between the door's read and its provisioning. The in-agent window is covered only by the local twin, as the same user. | test_agent_default_source_container.sh:76-84 | Name it so in the script's comment | | |
| N8 | no | nit | this branch | 1eeb7578 adds exceptions so that agent-store.md and operator-input-freeze.md can spell store modes. The sibling mechanism docs (state-door.md, authority-founding.md) spell no mode. | tests/docs/rule_exceptions.txt:21-24 | Keep the exceptions, or cite the File Permissions table and drop them | | |

## Not run

- The container script at 1eeb7578: this is RPM CI's run at 1eeb7578, in progress when I wrote this (A5).
- The glibc 2.28 `fchmodat` case (N3) under an owner-clearing umask in rocky 8.
- A two-user parent that is writable and non-sticky, where another user renames S after the door.
  P1 shows the single-user mechanism, and agent_store.cc:250-252 bounds what another user can swap in.
- The session title: this run is a subagent, not its own session.
