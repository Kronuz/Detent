# quickstart-zero-config: journal

State: ready for review (revision 6, design and model at 98abcff0, jobs 261221-211453-97cdfe 261221-211455-d69fcf)
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 6 (revision 6): the r4 re-review's B9, B10 and N19-N24 folded in; the write protocol kept
  unchanged (B7, B8, N17, N18 closed). Root of B9 and B10: `S` is `0700` and its owner's, and D3's
  gate and the lookup candidate sat inside it.
- Round 5 and earlier: history in git (6b303708, 6b3c918f and before).

## Next

1. The lead confirms revision 6 (`campaign accept --confirm`; no new review round).

## Round 6: findings folded in

Class (B9, B10, swept together): "a reader outside the account never needs `S`, and an
unreachable `S` is absence, never an error". Sites: every read of `S` or `S/founded` by any
program and role, listed with file:line and the test that pins each in its split, in the design's
new "Readers of the state directory" (12 rows: the candidate at a start and at `--status`, the found
candidate's `ca.pem`, D1's rows, staging, the release 1 path, D3's gate, the `--system` generation
default, the agent's managed file, D5's producer file and state, `S/agent`, the brew service's `S`).

| Finding | Fix (design section) | Model | Test in its split |
|---|---|---|---|
| B9 | D3: under `--system`, nothing named, the generation directory defaults to `default_agent_state_dir(true)` (`0755`, `detent-agent.service:15-16`, `rc.d/detent_agent:19`; C7 makes launchd's), no gate in `S`; additive over `main.cc:302-303` and `:198` | readers: every caller's `--system` get and status equal the account's; ablation `b9` fails | C5: `detent get NAME --system --default 7` prints 7, `--status --system` gains the line; C7: system blocks as an unprivileged login user |
| B10 | D1: the candidate read wherever no main file is found, `--status` included; `S` is the caller's only when located without throwing, `lstat`ed, owned by the effective user; inside, `symlink_status(p, ec)`; anything else is absence | readers: no answer is an error, release 1's answers kept; ablation `b10` fails (HOME-less `--status`, a read in another's HOME) | C3: start and `--status` with the user `S` at `0000` and with `HOME` unset give release 1's exit and output; container: `--status --system` as a login user and as root |
| N19 | certificates `0600` (path table, File Permissions row, Security) | publish through one IO at one mode, `stage` refuses a key at `0644`; every founded file checked `0600`; ablation `certmode` fails | C3: every mode by `stat` |
| N20 | C3 gains `src/detent_authority/CMakeLists.txt`, `tests/detent_authority/CMakeLists.txt`, `.github/workflows/rpm.yml`; C4 and C5 `tests/detent_agent/CMakeLists.txt`; C7 `rpm.yml`, `bottles.yml` | text | |
| N21 | D1 row: an `S` another user owns (root's start among them) refused `EX_CONFIG` naming the owner, before any read in it | principal host: root's start writes nothing, the unit's then founds; ablation `owner` fails (root founds, the unit gets `EACCES`; readers: root's `--status` meets the private reader) | C3: container root start exits 78 naming `detent`, `S` byte-identical |
| N22 | D1 row reads `S/authority` and `S/authority.history` | host "history without its store"; `serve` creates both then syncs `S`; ablation `history` fails | C3: each name alone exits `EX_CONFIG` naming it |
| N23 | lifecycle preamble and step 2: `S` made by `provision_directory` (`directory.cc:65-133`), which creates `C` and `C/state` on macOS | `provision` step; kill, power, hosts and operator again in macOS's layout (`S` = `C/state`), invariant admits only `C` and `S` there | C3: macOS fresh `HOME` creates `C` and `C/state` alone |
| N24 | C7 caveat: the brew service's `S` ignores the shell's `XDG_STATE_HOME` | text (not founding behavior) | C7: bottle e2e with `XDG_STATE_HOME` unset |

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
| A3 | `docs/design/quickstart-zero-config.md`: "## Security", "## Readers of the state directory"; model job 261221-211453-97cdfe |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

Jobs, round 6, at 98abcff0: 261221-211453-97cdfe, the model (a probe; A3 is [artifact]);
261221-211455-d69fcf, the reviewer's B9/B10 probe rerun by its script, unchanged (same command as
261221-202950-ca0465, which passed at 6b303708; its 462907 sibling was cancelled by the new model
job). Local run of the model at 98abcff0 (nice 19, 7 min 25 s): the design 33,697 runs, 0
failures, hosts 54/54, operator states 76,762/76,762, readers 162/162; each ablation fails: lock
53,537 (ENOENT), lastsync 32,244 (served unsynced), runsync 133, readorder 3,102 (refused
`S/authority`), inplace 19,704 (partial `S/founded`), elsewhere 50,067 (EXDEV), nonempty (9 hosts,
403 states: ENOTDIR/ENOTEMPTY), cleanup (2 hosts: stray published, both layouts), inconfig
(1,328,694; 28 hosts: "founding wrote C"), history (2 hosts: founds beside the old history),
certmode (12,372: EPERM, `stage` refuses the keys), owner (2 hosts: root founds, the unit gets
EACCES; 10 reader cases: the private reader's refusal), b9 (4 reader cases: another user's `--system`
get refuses "no source"), b10 (72 reader cases: EACCES, cannot locate). Local probe run: under `S` at
`0000`, `exists(p)` throws EACCES; `symlink_status(p, ec)` gives type `none`, ec 13, no throw.

Round 5: 261221-201217-aa137e (model at 6b303708) and probe 261221-202950-ca0465 passed.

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

- Round 6: one rule reaches `S` for every program: located without throwing, `lstat`ed, owned by
  the effective user, `symlink_status(p, ec)` inside; anything else is absence. It covers B10's two
  cases, N21's root start, and a site the review did not list: root's `--status --system` on a
  founded host would read the account's candidate and meet the private reader's ownership refusal
  (`config_trust_internal.hh:154-156`) where release 1 answers from defaults.
- Round 6: a start beside an `S` another user owns is refused `EX_CONFIG` naming the owner (N21's
  fix); an `S` that cannot be located or searched keeps release 1's refusal (`main.cc:128`, 64).
  Both are refusals where release 1 refuses.
- Round 6: the reviewer's probe (`unsearchable_state.sh`) is descriptive and exits 0 on any
  result, so it is rerun unchanged: its `symlink_status(p, ec)` line (type `none`, `ec` 13, no
  throw) is the fix's primitive. Local run at 21:2x gave exactly that.
- Round 6: macOS's layout reruns kill, power, hosts and operator, not two and late: the flock's
  interleavings do not depend on where `S` lies. N20 and N24 are text, not founding behavior.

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
