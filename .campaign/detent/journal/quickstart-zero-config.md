# quickstart-zero-config: journal

State: ready for review (design and model at 012d50a5, job 261221-190421-f4bed3)
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 3: the fix check's CHANGES (B7 blocking, N9-N16) and the lead's ruling (founding never
  replaces a file it did not write) folded into revision 3 at 012d50a5: D1's table, "Founding
  lifecycle" (unlocked refusal reads before step 1), the model's guard, late-start scenario and
  eight refusal hosts.
- Round 2: the design review's CHANGES (`.campaign/detent/reviews/quickstart-zero-config-design.md`,
  B1-B6, N1-N8) folded into `docs/design/quickstart-zero-config.md` revision 2, with the founding
  model `docs/design/quickstart-zero-config-model.py`. Owner answers D238-D241 folded (D240 into D1,
  "Founding lifecycle", "System founding").

## Next

1. Design re-check (lens `design`) of revision 3: B7's fix and N9-N16.

## Findings folded

| Finding | Class | Section of the design | Settled by |
|---|---|---|---|
| B1 founding lock | founding lifecycle | "Founding lifecycle" (flock on `S/founding.lock`, the loser re-reads) | model job 261221-182509-903e66: two starts, every schedule, either killed; `--ablate lock` fails (mixed foundings) |
| B2 crash model | founding lifecycle | "Founding lifecycle" (write order, seed, main file last as commit, state table: resume or redo, never refused but a lost configuration); D1 keyed on `S/authority` | model job 261221-182509-903e66: kill at each step then a killed restart; power loss with any unsynced subset; ablations `seed`, `order`, `lastsync`, `cleanup` each fail |
| B3 system founding | system founding | D1, "System founding" (per-platform owners, units drop `--config`, `ReadWritePaths`, `RestartPreventExitStatus=78`, `sudo -u detent`, security delta, lost options) | C3's RPM-container test, C7's package e2e (text round: no runtime here, macOS host) |
| B4 certificate lifetime | certificate lifetime | D7 (leaf lives to the CA's notAfter, nothing renews while running, the reason), Contracts, Security step 3, Shared (no `pki check`) | text: no mechanism to model |
| B5 default managed path | default managed path additive | D3 (only when neither managed file nor generation directory is named and `C/managed.json` exists; system under `--system`, no fallback) | probe 261221-174422-69d1d2 cases B, C, E (the reviewer's) fix the release 1 behavior kept; C5's four tests |
| B6 packaging | packaging one layout | C7 in Changes (formula runs the agent on the founded layout, units, RPM, package e2e), Quick-start step 6 (reboot, unsupervised agent) | C7's package e2e job |
| N1 read-started agent | text | "First run", last paragraph | probe 261221-174422-69d1d2 cases C, D |
| N2 split complete | text | Changes: C4 after C5, pin bumps in C2/C3, rc5-operator-values rows, C6's documents, C7, all before the tag | text |
| N3 one mechanism | text | D5 (control.sock row), D6 (consensus, not pki, and why), C1 (one SPIFFE prefix builder), C2 check, Shared table | text |
| N4 producer session | text | Contracts, `detent set`: exit 1 and the remedy; C4 check | text |
| N5 founding placement | text | D1 (`run`, not `process::parse`; `--status` never founds; explicit absent `--config` refused) | C3 tests |
| N6 long hostname | text | First run (fixed principal `agent`) | text |
| N7 secrets placement | text | Security; Quick-start step 2 | text |
| N8 system configuration fallback | main defect | not in the design: hunt candidate below | hunt row for the lead |

Round 3 (review at e30438ee):

| Finding | Class | Section of the design | Settled by |
|---|---|---|---|
| B7 founding over an operator's file | founding lifecycle | D1 (the guard row, `C`'s other files named, "a refused start writes nothing"), "Founding lifecycle" (the unlocked reads before step 1 and their order; no crash state holds `C`'s files without seed or main), C3's checks | model job 261221-190421-f4bed3: hosts scenario, eight hosts refused naming the file, every entry unchanged (the review's four, plus `detent-agent.json` alone, `detent-relay.json`, secrets, lost configuration); `--ablate guard` fails (founds, writes); late scenario (82,251 read placements) never refuses beside a founding; `--ablate readorder` fails (refuses) |
| B7 class sweep | founding lifecycle | sites: the refusal under the lock (same rows, `refusal()` shared), the resume row (seed present admits `C`'s files), the lost-configuration row (now before any write), the user-mode lookup's system main file (N10) | model: one `refusal()` serves both reads; kill/power/two scenarios hold with the guard |
| N9 RPM `detent-agent.json` | packaging one layout | "System founding" (C7 drops it; kept, D1 would refuse and user reads inherit it); Changes C7 and its check | C7's user-mode RPM e2e |
| N10 user-else-system main file | founding additive | D1 (the main file is the lookup's; founding only where `main.cc:128` refuses; writes the user `C`) | C3 check |
| N11 notAfter check | certificate lifetime | Changes checks C1, C3 | C1, C3 tests |
| N12 expiry warning | certificate lifetime | D7 (at start, `seconds_to_expiry` under `expiry_warning`, any `publisher_tls` certificate), C3 scope and check, Shared table | C3 test with a short-lived hand-written certificate |
| N13 launchd/rc.d restart loop | system founding | "System founding", Quick-start step 6 (the refusal repeats in the log) | text |
| N14 one mode per platform | packaging one layout | Quick-start step 6 | text |
| N15 model's schedules overstated | founding lifecycle | "Founding lifecycle", the model paragraph; the model's docstring | text |
| N16 validity not frozen | certificate lifetime | Contracts (founding's default, a release may shorten), D7 (renewal quest keeps a host without `ca.key`) | text |
| N5 C3 checks | founding lifecycle | Changes C3 (`--status` never founds; explicit absent `--config` refused) | C3 tests |

Not folded: N8 (main, pre-existing: the lookup's system fallback; hunt row below, and C7's N9 fix
removes it from the Quick-start's RPM path). N1-N4, N6, N7 were closed in round 2.

## Hunt candidates

- N8 (main, pre-existing): on an RPM host a user-mode `detent get NAME` with no user
  `detent-agent.json` reads `/etc/detent/detent-agent.json` (`src/detent_cli/config.cc:99-102`),
  inherits its `managed_path` with `system=false` (`src/detent_agent/main.cc:65-68,323`), and starts a
  private agent that cannot open the service's `0600` managed file; the read fails with a startup
  error instead of pointing at `--system`. Class: system configuration fallback.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/quickstart-zero-config.md`: "## First run" |
| A2 | `docs/design/quickstart-zero-config.md`: "## Changes" |
| A3 | `docs/design/quickstart-zero-config.md`: "## Security" |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

Jobs, round 3: 261221-190421-f4bed3 at 012d50a5 (the model as committed): passed (exit 0, 29 s): the design 94,648 runs (82,251 of them the
late-start reads), 0 failures, 8/8 refusal hosts refused naming the file with every entry
unchanged; each ablation fails: lock 32,401, seed 1,766, order 866, lastsync 14, cleanup 11,723,
guard (7/8 hosts founded over, files written), readorder 75,144 (a start beside a founding refuses).
Supersedes the reviewer's probe 261221-184737-8e6432 (its four hosts are among the eight).

Jobs, round 2: 261221-182509-903e66 at d50ca886, passed (exit 0, 15 s): the design 10,837 runs, 0 failures, the
lost configuration the only refusal; ablations fail as expected: lock 32,435 (mixed foundings,
stale clients), seed 1,570 (stale clients), order 746 and lastsync 14 (partial load), cleanup
10,195 (seed left). Examined: the reviewer's probe 261221-174422-69d1d2.

## Result

Design only: `docs/design/quickstart-zero-config.md` revision 2 and its model
`docs/design/quickstart-zero-config-model.py`. First run: `detent-authority --daemonize`, `detent
set NAME DEFINITION`, `detent get NAME`, in user mode or as a system service. Implementation quests
C1-C7 in its Changes.

## Rulings I made

- The founding model lives at `docs/design/quickstart-zero-config-model.py`, beside the design, as
  `dense-distribution-model.py` does: outside the quest's listed file set, the design's own
  companion; the lead may move it.
- Founding resumes from a seed (`S/identity/founding.json`) rather than redoing: a redo after a kill
  between the client files' rename and the main file's would hand a reader that already started an
  agent tokens and a CA the authority never uses (the model's `seed` ablation).
- An explicit `--config` naming an absent file stays refused (release 1): the units drop `--config`
  instead, so a mistyped path never founds.
- Under `--system` founding creates neither `C` nor `S`: the package does, owned by the account
  (`/etc/detent` becomes `detent` `0755`); the operator acts as the account (`sudo -u detent`).
- The founded leaf lives to its CA's notAfter (D7), so no renewal or TLS reload is needed before
  the tag; online renewal is a later consensus quest lifting Xapiand's `renewal_times`.
- Homebrew's one service supervises the agent: a stopped agent serves stale values silently, a
  stopped authority fails `detent set` loudly (exit 75).
- The founded agent principal is the fixed `agent` (N6).
- `C`'s guarded names are every name founding writes there plus every name release 1 reads there
  (`detent-agent.json`, `detent-relay.json`), per the lead's ruling; `S` (macOS `C/state`) and
  `founding.lock` are not among them.
- The refusal rows are read once more before step 1, unlocked, in the order `C`'s files,
  `S/authority`, seed, main file, so a refused start writes nothing (not even `S` or the lock);
  that order is the only one a concurrent founding cannot trip (the model's `readorder` ablation).
- The expiry warning is at start only, on every `publisher_tls` certificate (one path for founded
  and hand-written); a running-time warning needs a timer, which M8 brings.
- Session title: this run is a subagent, not a `claude -n` session.
