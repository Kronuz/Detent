# quickstart-zero-config review: design

Commit: fd398ad2c41378419a893ce93553e30a6fb2c0a2
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This is the check of revision 3's fix for B7 (design and model at 012d50a5, journal at fd398ad2)
against the CHANGES at e30438ee. It applies the lead's ruling: founding never replaces a file it
did not write. It founds only when the configuration directory holds no main file, no seed and no
client file; otherwise it refuses `EX_CONFIG` naming the file, before any step.
`git diff e30438ee..fd398ad2` touches only the design, its model and the journal. B1-B6 stay
closed. B7 is closed at the sites round 2 named: the four hosts are refused with every byte kept,
and the unlocked reads' order with the locked recheck is sound. Two more sites of the class remain,
both shown by probe 261221-192722-604cd9:

1. B7, the list. Consensus's publish stages each file as `<name>.new` and deletes any file of that
   name first. Founding therefore deletes an operator's `managed.json.new` (or one of the other
   three), and D1's list omits those four names.
2. B8, the resume row. It renames over an operator's file written after a killed or failed founding.

Both belong to this lens's class "founding lifecycle", now in its third round, so the converge item
stays open. The two tables below answer every file and every state for one ruling. N9-N16 are
placed in the split as round 2 said. N17 and N18 are notes.

## Evidence I relied on

- Model job 261221-190421-f4bed3 (at 012d50a5, exit 0, 29 s). The design ran 94,648 runs (82,251 of
  them late-start read placements) with 0 failures, and 8/8 hosts were refused naming the file with
  every entry unchanged. Each ablation fails: lock 32,401, seed 1,766, order 866, lastsync 14,
  cleanup 11,723, guard (7/8 hosts founded over), readorder 75,144. The model is byte-identical at
  fd398ad2 (`012d50a5..fd398ad2` changes the design's line 140 and the journal), so the job stands
  for this head. Its hosts include round 2's four probe hosts (`quickstart-zero-config-model.py:447-463`:
  user agent host, the same with its store, system agent host, producer host), so round 2's probe
  261221-184737-8e6432 is superseded.
- Round 1's probe 261221-174422-69d1d2 (cases A-E): no code changed, so its release 1 results hold.

## What I checked myself

Probe job 261221-192722-604cd9 ran at fd398ad2: exit 0 in 182 s, `PROBE pass`. Its script is
`.scratch/detent/review-quickstart-zero-config-design-b7/founding_b7_sites.py`. It loads the model
from the job's checkout, so rerun it on a fix. Job 261221-192358-28444c was an earlier run of the
same probe that failed in the probe itself (part 1, the lock ablation): two unlocked starts racing
on one staged name raised instead of failing as consensus does. The fix models consensus's failure
path; the run above supersedes it.

0. **Copy.** `found` and `precheck` are copied with two switches. With both off, the copy's whole
   run (every scenario and ablation) prints the model's output line for line.
1. **Staged names.** The probe's publish and rename(2) do what consensus's do, run through that
   copy. Stage removes `<name>.new`, then creates it exclusively (`admission_join.h:405-413` at
   514f0086). Each rename moves it over the name (`:445`). A failure removes every `<name>.new`, and
   the start exits (`:448-452`). The design's suite still holds under it: 97,180 runs, 0 failures,
   8/8 hosts, each ablation failing. So the model's crash results stand, and the refinement is
   faithful. Then four hosts, each a `C` holding only an operator's `<name>.new` for one of the four
   names founding publishes in `C`. On each the design founds and the operator's file is gone. The
   model's own publish keeps it, so the model cannot see this site.
2. **Staged guard.** The four `.new` names are added to the guard: 97,180 runs, 0 failures, 12/12
   hosts refused with every entry unchanged, and every ablation still fails (readorder 100,444).
   No crash, power or concurrency path meets founding's own `.new` without its seed.
3. **Resume.** Every state a killed or powered-off first founding leaves with the seed and no main
   file, plus an operator's file at one of `C`'s three names that the state lacks: 12 states. The
   design resumes and replaces the operator's file in all 12. The model's own `check` reports a
   stale client in the 8 states where that file is `managed.json` or `producer.json`.
4. **Resume check, with part 2's fix.** With the seed present, each of `C`'s three files present
   must hold the seed's values, else the start is refused naming it. The whole suite holds (97,180
   runs, 0 failures, 12/12 hosts), every ablation still fails, and all 108 states of part 3 (more
   under consensus's staging) are refused naming the file, every entry unchanged.

I read the following, at fd398ad2 unless named:

- `git diff e30438ee..fd398ad2` whole, and the design and model whole.
- Consensus `admission_join.h:385-456,770-806` at 514f0086.
- `src/detent_cli/config.cc:17-180`, `include/detent/config_trust_internal.hh:138-176`,
  `src/detent_delivery/configuration.cc:48-57`, `src/detent_authority/service_options.cc:47-53`.
- `src/detent_authority/main.cc:55-133,376-380`.
- The RPM's `cpack.cmake`, `config/*` and scriptlets; the three systemd units; the formula.
- Every `.new`, `identity` and config- or state-directory path in `src`, `include`, `site`, `docs`
  and `packaging`.

## Every file founding writes, against what else is there

| Directory | Founding writes or removes | Release 1, its packages and docs put there | D1's guard |
|---|---|---|---|
| `C` | `detent-authority.json`, `authority-secrets.json`, `managed.json`, `producer.json` (step 3's renames) | the three main files the lookup reads (`config.cc:90-102`); `managed.json` (the RPM's `detent-agent.json`); `authority-secrets.json`, `relay-secrets.json`, `tls/*` (the RPM's samples); the two `.sample` files | complete for these: every name founding writes or the lookup reads. The samples stay outside it, so a fresh RPM install founds. |
| `C` | each of the four as `<name>.new`: stage removes it, then creates it (`admission_join.h:405-413`); a failure removes all four (`:448-452`) | nothing (no `.new` anywhere in `src`, `site`, `docs` or `packaging`); an operator's or a tool's draft before an `mv` | missing: B7 |
| `S` | `identity/` (five files and their `.new`), `founding.lock` | `agent/` (`config.cc:78-80`); `authority/` (the RPM sample's `directory`); `producer/` (C4) | `S/authority` by its row. `identity/` is founding's alone: no release 1 program, package or page writes there (the samples put TLS files in `C/tls`). |

## Every state and event of the lifecycle

| State at a start | Event | The design at fd398ad2 | Holds |
|---|---|---|---|
| main file found (user else system) | a start | runs, as release 1 | yes |
| no main file, `--config` names it | a start | refused, as release 1 | yes |
| no main file, `S/authority` holds an entry | a start | refused (lost configuration), nothing written | yes (model hosts) |
| nothing | a start; a kill or power loss at any step; two starts; a late start's four reads | founds; resumes; one founding's files, no stale client | yes (job 261221-190421-f4bed3) |
| no seed, a name of D1's list in `C` | a start | refused naming it, every byte kept | yes (model hosts) |
| no seed, only `<name>.new` in `C` | a start | founds and deletes it | no: B7 (probe part 1) |
| seed, `C` absent or partial | a start | resumes from the seed | yes |
| seed, `C` absent or partial | an operator writes one of `C`'s three files, then a start | resumes and renames over it | no: B8 (probe part 3) |
| main file and seed | a start | unlinks the seed, runs | yes |
| a dangling link at the main file or a guarded name | a start | reads as absent, founds over the link | nit: N18 |

**The unlocked reads and the locked recheck are sound.** Founding writes in this order: the seed
(durable before step 3), then `C`'s files, then the main file. It never deletes the main file, and
it unlinks the seed only after the main file. Only a committed authority writes `S/authority`, so a
main file precedes any entry there. A start reads `C`'s files, then `S/authority`, then the seed,
then the main file. If it sees a founding's own file in `C`, it later sees that founding's seed, or
its main file. If it sees an entry in `S/authority`, it later sees the main file. The order among
`C`'s names does not matter; only all of them must come before the seed. That holds with the four
`.new` names too, which a founding creates only after its seed is durable (probe part 2).

Under the lock, no other founding writes. A committed authority's write follows its main file, and
the recheck reads the main file first. So only an external write between the reads and the lock
can refuse there. The late scenario places a second start's four reads at every four steps of a
first founding (82,251 placements) and never refuses, and the readorder ablation fails. The order's
one risk is in C3 (N17).

**Model fidelity.** The model has the real sequence in these respects:

1. Consensus's publish order: stage and sync every file, rename each, and sync the directory before
   the last.
2. A lock held from the table read to the last write.
3. Kills that keep every operation, and power losses that lose any subset of each directory's
   unsynced operations.
4. The precheck's order.
5. Round 2's four hosts.

It misses two things:

1. The staged `<name>.new` entries and publish's failure path (model `:122-135`: a staged file is
   no entry), so it cannot see B7's remaining site.
2. An operator's write between a killed founding and its restart, so it cannot see B8.

Probe part 1 shows that adding the staging changes no crash result.

## N9-N16 in the split

- **N9** is in C7: the RPM ships without `detent-agent.json` (design 167-171, 232), and C7's check
  runs with no `/etc/detent/detent-agent.json` (245). The lookup's fallback is kept, and the design
  notes that a kept file would also block system founding.
- **N11** is in C1 (equal notAfter, 239) and C3 (`node.pem`'s notAfter equals `ca.pem`'s, 241).
- **N12** is in C3. D7 warns at start through `seconds_to_expiry` against `expiry_warning`, for
  founded and hand-written certificates alike (90-95). The warning is in C3's scope (228) and
  checks (241) and in the Shared table (303). Its call site, after the publisher context is built
  (`main.cc:376-380`), is inside C3's file set.
- **N16** is in Contracts: validity is founding's default, not frozen (253-255). D7 binds the later
  renewal quest to keep the leaf of a host without `ca.key` (96-98, 103-105).
- **N5, N10, N13, N14 and N15** are folded as the journal maps them. C3's checks (241) gain
  `--status` and the explicit absent `--config`. D1 has user-else-system (24-27). The launchd and
  rc.d loop is described (171-173, 330-331). Step 6 gives one mode per platform (326-331). The
  model paragraph and docstring are fixed (140-144, model 11-12).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B1 | no | gap | this branch | Closed: the founding lock and the loser's re-read. | design 115-116; job 261221-190421-f4bed3 (lock ablation 32,401) | C3's two-start hook test (design 241) | founding lifecycle | |
| B2 | no | gap | this branch | Closed: the write order, the seed, the main file last as the commit, the state table. | design 118-133; job 261221-190421-f4bed3 (kill, power, killed restart; seed, order, lastsync, cleanup ablations) | C3's kill-at-each-write and `S/agent` tests (design 241) | founding lifecycle | |
| B3 | no | gap | this branch | Closed: system founding per platform, the units' changes, the operator's commands, the security delta. | design 155-183 | C3's RPM-container founding; C7's package e2e | system founding | |
| B4 | no | gap | this branch | Closed by round 1's second option, an interim under D239; its check is N11, its warning N12, its contract N16. | design 88-105, 239-241, 253-255 | | certificate lifetime | |
| B5 | no | defect | this branch | Closed: D3 is additive. | design 57-67; probe 261221-174422-69d1d2 | C5's checks | default managed path additive | |
| B6 | no | gap | this branch | Closed; the RPM's own file was N9, now closed. | design 232, 245, 326-334 | C7's package e2e | packaging one layout | |
| B7 | yes | defect | this branch | Closed at round 2's four hosts, which job 261221-190421-f4bed3 refuses intact. Still open for the list: consensus's publish stages every file as `<name>.new`, removing any file of that name first, and on a failure removes all of them. Founding therefore deletes an operator's `detent-authority.json.new`, `authority-secrets.json.new`, `managed.json.new` or `producer.json.new`, for example a draft written before an `mv`. D1's list, "every name founding writes", omits these four names, so the guard admits them. The model's publish creates no staged entry, so the model cannot see it. | probe 261221-192722-604cd9 part 1 (each of the four `.new` hosts founded over, the file gone; the model's publish keeps it); consensus `admission_join.h:405-413,448-452`; design 27-29, 41-43; model 122-135 | D1's list gains the four `.new` names, refused like the others when there is no seed. With the seed present they are founding's own staging (a killed stage may leave a partial one, which stage removes). The model stages as consensus does (the probe's `stage_like_consensus`), and its hosts gain the four. Probe part 2 shows the fix holds: 97,180 runs, 0 failures, 12/12 hosts, each ablation failing. C3 test: a `C` holding only each `.new` name in turn exits `EX_CONFIG` naming it, the file byte-identical. The alternative, C1's public `publish` staging under a name no operator writes, is no simpler. | founding lifecycle | round 2's fix (B2: the configuration as one consensus publish in `C`); round 3's list |
| B8 | yes | defect | this branch | The resume row admits any of `C`'s files (design 35), so a resumed founding renames over a file an operator wrote after a founding was killed or failed past the seed. Nothing removes the seed after a step-3 failure (EACCES or EROFS on a `C` the account cannot write, ENOSPC). An enabled unit retries every 2 s. So an operator who then writes `managed.json`, to make the host an agent host or to write the configuration by hand, has it replaced at the next start: B7's harm, against design 41-43's "keeps every byte". An `XDG_CONFIG_HOME` change between the two starts points the resume at another `C` the same way. | probe 261221-192722-604cd9 part 3 (12 of 12 states replaced; a stale client in 8); design 35, 41-43, 127-133; `packaging/systemd/detent-authority.service:18-19` | With the seed present, each of `authority-secrets.json`, `managed.json` and `producer.json` that is present must hold the bytes founding renders from the seed, else the start is refused `EX_CONFIG` naming the first. Publish writes whole files, so founding's own always match. The files are read at the "`C`'s other files" read and compared after the seed read, so the order stands. Probe part 4 shows the fix holds with B7's: 97,180 runs, 0 failures, every ablation failing, all 108 states refused intact. Add these states to the model. C3 test: a start stopped after the seed (`DETENT_AUTHORITY_STOP_AT`), an operator's `managed.json` written (each of the three in turn), then a start exits `EX_CONFIG` naming it, the file byte-identical; the kill-at-each-write test still ends running. | founding lifecycle | round 2's fix (B2's seed and resume row) |
| N1 | no | gap | this branch | Closed in round 2: concurrent first reads, the 180 s wait, `--system` reads start nothing. | design 214-217 | | read-started agent | |
| N2 | no | gap | this branch | Closed in round 2: the order and every Detent artifact before the tag. | design 221-235 | | split complete | |
| N3 | no | gap | this branch | Closed in round 2: consensus, not pki; one prefix builder; `control.sock`. | design 74-86, 226-227 | | one mechanism with Xapiand | |
| N4 | no | gap | this branch | Closed in round 2: `fenced_session` exits 1 naming the remedy. | design 262-264 | | producer session recovery | |
| N5 | no | nit | this branch | Closed: C3 checks that `--status` never founds and that an explicit absent `--config` stays refused. | design 241 | | founding lifecycle | |
| N6 | no | nit | this branch | Closed in round 2: the fixed principal `agent`. | design 205, 214 | | founded credentials valid | |
| N7 | no | nit | this branch | Closed in round 2: `C` holds secrets. | design 274, 321 | | secrets placement | |
| N8 | no | defect | main | A hunt candidate in the journal: the lookup's system fallback; N9's fix takes it off the Quick-start's RPM path. | journal "Hunt candidates" | hunt row for the lead | system configuration fallback | |
| N9 | no | gap | this branch | Closed: C7 drops the RPM's `detent-agent.json`; the lookup's fallback stays. | design 167-171, 232, 245 | C7's user-mode RPM e2e | packaging one layout | |
| N10 | no | gap | this branch | Closed: the main file is the lookup's, user else system; founding only where `main.cc:128` refuses. | design 24-27, 241 | C3 check | founding additive | |
| N11 | no | gap | this branch | Closed: checks for equal notAfters. | design 239, 241 | C1, C3 tests | certificate lifetime | |
| N12 | no | defect | this branch | Closed: the start-time warning for every `publisher_tls` certificate, in C3. | design 90-95, 228, 241, 303; `main.cc:376-380` | C3 test | certificate lifetime | |
| N13 | no | gap | this branch | Closed: the launchd and rc.d restart loop is stated. | design 171-173, 330-331 | | system founding | |
| N14 | no | gap | this branch | Closed: one mode per platform for both daemons. | design 326-331 | | packaging one layout | |
| N15 | no | nit | this branch | Closed: the model's schedules are stated as run. | design 140-144; model 11-12 | | founding lifecycle | |
| N16 | no | gap | this branch | Closed: validity is founding's default, not a contract; the renewal quest keeps a host without `ca.key`. | design 96-98, 103-105, 253-255 | | certificate lifetime | |
| N17 | no | gap | this branch | The unlocked reads' order has no C3 test, and the natural code reads in the failing order. `process::parse` looks up the main file (`main.cc:66`, `config.cc:128`) before `run`, so taking parse's result as the main-file read puts it first. That is the model's readorder ablation: a start beside a completing founding refuses naming `authority-secrets.json`. | job 261221-190421-f4bed3 (readorder 75,144); design 46, 109-113, 241 | The precheck looks the main file up again after the seed, never using parse's result. C3 check: a start held at a hook after its lookup while a first start founds to the end, then released, runs. | founding lifecycle | round 3's fix |
| N18 | no | nit | this branch | Presence is release 1's `std::filesystem::exists`, which follows links. A dangling link at the main file or at a guarded name reads as absent, and founding renames over the link. Release 1 opens every main, managed and secrets file `O_NOFOLLOW`, so no link there ever served; only the link is lost. | `config.cc:101,128`; `config_trust_internal.hh:151`; `configuration.cc:54`; `service_options.cc:51` | D1's "holds" means an entry by `symlink_status`, a dangling link included, for the main file and every listed name; fold it into B7's fix. C3 test: a dangling `managed.json` is refused, the link kept. | founding lifecycle | |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

## Not run

- Nothing is built, and the tests B7, B8, N17 and N18 name are C3's. The staging in my probe is a
  transliteration of consensus's publish (`admission_join.h:405-456`), not a run of it. The deletion
  of an existing `<name>.new` is consensus's stated contract (`:406`, "over a failed save's
  leftover").
- An I/O failure is not an event in the model or my probe. Its state (the seed durable, `C` partial,
  the staged files removed) is a kill's, which probe part 3 covers.
- systemd, launchd and rc.d were not run, so `Restart`, `ReadWritePaths` and the restart loop rest on
  the unit files (C7's e2e runs them).
- `campaign status` shows no CI run and no docs check at fd398ad2. The diff is design-only and was
  not examined further.
- Session title: this is a subagent run, not a `claude -n` session.
