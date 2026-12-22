# quickstart-zero-config: journal

State: ready for review (revision 7 at e630d0d7; model 261221-220403-13dfad, probe 261221-220404-6a6f9e, ablation probe 261221-220407-4f7c37)
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 7 (revision 7): design check r5's B11 folded in by the lead's ruling, N25 and N26 folded,
  N27 and N28 answered below. Write protocol unchanged.
- Round 6 and earlier: history in git (98abcff0, 6b303708 and before; round 6's table in this
  journal at baeae03e).

## Next

1. The design lens re-checks revision 7 (the converge ruling's design-lens APPROVE).

## Round 7: findings folded in

Class (B11, the lead's ruling): "every directory founding creates or reads as the caller's is
owned by the effective user, at the path or at its nearest existing ancestor". Sites: D1's rows
(an existing `S`: N21's row; an absent user `S`: the new ancestor row; `S` as a link or a file:
N25's row), the lifecycle preamble, its `S` row and steps 1 and 2 (`provision_directory`), and the
readers table's new row, `S`'s nearest existing ancestor (the read the r5 review found missing).
Under `--system` founding creates no `S` (an absent one is refused), so the ancestor half is user
mode's only; `S/.founding`, `S/founded` and `S/authority*` sit beneath the checked `S`.

| Finding | Fix (design section) | Model | Test in its split |
|---|---|---|---|
| B11 | D1: the invariant; a row "absent in user mode, its nearest existing ancestor another user's: refused `EX_CONFIG` naming it and its owner, before any write"; the founding row needs the caller's ancestor; lifecycle `S` row, steps 1-2; readers row | `table` applies the ancestor rule (`stat`-like: the nearest existing entry); principal gains root's user-mode start under the account's `HOME` and no `S` (Linux; macOS without and with `C`), then the account's; readers' authority start checked against `found()` for owner and root, fresh and founded, `--system` and both user layouts (12 cases); ablation `ancestor` fails | C3 `test_founding_root`, as root in `rpm.yml`'s rockylinux 8 container job: `HOME`, and separately `XDG_STATE_HOME`, naming a login user's directory, no `S`: exit 78 naming it and the user, entry for entry as before, then that user's start founds |
| N25 | D1 row: `S` a link or a file (`lstat`) refused `EX_CONFIG` naming `S`, never followed | hosts "S is a link", "S is a file", both layouts | C3: each exits `EX_CONFIG` naming `S`, nothing written |
| N26 | option (a): System founding says root's `--status --system` on a founded host prints `not reachable` while serving; C6's and C7's pages give `sudo -u detent detent-authority --status --system` | text | C6/C7 page blocks |
| N27 | readers' authority start now cross-checked against the lifecycle's `found()` for the callers the model's filesystem expresses (owner, root); the rest stays an oracle, said in the docstring; C3 and C5's tests carry the proof for "other" | `lifecycle_starts` | |
| N28 | text: macOS's `S` is `C/state` only without `XDG_STATE_HOME` (D1, First run) | | |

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
| A3 | `docs/design/quickstart-zero-config.md`: "## Security", "## Readers of the state directory"; model job 261221-220403-13dfad |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

Jobs, round 7, at e630d0d7: 261221-220403-13dfad, the model (a probe; A3 is [artifact]);
261221-220404-6a6f9e, the reviewer's B11 probe (`root_user_mode.py`), the same command as
261221-214746-1a9645, unchanged: it is not written to fail on the fix (it fails only when root's
start runs and leaves a root-owned `S` under the account's directory); 261221-220407-4f7c37, the
reviewer's `ablation_reasons.py` rerun (descriptive, lists no `ancestor`). Local runs at
e630d0d7 (nice 19): `--ablate none` 33,697 runs, 0 failures, hosts 64/64, operator states
76,762/76,762, readers 174/174; `ancestor` fails: 3 host lines (root's user-mode start runs, the
account's next is "refused S owned by root") and 2 reader lines ("lifecycle run, design refused
HOME owned by account", Linux and macOS); `owner` still fails (2 hosts, 12 reader lines). The B11
probe locally: `PROBE pass`, root "refused HOME owned by account" in both layouts, the account's
start then runs, the oracle agrees.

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

Design only: `docs/design/quickstart-zero-config.md` revision 7 and its model
`docs/design/quickstart-zero-config-model.py`. First run: `detent-authority --daemonize`, `detent
set NAME DEFINITION`, `detent get NAME`, in user mode or as a system service. Implementation quests
C1-C7 in its Changes.

## Rulings I made

- Round 7: the ancestor is `stat`ed (links followed), `S` itself `lstat`ed: `provision_directory`
  follows existing components and opens the final one and every one it creates `O_NOFOLLOW`
  (`directory.cc:86-90`), so FreeBSD's `/home` link keeps working. Considered and not adopted: also
  requiring no group or other write on the ancestor (closes a `/tmp` planted-link race for root's
  `XDG_STATE_HOME` under `/tmp`, but refuses a group-writable `HOME`; the race gives the planter no
  read of root's `0700` files). The lead may tighten it.
- Round 7: a user `S` under another user's directory (`/tmp` among them) is refused until the caller
  creates `S`; the message names the ancestor. A refusal where release 1 refuses (64 becomes 78).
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
