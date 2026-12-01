# server-composition-adoption review: correctness

Commit: Detent:9df98c9f (quest/detent/server-composition-adoption; the third fix round's re-review,
covering both mechanisms whole: private files and the descriptor budget. The code is 4b302a82's;
9df98c9f and the branch head 52667493 change only the journal)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- At 4b302a82, the code of 9df98c9f: 261201-070957-7b37b2 (86 of 86 authority, relay and system
  tests), 261201-071000-5d9554 (7 of 7: the descriptor budget, managed config, agent secrets mode and
  daemon tests), 261201-070947-b75d8d (build and suite) and 261201-071003-dbf8a0 (docs check, site
  build, links).
- Fails-without, read whole:
  1. 261201-071007-2bd5b0: exits 1 at 3cb2e0ce's pages, with nine REMOVED lines from the three
     private-file rules.
  2. 261201-071017-b2b9ae, at mutant 77bc5454 (the fixed 64 reserve): at `--reactors 16`,
     connection 132 of 136 is reset.
  3. 261201-071026-b19d4f, at mutant 7955ca46 (`managed.json` read at 0027): both N11 tests fail.
- CI 46677509833 at 9df98c9f: success. Every Linux job (gcc, clang, arm64, asan-ubsan, tsan) and
  both macOS jobs are green; freebsd was skipped. `test_authority_descriptor_budget` passed on Linux
  in 0.54 s (gcc), 0.56 s (clang) and 1.13 s (tsan), and on macos-x86_64 in 2.46 s. Docs
  46677508536 is green.

## What I checked myself

The scripts are under `.scratch/detent/review-server-composition-adoption-correctness-r3/` in the
home checkout. Each one ran as a light `--quest` job at 9df98c9f against the slot's build, on macOS.

### Private files

1. The table against the code. Each row matches:
   - `service_options.cc:58` (0027) and `:311` (0077).
   - `relay/configuration.cc:139` (0022) and `:167` (077).
   - `detent_delivery/configuration.cc:60` (`managed.json`, 0077).
   - `detent_cli/config.cc:157-161,179` (`detent-agent.json`, trusted fields only).
2. No reader of a private file is missing. Every other file the daemons open by a configured path
   is a certificate or a CA, which is public, or a TLS private key. The keys are read with no mode or
   owner check, as the table's last row says, by three readers:
   - the authority's publisher (`authority/main.cc:263`);
   - its peer transport (`service_options.cc:245` into consensus `transport/peers.h:93`);
   - the relay's listener (`relay/configuration.cc:210`).
   That is the open `server_context` deviation, a policy question (O1), not a defect.
3. N11. The one reader at 0077 keeps every path the agent's `lstat` check covered: a missing file, a
   symlink (`O_NOFOLLOW`), a non-regular file and group or other bits. It adds owner, link count, ACL
   and size. It is the only reader of `managed.json` (`detent_delivery/configuration.cc:60`). Its
   message is wrapped, so `test_secrets_mode.sh` still matches (5d9554).
4. Docs, site pages, packaging and examples. I swept README, QUICKSTART, the top-level `docs/*.md`,
   the site, `packaging/` and CHANGELOG for the file names and for 0600/0640/0644, world, root,
   chmod, chown and `install -m`. Every statement matches the table, except `configuration.md`'s
   claim for `detent-agent.json` (F7, shown by 261201-080000-af975f).
   - The units run each daemon as `detent` or `_detent` and pass only `--config`.
   - The services page installs the main file root:detent 0640, the secrets file detent:detent
     0600, and `detent-agent.json` root 0644 through `sudo tee`.
   - Both quickstarts `chmod 600` files the user owns.
5. The three `check_docs.py` rules, against sentences that state the class in other words
   (`check_docs_class.py`, 261201-075840-ef3fed). They catch the phrasings they were written from
   and miss 11 of 15 that state the class (F6). The real tree gives no finding.

### Descriptor budget

1. Accounting against `lsof`. A single voter at 1, 4, 16 and 64 reactors holds 24, 33, 69 and 213
   at idle, the note's 25/34/70/214 less one. With 3 and 7 voters it holds 28/37/73/217 and
   37/45/81/225: the note's per-peer 2 and fixed-voter -1, within one.
   - Read: one shared acceptor; a connection over max_clients is accepted, then closed, so it costs
     one descriptor for a moment; an accept that hits EMFILE retries with backoff.
   - Read: the pid file is one descriptor. Voter names resolve on at most 16 lookup threads
     (consensus `transport/resolve.h:165`), one lookup per peer, so the per-peer margin covers them.
     I did not run DNS.
2. The boundary, `boundary.py`. The target voter runs under `ulimit -n` 200, or reserve + 100 when
   that is more, soft and hard alike. It holds the lowered max_clients, keeps each one answering
   through 100 transactions, and refuses an explicit K + 1 with 78.
   - Single voter (261201-075241-70caba): max_clients is exactly limit - reserve (164/152/104/100).
     Every connection is served. The peak is 191/187/176/315, a margin of 9/13/24/73. K + 1 exits 78
     in all four cases.
   - 3 and 7 voters at 1/4/16/64 reactors (261201-080626-92f5b5): 8 of 8 hold. max_clients is
     exactly limit - reserve, every connection is served, and K + 1 exits 78. The peak leaves a
     margin of 13/16/28/76 with 3 voters and 21/24/36/84 with 7.
   - 70caba failed the 8 multi-voter cases. Root cause: my probe. It refreshed each held connection
     every 10 transactions, and a 3-voter commit took about 0.45 s, so a held connection sat idle
     past the authority's 5 s keep-alive close (N15). 92f5b5 keeps them active from a thread and
     passes.
3. Transients at max_clients (`transients.py`, `history_stall.py`, `log_fill.py`), single voter,
   `--reactors 1`, limit 200, 164 connections held:
   - A seal of 64 transactions on 64 namespaces, with layout `{seal_transactions 64, period 1,
     carry_count 0}`, writes one history group of 64 files. Alone, the descriptor peak is 90 with no
     connection held. Held, history stops (F5): 261201-075249-64ac19, 261201-081900-da161c. With
     `consensus_limits.log_entries` 1024, the held run then refuses every write once the log is
     full (261201-083014-e6957b).
   - Journal compaction (`consensus_limits.log_entries` 64, 400 transactions on one namespace)
     holds (261201-081927-135053). Checkpoints are published through 385 held and 381 alone, all 400
     apply, the peak is 193 of 200, and no held connection is lost. The probe's other line, history
     file counts, varies between identical runs: alone gave (46 seals, 69 others) in 64ac19 and
     (40, 60) in 135053. So that line is not a finding.
   - The seal case's second line, "applied N held, M alone", is my probe's preconditions. Round 2
     writes each namespace again with `absent_namespace_revision` 1. A namespace first written
     before the leader enables positions keeps its global revision as its starting position
     (`state.cc:161-167`, `state_administrative.cc:112-114`), so for ns01 to nsK the authority
     answers 409 with revisions 2 to K + 1, and ns00, at 1, applies. The leader enables positions
     once its history is ready, retrying each second (`service_runtime.cc:1662-1676`), so K varies
     between identical runs: alone 24, 56, 24 and 52, held 63, 63, 63 and 17 (64ac19, 135053,
     af3f1b, 396a63), and applied is 128 - K in each. Held runs enabled positions later in 3 of 4,
     but every run had them before round 2. `history_stall.py` writes fresh namespaces and applies
     every write in both runs.
4. The relay (`relay_boundary.py`, 261201-081244-58e2fb and 261201-083117-b1c94b). Three voters,
   and a relay mirroring 64 namespaces under limit 200, which lowers max_clients to 160. It holds all
   160 connections. It stops adopting layouts while they are held (F5). Its "applied" line is the
   same precondition: setup writes each namespace once, and rounds 1 and 2 expect revisions 1 and
   2, so enabling positions after the K-th setup write refuses 2K - 1. b1c94b refused 5 alone
   (K = 3, all printed, all 409) and 25 held (K = 13; the five printed are 409).
5. TLS reload: there is none. Neither daemon handles SIGHUP or calls a reload; certificates and keys
   are read once at start. SIGHUP kills the authority at once: exit 129, no drain, no log line
   (`hup.sh`, 261201-080712-3d5ad5). This predates the quest: there is no SIGHUP in `src/` at the
   merge base. So there is no reload transient to budget.

F1 holds. `config_trust_internal.hh` is unchanged since round 8, and `test_daemon.sh` keeps the ACL
refusal (7b37b2). F3 holds: K + 1 exits 78 in all twelve boundary cases, and the Linux CI runs the
budget test. N15 is in the journal at 9df98c9f as a follow-up for the lead ("either start the
request clock at the first byte (http) or document the 5 s bound").

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no (fixed) | defect | Still fixed. The five private files go through `read_private_configuration` on one descriptor. | 7b37b2; `config_trust_internal.hh:69-105` | |
| F2 | no (fixed) | defect | Fixed. The nine lines are reworded, and no scanned page states a weaker rule. F6 covers the guard; F7 is a claim stronger than the code. | 2bd5b0; ef3fed (real tree: 0 findings) | |
| F3 | no (fixed) | gap | Still fixed. | 70caba, 92f5b5 | |
| F4 | no (fixed) | defect | Fixed. The reserve is 32 + 4 x reactors + 4 x peers. At every reactor and voter count probed, the default shrinks to exactly limit - reserve and serves every connection it allows. | 70caba, 92f5b5; fails-without b2b9ae; `descriptors.hh:18-26` | |
| F5 | yes | defect | The reserve does not cover the history files a daemon holds open at once. The note says its 10 over the fixed count covers "journal rotation, checkpoints, history fetches" (`server-composition.md:94-95`), but two paths hold one open file per file in a batch, with no bound: the authority writes a seal's roll-ups as one group and keeps every file open until one SyncFiles (`history.cc:97-142`), and the relay stages every file a new layout wants until one sync (`mirror.cc:225-266`). With no connection held, a 64-namespace seal opened 64 at once (peak 90; the relay up to 85). At the default-shrunk max_clients the margin is about 11 (authority, `--reactors 1`) and 18 (relay). The authority created 11 of the group's 64 files and then stopped history for good, with no log line. Two more seals left no layout, and none came after 163 of the 164 connections closed. Apply goes on, but no seal becomes durable (`node.cc:165`), so checkpoints, which follow the newest durable seal (`node.cc:121-127`), stop until a restart; a restart recovered it. The log then fills. With `consensus_limits.log_entries` 1024, the held run applied 941 writes, then answered `503 outcome_unknown` to every write for the 5 s the probe retried, at applied index 1008, with checkpoint_due true and no checkpoint published. It still refused after the connections closed, and nothing was logged. Alone, 3000 of 3000 applied, with checkpoints through 2928 (e6957b). The default bound (65,536 entries or 64 MiB) only delays it. The relay fetched 0 of the 189 files it fetched alone (1 of 244 in a second run), with 8 sync failures and "Too many open files" in its log both times. By the code (not run), the packaged units have the same margin at the default 1024 connections: `raise_open_files` raises the soft limit only to max_clients + reserve (`reactor.h:727-757`), up from launchd's 256 or systemd's 1024. | da161c, e6957b, 64ac19 (seal case), 58e2fb, b1c94b; `history.cc:97-142,604,612-618`; `node.cc:121-127,165,606-615`; `mirror.cc:225-266` | Bound what a batch holds open: write and sync a group's files in chunks of at most B, closing each chunk once it is synced, and rename and publish the table after the last chunk, as now. Do the same in the relay's adoption, and count B in the reserve's fixed part. Log the stall too: `History::stall` is silent today. A reserve sized to the largest group is not viable, since a seal can roll up every namespace (4,096). If `history.cc` and `mirror.cc` belong to another quest, narrowing the note's claim and filing that quest is the lead's call. The defect stands either way. Test: `history_stall.py` (held equals alone), `log_fill.py` and `relay_boundary.py`; all three fail at 9df98c9f. |
| F6 | yes | defect | `check_docs.py`'s private-file rules catch the phrasings they were written from, not the class the note says they refuse: "a weaker rule for a secrets file (world access, group read, 0640/0644) or a root-owned 0600 file for the service" (`server-composition.md:134-135`). Of 15 sentences stating that class, 11 pass: <br>1. "Create the secrets file owned by root with mode `0600`"; <br>2. `sudo chown root:root ...; sudo chmod 0600 ...`; <br>3. `sudo install -m 0600 authority-secrets.json /etc/detent/`, which is root-owned; <br>4. "Keep `managed.json` root-owned at `0600`"; <br>5. "readable by the detent group"; <br>6. `chmod g+r`; <br>7. modes 0660, 0440 and 0604; <br>8. "Any local user may read `managed.json`"; <br>9. `chmod o+r`. <br>The controls are caught (0640, group-readable, world-readable, `install -o root`, "root or the service account"). | ef3fed; `check_docs.py:243-272` | Either state what the rules catch, or widen them to the class. For a secrets subject: any octal mode with a nonzero group or other digit, `[go]\+[rwx]`, "readable by ... group", "any (local) user". For 0600: root as the owner (`owned by root`, `root-owned`, `chown root`, an `install` with no `-o` naming the service account). Test: `check_docs_class.py`'s cases as a unit test of `check_docs.py`; it fails at 9df98c9f. |
| F7 | yes | defect | The configuration reference states a rule the agent does not enforce. It says "Detent reads each of these files as a regular, single-link file with no ACL beyond its mode, owned by root or the user it runs as, and refuses any other" (`configuration.md:172-173`), and its row gives `detent-agent.json` "(no group or other write)" (`:166`). `load_config` refuses that file only when it sets a trusted field, and never counts links (`config.cc:157-161,179`). Run: <br>1. With no trusted field, at 0666 and with two links: accepted. <br>2. With `publisher_user`, at 0600 and with two links: accepted. <br>3. With `publisher_user` at 0666: refused. <br>The mechanism table's row is right (`server-composition.md:118`). | af975f; `config.cc:157-161,179`; `configuration.md:166,172-173` | Say what the agent checks: `detent-agent.json` is refused only when it sets `publisher_user`, `reader_validation` or a `reader_*` field, and then for group or other write, another owner, an ACL or a final symlink, with no link count. Reading the agent's main file through the one reader would refuse configurations accepted today, so that is the owner's call (N8). |
| O1 | no (owner's call) | gap | TLS private keys are read with no mode or owner check, by the authority's publisher, its peer transport and the relay's listener, as the table's last row says (the `server_context` deviation). | `authority/main.cc:263`; `service_options.cc:245`; `relay/configuration.cc:210` | Options: <br>1. Keep it documented, as now. <br>2. Read each key through `read_private_configuration(key, 0077)`. It would refuse group-readable keys deployed today (compare Xapiand's 0640 key ruling, `SHARED_LIBRARY_DECISIONS.md:90`). <br>3. Adopt `server_context`, which also refuses expired certificates. |
| N2, N4, N5, N6, N10, N15 | no | as before | Recorded in the journal as follow-ups. | Journal at 9df98c9f | |
| N7, N8 | no (listed) | as before | Listed deviations. | `server-composition.md` | |
| N11 | no (fixed) | gap | One reader at 0077, with the agent's message kept. | 5d9554; fails-without b19d4f | |
| N12 | no (superseded) | gap | The rules now match per sentence. Whether they match the class is F6. | ef3fed | |
| N13, N14 | no (fixed) | nit | `configuration.md:166` and `SERVICES.md:78` say 0644 is fine. The fit warning is logged after the fork, and printed to stderr before it only when detaching. | `authority/main.cc:243,252`; `relay/main.cc:127,141` | |
| N16 | no | gap | SIGHUP kills a daemon with no drain and no log line, so an operator who expects the usual HUP reload loses requests in flight. This predates the quest. | 3d5ad5 | Ignore SIGHUP, or stop on it as on SIGTERM. |
| N17 | no | nit | `read_private_configuration` opens with `O_NONBLOCK` and without `O_NOCTTY` before it refuses a non-regular file, so a FIFO or a tty that a trusted owner names is opened, then refused. | `config_trust_internal.hh:80,83` | Add `O_NOCTTY`. |
| N18 | no | nit | Outside the mechanisms, and older than the quest: the services page installs `rc.d/detent-authority` and runs `service detent-authority`, but the script is `detent_authority`. | `operations/services.md:96,99`; `packaging/rc.d/detent_authority` | |

## Not run

- Linux and FreeBSD. Every probe ran on macOS. CI runs the budget test on Linux, not the
  transients or the relay at max_clients. The FreeBSD ACL branch is read only, and CI skipped
  freebsd.
- DNS lookups for named voters. All probes use literal addresses.
- F5 under the default layout policy (period 64, carry_count 2): I used a legal policy that puts 64
  roll-ups in one group. The code puts every roll-up of a seal in one group
  (`history_layout.cc:170,298`).
- F5 on the packaged units at their default limits: shown by the code only.
- The 20 held relay refusals that b1c94b does not print: classified by their count only.
- The suite and CI: I reused 7b37b2, b75d8d and CI 46677509833.
- This review ran as a subagent, not as a titled session of its own.
