# quickstart-zero-config: journal

State: ready for review (revision 8 at 4745921e; model 261221-232302-08e7af, docs 261221-232315-9cc05c)
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 8 (revision 8): D243 from the architecture review (main's cd66f8f0, sections 3 and 4).
  Write protocol unchanged.
- Round 7 and earlier: history in git (e630d0d7, fece7fc9 and before).

## Next

1. One design-lens check of the diff from e630d0d7, after the model job at this head is done
   (review section 4, item 4).

## Round 8: D243 folded in

Invariant (the review's name, reused): "whoever founds owns the place: every directory founding
writes is the effective user's own, as a fact about the directory it writes, for every caller the
program admits". Deleted: ruling 5 (ancestor-owner rule) and its sites: D1's invariant paragraph,
the ancestor row, the founding row's ancestor clause, the `/tmp` sentence, the lifecycle preamble,
`S` row and steps 1-2, the readers' ancestor row and header, the model's `at` inference and
`ancestor` ablation, the model sentences, C3's `test_founding_root`. Root's two rows became one R1
row; rows 69-70 became one R2 row ("does not open as the caller's own").

| Rule | Sites (design) | Model | Test in its split |
|---|---|---|---|
| R1: no start founds as root; nothing creates the default `S` implicitly as root | D1 (R1 paragraph, root row), lifecycle step 1, System founding (plain `sudo`), Readers (start row, D5 row, `S/agent` row), D4, D5, Security ("Who founds"), Quick-start block 2, Q1 | `table` refuses `euid == root` first; principal: root's `--system` start beside the account's `S` and beside a root-owned `S`, root's user-mode start (both layouts, macOS with and without `C`); `design_read` root answers "refused root"; ablation `root` fails (hosts 65/70, readers 163/174) | C3a: as root in the container, `HOME`/`XDG_STATE_HOME` a login user's with no `S`, `--system` beside the account's and a root-owned `S`; C5: root `detent get NAME --managed M` creates nothing, `managed store is missing`; C4: root `detent set` with `DETENT_PRODUCER_CONFIG` creates nothing |
| R2: `S` used only when it opens as the caller's own (`O_NOFOLLOW \| O_DIRECTORY`, `fstat`: owner = euid, no group/other write); founding re-checks `provision_directory`'s descriptor before its first write, writes relative to it | D1 (R2 paragraph, R2 row), lifecycle preamble, `S` row, steps 2-3, Readers (header, door row, provision row), D3, D4, D5, `--status` | `table` door; `found` checks the descriptor after `provision`; new scenario `planted` (mallory creates `S` dir or link between the unlocked reads and `provision_directory`; macOS: `C` instead, residual run with `S` the caller's own); ablations `owner` (door removed) and `descriptor` (door kept, provision's descriptor unchecked) fail (hosts 67/70 each) | C3a: second login user, `S` another's `0777`, the caller's `0770`, a link, a file; the census; C3b: `XDG_STATE_HOME` in a `1777` directory, a start held between steps 1 and 2 while another user creates `S` |

C3 split (review section 4): C3a `state-door` (S, high risk, security lens) after
rc5-operator-values; C3b `authority-founding` (L, high risk) after C1 and C3a; C5 after C3a, beside
C3b. Changes' order line and table updated.

For the lead (outside my file set):

1. Hunt row for main (review section 4), for `.campaign/detent/hunt.md`: `provision_directory`
   enters an existing component with no owner check and follows a link at any component but the
   last (`src/detent_local/directory.cc:86-90`); release 1 reaches it through
   `--initialize-managed` (`src/detent_agent/managed_host.cc:235-237`). Class: unchecked walk.
2. Quest file contract line (review section 4, item 3): "every change is an addition" should read
   "additive on hosts release 1 can have".
3. Two failed jobs in no journal before this round: 261221-221105-e6eea9 (round 6's
   `ancestor_race.py`, fails at revision 7: the finding D243 ends; revision 8 deletes the rule it
   probes) and 261221-224512-31588b (the architect's probe defect, rerun as 261221-224553-6e0a10).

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
| A3 | `docs/design/quickstart-zero-config.md`: "## Security", "## Readers of the state directory"; model job 261221-232302-08e7af (revision 8) |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

Jobs, round 8: 261221-232302-08e7af, the model at revision 8 (a probe; A3 is [artifact]); 261221-232315-9cc05c, the docs
check. Local runs (nice 19, before the job): `--ablate none` 33,697 runs, 0 failures, hosts 70/70,
operator states 76,762/76,762, readers 174/174; `root` fails (hosts 65/70, readers 163/174: root's
`--system` start beside a root-owned `S` runs, root's user-mode start founds); `owner` fails (hosts
67/70: planted `S` founds, writes beneath it); `descriptor` fails (hosts 67/70: writes
`S/.founding` inside the planted `S`, planted link `ENOENT`). The architect's diff
(`.scratch/detent/quickstart-zero-config-architecture/principal_by_construction.py`) is folded in;
its Part 2 patches revision 7's text and no longer applies to this model.

Round 7, at e630d0d7: 261221-220403-13dfad (model), 261221-220404-6a6f9e, 261221-220407-4f7c37.
Round 6: 261221-211453-97cdfe (model at 98abcff0) and probe 261221-211455-d69fcf.
Round 5: 261221-201217-aa137e (model at 6b303708) and probe 261221-202950-ca0465 passed.

macOS rename/flock probe (macOS 15.8.1, APFS, Python, scratch): flock on a directory descriptor
works and refuses a second (EAGAIN); rename onto an empty directory succeeds with the lock moving
with the inode; onto a non-empty one ENOTEMPTY, target unchanged. Linux not run here (docker
broken): C3's test runs it on Linux CI.

Earlier rounds: 261221-195911-c3678d (round 4 model), 261221-190421-f4bed3 (round 3 model),
261221-182509-903e66 (round 2 model), probe 261221-174422-69d1d2 (D3 cases: release 1 behavior, independent of the default's path). Reviewer's
261221-192358-28444c failed and was superseded by its rerun 261221-192722-604cd9 (passed).

## Result

Design only: `docs/design/quickstart-zero-config.md` revision 8 and its model
`docs/design/quickstart-zero-config-model.py`. First run: `detent-authority --daemonize`, `detent
set NAME DEFINITION`, `detent get NAME`, in user mode or as a system service. Implementation quests
C1, C2, C3a, C3b, C4-C7 in its Changes.

## Rulings I made

- Round 8: R2 has two sites, the door and founding's check of `provision_directory`'s
  descriptor; the model ablates each (`owner`, `descriptor`), so the second is shown load-bearing
  on its own. The planted scenario also plants a link at `S` (refused naming `S`, not `ENOENT`).
- Round 8: R1 refuses root at every `S` row of a start, a root-owned `S/founded` included; root's
  `--status` follows R2 (release 1's answer unless `S` opens as root's own). D4 initializes nothing
  implicitly as root in either mode; `--initialize-managed` stays root's way.
- Round 8: the model has no directory mode bits; R2's "no group or other write" is pinned by C3a's
  `0770`/`0777` container tests, said in the model paragraph and docstring (adversaries listed).
- Round 8: the review's owner question is Q1 in "Owner answers", D243's option 1 recommended.
- Round 8: C3's split is labeled C3a (`state-door`) and C3b (`authority-founding`), so the other
  rows keep their numbers; R1's remedy line goes in `src/detent_authority/main.cc` (C3a's set).
- Round 7 (N25): `S` as a link or a file is refused `EX_CONFIG` naming `S`, not followed, as
  `S/founded`'s link is; reads treat it as absence (release 1's answer). Not the link-following
  option: one rule for both names.
- Round 7: a main file found or named decides before any `S` row (D1 rows 1-2); the model's
  `table` now returns "hand" before an `S` refusal, as the design's table always said.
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
