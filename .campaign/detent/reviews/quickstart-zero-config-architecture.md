# quickstart-zero-config review: architecture

Commit: Detent:fece7fc9ef5ab95eec197cd365493df5d892f232 (the design's revision 7 is Detent:e630d0d7)
Verdict: Option (b). Delete ruling 5's ancestor-owner rule and take root out of founding's domain: no start founds as root, nothing creates the default `S` implicitly as root, and `S` is used only when its descriptor is the caller's own, which is completion's existing check. Land that as revision 8 of the design, and split C3 into `state-door` and `authority-founding`.
Date: 2026-12-21

The loop is one class with one cause. The design admits a caller the kernel does not stop (root),
in a place picked from that caller's environment, and then proves ownership by inspecting names.
Three rulings added an inspection, and each reopened in the next round; two moved founding to a
place it owns, and its writes never reopened. Revision 7 is not closed: round 6's probe fails at its
head (job 261221-221105-e6eea9), and D4 and D5 reach the same class from two more programs. With
root out, the kernel is the rule and the ancestor rule has nothing left to do: the design's own
model holds with that change at revision 7's counts (job 261221-224612-c955c2). No recorded
decision changes; section 3 asks the owner one confirmation.

Read: the quest file and its ruling; PLAN D43, D209 and D236-D242; the journal at each revision; the
five committed design rounds (Detent:87624b06, Detent:203bad89, Detent:a05d866f, Detent:0a516138,
Detent:882abe20) and round 6's two probes, which have no review file; revision 7 and its model,
whole; the code they cite; completion at Detent's pin (completion:c4d6fab); Xapiand's founding
(Xapiand:f8d77a671, `docs/design/cluster-membership.md` M1-M4, `src/main.cc`, `src/opts.cc`).

Probes, kept in `.scratch/detent/quickstart-zero-config-architecture/`, all at Detent:fece7fc9:

| Job | What | Result |
|---|---|---|
| 261221-224612-c955c2 | `principal_by_construction.py`: revision 7's model with option (b)'s diff (23 lines out, 14 in, printed in the log), every scenario and ablation, and round 6's cases on both models | pass, 796 s |
| 261221-224553-6e0a10 | the same script with `--skip-suite` (the cases only) | pass |
| 261221-225958-3517bb | `root_ablation_lines.py`: every line the changed model prints with root admitted | pass: 23 lines |
| 261221-224512-31588b | the first script's first version | failed on the probe's own defect: its check read `S` after the layout had changed to macOS's, and it counted only unsynced operations. Fixed in the script; 6e0a10 is the rerun |

Evidence accepted: 261221-220403-13dfad (revision 7's model, passes), 261221-221105-e6eea9 (round
6's `ancestor_race.py`, fails at this head), 261221-221103-9f8be4 (round 6's `ancestor_reasons.py`,
passes), 261221-214746-1a9645 (B11 at revision 6, fails).

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| 1, revision 1 (Detent:87624b06) | 0 | 0 | 1: B5 | 5: B1-B4, B6 | 0 |
| 2, revision 2 (Detent:203bad89) | 0 | 1: B7, founding replaces the operator's files in `C`; its `--system` site was made by round 1's fix (D240) | 0 | 0 | 0 |
| 3, revision 3 (Detent:a05d866f) | 2: B7, the list of guarded names omits consensus's `.new` names; B8, the resume row renames over a later file | 0 | 0 | 0 | 0 |
| 4, revision 5 (Detent:0a516138) | 2: B9 and B10, the gate and the candidate moved into a `0700` directory | 0 | 0 | 0 | 0 |
| 5, revision 6 (Detent:882abe20) | 0 | 1: B11, the owner rule reads only an `S` that exists | 0 | 0 | 0 (the walk it meets is main's, `directory.cc:86-90`; see section 4) |
| 6, revision 7 (probes, no review file) | 1: job 261221-221105-e6eea9, the ancestor is checked by name and then walked again | 2: D4's store and D5's state (section 2, item 6) | 0 | 0 | 0 |

After round 1 no blocking row is new: 5 were made by the previous fix and 4 are the same class at
another site. The rulings, by kind:

| Ruling | Kind | What the next round found |
|---|---|---|
| 1. Refuse over client files | an inspection: a list of names in `C` | B7 again, and B8 |
| 2. One rename of a staging directory, no resume | a place: founding's names are its own | nothing; round 4: "The write protocol holds" |
| 3. Found in `S`, never writing `C` | a place: the account's directory | nothing in `C`; the two reads it moved behind `0700` (B9, B10) |
| 4. One helper for `S`; an unreachable `S` is absent; `--system` reads default to the agent's store | a place (B9), a read that cannot throw (B10), and an inspection: `S`'s owner by `lstat` | B11, at the inspection |
| 5. The ancestor-owner rule | an inspection: a `stat` of a path | job 261221-221105-e6eea9 |

Every ruling that gave founding a place of its own closed its rows. Every ruling that inspected a
name reopened in the next round.

## 2. The invariant the current shape cannot hold

**Whoever founds owns the place: every directory founding writes is the effective user's own, as a
fact about the directory it writes, for every caller the program admits.**

Revision 7 picks the place from the caller's environment (`--system`, `XDG_STATE_HOME`, `HOME`, the
platform; `src/detent_cli/config.cc:47-66`), which says nothing about who runs. It admits every
effective user, root among them, the one caller the kernel does not stop. So it must prove ownership
afterwards, and each proof inspects a name that a second walk then opens. Each fix, with the code
that moves the break:

1. Ruling 1 guards names. consensus `stage` removes `<name>.new` before it creates it
   (`admission_join.h:405-413`, round 3's B7): the names founding touches are a library's, not the
   list's.
2. Ruling 2 stages a directory and renames it once, which ends names, but in `C`. Under `--system`
   that is `/etc/detent`, `root` `0755` (`packaging/rpm/cpack.cmake:52`), read-only to the unit
   (`packaging/systemd/detent-authority.service:21`): founding there needs the account to own the
   package's directory (the journal's revision 4).
3. Ruling 3 founds in `S`, the account's `0700`. D3's gate and the lookup's candidate went with it:
   readers outside the account lost the default (B9), and `std::filesystem::exists` throws there
   (`config.cc:101`, B10).
4. Ruling 4's helper `lstat`s `S` and compares its owner. An absent `S` has none, and
   `provision_directory` creates each missing component as whoever runs
   (`src/detent_local/directory.cc:86,111`): root with a user's `HOME` (B11, job
   261221-214746-1a9645).
5. Ruling 5 `stat`s the nearest existing ancestor. Then `provision_directory` opens `/` and walks
   the path again (`directory.cc:74,81`), accepts a component that exists by now (`:86-87`), and
   enters it with no owner check, following a link unless it is the last (`:89-90`). The sentence
   that carries the rule, "That ancestor's owner is the only user besides root who can change what
   lies beneath it" (design 45-47), is false for a group- or other-writable ancestor: `/tmp` is
   root's, so the rule passes root there, and any user may create in it. Job 261221-221105-e6eea9,
   and Part 1 of job 261221-224612-c955c2: another user creates the first missing component between
   the two walks. In macOS's layout root then founds `C/state/founded` beneath that user's `C`; in
   Linux's the start refuses the planted `S` only after creating and removing `S/.founding` inside
   it. The journal recorded the hole when it adopted the rule ("Considered and not adopted: also
   requiring no group or other write on the ancestor").
6. The rule is founding's alone. D4 (design 146-149) turns release 1's refusal, "managed store is
   missing: initialize it first" (`src/detent_local/disk_store.cc:490-491`), into an implicit
   `provision_directory` (`src/detent_agent/managed_host.cc:235-237`) of the default store `S/agent`
   (`src/detent_agent/main.cc:67-68`). A named managed file reaches it whoever owns `S`; the readers
   table covers only D3's path to it (design 394). Root with a user's `HOME` and
   `DETENT_MANAGED_CONFIG` then creates a root-owned `S` there: B11's harm from another program.
   D5's state, `S/producer/<cluster>`, with a credential named by `producer_path` or
   `DETENT_PRODUCER_CONFIG`, has the same shape (design 151-155 covers only the case with no
   credential). Neither is in the model, whose readers scenario is an oracle of the table (N27).
   These two are by `file:line`, not run.

Four mechanisms already hold ownership on the object itself. Revision 7 uses none of them for this:

1. The kernel, for every caller but root: it creates only where it may write, and what it creates
   is its own.
2. completion's `PosixIO`. Its default refuses a directory that is a link, another owner's, or
   group- or other-writable, by `O_NOFOLLOW` and `fstat` on the descriptor (completion:c4d6fab
   `include/completion/posix.h:95,109-112`). Release 1's agent store opens through it
   (`disk_store.cc:480`), and founding's two `publish` calls will (lifecycle steps 6 and 7).
3. The service manager, which makes the account and its directory together: `User=detent` with
   `StateDirectory=detent`, `0700` (`detent-authority.service:7,15-16`); `install -d -o detent`,
   then `daemon` as `detent` (`packaging/rc.d/detent_authority:11,16`); launchd's `UserName`
   (`packaging/launchd/org.detent.detent-authority.plist:26-27`).
4. Xapiand, which refuses root without `--uid` (Xapiand:f8d77a671 `src/main.cc:511-516`) before it
   creates or founds anything (`:1144`).

## 3. The design that ends it

**The options.**

| | (a) One directory, told or owned, no lookup | (b) The caller owns it by construction | (c) Revision 7 as it is |
|---|---|---|---|
| Deletes | `default_state_dir` from founding; the owner and ancestor rules | the ancestor rule; root's rows; the owner inference by name | nothing |
| Adds | a directory flag or variable on all three commands, or a directory compiled in | one refusal | to become true: a checked walk inside `provision_directory`, and the rule again in D4 and D5 |
| D238: two or three hands-free commands | only where the package's directory is the user's (a Homebrew prefix); elsewhere every command names the directory | yes, for every caller but root | yes, root in its own `HOME` included |
| D239: Xapiand's way, no second one | no: a second way to locate state beside release 1's `default_state_dir`, which the agent's store keeps (`config.cc:78-86`, D236) | yes: consensus's founding, completion's trust and flock, Xapiand's rule for root | the libraries, plus a path rule no other program has |
| D240: `--system` founds as its account, files editable | yes | yes, in D240's own words ("as its service account") | yes |
| D241: `detent set`, `*` | yes | yes | yes |
| Holds the invariant | no: root told a directory writes it as root. Xapiand holds it by refusing root, which is (b) | yes | no |
| Proof | with the lookup's default and no inference it is revision 6: job 261221-214746-1a9645 fails, as does revision 7's `ancestor` ablation (job 261221-220403-13dfad: hosts 61/64, readers 172/174) | job 261221-224612-c955c2 | 261221-220403-13dfad passes; 261221-221105-e6eea9 fails; D4 and D5 by `file:line` |

On (a): Xapiand has one directory, `-D`, defaulting to its install root (Xapiand:f8d77a671
`src/opts.cc:339-340`), and no environment lookup. Revision 7 already has the rest of its shape:
emptiness decides (rulings 2 and 3), and `S` has no user-to-system fallback (design 120). What
remains of (a) is deleting the environment lookup. That costs D238 on every host where the
package's directory is not the user's, and it is not what holds the invariant in Xapiand: the
refusal of root is.

**Delete**, from revision 7:

1. Ruling 5: the invariant's second half and its justification (design 41-47), the B11 clause
   (60-62), the row at 71 and the clause in the row at 74, the `/tmp` sentence (79-81), the clause
   at 83, the lifecycle's clauses (188, 195, 214, 220), the readers row (387) and the clause at
   374-375, the model's sentences (279-281, 295-296, 409-410), and C3's `test_founding_root` (470).
2. Root from founding's domain, with the rows that tell root's cases apart: "Root is no exception"
   (57-62) becomes R1's sentence, and the rows at 69-70 become one, "`S` does not open as the
   caller's own". The row at 68 (an `S` that cannot be located or searched) stays.
3. In the model: the `at` and `ancestors` inference, and the `ancestor` ablation.

**Rule**, two sentences in their place:

- R1. No start founds as root, in either mode, and nothing creates the default `S` implicitly as
  root: where a start would found, root gets release 1's refusal
  (`src/detent_authority/main.cc:128`) and a line naming the remedy. Release 1's
  `--initialize-managed` keeps its meaning (D4).
- R2. `S` is used, by every program, only when it opens as the caller's own. Ruling 4's one function
  opens it with `O_NOFOLLOW` and `O_DIRECTORY` and requires, on that descriptor, the effective user
  as owner and no group or other write (completion's rule). Founding makes the same check on the
  descriptor `provision_directory` returns, before its first write; its `mkdir`, `rename` and sync
  are relative to it.

Kept: rulings 2 and 3; an absent `S` created in user mode only; B9's default (the agent's `0755`
store) and B10's read that cannot throw.

Why it holds: every caller R1 admits is one the kernel stops, so what it creates is its own and
lies where it may write. R2 checks the directory that is written, not its name. Founding writes
nowhere else (rulings 2 and 3). No ancestor enters the argument.

**The converge questions.**

1. Is the class this quest's? Yes for founding and for D4's and D5's implicit creations, which the
   design introduces. The unchecked walk is main's: a hunt row (section 4).
2. Does an existing mechanism hold the invariant? Yes, the four of section 2.
3. What does reverting the introducing fix cost? Reverting ruling 5 costs B11's refusal, which R1
   gives back with one comparison. Reverting ruling 4's `lstat` inference costs nothing:
   completion's check replaces it.

**Cost.**

1. A root shell gets a refusal: `sudo detent-authority`, a container with no user. Revision 7
   already refuses root except where the nearest existing directory is root's: its own `HOME`,
   `/tmp` (job 261221-221105-e6eea9's first case), and a `--system` start beside a root-owned `S`.
   That last one leaves a root-owned `S/founded` the account cannot read once rc.d gives `S` alone
   to the account (`rc.d/detent_authority:16`): N21's harm again (by `file:line`, not run).
2. Outside the invariant, and stated: a caller whose `HOME` or `XDG_STATE_HOME` has an ancestor
   another user may write (round 6's second case; Part 3 prints it for macOS's layout). That user
   can move `S` away, so the next start refuses or founds anew. It cannot read or change a founded
   file, and a planted `S` or main file is refused on its descriptor (R2;
   `include/detent/config_trust_internal.hh:154-156`, through `src/detent_cli/config.cc:135`). The
   caller granted that write.
3. Gained: an unprivileged caller's `XDG_STATE_HOME` under `/tmp` founds, where revision 7 refuses
   until a `mkdir` (Part 3: `refused HOME owned by root` at revision 7, `run` under (b), both
   layouts).

**Proof.** The model, job 261221-224612-c955c2 (revision 7's model with the diff, nothing else
changed):

1. `none` holds at revision 7's counts: 33,697 runs, 0 failures, hosts 64/64, operator states
   76,762/76,762, readers 174/174.
2. Without R1 (ablation `root`) it fails: hosts 60/64, readers 163/174. Job 261221-225958-3517bb
   lists the 23 lines: root's user-mode start founds in the account's `HOME` on three hosts (Linux;
   macOS with and without `C`), and each time the account's next start is refused, `S owned by
   root`; 16 reader lines; one line is the door's refusal under another message.
3. Without R2 (ablation `owner`) the model's own scenarios hold, since none has an unprivileged
   caller beside another user's `S` at a start. The probe supplies that case: the start runs, and
   writes in a directory another user owns. Revision 8's model takes it as a scenario.
4. The other 13 ablations fail, as at revision 7.
5. Round 6's cases (Part 3): root is refused before any write in both layouts, and the account's
   start beside a planted `S` is refused before any write.

The tests are `state-door`'s, in section 4.

**Owner question.** None of D237-D241 changes: D240 says "as its service account", and D238's three
commands stand for every user. One confirmation, because it narrows who gets them: may founding
refuse root outright, as `xapiand` does without `--uid`?

1. Yes (recommended). One rule in both modes. A refusal can become an acceptance after the tag as
   an addition (D209); admitting root now could not be withdrawn.
2. Root founds only in an `S` that already opens as root's own (one `mkdir -m 0700` first), in user
   mode only. It holds by R2, costs a second state for root in D1's table, and can be added later.
3. Keep revision 7's founding as root. It needs a checked walk in `provision_directory`, a new
   mechanism in a function release 1's store shares, and the same rule in D4 and D5.

## 4. What lands now and what splits

**Lands now: the design at revision 8.** Revision 7 does not land as it is: D1 states a sentence
its own model's cases contradict (design 45-47), and C3 would implement the ancestor rule and
`test_founding_root` from it.

1. The design: revision 7 with section 3's deletions, and R1 and R2 in D1, in steps 1 and 2 of
   "Founding lifecycle", in "Readers of the state directory" and in "Security". D4 and D5 each say
   that their default lies beneath `S` and is reached through R2.
2. The model: the probe's diff, with the `ancestor` ablation renamed `root`, plus the planted
   directory as a scenario (the probe's `cases`), so `owner` fails in the model's own `main`.
3. The quest file's contract line (27) reads "additive on hosts release 1 can have".
4. One design-lens check of the diff from Detent:e630d0d7, started after the model job at its head
   is done. A dispute is settled by a probe job, not by another text round.

**The splits.**

| Quest | Becomes | Starts |
|---|---|---|
| C1 `consensus-founding`, C2 `xapiand-founding-adopt` | unchanged: no ruling touched them (design 454, "the rulings add nothing here") | C1 when revision 8 lands; C2 after C1 |
| C3 | `state-door` (S, high risk, security lens): the one function that reaches `S`, with R1, R2 and B10's read, and its principal tests in `rpm.yml`'s rockylinux 8 container | after rc5-operator-values, which holds `src/detent_cli/config.{hh,cc}`, `src/CMakeLists.txt` and the tests' lists now (Detent:5a9ded3b) |
| C3 | `authority-founding` (L, high risk): the lifecycle, D2, the lookup's candidate, the expiry warning; its writes relative to the door's descriptor | after C1 and `state-door` |
| C5 `agent-default-source` | unchanged, plus one check: as root, `detent get NAME --managed M` with a login user's `HOME` and no `S` creates nothing and gives release 1's answer (the agent's `managed store is missing`) | after `state-door` (was: after C3), beside `authority-founding` |
| C4 `cli-set` | unchanged, plus the same check with a named credential | after C5 |
| C7, C6 | unchanged, less `test_founding_root`'s rows; the page says in one line that founding does not run as root, with the remedy | as planned |

`state-door`'s checks:

1. As root in the container: a start with `HOME`, and separately `XDG_STATE_HOME`, a login user's
   and no `S`; a `--system` start beside the account's `S`, and beside a root-owned one. Each exits
   as release 1 does, with R1's line, and the directories are entry for entry as before.
2. As a second login user there: `S` another user's at `0777`; `S` the caller's at `0770`; `S` a
   link; `S` a file. Each is refused naming `S` and the reason, with nothing created inside. The
   first fails without R2's `fstat`.
3. B10's cases as revision 7 pins them (`HOME` unset; `S` at `0000`).
4. A census, as a test: every call of `default_state_dir` and `default_agent_state_dir` outside the
   door is on a list of release 1's sites, so a later program cannot reach `S` around it.

Hunt row for main: `provision_directory` enters an existing component with no owner check and
follows a link at any component but the last (`src/detent_local/directory.cc:86-90`). Release 1
reaches it through `--initialize-managed` (`managed_host.cc:235-237`).

## 5. Process causes

| Cause | Where | The change that stops it |
|---|---|---|
| Rulings added an inspection where a deletion existed | Rulings 1, 4 and 5. None answers the skill's three questions; the second, asked at ruling 4, names the kernel, completion's trust and Xapiand's rule | A converge ruling writes the three answers, one line each |
| Text rounds on a design | Five in four hours (17:55, 18:55, 19:33, 20:52, 21:52) and a sixth begun; the skill gives a design one review and one text fix round | After the second round the lead converges, or moves the dispute into the implementing quest's criteria |
| A design reviewed as code | `sudo -E` and `/tmp` cases probed against a Python model each round; they are a container test | The design lens rules on decisions and their model; a principal or race case becomes a criterion of the quest that implements it, with its test named |
| A model's count closed a class whose adversary the model lacks | The ruling cites "33,697 runs, 0 failures ... all 14 ablations fail"; the readers scenario is an oracle of the table (N27) and no scenario has a second writer; round 6 failed it with a 57-line script | A ruling cites a model only for a class its scenarios contain, and the model lists its adversaries |
| Reviews before evidence | Round 4 was written with its model job and both probes queued (Detent:0a516138, review lines 51, 63, 69, 254); round 5 with CI running (Detent:882abe20, line 165) | A reviewer starts when the head's jobs are done |
| One invariant under five class names | "founding lifecycle", "system founding", "default managed path additive", "founding additive", "S is the caller's (founding principal)" | The lead names the invariant in the first ruling, and reviewers reuse the name |
| "Every change is an addition" applied to hosts release 1 cannot have, and to root | The quest file's line 27, written before D239; it produced the "absence, never an error" rows and N26 (root's `--status` prints `not reachable` beside a serving authority) | Item 3 of section 4; a new state may refuse (D43) |
| Work no ruling touched waited | C1 and C2 since 17:55, on a rule in C3's helper | At the first converge, split what no finding touches |

## Notes

1. `campaign status` at this head: the docs check has no job, and the branch has no CI run. The
   check of revision 8 needs both. It lists two failed jobs outside any journal:
   261221-221105-e6eea9 is round 6's finding (section 1), and 261221-224512-31588b is this review's
   probe defect (the table above).
2. Not run: nothing here ran as root or as a second user on a real host; those are `state-door`'s
   container tests. The model has no permission bits: it lets the account create inside another
   user's directory, which the kernel allows only when that directory is writable to it.
3. Not re-read: consensus's lines, cited from round 3's review.
4. N26 stays as revision 7 has it. With R1 the plainer answer for root's `--status --system` beside
   a founded `S` is a line naming the account; that is C6's wording and the owner's call, outside
   this class.
5. The quest's risk is low and its correctness lens is removed, which fits a design document.
   `state-door` and `authority-founding` are high risk.
6. This is a subagent run, not a session of its own.
