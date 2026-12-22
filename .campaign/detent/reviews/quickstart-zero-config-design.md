# quickstart-zero-config review: design

Commit: e30438eeb0047409d845c7db8e49815e84be47f6
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The check of revision 2's fixes (design at 775fa666, model at d50ca886, journal at e30438ee) against
round 1's CHANGES at 01a7587e, under D238-D241 and the freeze rules (rc5 D3 and D5, D209, D236).
`git diff 01a7587e..e30438ee` touches only the design, its model and the journal. Each of B1-B6 is
closed at the sites round 1 named. One new site of B1 and B2's class blocks: D1 founds over a
configuration directory that already holds an operator's `managed.json` or `producer.json` and
replaces it (B7, probe 261221-184737-8e6432). Its class is round 1's "founding lifecycle", so it
opens the converge item. N9-N16 are notes; N9 and N11 belong in C7's and C1/C3's quest files.

## Evidence I relied on

- Model job 261221-182509-903e66 (at d50ca886, exit 0, 15 s): the design 10,837 runs, 0 failures,
  the lost configuration its only refusal; each ablation fails (lock 32,435 failures, seed 1,570,
  order 746, lastsync 14, cleanup 10,195). The model is byte-identical at e30438ee (d50ca886..e30438ee
  changes the design's line 108 and the journal), so the job stands for this head. I read the model
  whole against the real sequence: its `publish` is consensus's (`admission_join.h:405-456` at
  514f0086: stage and sync every file, rename each, the last after a directory sync, then a final
  sync; a failure removes the staged files); a kill keeps every operation, a power loss drops any
  subset of each directory's unsynced operations; the lock is taken after step 1's directories and
  held to the last write; every start, a second one included, reads the table under it.
- Round 1's probe 261221-174422-69d1d2 (cases A-E): no code changed since 01a7587e, so its release 1
  results hold here.

## What I checked myself

Probe job 261221-184737-8e6432,
`.scratch/detent/review-quickstart-zero-config-design-fix/founding_over_operator_files.py` (it loads
the model from the job's checkout; rerun it on a fix):

1. The design's `found` on four hosts D1's table admits (no main file, no `S/authority` entry) whose
   `C` already holds an operator's client file: a user agent host (`C/managed.json`), the same with
   its store `S/agent`, a system agent host (`/etc/detent/managed.json` beside root's
   `detent-agent.json`, an empty `S`), a producer host (`C/producer.json`). Each founds (`run`) and
   replaces the operator's file with the founded one; the model's own `check` reports `stale client`
   on each (a reader saw the operator's value, which the commit no longer holds). The model never
   starts from such a state.
2. A copy of `found` with the guard off reproduces the model's report line for line.
3. The guard on (no main file, no seed, and any of `authority-secrets.json`, `managed.json`,
   `producer.json` in `C`: refused): the model's whole suite still holds, 10,837 runs and 0
   failures, the same count as the model's own run, so the guard changes no crash or two-start path;
   the lost configuration is still refused and each ablation still fails. No crash state holds a
   client file without the seed or the main file. The four hosts are refused, their file unchanged.

The job ran at e30438ee, exit 0 in 19 s, `PROBE pass`.

Read for the named risks, at e30438ee unless named: the design and model whole; consensus
`admission_join.h:370-450,665-810` (publish, `Issuer`'s one-year `valid` default, `Joined::save`);
Xapiand master 0bb3ca326 `src/cluster/identity.cc:45-63,232-389` (the founder's `Issuer` at `:373`
with the default `valid`, no renewal anywhere in `src/` at 0bb3ca326 or master b4eaca563) and
quest/xapiand/cert-renewal 7b442816a (`identity.h:124-127`, `docs/design/cluster-membership.md:194-207,
261-343`: one-year leaves renewed at 2/3 with the same key, the CA key online); reactor f3775667
`reactor_tls.h:344-385` and `docs/API.md:103-104`; http 2c2e6880 `http_asio/response.h:84-92`;
`src/detent_cli/config.cc`, `include/detent/config_trust_internal.hh`, `src/detent_agent/main.cc:30-345`,
`src/detent_authority/main.cc:1-133,318-380`; the systemd, launchd and rc.d templates, the RPM file
list and `detent-agent.json`, the formula; `site/.../operations/services.md`, File Permissions
(`reference/configuration.md:161-188`); `cli/detent-authority.exits`; PLAN.md D3, D5 (rc5 at
91ab11c0), D209, D210, D236, D238-D241.

## B1-B6

1. **B1, founding lock: closed.** An exclusive `flock` on `S/founding.lock` from the table read to the
   last write; a second start blocks and reads the table again, so it runs from the winner's files
   and loses the per-port pid lock as release 1 does (design 87-88). The model's two-start scenario
   finds mixed foundings and stale clients without the lock. C3's test: two starts held at a hook
   between the table read and the first write (design 195).
2. **B2, crash model: closed.** The identity is one publish with the seed last, the configuration one
   publish with the main file last as the commit, the seed unlinked only after; the table resumes
   from the seed, redoes without it, and refuses only a lost configuration, keyed on `S/authority`,
   so `S/agent` never blocks (design 89-113). The model checks every kill point with a killed
   restart and power loss with any lost subset; the seed, order, lastsync and cleanup ablations each
   fail. C3's tests: a kill at each write then a restart; `S/agent` alone (design 195).
3. **B3, system founding: closed.** Per platform, who creates `C` and `S`, owners and modes, the
   units' changes (no `--config`, `ReadWritePaths=/etc/detent`, `RestartPreventExitStatus=78`),
   `sudo -u detent` for `set` and `--status` (plain `sudo` refused by the private reader,
   `config_trust_internal.hh:154-156`), and the security delta: a detent-owned `/etc/detent` lets the
   account replace root's `detent-agent.json`, which root and every user then refuse (owner neither
   root nor them), so it gains nothing (design 115-137). C3 founds as the account in an RPM
   container; C7 runs the package e2e. N13 for launchd and rc.d.
4. **B4, certificate lifetime: closed** by round 1's second option, stated: the founded leaf lives to
   the CA's notAfter and nothing renews, `pki check` and renewal-at-start are gone, nothing reads
   `ca.key` after founding (design 75-83, 205-207, 241-242, 255). Its check is missing (N11) and the
   warning D7 cites does not exist in Detent (N12). The lead's question is answered below.
5. **B5, default managed path: closed.** D3 applies only when neither a managed file nor a
   generation directory is named and `C/managed.json` exists (the system one under `--system`, no
   fallback): case B stays an instant answer, case C is untouched, case E keeps exit 1 and gains its
   generation line, and the empty-`HOME` "no source" row is unchanged (design 44-54; C5's checks,
   design 197).
6. **B6, packaging: closed** for the formula (its service without `--config`, D3 finding
   `C/managed.json`), the package e2e (`run_e2e.py --installed`, a CI job) and the page's step 6 (an
   unsupervised agent serves its last generation; release 1's rule kept, the owner's call noted)
   (design 186, 199, 278-283, 296-297). The RPM's own `detent-agent.json` is a second site, which
   C7's e2e catches (N9).

## The lead's question: a ten-year leaf under D239

An interim, not a second way. There is one issuance path: C1's `found_node` passes `valid` to
consensus's `Issuer`, whose parameter Xapiand's founder leaves at its one-year default
(`admission_join.h:681`; Xapiand `identity.cc:373`); Detent passes the CA's remaining life. Renewal is
absent, not different: Xapiand master renews nothing either; M8 is on the blocked cert-renewal
branch. Nothing frozen pins the lifetime: rc5 D3's list has no certificate field, D236 freezes
operator inputs, and M8 reads L from the certificate itself (cluster-membership.md:265-266), so
adopting it later renews a ten-year leaf at 2/3 of its own life, or a release founds shorter
leaves, through the same files and names, with a timer and a context reload (http holds one
context, `http_asio/response.h:88`) as additions. Two conditions keep it an interim (N16): Contracts
must not freeze the leaf's validity, and since M8 renews with the CA key online while Security step
3 takes `ca.key` off the host, the renewal quest must treat a host without `ca.key` as one that keeps
its leaf.

The security cost on one host: none against anyone who can read `S/identity`, since `ca.key` sits
beside `node.key` with the same owner and mode, and its holder mints any leaf. Against a leak of
`node.key` alone (the serving process's memory, a core dump, a backup made without `ca.key`), a local
user holding it who binds 127.0.0.1:8317 while the authority is down impersonates the authority
until the leaf expires: ten years instead of one, collecting the agent's token and the `*` producer
token from `detent set`.
A one-year leaf under M8 would not end that window either: M8 renews the same key
(cluster-membership.md:269-272, 341) and every renewed certificate is presented to any client, so
only key rotation or CA replacement ends it, and neither design rotates. The cost that is real is
N12: CA and leaf expire together at ten years with no warning.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B1 | no | gap | this branch | Closed: the founding lock and the loser's re-read. | design 87-88, 107-113; model job 261221-182509-903e66 (lock ablation) | C3's two-start hook test (design 195) | founding lifecycle | |
| B2 | no | gap | this branch | Closed: write order, seed, main file last as the commit, the state table, D1 keyed on `S/authority`. | design 89-113; model job 261221-182509-903e66 (kill, power, killed restart; four ablations) | C3's kill-at-each-write and `S/agent` tests (design 195) | founding lifecycle | |
| B3 | no | gap | this branch | Closed: system founding per platform, the units' changes, the operator's commands, the security delta. | design 115-137; `packaging/systemd/detent-authority.service:9,15-17,21`; `packaging/rpm/cpack.cmake:52`; `config_trust_internal.hh:154-156` | C3's RPM-container founding; C7's package e2e | system founding | |
| B4 | no | gap | this branch | Closed by round 1's second option: the leaf to the CA's notAfter, nothing renews; an interim under D239 (above). | design 75-83, 205-207, 241-242, 255 | N11, N12, N16 | certificate lifetime | |
| B5 | no | defect | this branch | Closed: the default only when neither a managed file nor a generation directory is named and `C/managed.json` exists; no fallback. | design 44-54, 197; probe 261221-174422-69d1d2 cases B, C, E | C5's four checks | default managed path additive | |
| B6 | no | gap | this branch | Closed for the formula, the package e2e and step 6; the RPM's file is N9. | design 186, 199, 278-283 | C7's package e2e | packaging one layout | |
| B7 | yes | defect | this branch | D1 founds whenever the main file is absent and `S/authority` holds nothing, and step 3's publish renames over `managed.json`, `producer.json` and `authority-secrets.json`. An agent host holds `C/managed.json` for its remote authority (release 1's system layout keeps `/etc/detent/managed.json`; D3 makes `C/managed.json` every agent host's default, Security step 2), so one start of the authority there (the RPM installs its unit; step 6 and services.md enable both) replaces the agent's credential and address with a local founding's: the production token is lost and the agent follows a new cluster. D240 founds when the service "finds no configuration and no state". The model's own invariant (no reader sees a value the commit does not hold) fails from this state, which it never starts from. | probe 261221-184737-8e6432 part 1; `quickstart-zero-config-model.py:134-181`; consensus `admission_join.h:441-447` (each staged file renamed over its name); design 25-30, 95-96, 99-105, 279; `site/src/content/docs/operations/services.md:29,51`; PLAN.md D240 | A table row: no main file, no seed, and any of `authority-secrets.json`, `managed.json`, `producer.json` in `C`: refused `EX_CONFIG`, naming the file, nothing written. No crash state reaches it (founding writes `C`'s files only once the seed is durable and unlinks the seed only after the main file is), as probe part 3 shows over the model's whole suite; add the state to the model. C3 test: a `C` holding only an operator's `managed.json`, in user mode and as the account in the RPM container, exits `EX_CONFIG` and leaves it byte-identical. | founding lifecycle | the user site always; the `--system` site round 1's fix (D240) |
| N1 | no | gap | this branch | Folded: concurrent first reads, the 180 s wait, `--system` reads start nothing. | design 168-171 | | read-started agent | |
| N2 | no | gap | this branch | Folded: C4 after C5, pin bumps, rc5-operator-values rows, the documents, C7, all before the tag. | design 175-189 | | split complete | |
| N3 | no | gap | this branch | Folded: the `control.sock` row, consensus not pki and why, one prefix builder, C2's check. | design 61-73, 180-181, 194, 247-262 | | one mechanism with Xapiand | |
| N4 | no | gap | this branch | Folded: `fenced_session` exits 1 naming the remedy; C4 checks it. | design 214-216, 196 | | producer session recovery | |
| N5 | no | nit | this branch | Folded in D1; C3's checks list lacks "`--status` never founds" and "an explicit absent `--config` stays refused": add them. | design 30-37, 195 | C3 checks | founding lifecycle | |
| N6 | no | nit | this branch | Folded: the fixed principal `agent`. | design 159, 168 | | founded credentials valid | |
| N7 | no | nit | this branch | Folded: `C` holds secrets, on the page and in Security. | design 226, 273 | | secrets placement | |
| N8 | no | defect | main | Hunt row as before; on the Quick-start's RPM path it is N9. | as round 1 | hunt row | system configuration fallback | |
| N9 | no | gap | this branch | On an RPM host the user-mode first run fails at `detent get`: with no user `detent-agent.json` the lookup reads the RPM's `/etc/detent/detent-agent.json`, whose `managed_path` names `/etc/detent/managed.json`, so D3's default never applies and the read starts an agent on a file the user cannot open (N8). C7's own check (the page's blocks in user mode on the installed RPM) would fail as designed, while the design keeps the file ("so the system agent needs no change"). | `src/detent_cli/config.cc:99-102`; `src/detent_agent/config.cc:64`; `src/detent_agent/main.cc:65-68,323`; `packaging/rpm/config/detent-agent.json`; `packaging/rpm/cpack.cmake:24-25,53`; design 127-128, 199 | C7 drops the RPM's `detent-agent.json`: under `--system` D3's default reads `/etc/detent/managed.json` without it, and no user read inherits it. Never by narrowing the lookup's fallback (release 1's, D236). C7's user-mode RPM e2e is the test. | packaging one layout | |
| N10 | no | gap | this branch | D1 now defines `C` as "the user one, or the system one under `--system`", dropping revision 1's "(user, else system)". In user mode the lookup reads the system main file when the user's is absent and release 1 runs from it, so founding must stay where `main.cc:128` refuses (neither file exists); read literally, D1 would found a user authority beside a system file release 1 runs from. | `src/detent_cli/config.cc:99-102`; `src/detent_authority/main.cc:66-80,128`; design 21-30; revision 1's D1 | D1: founding runs when the lookup finds no main file, user else system, and writes the user `C`; C3 test: a user-mode start with only a system main file present runs from it as release 1. | founding additive | round 1's fix |
| N11 | no | gap | this branch | B4's fix has no check: C1's and C3's checks name SANs, the backdate and modes, not the leaf's notAfter, and `Issuer` defaults `valid` to a year, so an implementation keeping the default ships B4's one-year cliff unannounced. | design 193, 195, 205-207; consensus `admission_join.h:681` | C1: `found_node` to the CA's notAfter gives equal notAfters; C3: the founded `node.pem`'s notAfter equals `ca.pem`'s. | certificate lifetime | |
| N12 | no | defect | this branch | Nothing warns before the CA and the leaf expire together: reactor's `expiry_warning` is a constant and `seconds_to_expiry` a helper its servers call, and Detent calls neither (no match in `src/` or `include/`); a restart after expiry is refused at configure. D7 and the Shared table cite reactor's warning as Detent's. | design 77-78, 255; reactor `reactor_tls.h:344-350,378-385`, `docs/API.md:103-104` | The authority logs its certificate's `seconds_to_expiry` against `expiry_warning` at start (one reactor call; M8's 5/6 rule when it lands), or the design says nothing warns; a C3 check with a test-only short CA life. | certificate lifetime | |
| N13 | no | gap | this branch | The lost-configuration refusal (`EX_CONFIG`) stops systemd (`RestartPreventExitStatus=78`), but launchd (`KeepAlive` true, every 5 s) and rc.d (`daemon -r`) restart it forever. | `packaging/launchd/org.detent.detent-authority.plist:7-8,24-25`; `packaging/rc.d/detent_authority:22`; design 122 | The page says the refusal repeats in the log until the operator acts, or C7 picks launchd and rc.d settings that stop on it. | system founding | |
| N14 | no | gap | this branch | Step 6 pairs a brew-supervised agent with "the authority by `--daemonize` or the launchd templates"; the templates run the authority under `--system` as `_detent`, founding `/Library/Application Support/Detent`, while the brew agent reads the user's `C/managed.json` (D3, no fallback): two layouts. | design 280-281; `packaging/launchd/org.detent.detent-authority.plist:13-16,26-27`; `src/detent_cli/config.cc:68-70` | The page gives each platform one mode for both daemons: user (the brew agent, a `--daemonize` authority a reboot stops) or system (both templates). | packaging one layout | |
| N15 | no | nit | this branch | "Two first starts, every schedule, either killed" overstates the model: it enumerates the first 8 scheduling choices (alternating after) and kills one start at every fourth step; the exhaustive kill scenario and the lock carry the rest. | `quickstart-zero-config-model.py:283-296`; design 108-109 | Say so. | founding lifecycle | |
| N16 | no | gap | this branch | B4 as an interim: Contracts lists the leaf's validity as if frozen, and Security step 3's "`ca.key` off the host" binds a later renewal. | design 205-207, 241-242 | Contracts: the founding default, which a release may shorten (M8); the renewal quest keeps the leaf of a host without `ca.key`. | certificate lifetime | |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

## Not run

- Nothing is built; B7, N10 and N11's tests are C3's and C1's. N9 rests on the lookup's code and the
  RPM's file list: this host is macOS, and I wrote nothing under `/Library/Application Support`.
- systemd, launchd and rc.d at runtime, so `RestartPreventExitStatus`, `ReadWritePaths` and the
  units' start order rest on the unit files (C7's e2e runs them).
- `campaign status` shows no CI run and no docs check at e30438ee; a design-only diff, not examined.
- The model's `found` is not the C3 code; its fidelity is my reading of consensus's publish, not a run
  of the real sequence.
- Session title: this is a subagent run, not a `claude -n` session.
