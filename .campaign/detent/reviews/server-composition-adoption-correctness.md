# server-composition-adoption review: correctness

Commit: Detent:cd66ff74 (quest/detent/server-composition-adoption; round 4, a whole-mechanism re-review
of private files, `--status` and the descriptor budget under D175. The code is 44a346c3's; 11b3078d,
d88b31cf and cd66ff74 change only the journal)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-133359-7680cc at 11b3078d: 90 of 90, among them `test_authority_private_config`,
  `test_relay_private_config`, `test_agent_private_config`, `test_relay_config`,
  `test_managed_config`, `test_agent_secrets_mode`, `test_authority_daemon`, `test_authority_service`
  and `test_authority_descriptor_budget`. 261201-132342-d02d9a built 44a346c3.
- Fails-without, read whole: 261201-132346-7be2de, at the pre-D175 mutant e31850b6, fails all three
  private-config tests at their first changed case: `detent-authority.json` at 0644 is refused,
  `relay.key` at 0640 and `detent-agent.json` at 0664 are accepted.
- CI 46748421723 at 11b3078d: every build and test job is green (macos-arm64, macos-x86_64, Linux gcc,
  clang and arm64, asan-ubsan, tsan, bindings-ubuntu-24.04). Its conclusion is failure only because
  bindings-macos-15 was cancelled with no runner and no step run; freebsd and headers were skipped.
- Not relied on: docs 261201-125601-941f91 ran at fa695597, before 91a5808b rewrote
  `SHARED_LIBRARY_DECISIONS.md:90`. No Docs workflow has run since; the branch's last, 46743355352,
  is at cc91c97e (F8).

## What I checked myself

The scripts are under `.scratch/detent/review-server-composition-adoption-correctness-r4/` in the
home checkout. Each ran as a light `--quest` job at cd66ff74 against the slot's build, on macOS.

### 1. Every main and private file, its reader, rule, test and doc lines

| File | Daemon | Reader | Refuses | Test that pins the refusal | Doc lines |
|---|---|---|---|---|---|
| `detent-authority.json` | authority | `load_config` (`detent_cli/config.cc:134`, then 64 KiB at `:138`), then `load_service_options` (`service_options.cc:58`) | `022` | `test_authority_private_config` | note `:116`; `configuration.md:165`; `CHANGELOG.md:16-19`; `services.md:20,29`; `SERVICES.md:72`; `AUTHORITY_ARCHITECTURE.md:44`; `durable-authority.md:38-39` |
| authority `secrets` | authority | `service_options.cc:313` | `077` | `test_authority_private_config`; `test_daemon.sh:35-41` (0640, the daemon exits nonzero); `test_service.cc:174-187` (a read ACL, Linux only) | note `:119`; `configuration.md:166`; `services.md:20,30`; `SERVICES.md:72`; `operations/authority.md:55-57`; `security.md:32-36` |
| TLS key (`peer_tls`, `publisher_tls`) | authority | `service_options.cc:239`, then `reactor::tls::configure` by path (`authority/main.cc:263`; the peer transport) | `077` | `test_authority_private_config` (both keys) | note `:122`; `configuration.md:167`; `CHANGELOG.md:19-21`; `services.md:20`; `durable-authority.md:184-185` |
| `detent-relay.json` | relay | `load_config` (`relay/main.cc:53`), then `load_host_options` (`relay/configuration.cc:138`) | `022` | `test_relay_private_config` | note `:117`; `configuration.md:165`; `RELAY.md:15` |
| relay `secrets` | relay | `relay/configuration.cc:167` | `077` | `test_relay_private_config`; `test_relay_config.cc:175` | note `:120`; `configuration.md:166`; `RELAY.md:38` |
| relay TLS key | relay | `relay/configuration.cc:210`, then `configure` by path (`:212`) | `077` | `test_relay_private_config` | note `:122`; `configuration.md:167`; `RELAY.md:38` |
| `detent-agent.json` | agent, `detent` | `load_config` (`detent_agent/config.cc:64` into `detent_cli/config.cc:134`) | `022` | `test_agent_private_config` | note `:118`; `configuration.md:165`; `USAGE.md:234`; `SERVICES.md:92` |
| `managed.json` | agent | `detent_delivery/configuration.cc:60` | `077` | `test_agent_private_config`; `test_managed_config`; `test_agent_secrets_mode` | note `:121`; `configuration.md:166`; `USAGE.md:161`; `managed-delivery.md:48-49`; `services.md:134` |

Each private-config test (`test_private_config.hh:58-91`) refuses every loose class of its kind
(main: 0664, 0646, 0666; secret: 0640, 0620, 0610, 0604, 0602, 0601), a second link, a final symlink
and an ACL write grant (`chmod +a 'everyone allow write'`, `setfacl -m u:nobody:rw`), and passes 0644
or 0600. Owner checks need another account and are not run (`:4`). Certificates and CAs are public
and get no check: the relay's upstream CA (`relay/configuration.cc:131`), the delivery CA
(`detent_delivery/configuration.cc:152`) and the authority's `--upstream-ca`, used by `--status` only.

### 2. Class sweep

1. Code. Every open of a main, secrets or key file goes through the one reader: it is called at the
   rows above and nowhere else, and no `ifstream`, `fopen` or `::open` in `src/` or `include/` reads
   configuration material around it. Each key is opened again by path by `reactor::tls::configure`
   after the check, the note's listed deviation (`server-composition.md:30`).
2. Docs. The table's doc lines, plus `quickstart.md:95,108,167`, state what the code does, except the
   ACL wording (F10), the documented `--status` command under the documented layout (F9), the note's
   claim for `test_daemon.sh` (N19) and `detent-agent.json`'s modes for readers (N20).
3. `check_docs.py` at the head (261201-135903-a3431f) fails on a correct sentence (F8). Against fresh
   sentences of the class the note says it refuses (`check_docs_class.py`, 261201-135905-3e506b) it
   misses 19 and refuses 3 correct ones (F6). Its own `PRIVATE_CASES` pass.

### 3. What `--status` reads (`status.py`, 261201-135916-2cc3d9)

A single-voter authority with publisher TLS runs. Each file is made unreadable to the caller with mode
0000 on the probe's own copy, which is what an operator meets on a service-owned 0600 file, then
restored:

- Authority, every file readable: exit 0, `running (pid ...)` and the health body.
- Its secrets file unreadable: exit 1, `authority secrets: cannot open private configuration`;
  restored, exit 0.
- Its publisher key unreadable: exit 1, `authority TLS key: cannot open private configuration`;
  restored, exit 0.
- Relay, none running: its secrets or its key unreadable, exit 1 with `relay secrets ...` or `relay
  TLS key ownership, permissions or size`. Every file readable: exit 1, `Connection refused`, so the
  loader passed.

### 4. A deny-only ACL (`acl_deny.sh`, 261201-135919-ddb56d)

`detent-agent.json` holding `{"verbosity":1}` at 0644: `detent-agent --status` reads it (`not
running`). With only `group:everyone deny delete` added, it is refused: `config ...: private
configuration ownership, permissions or size`.

### 5. The descriptor reserve at its boundary (`boundary.py`, 261201-135923-0e5b0b)

The target voter runs under `ulimit -n` 200, or reserve + 100 when that is more, soft and hard alike.
It holds the lowered max_clients, keeps each connection answering through 100 transactions, and is
started again with an explicit K + 1. 4 of 4 hold:

| Reactors x voters | Limit | Reserve | max_clients | Idle | Held | Peak (margin) |
|---|---|---|---|---|---|---|
| 1 x 1 | 200 | 36 | 164 | 24 | 189 | 191 (9) |
| 64 x 1 | 388 | 288 | 100 | 213 | 314 | 316 (72) |
| 16 x 3 | 204 | 104 | 100 | 73 | 173 | 176 (28) |
| 4 x 7 | 200 | 72 | 128 | 44 | 173 | 176 (24) |

In each case max_clients is exactly limit - reserve, every held connection is served, and K + 1
exits 78. `descriptors.hh` is unchanged since 4b302a82, and the suite's budget test passes (7680cc).

Correction to round 3: it said `test_daemon.sh` keeps the ACL refusal. It has no ACL case, at
9df98c9f or now. The secrets ACL case is `test_service.cc:174-187`, which needs `setfacl` (Linux
only); the private-config tests' write grant covers every kind on macOS and Linux.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no (fixed) | defect | Still fixed. Every main, secrets and key file goes through `read_private_configuration` on one descriptor (the table above). | 7680cc; `config_trust_internal.hh:73-108` | |
| F2 | no (fixed) | defect | Still fixed. No scanned page states a weaker mode for a private file; the real tree's only findings are F8's false ones. | a3431f, 3e506b | |
| F3 | no (fixed) | gap | Still fixed. An explicit K + 1 exits 78 in 4 of 4 cases. | 0e5b0b | |
| F4 | no (fixed) | defect | Holds at the head. The reserve is 32 + 4 x reactors + 4 x peers, and the default shrinks to exactly limit - reserve and serves every connection it allows, at 1 to 64 reactors and 1 to 7 voters. | 0e5b0b; 7680cc; `descriptors.hh:21-26,37-39` | |
| F5 | no (moved, D174) | defect | The owner moved it to history-batch-descriptors, whose A2 rewrites the note's Descriptor budget section. Until then "history fetches" (`server-composition.md:95`) claims a margin the history batches exceed. | `history-batch-descriptors.md:8,13` | |
| F6 | yes | gap | Reopened. The note says `check_docs.py` refuses a sentence that states a file's rule otherwise than its row, by "a mode, a `chmod` grant or an access phrase ... with a refused bit, an ACL grant, or a root owner with no group or other read", and that "a clause that states a refusal is not read as a grant" (`server-composition.md:136-141`). Of 29 fresh sentences, 24 state a refused rule and 5 a correct one. 19 of the 24 pass, all but the 5 in forms the rules know, and 3 of the 5 correct ones are refused: <br>1. `chmod` forms: `g=r`, `u+rw,g+r`, `go=rw`, `-R 640`. <br>2. Modes: `640` with no leading 0 (twice), `install --mode=640`, `-rw-r-----`. <br>3. Access phrases: "Everyone can read", "Other users may read", "readable by all", "Anyone may write", "The detent group may write", "group-accessible". <br>4. ACL grants: `chmod +a "deploy allow read"`, `setfacl --modify u:deploy:r`. <br>5. A root owner: `chown 0:0` then `chmod 600`, `install -o 0 -g 0 -m 600`, "as root with mode `0600`". <br>6. Refused, though correct: "Never make `managed.json` world-readable.", "Do not run `chmod g+r managed.json`.", "Keep `managed.json` at `0600`, not `0640`." <br>Causes: `OCTAL` takes a bare three-digit mode only right after `chmod`, `-m` or a lowercase `mode`; `SYMBOLIC` knows only `+`; `NEGATED` is case-sensitive and guards only phrase grants. | 3e506b; `check_docs.py:301-304,317,346-350` | Recommended: claim a closed grammar and test all of it. Commands: `chmod` with an octal or any POSIX symbolic mode (`[ugoa]*[-+=][rwxXst]*`, comma lists, options before the mode), `install -m`/`--mode` with `-o`/`--owner`, `chown`, `setfacl -m`/`--modify`, `chmod +a`; `ls -l` mode strings; a fixed list of phrases. Say that other prose is not checked, and read "never", "do not" and "not NNNN" as refusals. Widening the rules phrase by phrase is the alternative; it missed 11 last round and 19 now. Test: the grammar enumerated (each who x op x perm and each octal spelling with a refused bit) and these 29 sentences as `PRIVATE_CASES`; they fail at 11b3078d. |
| F7 | no (fixed, D175) | defect | Closed by D175. `detent-agent.json` goes through the one reader at `022` for every field (`detent_cli/config.cc:134`), so 0666 and a second link are refused, as `configuration.md:172-174` says. That sentence's ACL half is F10. | 7680cc; fails-without 7be2de | |
| F8 | yes | defect | The docs check fails at the head. `python3 -I tests/docs/check_docs.py` exits 1 with four REMOVED lines at `SHARED_LIBRARY_DECISIONS.md:90`, "mode bits 0002, its reader refuses 077", for both `secrets` rows, `managed.json` and the TLS key. The sentence is right: "Detent refuses any group or other access on secrets files and TLS private keys (077) and group or other write on its main configuration files (022), D175". The parentheses cut it into clauses (`check_docs.py:319`), so "group or other write" sits in a clause with no refusal verb and no file of its own, and takes the whole sentence's files, the secrets and keys (`:433`). 91a5808b wrote it after the last docs job, and no Docs workflow ran after it: `docs.yml`'s push paths (`:5-13`) leave out `docs/*.md`, `README.md` and `QUICKSTART.md`, which this quest's `removed()` scans (`check_docs.py:539-541`), and `ci.yml` ignores them (`:5`). | a3431f, 3e506b; `check_docs.py:319,433,539-541`; `.github/workflows/docs.yml:5-13` | Let the refusal reach the conjunct, for example by keeping a parenthesis that holds only a mode inside its clause. Test: the sentence in `PRIVATE_CASES` as one that passes; the self-test fails at 11b3078d. Add the scanned pages to `docs.yml`'s paths, so a push that changes only a page runs the check. |
| F9 | yes | defect | `--status` needs the secrets file and the TLS key, which a health probe never uses, so under the documented layout only the service account can run it. The authority loads its whole role configuration before the status branch (`authority/main.cc:226-227`), reading the secrets (`service_options.cc:313`) and each key (`:239`); `probe_health` uses only the bind address, the CA and the name (`authority/main.cc:88-101`). The relay's status branch calls `load_host_options` (`relay/main.cc:108-109`), which reads its secrets (`relay/configuration.cc:167`) and key (`:210`), and uses the endpoint, the CA and the hostname. The services page installs each secrets file and key owned by the service account at 0600 (`services.md:20,30`), and the guides give the command with no account (`operations/authority.md:131`, `RELAY.md:92`). An operator gets EACCES; root opens the file and fails the owner check (`config_trust_internal.hh:88`). On main the authority's `--status` read only `authority.json`, root-owned (main's `authority/main.cc:139-142` and `services.md:20`), so root could run it: a regression. | 2cc3d9; `authority/main.cc:88-101,226-227`; `relay/main.cc:108-115`; `config_trust_internal.hh:88` | `--status` reads only the main file, never the secrets file or a key. Test: `status.py`'s cases in the suite (a running authority and relay answer `--status` with their secrets file and key at 0000); they fail at 11b3078d. With a main file owned by the service account, `--status` still runs as that account (the owner check); say so beside the command. |
| F10 | yes | defect | The ACL rule is stated otherwise than the reader enforces it, both ways. <br>1. Stricter than stated, on macOS. `SERVICES.md:92` says a root-owned 0644 `detent-agent.json` "is valid when its ACL does not add access rules", and `USAGE.md:234` refuses only "an extended ACL that adds access rules" (its next sentence says macOS refuses any). The reader's `ModeOnly` policy refuses any extended ACL (`config_trust_internal.hh:20-40,64`): with only `group:everyone deny delete`, the file is refused. <br>2. Looser than stated, on Linux, by the code. `CHANGELOG.md:16-18` says a main file with "an ACL" is refused; `configuration.md:172-174` and the note (`server-composition.md:108`) say "no ACL beyond its mode"; the note says a Linux grant "shows in the group bits through the mask, so the mode check refuses it" (`:124-126`); the quest's A5 says "refused with ... an ACL". A read entry (`setfacl -m u:deploy:r`) raises the mask to read, which `main_file` (`022`) passes, and the Linux branch returns true (`config_trust_internal.hh:53-57`). The driver tests only a write grant (`test_private_config.hh:33,37`), though its header says each kind refuses "an ACL" (`:3-4`). | ddb56d; `config_trust_internal.hh:20-40,53-57,64,68`; `test_private_config.hh:3-4,30-37` | The minimum, for both: state the rule as the code has it, in each place. macOS refuses any extended ACL, deny-only included; FreeBSD accepts only a trivial one; Linux judges an ACL by the mode bits it raises, so a main file may carry a read grant and a secrets file or key may not. Pin it in `test_private_config.hh`: a deny-only ACL refused on macOS; on Linux, a read entry passes a main file and is refused for a secret. Code options, the owner's call and never blocking: <br>1. Keep the code, with the minimum above. <br>2. Refuse any extended ACL on Linux too, as A5 reads. An extended POSIX ACL is the `system.posix_acl_access` attribute, so `fgetxattr` failing with ENODATA means mode-only, with no libacl. It narrows what Linux accepts today. <br>3. Accept a deny-only ACL on a main file on macOS (`DenialsAllowed`), as `SERVICES.md:92` reads. |
| O1 | no (resolved, D175) | gap | Each key passes the reader at `077` before `configure` opens it by path; that check-then-open is the note's listed deviation. | `service_options.cc:239`; `relay/configuration.cc:210-212`; `server-composition.md:30` | |
| N2, N4, N5, N6, N10, N15 | no | as before | Journal follow-ups. | | |
| N7, N8 | no (listed) | as before | Listed deviations. | `server-composition.md` | |
| N16 | no | gap | As before: SIGHUP kills a daemon with no drain and no log line. It predates the quest. | 3d5ad5 (round 3) | Ignore SIGHUP, or stop on it as on SIGTERM. |
| N17 | no (fixed) | nit | The reader opens with `O_NOCTTY`. | `config_trust_internal.hh:84` | |
| N18 | no | nit | As before, and older than the quest: the services page installs `rc.d/detent-authority` and runs `service detent-authority`, but the script is `detent_authority`. | `operations/services.md:97,100`; `packaging/rc.d/detent_authority` | |
| N19 | no | nit | The note says `test_daemon.sh` shows the daemon refusing "a secrets file readable through an ACL (F1)" (`server-composition.md:157-158`). It has no ACL case; that case is `test_service.cc:174-187`, Linux only. | `test_daemon.sh`; `test_service.cc:174-187` | Name `test_service.cc` and the private-config tests. |
| N20 | no | nit | By the code: `configuration.md:165` lets every main file be root-owned 0640 or the service account's 0600. Every local reader reads `detent-agent.json` (`detent get`; "public", `SERVICES.md:92`), and either mode stops a reader outside that group or account. | `configuration.md:165`; `detent_agent/config.cc:64` | Give `detent-agent.json` its own row: root-owned 0644. |
| N21 | no | nit | A refused configuration file exits 1, while an open-files limit that cannot hold an explicit `--max-clients`, "a condition of the environment the operator must change", exits 78 (`descriptors.hh:13`). | 2cc3d9 (exit 1); `test_daemon.sh:37` | Exit `EX_CONFIG` for a refused configuration file too. |
| N22 | no | gap | CI 46748421723 at 11b3078d failed only on bindings-macos-15, cancelled with no runner; A3 needs a green run at the landing commit. | CI 46748421723 | Rerun it. |

## Not run

- Linux and FreeBSD. Every probe ran on macOS. F10's Linux half and N20 are by the code; CI's Linux
  ACL cases grant write only, and CI skipped freebsd.
- Another account. Root's refusal in F9 is by `config_trust_internal.hh:88`; the probe stands in for
  an operator with mode 0000.
- A running relay under `--status`: the relay probe stops at the loader, and with every file
  readable it reached the connection.
- DNS lookups for named voters. All probes use literal addresses.
- The suite and CI: I reused 7680cc and CI 46748421723.
- This review ran as a subagent, not as a titled session of its own.
