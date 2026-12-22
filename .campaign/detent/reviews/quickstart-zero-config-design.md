# quickstart-zero-config review: design

Commit: a0aaa5b6adeb75eecdf17b3a9b37038874001250
Verdict: CHANGES
Date: 2026-12-21

Round 7 of the design lens: the D243 converge check of revision 8 (Detent:4745921e; the head adds
only journal lines), diff Detent:fece7fc9..a0aaa5b6, against the architecture review at
Detent:cd66f8f0, sections 2-4. Earlier rounds (B1-B11, N19-N28) are in this file's git history.

## Evidence I relied on

- Model job 261221-232302-08e7af at Detent:4745921e (the model and design are byte-identical at
  a0aaa5b6): exit 0, `RESULT pass`; `none` 33,697 runs, 0 failures, hosts 70/70, operator states 76,762/76,762, readers 174/174; all 16 ablations fail, `owner` and `descriptor` at hosts 67/70 (the planted directory founds, or `S/.founding` is written inside it) and `root` at hosts 65/70, readers 163/174.
- Docs check 261221-232315-9cc05c: exit 0 at Detent:fe794423.
- The architect's jobs at Detent:fece7fc9: 261221-224612-c955c2 (exit 0; Part 3 runs round 6's
  cases under design (b): root refused before any write in both layouts, a planted `S` refused, the
  macOS group-writable-`HOME` residual founds with `S` the account's) and 261221-225958-3517bb (exit
  0; the 23 lines of the `root` ablation). Revision 8's model reproduces them (probe part A below).

## What I checked myself

Probe job 261221-232939-252b65, script
`.scratch/detent/review-quickstart-zero-config-design-r7/planted_probe.py MODEL` (imports the model
at the job's checkout): exit 0, `RESULT pass`, at Detent:a0aaa5b6.

- Part A prints every failure line of `none`, `root`, `owner` and `descriptor` over the principal,
  planted and readers scenarios. `none`: 0 lines. `root`: 24 lines: root's user-mode start runs in
  the account's `HOME` (Linux; macOS with and without `C`), root's `--system` start beside a
  root-owned `S` runs, and each following account start is refused `S owned by root`: R1's reason.
  The other 16 reader lines and 4 lifecycle-versus-oracle lines come from R2's removal for root
  (N29). `owner`: 6 lines: a planted directory at `S` founds and `S/.founding` is written inside it;
  a planted link fails `ENOENT`. `descriptor`: 4 lines: `S/.founding` written inside the planted
  directory; the link `ENOENT`. Each ablation fails for the reason it names.
- Part B plants another user's directory, or a link, at every step of a start before its first
  write (not only after the three reads), in both layouts, and on macOS at `C` too: 28 plants. At
  `S`, each of the 20 is refused naming `S` with nothing written beneath it. Another user's `C` on
  macOS (4) founds with `S` the caller's own, the residual the design states (Security, "Who
  founds"). A link at `C` (4) ends `error ENOENT` with nothing written; the model does not resolve
  links (N30). No outcome is a write in a directory that is not the caller's.
- By reading, at the code: `provision_directory` (`src/detent_local/directory.cc:65-133`) opens the
  last component `O_NOFOLLOW` (`:89-90`), so a link at `S` fails there, and returns the descriptor
  R2 checks (`:131-134`); a non-last component that exists is accepted and entered with no owner
  check, following a link (`:86-90`). D4's store is provisioned by full path
  (`src/detent_agent/managed_host.cc:235-237`), the path `default_agent_state_dir(false)`, that is
  `default_state_dir(false) / "agent"` (`src/detent_cli/config.cc:78-80`, `src/detent_agent/main.cc:67-68`).

The six questions:

1. **Deletions.** Complete. No ancestor rule is left: the remaining "ancestor" words describe what
   `provision_directory` creates (design 86, 207, 232), the stated residual (544) and the model's
   path helper. Revision 7's root rows are one R1 row (design 73), which is R1 itself, not a case
   split; `test_founding_root` and the model's `at` inference and `ancestor` ablation are gone. One
   remnant: `design_read`'s root branch under `root` (N29).
2. **R1 and R2 at every site.** R1 is at D1 (43-48, row 73), lifecycle step 1, System founding
   (369-371), Readers (404, 415, 416), D4 (157-158), D5 (164), Security (540-543), Quick-start block
   2, and C3a's, C4's and C5's root checks (496, 498, 499). R2 is at D1 (50-67, row 75), the
   lifecycle preamble, path row and steps 1-2, Readers (395-409), D3 (121), Security and `--status`
   (92). Not at the creation half of D4 and D5: B12.
3. **The planted window.** Every outcome is refused naming `S`, or founds in an `S` that is the
   caller's own (probe part B), and C3b's check names the container test. The same window at D4's
   and D5's creations has no check: B12.
4. **The ablations.** Each fails for its named reason (probe part A, matching 3517bb); `root`
   also carries R2's removal in the readers oracle (N29).
5. **The split.** C3a after rc5-operator-values; C3b after C1 and C3a; C5 after C3a beside C3b; C4
   after C5; C7 after C3b and C5; C6 last; eight quests before the tag. Each of C3a and C3b names
   its checks and file set. One file-set gap (N31).
6. **D238-D241.** Hold. Three commands for every non-root user (First run); `--system` founds as
   the unit's account (`User=detent`, rc.d's `install -d -o detent -m 0700` then `daemon -u`,
   launchd's `UserName`), each `S` passing R2 (`0700`); the files are ordinary and edited as the
   account or by a copy in `C`; `detent set` and `*` unchanged. R1's cost, root refused, is Q1,
   adopted by D243 and open to the owner.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B12 | yes | gap | this branch | R2's check on `provision_directory`'s descriptor is specified for founding only, while D4 and D5 also create an absent `S` in user mode. D4 initializes "when `S` opens as the caller's own, or is absent in user mode and created by a caller R1 admits", naming no check of the created `S` (design 154-156); D5's state is reached "as D4's store is" (163-164). The door that C5 and C4 use (C3a, design 479) locates and opens `S` but creates nothing. Release 1's store path provisions `S/agent` by full path (`managed_host.cc:235-237`; `main.cc:67-68`), and `provision_directory` enters an existing `S` without an owner check (`directory.cc:86-90`). So another user who creates `S` between the agent's door read and that call gets the caller's store written inside their directory: the window founding refuses (probe part B; C3b's last check). The census does not catch it, because `main.cc:68` is one of release 1's listed sites (design 406, 496). The journal's R2 row names D4 and D5 as sites but gives neither a model case nor a test in its split. | Design 50-56, 154-156, 163-164, 406, 479, 481-482, 496-499; `src/detent_agent/managed_host.cc:235-237`; `src/detent_local/directory.cc:86-90`; journal "Round 8" R2 row | Option 1 (recommended): one provisioning call in the door (C3a): `provision_directory(S, 0700)` in user mode, then R2 on the descriptor it returns, used by founding (C3b), D4 (C5) and D5 (C4), each creating `agent`, `producer` and `.founding` relative to it. C5 and C4 each gain C3b's check: `XDG_STATE_HOME` naming a `1777` directory, the command held at a hook between the door's read and provisioning while a second login user creates `S` (`0777`), exits naming `S` with nothing created inside. It fails without the descriptor check. Option 2: D4 and D5 never create `S`: an absent `S` gives release 1's answer (`managed store is missing`) or D5's exit 1. This narrows new behavior and is the owner's call. | `S` used only as the caller's own (R2; "whoever founds owns the place") | |
| N29 | no | nit | this branch | The `root` ablation removes R1 in `table()` (model 356-357) but makes root's view "mine" in `design_read` (model 1080-1082, comment "root searches any S"). That also removes R2 for root in the readers oracle: 16 reader lines (root reading the account's founded files) and 4 lifecycle-versus-oracle mismatches come from R2's absence, not R1's. The hosts lines alone show R1's reason. | Probe 261221-232939-252b65 part A; model 1080-1082 | Under `root`, keep root's view of the account's `S` "foreign" so the ablation removes R1 alone; drop the comment. | ablation names its removal | revision 8 |
| N30 | no | nit | this branch | The model's filesystem does not resolve links (`put` raises `ENOENT` under a link, model 232-234), while the kernel, and `provision_directory` at any component but the last (`directory.cc:89-90`), follow them. A link at macOS's `C` ends `error ENOENT` in the model. The kernel would create `C/state` in the link's target, the caller's own when writable, which is the stated residual. The `owner` and `descriptor` link lines read `ENOENT` for the same reason. | Probe part B (macOS link at `C`); model 232-234 | One clause in the model's "Not modeled" paragraph: links are not resolved; a non-final link leads to the residual Part 3 runs. | model lists its adversaries | |
| N31 | no | gap | this branch | C5's new root check and C4's container checks run in the RPM container (design 498-499), but their file sets omit `.github/workflows/rpm.yml` (481-482). C3b holds that file while C5 runs beside it (486-488). | Design 481-482, 486-488, 498-499 | Add `rpm.yml` to C4's and C5's file sets and run C5 after C3b, or run both quests' container checks in C3a's door job. | split complete | revision 8 (C5); C4 since revision 7 |
| N32 | no | nit | this branch | R2's paragraph says an `S` that does not open as the caller's own makes "each such invocation" give release 1's answer (design 62-64). Row 75 refuses a start `EX_CONFIG` naming `S`. | Design 62-64, 75 | "each such read", with the start's row named as the exception. | D1 table | |
| N33 | no | nit | this branch | Step 9's release 1 path reads `S/founded/...` and creates `S/authority` by name, not relative to the checked descriptor (design 253; `service_runtime.cc:922-929`). In the stated residual (a parent another user may write), that user can also put an older `S` back later, a rollback of the store, which "move `S` away, so the next start refuses or founds anew" understates (design 544-546). | Design 253, 544-546 | One clause in Security's residual: or restore an older copy of `S`. | residual stated | |
| N34 | no | nit | this branch | An `S` that is a link, a user's state directory linked to another disk, gets no founding and no D3 default (N25, R2). Release 1's own `S/agent` path keeps following the link. Keeping this is fine; the page can name the remedy (`XDG_STATE_HOME` at the target). Owner's call. | Design 75, 81 | Optional: one line in C6's page. | | |
| N8 | no | defect | main | A hunt candidate, unchanged: the lookup's fallback to the system file. Also for the lead: the architecture review's hunt row for `provision_directory`'s unchecked walk (`directory.cc:86-90`), in the journal's "For the lead" list. | Journal "Hunt candidates" | Hunt rows for the lead | system configuration fallback; unchecked walk | |

## Not run

- No probe of D4 or D5: the model has no agent-store or producer-state creation, so B12 stands on
  `file:line`. Its fix's test is a container test in C5 and C4.
- Permission bits, and a rename of `S` after the check: not modeled, as the model states. They are
  C3a's and C3b's container tests.
- Nothing was built; no C++ ran.
