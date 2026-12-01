# server-composition-adoption review: correctness

Commit: Detent:3cb2e0cee43f (3cb2e0ce, quest/detent/server-composition-adoption; re-review of the F1-F3 fixes, 11558136..3cb2e0ce)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-061143-36da36: the A2/A4 set, 85 of 85 at 2791316c. The code at 3cb2e0ce is the same
  (3cb2e0ce only adds a journal line).
- 261201-061141-12c332 (F3 case, 3 of 3) and 261201-061146-d9d0f1 (docs check).
- Fails-without at the pre-fix code: 261201-053043-410763 (F1, the ACL refusal assertion),
  261201-053056-797a84 (F2, the removed `--authority` flag), 261201-061149-403c6c (F3, "expected
  exit 78 (EX_CONFIG), the daemon is still running").
- CI 46657229077 and 46657228128, green at b3ef23d2's code. I did not rerun the suite or CI.

## What I checked myself

The scripts are under `.scratch/detent/review-server-composition-adoption-correctness-r2/` in the
home checkout. Each one runs as a light `--quest` job at 3cb2e0ce against the slot's build.

- `acl_files.sh`, job 261201-062506-41841c, passes (macOS, `chmod +a`), 9 cases:
  1. The baseline pair starts, and so does a main file at 0640.
  2. A 0600 secrets file with "everyone allow read" is refused: "authority secrets: private
     configuration ownership, permissions or size". So is one with a deny-only ACL.
  3. A 0600 main file with "everyone allow write" is refused, and so is a hard-linked main file.
  4. `--status` with a secrets file readable through an ACL is refused.
  5. The agent's `managed.json` at 0600 with a read ACL is refused by the private reader ("private
     configuration ownership ..."). Without the ACL, the parser refuses it instead.
- `descriptors.py`, jobs 261201-062812-9bdecb and 261201-064111-6f6f87, fail. This is F4.
  1. A single-voter authority holds 25, 34, 70 and 214 descriptors at idle with `--reactors` 1, 4,
     16 and 64: about 22 plus 3 per reactor.
  2. Under an open files limit of 200, the default max_clients shrinks to 136:
     - `--reactors 4`: 135 connections held, each served; 200 transactions and a read on the 136th
       connection all applied (9bdecb).
     - `--reactors 16`: 6 of the 135 held connections got no health answer within 3 s, with 191 to
       200 descriptors open.
     - `--reactors 64`: the daemon printed "max_clients lowered to 136", then exited 1 with
       "kqueue: Too many open files".
  3. In 6f6f87, the worker connection broke at `--reactors` 4 and 16 (BrokenPipe). That run waits
     20 s before its transactions. 9bdecb, without that wait, applied all 200 at `--reactors 4`, so
     the probe's idle time explains the break, not the descriptor budget. N15 has the open question.
- `relay_descriptors.py`, job 261201-062847-066bb9, passes. It reuses `test_relay_sigterm.py`'s
  three voters. The relay (2 fixed reactors) holds 18 descriptors at ready and 22 after load. A
  3-voter publisher authority at the default 4 reactors holds 38. The 64 reserve covers both.
- Read:
  1. `config_trust_internal.hh`: `read_private_configuration` and `acceptable_acl` on every
     platform.
  2. Every caller of the private reader: the authority's `service_options.cc`, the relay's
     `configuration.cc`, `detent_delivery/configuration.cc` and the agent's `managed_host.cc`.
  3. `detent_cli/config.cc` `load_config`.
  4. `descriptors.hh` and the reactor's `raise_open_files` at reactor:d28e5e0.
  5. The fit call sites in both mains, `test_daemon.sh`, `test_relay_sigterm.py`, `check_docs.py`
     and every page the fix touched.
  6. A sweep of the owner and mode statements in README, QUICKSTART, the top-level `docs/*.md` and
     the site.

Answers to the named risks:

1. F1. One reader now serves the authority's main and secrets files, the relay's two files and the
   agent's `managed.json`. Its checks run on one descriptor (`O_NOFOLLOW`, `fstat`, `read`, then the
   ACL again and EOF), so no check-then-read gap is left. Only a trusted owner (root or the
   effective user) can change the mode mid-read.
   - `load_config` still reads the main file first without refusing an ACL, but only for process
     settings, and the private reader refuses it after.
   - The agent keeps a path-based `lstat` 0077 check before the reader's 0027 (N11).
   - On macOS, any extended ACL is refused (shown above).
   - On FreeBSD, `acl_is_trivial_np` (NFSv4, then POSIX). Read only, not run.
   - On Linux, `acceptable_acl` returns true by design: a named POSIX ACL entry shows in the group
     mode bits through the mask, so a read grant on a secrets file reads as 0640 and is refused.
     That is not a no-op. Linux NFSv4 ACLs (`nfs4_setfacl`) do not show there; that case is
     unchecked.
2. F2: partly fixed. The pages the first review named are right now; the same statements remain on
   six other lines (F2).
3. F3. The margin is justified only at a small reactor count (F4). The shrink cannot reach 0 or
   below: `fits` is 0 when the limit is 64 or less, and that throws `config_error` (78) even for the
   default. The agent opens no listener (no acceptor in `detent_agent`, `detent_delivery` or
   `detent_local`), so it has no `max_clients` to fit. Both tests now fail fast with a named
   message: a 10 s poll in `test_daemon.sh`, and `timeout=10` with an AssertionError in
   `test_relay_sigterm.py`.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no (fixed) | defect | Fixed. The authority's main and secrets files, the relay's two files and the agent's `managed.json` go through `read_private_configuration(path, forbidden)`, which checks mode, owner, nlink, size and the ACL on one descriptor. | Job 261201-062506-41841c; fails-without 261201-053043-410763; `config_trust_internal.hh:69-107` | |
| F2 | yes | defect | Partly fixed. The pages named in round 1 now state what the binaries enforce. The same statements remain elsewhere: a secrets file needs only "no world access" (the binaries refuse 0640), and private files may be root-owned at 0600, which the packaged units (`User=detent`) cannot open. The lines are listed under the table. | The `file:line` list under the table; `packaging/systemd/*.service:7`; `service_options.cc:51`; `relay/configuration.cc:167` | Reword each line as SERVICES.md now does: secrets files and `managed.json` are owned by the service account at 0600; a main file is root-owned at 0640 with the service group, or owned by the service account at 0600. Test: a `check_docs.py` rule against "without world access" and against "root or the service account" / "service account or root" on a line that names 0600. It fails without the rewording. |
| F3 | no (fixed) | gap | Fixed as asked. Both mains call `raise_open_files(max_clients + 64)` before the fork. An explicit value that does not fit exits 78; a default shrinks with a warning. The deviation table is refreshed: the `server_context` row has its reason, and the stale rows and Status line are gone. | 261201-061141-12c332; fails-without 261201-061149-403c6c; `descriptors.hh`; `server-composition.md:18,30-31,42` | |
| F4 | yes | defect | The reserve of 64 does not count what the daemon itself opens, which grows with `--reactors` (accepted up to 65535). Measured: about 22 plus 3 descriptors per reactor (25, 34, 70 and 214 at 1, 4, 16 and 64). Past about 13 reactors, `fit_clients` accepts a `max_clients` the limit cannot hold: at `--reactors 16` and limit 200, 6 of the 136 connections were not served. At `--reactors 64`, the daemon warned "max_clients lowered to 136" and then exited 1 on "kqueue: Too many open files", not 78. The note's contract (exit 78 when the limit cannot hold, else hold max_clients) fails on a legal configuration. The defaults (4 reactors: 34 single-voter, 38 as a 3-voter publisher; the relay's fixed 2: 22) fit. | Jobs 261201-062812-9bdecb and 261201-064111-6f6f87; `descriptors.hh:18,28`; `detent_authority/main.cc:214,238` | Size the reserve from the daemon's own use: pass the reactor count, and make the reserve a fixed part plus a per-reactor part (for example 32 + 4 x reactors), or measure the descriptors open at the call and add a per-reactor part. Fixing the rule as "64 covers up to N reactors" with a refusal above N also works. Test: in `test_daemon.sh` under `ulimit -n 200`, `--reactors 16 --max-clients 136` exits 78. It fails without the fix: the daemon starts. |
| N1 | no (fixed) | defect | The second signal's effect is now stated per daemon (usage text, RELAY.md, the agent and authority references). | `relay/main.cc:45`, `agent/main.cc:314`, `authority/main.cc:68` | |
| N2 | no | gap | Still open: the http drains never report unfinished work. | As round 1 | As round 1 |
| N3 | no (fixed) | gap | The reference row for `--shutdown-timeout-ms` now says the drain is synchronous and the bound caps the grace. | `reference/cli/detent-authority.md:28` | |
| N4 | no | gap | Still open: neither SIGTERM test asserts that a request straddling the signal finishes. | As round 1 | As round 1 |
| N5 | no | nit | Still open: `test_daemon_sigterm.sh` times the bound in whole seconds. | `test_daemon_sigterm.sh:38,41` | As round 1 |
| N6 | no | nit | Still open: `private_authority` is copied into four scripts. | As round 1 | As round 1 |
| N7 | no (listed) | nit | The 64 KiB `load_config` bound beside the reader's 1 MiB is now a listed deviation. | `server-composition.md:31` | |
| N8 | no (listed) | gap | The agent's D125 split is now a listed deviation awaiting the owner's ruling. | `server-composition.md:69` | |
| N9 | no (fixed) | nit | The usage text says "the configuration's publisher". | `authority/main.cc:72` | |
| N10 | no | nit | Still open: a bad `--shutdown-timeout-ms` exits 1 for the agent (`std::invalid_argument`), EX_USAGE for the others. | `agent/main.cc:109` | As round 1 |
| N11 | no | gap | The agent checks its secrets mode in a second place. `require_private_secrets` runs a path-based `lstat` with 0077, then `load_managed_options` calls the one reader with the default 0027. The effect is the same today: the window between `lstat` and `open` needs the trusted owner. It is still two mechanisms where one exists. | `managed_host.cc:132-138,191-192`; `detent_delivery/configuration.cc:57` | Pass 0077 to `read_private_configuration` for `managed.json` and drop `require_private_secrets`. Keep `test_secrets_mode.sh`'s message by wrapping the reader's error. |
| N12 | no | gap | The new `managed.json`/0640 rule in `check_docs.py` is line-scoped. Of round 1's three sites it would have caught only `configuration.md:166`: `managed-delivery.md:48-49` and `SERVICES.md:78` named the file on another line or in other words. The `--authority` rule is sound and scans only the top-level `docs/*.md`, so the history pages are out of scope. | `git grep` of both patterns at 11558136 | Optional: match per paragraph. |
| N13 | no | nit | `configuration.md:165` prescribes `detent-agent.json` at root 0640 (service group) or service-owned 0600. `services.md:31` creates it with `sudo tee` (root, 0644), and SERVICES.md calls it public. The binary accepts 0644, since only `load_config` reads it. | `configuration.md:165`; `services.md:31`; `SERVICES.md:78` | Say 0644 is fine for `detent-agent.json`. |
| N14 | no | nit | The fit warning goes to stderr before the fork, so under `--daemonize` it is not in the daemon's log. | `authority/main.cc:240`; `relay/main.cc:124` | Log it again after the fork, or say so. |
| N15 | no | gap | Not settled, outside F1-F3. A keep-alive connection idle about 20 s was closed by the authority (BrokenPipe on the next request), against `--idle-timeout-ms` 75000. The likely cause is `request_timeout` (`authority_network_timeout`) counting across keep-alive. I did not root-cause it. | Job 261201-064111-6f6f87, `--reactors 4` case; `authority/main.cc:263-270` | Settle what bounds an idle keep-alive connection and state it in the reference. |

### F2 details

These lines remain after the fix:

1. `site/src/content/docs/operations/security.md:33`: "Configuration files holding tokens must
   be ... owned by root or the service account, without world access". The binaries refuse group
   access on a secrets file (0077), so the 0640 file this allows is refused.
2. `docs/USAGE.md:161`: `managed.json` "owned by root or the service account, with mode `0600`".
3. `docs/RELAY.md:38`: the relay's secrets file "owned by root or the service account ... (mode
   `0600`)".
4. `docs/AUTHORITY_ARCHITECTURE.md:44`: `detent-authority.json` "owned by the service user or
   root, with mode `0600`". The fix edited this line but kept that clause.
5. `site/src/content/docs/guides/durable-authority.md:38-39`: the authority configuration "owned by
   the service account or root, with mode `0600`".

Items 2 to 5 are round 1's item 3 (`configuration.md:167`, now fixed) on other pages: a root-owned
0600 file passes the binary's owner check, but the packaged service account cannot open it.

## Not run

- Linux and FreeBSD. Every probe ran on macOS. `test_service.cc`'s Linux branch (`setfacl -m
  u:nobody:r`) exercises the mode mask, not an ACL path, and skips with a stderr line when `setfacl`
  is absent. Whether CI's Linux image has it, I did not check (no GitHub API today).
- Linux NFSv4 ACLs.
- A multi-voter authority at a high reactor count, and the relay under a tight limit. The relay
  has 2 fixed reactors and 22 descriptors, so F4 does not reach it.
- An agent descriptor survey. It has no listener, but its mapped generations hold descriptors
  (`detent_local/generation.cc:354,378`); whether it needs a raise of its own is outside this quest.
- The suite and CI: I reused 36da36 and the CI runs above.
- This review ran as a subagent, not as a titled session of its own.
