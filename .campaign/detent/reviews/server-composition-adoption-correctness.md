# server-composition-adoption review: correctness

Commit: Detent:115581367a2f (11558136, quest/detent/server-composition-adoption)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-050500-71a687: the A2/A4 set, 85 of 85 at b686182f. The code at 11558136 is the same: only
  the journal changed after the build commit 60b0ec20 (`git diff --stat 60b0ec20 11558136`).
- 261201-043020-977838 (Ninja build at 60b0ec20) and CI 46646853847 (green on every platform). I
  did not rerun the suite. test_authority_restart_wake is excluded as main's flake, owned by
  authority-restart-wake.
- 261201-052241-27d088 (mine): test_system_relay_sigterm passed 5 times. Each run had 2 to 4
  requests sent before the signal and answered after it, with exit 0 in 0.02 to 0.04 s.

## What I checked myself

The scripts are under `.scratch/detent/review-server-composition-adoption-correctness/` in the
home checkout. Each one runs as a light `--quest` job against the slot's Release build.

- `authority_config.sh`, job 261201-052019-33425a, passes. An earlier run, 261201-051915-9b4039,
  failed on one case. That was a bug in the probe: on macOS an absolute XDG_CONFIG_HOME also selects
  the config directory. The script covers 22 cases:
  1. Secrets modes 640, 604, 660, 666, 620, 602, 610 and 601 are refused; 0400 starts.
  2. A symlinked, hard-linked (nlink 2) or missing secrets file is refused.
  3. A credential in the main file and a role field in the secrets file are refused.
  4. The old `authority` field is refused.
  5. `--authority`, alone or beside `--config`, exits 64.
  6. With no config file, the daemon exits 64.
  7. An old `authority.json` in the config directory is not found (64); `detent-authority.json`
     there starts.
  8. `--status` with a 0640 secrets file is refused.
- `secrets_acl.sh`, job 261201-051918-b74d5b, fails. This is F1.
- `early_stop_authority.sh`, job 261201-051922-b30517, passes. It sent SIGTERM at 0 to 120 ms
  after exec (2 runs per step) and 1, 2 or 3 signals after ready (10 runs each), 273 runs in all:
  1. 179 runs got the stop before the listener: exit 0. These include stops before the lifecycle
     starts any component.
  2. 63 runs got the signal before the handler was installed: died of SIGTERM.
  3. One or two signals after ready: exit 0, 20 of 20.
  4. Three signals after ready: died of SIGTERM in 9 of 10 runs (flush then die); the other exited
     0 first.
  5. No hang, no crash, no other status.
- `early_stop_relay.py`, job 261201-051926-078b96, passes. It sent SIGTERM at 0 to 120 ms (2 per
  step), 300, 1000 and 3000 ms into the relay's startup with its upstream down: 191 runs exited 0
  and 54 died of the signal before the handler. No hang, no crash.
- Read: the three mains and hosts, `service_options.cc`, `detent_cli/config.cc`, task's
  `lifecycle.hh` and `process.hh` at task:477a7d3, http's `service.h` at http:24d2416, reactor at
  reactor:d28e5e0. Every changed test fixture (risk 3), packaging, the CHANGELOG entry and the site
  and docs pages the branch touched (risk 4). A git grep for `--authority`, `authority.json`,
  `relay.json` and `agent.json` outside historical docs found only the stale line in F2.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | detent-authority accepts a secrets file that is mode 0600 but readable by everyone through an ACL. The authority's secrets reader is a third hand-written private-file reader that checks only mode bits. The relay's reader checks `mode_only_acl`, and so does the agent's `read_private_configuration`. Risk 1 asks whether every path refuses a secrets file that group or other can read; this path does not. | Job 261201-051918-b74d5b: `-rw-------+ ... 0: group:everyone allow read`, then "durable single-voter authority listening". `src/detent_authority/service_options.cc:318-335`, against `src/detent_relay/configuration.cc:69,86` and `include/detent/config_trust_internal.hh:83` | Read the secrets through one shared private-file reader that checks the mode, the ACL and nlink, used by both the relay and the authority (one shape). Test: a test_service.cc case where a 0600 secrets file with a read ACL (`chmod +a` on macOS, `setfacl` on Linux) is refused. It fails without the fix. |
| F2 | yes | defect | Docs describe private files that the binaries refuse, or that the packaged units cannot read. See the details under the table. | The `file:line` list under the table; `src/detent_agent/managed_host.cc:136`; `tests/detent_agent/test_secrets_mode.sh:13-17` | 1. Say the agent's and authority's secrets files are owned by the service account with mode 0600, and the main file is root-owned and group-readable (0640) by the service group. 2. Fix the `install` line (`-o detent -g detent` for the secrets file). 3. Drop 0640 for `managed.json`. 4. Fix AUTHORITY_TRANSPORT.md. Test: the docs suite greps for the removed `--authority` flag (exits nonzero on any hit outside history), and for a `managed.json` mode table that allows 0640. |
| F3 | yes | gap | The A1 note's deviation table is stale against this commit's pins, and an outcome item is not done. See the details under the table. | `docs/mechanisms/server-composition.md:1,19,30,31`; reactor:d28e5e0 `reactor.h:767` and `reactor_tls.h:351`; `git grep raise_open_files 11558136 -- src` is empty | Call `reactor::raise_open_files(max_clients + reserve)` in the authority's and relay's mains before the components start, as the note's step 4 says (EX_CONFIG for an explicit `--max-clients` the limit cannot hold; the default shrinks with a warning). Adopt `server_context`, or list it with its reason. Refresh the Status line and the stale rows. Test: a daemon test under `ulimit -n 64` with `--max-clients 1024` exits EX_CONFIG. It fails without the fix. |
| N1 | no | defect | The docs say "A second signal changes nothing yet". That holds for the authority, whose drains are synchronous. For the relay and the agent, the second signal (hurry) moves the bound's `cancel` to now, so their drains are abandoned one grace (5 s) later instead of at the 35 s bound. | task `lifecycle.hh` `stop_bound_timer`; `src/detent_relay/host.cc:95`; `managed_host.cc` CoordinatorComponent::drain; relay usage text; `docs/RELAY.md`; `reference/cli/detent-agent.md` | Say what the second signal does per daemon. |
| N2 | no | gap | The http drains never report unfinished work. `HttpComponent::drain` and `ListenerComponent::drain` call `stop()`, which forces busy sockets after the grace, and return `{}`. A response forced closed still exits 0. The note's deviation row covers the blocking, not the reporting. | `src/detent_authority/main.cc:129`; `src/detent_relay/host.cc:115`; http `service.h:83-106` | Off the loop: `stop_accepting`, then `wait_requests(b.cancel)`, `cancel_requests`, `stop`. Report a line when the wait times out. |
| N3 | no | gap | In the authority, `--shutdown-timeout-ms` bounds nothing except capping the grace at 5 s: `AuthorityComponent::drain` is synchronous and the lifecycle's timer never fires. The flag's reference row reads "Bound on finishing in-flight requests after SIGTERM". | `main.cc:104-111`; the note's last authority deviation row | Say so in the reference, or make the drain asynchronous (as N2). |
| N4 | no | gap | The SIGTERM tests accept every 0-byte close after the signal. Neither asserts that a request in flight at the signal finishes: the relay test prints `straddled` and does not check it, and the authority test does not count it. The finishes are observed in practice: 2 to 4 per relay run (27d088). | `tests/detent_system/test_relay_sigterm.py:220-235`; `tests/detent_authority/test_daemon_sigterm.sh:44-60` | Assert straddled >= 1, or hold one long-lived request (a parked poll) that must get its whole reply after the signal. |
| N5 | no | nit | `test_daemon_sigterm.sh` checks the bound in whole seconds (`$SECONDS`). | `test_daemon_sigterm.sh:37-42` | Time it in milliseconds. |
| N6 | no | nit | `private_authority` is copied into four test scripts beside `authority.py`'s, and `test_relay_sigterm.py` and `bench/idle-wakeups/pair.py` hand-roll the same split. | `tests/detent_authority/test_{daemon_alone,dns_voters,lost_quorum,multivoter}.py` | Import the one helper. |
| N7 | no | nit | The authority's main file now passes through `load_config`'s 64 KiB cap before `load_service_options`, which allows 1 MiB. An authority file over 64 KiB is refused. | `src/detent_cli/config.cc` ("file exceeds 64 KiB") | One bound, or say it. |
| N8 | no | gap | For the agent, D125's split differs: role settings (namespaces, upstreams) stay in `managed.json`, the secrets file, and `detent-agent.json` holds only process settings. This is recorded as a contributor ruling, not as a deviation in the note. | `docs/mechanisms/server-composition.md`, detent-agent rows | The lead rules whether it stays, then the note lists it. |
| N9 | no | nit | The usage text says "CONFIG's publisher" but the synopsis names no CONFIG. | `src/detent_authority/main.cc:70` | Say "the configuration's publisher". |
| N10 | no | nit | A bad `--shutdown-timeout-ms` exits 1 for the agent (`std::invalid_argument`), but `EX_USAGE` for the authority and the relay. | `src/detent_agent/main.cc` (run_agent) | Exit EX_USAGE as the others do. |

### F2 details

1. Three pages still allow `managed.json`, the agent's secrets file, at "controlled `0640`". The agent
   now refuses 0640: `require_private_secrets` masks 0077, and `test_secrets_mode.sh` asserts that
   640 is refused. The pages:
   - `site/src/content/docs/reference/configuration.md:166`
   - `site/src/content/docs/guides/managed-delivery.md:48-49`
   - `docs/SERVICES.md:78`
2. `site/src/content/docs/operations/services.md:29` installs `detent-authority.json` and
   `authority-secrets.json` with `sudo install -m 0600`. That makes them root-owned 0600, which the
   packaged unit cannot open: it runs as `User=detent` (`packaging/systemd/detent-authority.service:7`).
   Line 20 says "Configuration is root-owned and readable by the service account". That cannot hold
   for a secrets file under the 0600 rule.
3. `configuration.md:167` says secrets files may be owned by "root or service account". A
   root-owned 0600 file is unreadable by the service.
4. `docs/AUTHORITY_TRANSPORT.md:47` still documents `detent-authority --status --authority CONFIG`,
   and says credentials sit in the main configuration.

### F3 details

1. "No descriptor check: the pinned reactor has no `raise_open_files`, ends with the reactor pin".
   The pin at this commit, reactor:d28e5e0, has `reactor::raise_open_files` (`reactor.h:767`). The
   quest outcome requires `raise_open_files(max_clients + reserve)` at start, and no main calls it.
   The default `max_clients` is 1024, and launchd's default soft limit is 256.
2. "Bounds by setters: the pinned http predates `Limits`" is false: every main builds `http::Limits`.
3. `reactor::tls::server_context` exists at the pin (`reactor_tls.h:351`), but the TLS rows keep
   `configure` "as before" and give no reason.
4. The Status line says the authority's config merge remains, pointing to a "Remaining" section.
   That section does not exist, and the merge is done.

## Not run

- Debug or sanitizer builds of the early-stop probes. They ran on the slot's Release build, so the
  T13 `live_frames` asserts in the hosts were compiled out. A stop that comes before the lifecycle
  starts any component skips `begin_shutdown`, `drain` and the relay's `shutdown`; the runs show
  only that it exits cleanly in Release.
- An early-stop sweep of detent-agent, or of any daemon under `--daemonize`.
- Linux and FreeBSD. The ACL probe and every other probe ran on macOS only. F1's code path is the
  same on every platform, but the Linux ACL case is untested.
- A load test with a response large enough to be forced closed after the grace (N2 is read from
  the code, not shown by a run).
- The suite and CI: I reused 71a687 and 46646853847.
- This review ran as a subagent, not as a titled session of its own.
