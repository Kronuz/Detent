# quickstart-zero-config: journal

State: ready for review (revision 9 at b7e484a6; model job 261221-235715-a7913e)
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 9 (revision 9): B12 per the lead's ruling (the door owns provisioning).
- Round 8 and earlier: history in git (4745921e, e630d0d7 and before).

## Next

1. One design-lens check of the diff from a0aaa5b6, after model job 261221-235715-a7913e.

## Round 9: B12 folded in

Class (invariant): `S` is used only as the caller's own, at every creator, through one door call.
Sites: founding (C3b), D4's store `S/agent` (C5), D5's state `S/producer/<cluster>` (C4).

| Site | Design | Model | Test in its split |
|---|---|---|---|
| The door's provisioning call | R2 paragraph, D1 absent-`S` paragraph, lifecycle `S` row and step 2, Readers and creators (new provisioning row), C3a | `door()`, used by `found()` and `create_beneath()`; `owner`, `descriptor` fail at all three sites | C3a: the call beside the four bad `S`s as a second login user |
| Founding | Readers and creators (founding row) | `planted` (unchanged) | C3b's planted-`S` check (unchanged) |
| D4 | D4, Readers and creators (D4 row), C5 row and checks | `stores` D4 cases; `storepath` fails (hosts 96/102) | C5: planted-`S` check, swapped name of an existing store, root creates nothing |
| D5 | D5, Readers and creators (D5 creation row), C4 row and checks | `stores` D5 cases; `statepath` fails (hosts 96/102) | C4: planted-`S` check, root creates nothing |
| Census | R2 paragraph, provisioning row, C5 | (static) | C5: `tests/detent_agent/test_state_census.py`, no exceptions; fails with `main.cc:67-68` as release 1 |

Review items: B12 (above); N29 (`root` ablation now removes R1 alone: readers 168/174, all six
lifecycle-start lines, no R2 removal in the oracle; hosts 95/102 include D4's and D5's root
creations); N30 (model docstring: links not resolved, residual named); N31 (`rpm.yml` in C4's and
C5's sets; C5's `rpm.yml` job after C3b's or rebased onto it); N32 ("each such read", the start
the exception); N33 (Security residual: an older `S` put back); N34 not taken (owner's call, optional).

For the lead (outside my file set), still open from round 8: the hunt row for
`provision_directory`'s unchecked walk (`directory.cc:86-90`, reached through
`--initialize-managed` at `managed_host.cc:235-237`; D4 now removes that path for the default user
store); the quest contract wording "additive on hosts release 1 can have".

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
| A3 | `docs/design/quickstart-zero-config.md`: "## Security", "## Readers and creators of the state directory"; model job 261221-235715-a7913e (revision 9) |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

Round 9 job: 261221-235715-a7913e, the model at b7e484a6 (a probe; A3 is [artifact]). Local runs
(nice 19, scratch `.scratch/detent/quickstart-zero-config/`): `none` 33,697 runs, 0 failures,
hosts 102/102, operator states 76,762/76,762, readers 174/174; `storepath` and `statepath` hosts
96/102 (store or state written inside another user's `S`); `root` hosts 95/102, readers 168/174;
`owner`, `descriptor` hosts 89/102. Other ablations not rerun locally: the job runs all 19.

Earlier rounds: round 8 261221-232302-08e7af, 261221-232315-9cc05c; round 7 261221-220403-13dfad;
round 6 261221-211453-97cdfe, 261221-211455-d69fcf; round 5 261221-201217-aa137e,
261221-202950-ca0465; rounds 2-4 261221-182509-903e66, 261221-190421-f4bed3, 261221-195911-c3678d;
probe 261221-174422-69d1d2. macOS rename/flock probe (APFS): flock on a directory descriptor
refuses a second; rename onto an empty directory moves the lock with the inode; onto a non-empty
one `ENOTEMPTY`. Linux: C3b's test.

## Result

Design only: `docs/design/quickstart-zero-config.md` revision 8 and its model
`docs/design/quickstart-zero-config-model.py`. First run: `detent-authority --daemonize`, `detent
set NAME DEFINITION`, `detent get NAME`, in user mode or as a system service. Implementation quests
C1, C2, C3a, C3b, C4-C7 in its Changes.

## Rulings I made

- Round 9: the census lands in C5, not C3a: `main.cc:67-68` is the one caller outside the door
  today and C5 routes it through, so the census holds with no exceptions from its first commit and
  binds C3b and C4 when they land after.
- Round 9: the door hands its checked descriptor out, so `ProvisionedDirectory` gains a
  `descriptor()` accessor; `include/detent_local/directory.hh` joins C3a's set.
- Round 9: D4 keeps release 1's store identity check and extends it to an existing store, so a
  name swapped after the door's check is refused; a named `--generation-dir` and the `--system`
  store (not beneath `S`) keep release 1's provisioning.
- Round 9: two ablations (`storepath`, `statepath`), one per site, so each is shown load-bearing.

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
