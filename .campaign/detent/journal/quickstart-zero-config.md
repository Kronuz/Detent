# quickstart-zero-config: journal

State: ready for review (revision 4, design and model at 6b3c918f, job 261221-195911-c3678d)
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 4: the lead's ruling (below) folded into revision 4: D1 (one name, `C/founded`, one rename
  of `C/.founding`; the lookup's last candidate), "Founding lifecycle" (path table, steps, crash
  table, rename semantics), "System founding" (packaging facts, the subdirectory choice), D2/D3/D5
  paths, C1/C3/C5/C7 and the checks, the model rewritten.
- Rounds 2-3: the design review's B1-B6, N1-N8 and the fix check's B7, N9-N16 (history in git:
  fd398ad2 and earlier).

## Next

1. Whole-mechanism design re-review (lens `design`, at max) of revision 4.

## Lead ruling, round 4 (third round on one mechanism)

Founding publishes with a single directory rename: a staging directory of its own beside the
target, every file written there (consensus's `.new` included), renamed onto the target, which must
be absent or an empty directory; anything else refuses `EX_CONFIG` and writes nothing. No resume
row: a killed founding's staging directory is founding's own, and the next founding removes it and
starts over. The per-name guards and the resume row are deleted (B8 and N18 go with them).

## Findings folded, round 4 (review at fd398ad2)

| Finding | Class | Section of the design | Settled by |
|---|---|---|---|
| B7 consensus's `.new` in `C` | founding never touches an operator's file | D1 (one name written, `C/founded`); "Founding lifecycle" path table: every `.new` lives in `C/.founding` or `C/.founding/tls` | model hosts: the four `.new` names in `C` found cleanly, each byte-identical; operator scenario |
| B8 resume over an operator's later file | same | no resume row: a leftover `C/.founding` is emptied, `C/founded` is renamed only onto absent or empty | model operator scenario: every crash state plus an operator's file at each name of `C` and `C/founded` |
| N17 read order untested | founding lifecycle | "Founding lifecycle" step 1 (lookup made again after `S/authority`); C3's check | model `readorder` ablation fails (late scenario); C3 test |
| N18 dangling link | same | D1: presence by `lstat`; a link at `C/founded` refused | model host "founded is a link"; C3 test |
| (item 2) `--system` | system founding | "System founding": packaging facts with file:line; founding owns `C/founded` | text; C7's RPM e2e |
| (item 3) rename(2) | founding lifecycle | "Founding lifecycle", rename paragraph | macOS probe (below); C3 on Linux CI |
| (model) unsynced `C` after a killed start | founding lifecycle | step 2: the parent of `C` and `S` synced also when present | found by the model's first run (148 failures), fixed; `runsync`/`lastsync` ablations |

Class sweep (one name written): sites are every path founding touches, listed in the design's path
table; each lives in `C/.founding`, `C/founded`, or is `C`/`S` created when absent. The model's
operator scenario checks every name of `C` and `C/founded` against every crash state.

Not folded: N8 (main, pre-existing; hunt row below). Rounds 2-3 closed B1-B6, N1-N7, N9-N16; their
"Settled by" mapped to the seed and guard model, now replaced by the rename model.

## Hunt candidates

- N8 (main, pre-existing): on an RPM host a user-mode `detent get NAME` with no user
  `detent-agent.json` reads `/etc/detent/detent-agent.json` (`src/detent_cli/config.cc:99-102`),
  inherits its `managed_path` with `system=false` (`src/detent_agent/main.cc:65-68,323`), and starts a
  private agent that cannot open the service's `0600` managed file; the read fails with a startup
  error instead of pointing at `--system`. Class: system configuration fallback.

## Blocked on

Nothing. For the lead's attention, two consequences of the subdirectory choice (item 2), recorded
under Rulings: a start by mistake on an agent, relay or producer host now founds into `C/founded`
beside that role's files instead of refusing (D1, Lost); and `/etc/detent` becomes `detent` `0755`
(as in round 2), so the account can replace the root-owned samples and a hand-written main file.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/quickstart-zero-config.md`: "## First run" |
| A2 | `docs/design/quickstart-zero-config.md`: "## Changes" |
| A3 | `docs/design/quickstart-zero-config.md`: "## Security"; model job 261221-195911-c3678d |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

Jobs, round 4: 261221-195911-c3678d, the model at 6b3c918f (queued as a probe: `--for A3` is refused,
A3 being an [artifact] criterion proven in the journal).
Local run before it (nice 19, 3 min 54 s): the design 31,294 runs, 0 failures, hosts 25/25,
operator states 31,954/31,954; each ablation fails: lock 52,579 (ENOENT, mixed), lastsync 30,022
(served unsynced), runsync 93, readorder 3,290 (refused `S/authority` beside a founding), inplace
19,310 (partial `C/founded` refused), elsewhere 51,518 (EXDEV), nonempty (8 hosts, 426 states:
ENOTDIR/ENOTEMPTY instead of a refusal), cleanup (1 host: stray published).

macOS rename/flock probe (macOS 15.8.1, APFS, Python, scratch): flock on a directory descriptor
works and refuses a second (EAGAIN); rename onto an empty directory succeeds with the lock moving
with the inode; onto a non-empty one ENOTEMPTY, target unchanged. Linux not run here (docker
broken): C3's test runs it on Linux CI.

Earlier rounds: 261221-190421-f4bed3 (round 3 model), 261221-182509-903e66 (round 2 model), probe
261221-174422-69d1d2 (D3 cases, still valid at `C/founded/managed.json`). Reviewer's
261221-192358-28444c failed and was superseded by its rerun 261221-192722-604cd9 (passed).

## Result

Design only: `docs/design/quickstart-zero-config.md` revision 4 and its model
`docs/design/quickstart-zero-config-model.py`. First run: `detent-authority --daemonize`, `detent
set NAME DEFINITION`, `detent get NAME`, in user mode or as a system service. Implementation quests
C1-C7 in its Changes.

## Rulings I made

- The founding model lives at `docs/design/quickstart-zero-config-model.py`, beside the design, as
  `dense-distribution-model.py` does: outside the quest's listed file set; the lead may move it.
- Founding's target is the subdirectory `C/founded` in both modes, not `C`: under `--system` the
  rename writes `C`'s parent (`/etc`), root's, so shipping nothing cannot found; one shape in both
  modes keeps every default in one place. The lookup gains `C/founded/detent-authority.json` as its
  last candidate, read only where release 1 refuses.
- The staging directory has one fixed name, `C/.founding`, and the flock on its descriptor
  (completion's `lock_owner`, directory mode) is founding's lock; after locking, the name must still
  name the locked inode, else another start renamed it and this one starts again.
- The identity moves from `S/identity` into `C/founded/tls` (the RPM sample's layout), so one
  rename commits everything; the seed is gone (nothing resumes).
- Founded files name each other relative to the main file (release 1 resolves them so), so the
  staged bytes are final before the rename.
- A start running from `C/founded` syncs `C` first, and founding syncs `C`'s and `S`'s parents even
  when they exist: a killed start may have left either unsynced (the model's first run found it).
- On a failed write or rename founding removes `C/.founding` (no secret left behind); a kill leaves
  it for the next start to empty.
- The founded leaf lives to its CA's notAfter (D7); Homebrew's service supervises the agent; the
  agent principal is the fixed `agent`; an explicit absent `--config` stays refused; under
  `--system` founding creates neither `C` nor `S` (rounds 2-3, kept).
- Session title: this run is a subagent, not a `claude -n` session.
