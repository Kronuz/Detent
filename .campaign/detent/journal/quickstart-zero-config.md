# quickstart-zero-config: journal

State: ready for review (revision 5, design and model at 6b303708, job 261221-201217-aa137e)
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 5: the lead's ruling (below) folded into revision 5: D1 (one name, `S/founded`, one rename
  of `S/.founding`; never writes `C`; lookup's last candidate `S/founded/detent-authority.json`), D2
  rewritten (the founded main file is a configuration file that lives in `S`), D3/D5 defaults in
  `S/founded`, "Founding lifecycle" (path table, steps, crash table, systemd mounts), "System
  founding" (`C` unchanged; D240 check; File Permissions rows C7 changes; security), C1/C3/C5/C6/C7
  and their checks, Contracts, Security, Quick-start; the model.
- Round 4 and earlier: history in git (6b3c918f, fd398ad2 and before).

## Next

1. Whole-mechanism design re-review (lens `design`, at max) of revision 5.

## Lead ruling, round 5

Founding stages `S/.founding` and renames it onto `S/founded` (`S` the role's state directory, the
unit's `StateDirectory`); it never writes `C`, which keeps the package's owner and modes. Lookup's
last candidate, D3's managed file and the producer credential move to `S/founded`. D2's "Lost:
running from the state directory alone" rewritten. Revision 4's consequence 1 accepted.

| Item of the ruling | Section of the design | Settled by |
|---|---|---|
| founding in `S`, one rename | D1; "Founding lifecycle" path table and steps | model: every scenario of rounds 2-4 passes in `S` |
| never writes `C` | D1; lifecycle preamble; Security | model invariant: any op under `C` (even creating `C`) is a violation; `C` and the root read-only to the account in system mode; C3/C7 checks (`C` byte-identical, read-only `C` founds) |
| lookup, D3, D5 in `S/founded` | D1, D3 (the authority's `S` under `--system`, the agent unit reads it as `detent`), D5 | text; C3, C5 checks |
| D2 rewritten | D2 | text |
| D240 still holds | "System founding": edit in place as the account, or copy the main file into `C` (`0640 root:detent`, names made absolute) | text; C3 check (a copy in `C` wins) |
| systemd | lifecycle rename paragraph; system founding table (no `ReadWritePaths`) | C7 check: unit with `ProtectSystem=strict`, no `ReadWritePaths` |
| File Permissions rows | "System founding", File Permissions paragraph; C7 file set gains `configuration.md` | text |
| splits | Changes C1, C3, C5, C6, C7 and checks | text |
| ablation writing `C` | model `inconfig` (revision 4's shape) | fails: `EACCES` on every system host, "founding wrote C" in user mode |

## Hunt candidates

- N8 (main, pre-existing): on an RPM host a user-mode `detent get NAME` with no user
  `detent-agent.json` reads `/etc/detent/detent-agent.json` (`src/detent_cli/config.cc:99-102`),
  inherits its `managed_path` with `system=false` (`src/detent_agent/main.cc:65-68,323`), and starts a
  private agent that cannot open the service's `0600` managed file; the read fails with a startup
  error instead of pointing at `--system`. Class: system configuration fallback.

## Blocked on

Nothing. Consequence accepted by the lead: a start by mistake on another role's host founds beside
it in `S`; `rm -r S/founded S/authority S/authority.history` undoes it (D1).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/quickstart-zero-config.md`: "## First run" |
| A2 | `docs/design/quickstart-zero-config.md`: "## Changes" |
| A3 | `docs/design/quickstart-zero-config.md`: "## Security"; model job 261221-201217-aa137e |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

Jobs, round 5: 261221-201217-aa137e, the model at 6b303708 (a probe: `--for A3` is refused, A3
being an [artifact] criterion). Local run before it (nice 19): the design 28,864 runs, 0 failures,
hosts 27/27, operator states 38,266/38,266; each ablation fails: lock 51,098 (ENOENT), lastsync
27,463 (served unsynced), runsync 83, readorder 2,970 (refused `S/authority`), inplace 18,576
(partial `S/founded` refused), elsewhere 46,718 (EXDEV, staging in the runtime directory), nonempty
(8 hosts, 402 states: ENOTDIR/ENOTEMPTY instead of a refusal), cleanup (1 host: stray published),
inconfig (26 hosts: EACCES under `--system`, "founding wrote C" in user mode).

macOS rename/flock probe (macOS 15.8.1, APFS, Python, scratch): flock on a directory descriptor
works and refuses a second (EAGAIN); rename onto an empty directory succeeds with the lock moving
with the inode; onto a non-empty one ENOTEMPTY, target unchanged. Linux not run here (docker
broken): C3's test runs it on Linux CI.

Earlier rounds: 261221-195911-c3678d (round 4 model), 261221-190421-f4bed3 (round 3 model),
261221-182509-903e66 (round 2 model), probe 261221-174422-69d1d2 (D3 cases: release 1 behavior, independent of the default's path). Reviewer's
261221-192358-28444c failed and was superseded by its rerun 261221-192722-604cd9 (passed).

## Result

Design only: `docs/design/quickstart-zero-config.md` revision 5 and its model
`docs/design/quickstart-zero-config-model.py`. First run: `detent-authority --daemonize`, `detent
set NAME DEFINITION`, `detent get NAME`, in user mode or as a system service. Implementation quests
C1-C7 in its Changes.

## Rulings I made

- The founding model lives at `docs/design/quickstart-zero-config-model.py`, beside the design, as
  `dense-distribution-model.py` does: outside the quest's listed file set; the lead may move it.
- Founding's target is `S/founded` in both modes (lead ruling, round 5); not `S` itself: the rename
  would write `S`'s parent (`/var/lib`, root's), and `S` holds the store. Under `--system` an absent
  `C` no longer refuses (founding needs nothing there); an absent `S` does.
- On macOS user mode `S` is `C/state` (release 1, `config.cc:59-60`): creating it adds that one
  directory to `C`; the design says so rather than claiming macOS user mode touches nothing in `C`.
- D3's system default reads the authority's `S` (`/var/lib/detent/founded/managed.json`), not the
  agent's `/var/lib/detent-agent`: the agent unit runs as `detent` and `ProtectSystem=strict` leaves
  it readable.
- File Permissions' row changes go to C7 (`configuration.md` joins its file set); C6 edits that file
  after C7.
- The model's `elsewhere` ablation now stages in the runtime directory (another mount); `inconfig`
  is revision 4's whole shape.
- The staging directory has one fixed name, `S/.founding`, and the flock on its descriptor
  (completion's `lock_owner`, directory mode) is founding's lock; after locking, the name must still
  name the locked inode, else another start renamed it and this one starts again.
- The identity moves from `S/identity` into `S/founded/tls` (the RPM sample's layout), so one
  rename commits everything; the seed is gone (nothing resumes).
- Founded files name each other relative to the main file (release 1 resolves them so), so the
  staged bytes are final before the rename.
- A start running from `S/founded` syncs `S` first, and founding syncs `S`'s parent even when it
  exists: a killed start may have left it unsynced (the model's first run found it).
- On a failed write or rename founding removes `S/.founding` (no secret left behind); a kill leaves
  it for the next start to empty.
- The founded leaf lives to its CA's notAfter (D7); Homebrew's service supervises the agent; the
  agent principal is the fixed `agent`; an explicit absent `--config` stays refused; under
  `--system` founding creates no directory of the package's (rounds 2-3, kept).
- Session title: this run is a subagent, not a `claude -n` session.
