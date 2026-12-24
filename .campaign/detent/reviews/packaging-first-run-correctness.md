# packaging-first-run review: correctness

Commit: 672b1b05
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

None terminal. At review time the branch's RPM run 51274881628 (package-e2e included), Bottles run
51274881408, CI run 51274882485 and Release services run 51274881688 were running or queued, and
A2's job 261223-012132-678e06 was queued; only Docs 51274881691 had passed. The head is now
ccf087f5, which adds only the journal. Nothing below depends on those runs: the findings come from
the code at 672b1b05 and cite `file:line`. If package-e2e or a launchd/systemd leg fails, that failure
is a separate blocking finding until its cause is found.

## What I checked myself

1. Exit codes against restart policy (risk 1), from the code. `detent-authority` exits 78 on
   `config_error` (src/detent_authority/main.cc:532-534): a foreign `S` (main.cc:146,
   founding.cc:362), a lost configuration or a bad `S/founded` (founding.cc:369), a failed founding
   step, and an absent system `S` (provision_state_dir's `open_directory`, config.cc:158-171).
   Under systemd those stop. It exits 64 (`usage_error`) where `S` is present but cannot be searched
   (main.cc:147-149, founding.cc:363-366), and 1 or 75 otherwise; systemd restarts those.
   `detent-agent` has no `config_error` handler: every refusal exits 1 (src/detent_agent/main.cc:551-553),
   and under `--system` it throws no `config_error` at all (DefaultStore is user mode only,
   managed_host.cc:255-283). So the agent unit's `RestartPreventExitStatus=78` never applies, and
   every agent refusal restarts every 2 s under systemd (F3). That restart is also what lets a
   concurrent first boot work: the agent unit has no `After=` on the authority, so "no source
   configured" (main.cc:277) repeats until founding publishes `S/founded/managed.json`. launchd
   (`KeepAlive`) and rc.d (`daemon -r`) restart every refusal of both programs, as the design accepts.
2. Paths, owners and modes (risk 2). Linux: the units' `StateDirectory=detent` (0700) and
   `StateDirectory=detent-agent` (0755) match config.cc:69 and config.cc:190. macOS: the plist creates
   `/var/run/detent` and `/var/db/detent-agent` (0755) and `/var/db/detent` (0700), `_detent`; this
   matches config.cc:54,71,192. FreeBSD: the rc.d precmds (unchanged) match the same non-Linux paths.
   The `--system` lookup finds the same `C` file the removed `--config` named
   (config.cc:174-182,213-221: `/etc/detent`, `/Library/Application Support/Detent`,
   `/usr/local/etc/detent`), so an operator's file still wins. Probe 261223-012848-088d7c
   (`.scratch/detent/review-packaging-first-run-correctness/install_idempotent.sh`) runs macOS
   `/usr/bin/install -d -m` over an existing 0777 directory, a file and a link, and runs the plist's
   command string twice. It passed (exit 0). An existing 0777 directory is reset to 0700 and to
   0755. The plist's string exits 0 with modes 755, 755 and 700, and exits 0 again on a second run.
   A file in the way exits 71, which launchd restarts. A link is followed and its target is
   chmodded. That is harmless here, because only root can plant a link under `/var/db`. Resetting
   the owner needs root, so the probe did not test it. install(1)'s `install_dir` chowns the final
   directory the same way it chmods it.
   Resetting the owner needs root, so the probe does not test it.
3. Inputs (risk 3). The units, plists and rc.d scripts pass only `--system`, which both binaries
   accept. The caveats' second command, `detent set`, is not a command at 672b1b05: the reader
   accepts only `get` (main.cc:531-532), so it exits 1 with `unknown command: set` (F1).
   tests/release/services/lifecycle.sh passes no `--config` to the units. It writes
   `$CONFIG/detent-authority.json` and `detent-agent.json` (lib.sh:124-150), which the `--system`
   lookup finds, so it matches the new units but tests only an operator's `C`, never system
   founding. Its launchd legs create `/var/db/detent` and `/var/db/detent-agent` themselves before
   loading prepare-runtime (lifecycle.sh:99-100), so they hide what the plist creates (F2).
4. Proof (risk 4). package-e2e.sh checks values: the founded line by regex, `/etc/detent`'s tree
   (path, owner, group, mode, type, sha256) before and after, `detent get --system` printing `25` as a
   login user, `--status --system` printing a durable revision, and the owners and modes of `S` and
   the agent's store. It checks the units only by their text. run_e2e.py `--installed` does not run
   the blocks unchanged: it substitutes a leased port for 8317 in every block (run_e2e.py:492,571),
   applies `rewrite:` rules, and sets `DETENT_AUTHORITY_PORT`, which the authority honors
   (src/detent_authority/main.cc:74), and `XDG_RUNTIME_DIR` (run_e2e.py:549-550) (F4). The Quick-start
   page at this commit has no founding block and no system block. So in the container the founding
   path runs only in the script's hand-written system mode, and user-mode founding never runs
   against the installed package. Once C6 lands, its page runs here unchanged, because rpm.yml and
   bottles.yml now watch site/src/content/docs/**.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | The formula's caveats tell the user to run `detent set search:max_results '{"default":25}'`, but at 672b1b05 `detent` accepts only `get`, so the second of the "three commands" exits 1 with `unknown command: set`. D250 lands this quest before cli-set, and the formula is head-only (it builds main), so main ships a first run that fails at step two. No check runs the caveats' commands: bottles.yml runs only the current Quick-start page. | packaging/homebrew/detent.rb:66-72; src/detent_agent/main.cc:531-532; PLAN.md D250 | Either land after cli-set (the lead reorders D250), or leave `detent set` out of the caveats until cli-set adds it. In both cases, add a bottles.yml step that runs the caveats' three commands as printed, with a fresh HOME and XDG_STATE_HOME unset, and asserts `25`. It fails at 672b1b05 with `unknown command: set`. | caveats name only accepted inputs | |
| F2 | yes | gap | this branch | No test covers prepare-runtime's new job: creating `/var/db/detent` (0700) and `/var/db/detent-agent` (0755) as `_detent`, the only creator of the macOS system `S`. lifecycle.sh's launchd `install_templates` creates both first, and `prepare_runtime_leg` checks only `/var/run/detent`. A typo in the plist's one shell string would break macOS system founding (78, restarted under KeepAlive), and CI would stay green. | packaging/launchd/org.detent.prepare-runtime.plist:14-16; tests/release/services/lifecycle.sh:99-100,352-366 | In `prepare_runtime_leg`, remove the two directories (and in a second pass set them to 0777 and root-owned), run the job, and `check_path` each at 700 and 755 `_detent`. It fails at main's plist, which leaves both absent. tests/release/** is cli-set's under D250, so the lead routes the edit or moves the file. | each created directory has a check | |
| F3 | no | nit | this branch | The agent unit's `RestartPreventExitStatus=78` never fires: the agent exits 1 on every refusal and throws no `config_error` under `--system`. Both units' comment, "A refused founding (EX_CONFIG) repeats until the operator acts", describes what happens without the line, not what the line does, and the agent founds nothing. The agent's exit-1 restart is load-bearing for a concurrent first boot (no `After=` on the authority). | packaging/systemd/detent-agent.service:22-23; detent-authority.service:20-21; src/detent_agent/main.cc:551-553 | Options: keep the line in the agent unit for a future agent exit 78 (N6, the owner's call), or drop it there. Either way, reword the comment, e.g. "a refused founding (EX_CONFIG) stops here until the operator acts". | exit codes match restart policy | |
| F4 | no | nit | this branch | `--installed` keeps the harness's port substitution, `rewrite:` rules, `DETENT_AUTHORITY_PORT` and `XDG_RUNTIME_DIR`, so the installed run is not the page as a user types it. In the container, port 8317 is free. | tests/docs/run_e2e.py:492,549-550,571; packaging/rpm/package-e2e.sh:58 | Pass `--port 8317` in package-e2e.sh, so substitution is the identity and the variable equals the default. Optionally, have `--installed` also drop `XDG_RUNTIME_DIR`. | installed run = the page | |
| F5 | no | gap | main | Under systemd the authority exits 64, not 78, where `S` is present but cannot be searched (an operator's `chmod 000`, or a systemd that does not reapply `StateDirectoryMode` to an existing directory), and it restarts every 2 s. Hunt candidate. | src/detent_authority/main.cc:147-149; founding.cc:363-366 | Refuse an unsearchable `S` with `config_error`, naming it. | exit codes match restart policy | |
| F6 | no | nit | this branch | docs/SERVICES.md:13 still says "Templates pass explicit config files, so create them before starting services". The agent and authority templates no longer do. The file is outside the set. | docs/SERVICES.md:13 | Assign it to C6 or a docs follow-up. | docs match units | |
| F7 | no | nit | this branch | The caveats say `brew services` runs the agent under launchd with `~/Library/Application Support/Detent/state`. The formula is not macOS-only (`uses_from_macos`), and on Linux Homebrew `brew services` uses systemd --user with `~/.local/state/detent`. | packaging/homebrew/detent.rb:23,74-77 | Say "on macOS", or branch on `OS.mac?`. | caveats name only accepted inputs | |

## Not run

- Real systemd, launchd system plists, and rc.d with system founding: the container has no systemd and
  this host no docker daemon. Unchecked: the agent reading `/var/lib/detent` under
  `ProtectSystem=strict`; whether systemd 239 (Rocky 8) reapplies `StateDirectoryMode` to an existing
  directory (F5); whether the agent's 2 s restarts before founding stay under the default start
  limit (5 in 10 s); and founding under the authority plist after prepare-runtime. The Release
  services run covers only an operator's `C`.
- The owner half of install(1)'s reset (needs root).
- The brew service beside a shell-started agent: launchd may give the service no `TMPDIR`, which
  would put its runtime directory in `/tmp/detent-<uid>`, apart from the shell's. `detent get` would
  then start a second agent on the same `S/agent`. Next probe: `launchctl submit` of `env` in the
  gui domain, compared with the shell's `TMPDIR`.
- The CI runs named above, still in progress at review time.
