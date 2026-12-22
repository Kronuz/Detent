# quickstart-zero-config review: design

Commit: baeae03e605140aff96bc1431be6d5c64766869e
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside it is
a new quest or a hunt row, not a CHANGES.

This round re-reviews revision 6 (`6b303708..98abcff0`). The head `baeae03e` adds only a merge of
main (one test file) and a journal line: `git diff 98abcff0 baeae03e` touches nothing under
`docs/design`. Round 4's whole-mechanism verdict on the write protocol stands, and I did not
re-derive it. I checked the closure of the class the lead's converge ruling names: "S is the
caller's, and an unreachable S is absence".

**B9, B10 and N19 to N24 are closed** (table below). Each new ablation fails for the reason the
design gives it (probe 261221-214745-90d29a).

**One blocking finding, B11, is a site of the ruled class.** D1 applies the owner rule only to an
`S` that exists. In user mode an absent `S` founds whoever the caller is (design 64, 205-207), so
root, with a user's `HOME` or `XDG_STATE_HOME` (`sudo -E`), creates a root-owned `S` inside that
user's home and serves from it. On macOS it creates a root-owned `C` too. Probe 261221-214746-1a9645
runs the model's own `found()` and shows it in both layouts. Release 1 refuses that start and writes
nothing. This is also the read that the 12-row readers list misses (question 3).

## Evidence I relied on

- Model job 261221-211453-97cdfe at 98abcff0: `RESULT pass`, with the design at 33,697 runs and 0
  failures, hosts 54/54, operator states 76,762/76,762, readers 162/162, and all 14 ablations
  failing. No design or model file changed between 98abcff0 and baeae03e, so it holds at the head.
- Round 4's probe 261221-202950-ca0465 (done, exit 0). Under an `S` that the caller cannot search,
  `exists(p)` throws `EACCES`, `exists(p, ec)` gives 0 with `ec` 13, and `symlink_status(p, ec)`
  gives type `none` with `ec` 13 and throws nothing. That is the primitive D1's helper names (design
  46-48). The journal's rerun, 261221-211455-d69fcf, runs the same script.
- Round 4's probe 261221-202952-462907 was cancelled. Probe 261221-214745-90d29a replaces it.

## What I checked myself

The scripts are in `.scratch/detent/review-quickstart-zero-config-design-r5/`; rerun them on a fix.

1. **Probe 261221-214745-90d29a** (`ablation_reasons.py`, pass). It runs every scenario of the
   model, in both layouts and with the principal and readers scenarios included. It prints each
   distinct failure for `none` and the five new ablations:
   - `history`: two host lines, "run, not refused S/authority.history" (Linux and macOS). This is
     the claimed reason.
   - `certmode`: 13,328 lifecycle lines, all `error EPERM`. They are raised only by `publish`'s key
     check (model 315-316), which is consensus `stage` refusing a key at `0644`
     (`admission_join.h:415-416`). This is the claimed reason.
   - `owner`: 2 principal lines (root's `--system` start runs, then the unit's start gets
     `EACCES`) and 12 reader lines (root meets "private configuration ownership", and root founds).
     This is the claimed reason.
   - `b9`: 4 reader lines. For another user and for root, `detent get --system` gives "refused no
     source, not read agent store", and `agent --status` lacks the generation line. This is the
     claimed reason.
   - `b10`: 98 reader lines. They are "error EACCES" for a read in another user's `HOME`, and "error
     cannot locate state directory" for every `HOME`-less read. This covers both claimed cases.
   - `none`: 0 lines.
2. **Probe 261221-214746-1a9645** (`root_user_mode.py`, fails, so B11). On the fresh user-mode host
   (`""` is the account's home), it runs the model's own `found()` with `euid` root:
   - Linux: the start runs. `S` and `S/founded` are root's, and the account's own start next is
     "refused S owned by root".
   - macOS: the start runs. `C`, `C/state` and `C/state/founded` are root's, and the account's start
     is "refused C/state owned by root".
   - The model's readers oracle answers "refused S owned by account" for the same case (user mode
     with `HOME`, root, fresh host, a start), so the model contradicts itself.

I read these, at baeae03e unless another commit is named:

- `git diff 6b303708 98abcff0` and `git diff --stat 98abcff0 baeae03e`; the design whole; the
  model's layout, `provision`, `publish`, `table`, `found`, `scenario_principal` and readers
  (1-110, 155-500, 820-1117); the journal's round 6.
- `src/detent_agent/main.cc:50-72,160-216,295-330,405-440`; `src/detent_cli/config.cc:40-140`;
  `src/detent_authority/main.cc:316-345`; `src/detent_authority/service_options.cc:48-85`;
  `include/detent/config_trust_internal.hh:130-180`; `src/detent_local/directory.cc:55-140`.
- `packaging/systemd/detent-agent.service`, `packaging/rc.d/detent_agent:10-25`,
  `packaging/rc.d/detent_authority:10-20` and `packaging/rpm/scriptlets/pre.sh:4`.
- `tests/release/services/lifecycle.sh:1-30,228-245`; `cli/detent-authority.exits`;
  `site/.../operations/authority.md:125-140` and `site/.../reference/cli/detent-authority.md:86-95`.
- Every caller of `default_state_dir` (`git grep`, below).

### 1. Closure of each finding

| Finding | Closed by | Holds | Notes |
|---|---|---|---|
| B9 | D3's last paragraph (design 115-128). Under `--system`, with nothing named, the generation directory is `default_agent_state_dir(true)` with no gate in `S`. The units make it `0755` (`detent-agent.service:15-16`; `rc.d/detent_agent:19` `install -d -o detent -g detent -m 0755 /var/db/detent-agent`). C5 adds it beside `main.cc:67-68`, whose release 1 default needs `managed`. A `--system` read never launches the agent (`main.cc:323`, `!g_settings.system`), so nothing else is needed. Release 1 refuses at `main.cc:302-303` and omits the line at `:198` | Yes | C5's check (design 446) and C7's unprivileged login-user check (448) pin it. D3's managed default stays the account's. |
| B10 | D1 (design 35-54): the candidate is read wherever no main file is found, `--status` included. One helper locates `S` without throwing, `lstat`s it, requires a directory owned by the effective user, and uses `symlink_status(p, ec)` inside; anything else is absent. The readers table rows 361-362 apply it to the start and to `--status` | Yes, for an `S` that exists | Probe ca0465 shows the primitive. B11 is the absent-`S` site. N25 is an `S` that is a link or a file. |
| N19 | Certificates `0600`: path table 186, File Permissions 337-338, Security 474-476 | Yes | The `certmode` ablation fails with `EPERM` only. |
| N20 | C3, C4, C5 and C7 file sets name the CMakeLists and the workflows (design 430-434) | Yes | |
| N21 | D1 row 61: a start beside another user's `S` is refused `EX_CONFIG` naming the owner, before any read | Yes, under `--system` and for an `S` that exists | B11 is the same principal in user mode with `S` absent. |
| N22 | Row 63 reads both store names; C3's check names each (444) | Yes | The `history` ablation fails as claimed. |
| N23 | Lifecycle preamble 174-177; step 2 through `provision_directory` (205-207) | Yes | |
| N24 | Readers row 372; C7's caveats (434) | Yes | |

### 2. Question 3: does the 12-read list miss a read?

It misses one. Step 2, `provision_directory(S, 0700)` on an absent `S` in user mode (design 205-207),
reads and writes `S`'s ancestors, and the owner rule is never applied to them. Row 64 ("the
caller's, or absent in user mode", design 64) founds there for any caller. That is B11.

I found no other missed read:

- `default_state_dir` has one caller, `default_agent_state_dir` (`config.cc:78-86`), and that has
  one caller, `main.cc:68` (row 371).
- The relay reads no `S`.
- The reader library takes explicit paths (`src/detent_reader`).
- `detent`'s only reader command, `get`, goes through `process::load` (`main.cc:425-433`), which is
  row 367's gate.
- `git grep` for the state paths outside `docs/design`, `.campaign` and `site` finds only the docs,
  the units and `lifecycle.sh`.

### 3. Question 4: does N21's owner rule break a legitimate root `--status`?

No. A hand-written host keeps release 1's answer: row 58 runs before the owner rule. Release 1's
services test runs `detent-authority --status --system` as root on such a host
(`lifecycle.sh:19,238`), and that is unchanged. On a founded host, root could not read the
account's main file even without the rule, because `read_private_configuration` admits only
`st_uid` 0 or the effective user (`config_trust_internal.hh:155`, through `load_status_target`,
`service_options.cc:71-72`). The `owner` ablation shows that refusal.

What root gets with the rule is release 1's no-file answer: a plain-HTTP probe
(`cli/detent-authority.md:89`), which on a founded HTTPS authority prints `not reachable` and
exits 1 (`main.cc:335-336`) while the authority serves. That is misleading but not a regression
(N26).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B11 | yes | defect | this branch | D1's owner rule covers only an `S` that exists: row 61 applies to "another user's" `S`. Row 64 founds when `S` is "the caller's, or absent in user mode", and step 2's `provision_directory(S, 0700)` creates every missing ancestor at the caller's identity (design 64, 205-207). It checks no owner (`directory.cc:86-112`: `mkdirat`, then `fchmod` to the mode). Root's lookup locates `S` from `XDG_STATE_HOME` or `HOME` (`config.cc:55-63`), so with a user's environment (`sudo -E`, or a sudoers that keeps `HOME`) and no `S` yet, root founds inside that user's home. On Linux it creates `~/.local/state/detent` (and `~/.local/state` when absent), root's and `0700`. On macOS it creates `C` itself, `~/Library/Application Support/Detent`, root's and `0700`. It then serves a root authority on 127.0.0.1:8317. Afterwards the user's own start is refused naming root (row 61). On Linux the user's release 1 agent can no longer create its default store `S/agent` (`main.cc:67-68`, `config.cc:78-80`). On macOS every user-mode lookup's `exists(C/<file>)` throws `EACCES` (`config.cc:101,128`), so release 1 invocations that work today fail with a filesystem error, `detent get NAME --generation-dir P` among them. Release 1 refuses that start (`main.cc:128`, 64) and writes nothing. The design's own readers oracle expects a refusal here (model 951-975: root is "foreign" in user mode), and its lifecycle founds: the model contradicts itself. This is the read the 12-row list misses. | Probe 261221-214746-1a9645 (fails in both layouts); the lines cited | Make the owner rule cover an absent `S`. An absent `S` is the caller's only when its nearest existing ancestor is owned by the effective user; otherwise the start is refused `EX_CONFIG` naming that ancestor and its owner, before any write, as row 61. Every other read already treats an absent `S` as absence. In the model, `table` applies the rule to `S`'s nearest ancestor, `scenario_principal` gains this user-mode host in both layouts, and the readers oracle's (user mode, root, fresh) answer must equal the lifecycle's. In C3, a test as root (the CI container) with `HOME`, and separately `XDG_STATE_HOME`, naming a directory another user owns and no `S`: the start exits 78 naming the owner, and that directory is entry for entry as before. | S is the caller's (founding principal) | |
| N25 | no | gap | this branch | D1's table has no row for an `S` that is a link or a file. `lstat` succeeds, so row 60 does not apply; the helper "requires a directory", so row 62's "the caller's" does not apply either; and row 64 is only for an absent `S`. `provision_directory` opens the final component `O_NOFOLLOW` (`directory.cc:89-90`) and fails there. Release 1's agent follows a link at `S`, because `S` is an intermediate component of `S/agent`. A user with a linked `~/.local/state/detent` gets an unspecified answer from a start. Every other read is absence, which is release 1's answer. | Design 46-65; `directory.cc:86-90` | Add a row: refused as release 1 (64), or a link to a directory the caller owns treated as that directory. One C3 check. | S is the caller's (founding principal) | |
| N26 | no | nit | this branch | Root's `--status --system` on a founded host prints `not reachable` and exits 1 while the authority serves. With no main file it probes plain HTTP (`cli/detent-authority.md:89`; `main.cc:335-336`). Nothing that worked before breaks (question 4). | The lines cited | Options. (a) Keep it, and have C6 and C7's pages say that root's answer is the no-file one and give `sudo -u detent` (design 327-331 already gives it); I recommend this. (b) Let `--status` read a founded main file's publisher address and CA as root. That loosens the main-file ownership rule, so it is the owner's call. | founding additive | |
| N27 | no | nit | this branch | The readers scenario is an oracle. `design_read` (model 951-1001) restates the design's answers and branches on `ablate`, so its `b9`, `b10` and `owner` failures show that the table changes, not that the mechanism does. It never consults the lifecycle and disagrees with it on B11's case. C3 and C5's tests carry the proof. | Model 951-1053; probe 261221-214746-1a9645 | Derive the readers' start answer from `found()`/`table`, or state that it is an oracle. | model fidelity | |
| N28 | no | nit | this branch | Design 29-30 and 388-389 give macOS's `S` as `C/state` unconditionally. `XDG_STATE_HOME`, when set and absolute, wins on macOS too (`config.cc:55-56` come before the Apple branch). | `config.cc:55-63` | Say "macOS, without `XDG_STATE_HOME`, `C/state`". | founding lifecycle | |
| B9 | no | defect | this branch | Closed (table 1). | Design 115-128; probe 90d29a (`b9`) | C5, C7 checks | default managed path additive | |
| B10 | no | gap | this branch | Closed for an `S` that exists (table 1). B11 and N25 are the remaining sites. | Design 41-54, 361-362; probes ca0465 and 90d29a (`b10`) | C3 checks | founding additive | |
| N19 | no | defect | this branch | Closed. | Design 186, 337, 474; probe 90d29a (`certmode`) | C3 `stat` check | founded file modes | |
| N20 | no | gap | this branch | Closed. | Design 430-434 | | split complete | |
| N21 | no | defect | this branch | Closed for an existing `S`. B11 carries its user-mode, absent-`S` site. | Design 61; probe 90d29a (`owner`) | C3 container check | system founding principal | |
| N22 | no | gap | this branch | Closed. | Design 63, 444; probe 90d29a (`history`) | C3 check | lost configuration | |
| N23 | no | nit | this branch | Closed. | Design 174-177, 205-207 | | founding lifecycle | |
| N24 | no | nit | this branch | Closed. | Design 372, 434 | C7 caveat and bottle e2e | packaging one layout | |
| N8 | no | defect | main | A hunt candidate, unchanged: the lookup's fallback to the system file. | Journal "Hunt candidates" | Hunt row for the lead | system configuration fallback | |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

B11's class is the converge ruling's own: founding touching a name it does not own, where `S` must
be the caller's. Founding in user mode has created its directory at the caller's identity since
revision 1, first in `C` and since revision 5 in `S`; revision 6's owner rule left the absent-`S`
case open.

## Not run

- CI at baeae03e was still running when this round ended (`campaign status`). The quest's diff is
  design-only, plus main's one test file.
- B11's reachability through `sudo` depends on the sudoers in use. I did not run anything as root,
  and this machine's `/etc/sudoers` cannot be read. `sudo -E`, or `--preserve-env` with `HOME` or
  `XDG_STATE_HOME`, reaches it on any system. The model run is the evidence of the behavior.
- Nothing is built. Every test named belongs to C3, C5 or C7.
- systemd, launchd, rc.d and brew services were not run.
- Session title: this is a subagent run, not a `claude -n` session.
