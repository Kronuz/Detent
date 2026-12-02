# server-composition-adoption review: correctness

Commit: Detent:1e18f72153ca0b4433aec3c6d091a16bbabd2baa (quest/detent/server-composition-adoption; round 5, a
whole-mechanism re-review of private files, `--status` and the docs check under D179 and V5. The code is
4feffaf7's; 1e18f721 changes only the journal)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- Suite 261201-152147-729ade at 4feffaf7, rebuilt in its slot: 92 of 92, among them `test_status_unreadable`,
  `test_private_config_reader`, the three private-config tests, `test_relay_service`, `test_relay_config`,
  `test_managed_config` and `test_agent_secrets_mode`.
- Docs 261201-152218-93ed1e at 4feffaf7: "docs check: 32 gaps, 32 listed, 0 unlisted, 0 stale", no REMOVED or
  SELFTEST line; the site builds 60 pages, 0 broken links.
- Linux 261201-152218-0a3dfa at 4feffaf7: `test_private_config_reader` passes in gcc:13 with acl on ext4.
- CI 46769140723 at 1e18f721: every job green (freebsd and headers skipped). linux-x86_64-gcc runs the reader
  test, the three private-config tests (with `CI` set, so their `setfacl` cases must run) and
  `test_status_unreadable`, on the ubuntu-24.04 host. Docs 46769140020 green.
- Fails-without, logs read: 6ffd83 (both `main_only` flips: "authority TLS key: cannot open private
  configuration"), 5a426a (the pre-D179 header on Linux: `u:nobody:r` on main.json accepted), ccb58e (the pages
  before D179 refused), 84cd76 (round 4's tokens miss r4's set), dfb080 (the old docs.yml misses scanned pages).

## What I checked myself

Scripts are under `.scratch/detent/review-server-composition-adoption-correctness-r5/` in the home checkout;
each ran as a `--quest` job at 4feffaf7 on macOS.

### 1. Table first: every main, secrets and key file a daemon reads

| File | Daemon | Reader, rule | Test that pins the refusal | Row |
|---|---|---|---|---|
| `detent-authority.json` | authority | `load_config` (`detent_cli/config.cc:134`), `load_service_options` and `load_status_target` (`service_options.cc:71,81`); `main_file` | `test_authority_private_config` (`test_private_config.cc:67`); `test_private_config_reader` | `configuration.md:169` |
| authority `secrets` | authority | `service_options.cc:340`, skipped under `main_only`; `secret_file` | `test_authority_private_config :68`; `test_service.cc`; `test_daemon.sh:35-41` | `:171` |
| TLS keys (`peer_tls`, `publisher_tls`) | authority | `service_options.cc:263`, skipped under `main_only`, then `reactor::tls::configure` by path; `secret_file` | `test_authority_private_config :69-70` | `:172` |
| `detent-relay.json` | relay | `load_config` (`relay/main.cc:53`), `load_host_options` and `load_status_target` (`relay/configuration.cc:151,156`); `main_file` | `test_relay_private_config :50` | `:169` |
| relay `secrets` | relay | `relay/configuration.cc:185`, skipped under `main_only`; `secret_file` | `test_relay_private_config :51`; `test_relay_config.cc` | `:171` |
| relay TLS key | relay | `relay/configuration.cc:235`, then `configure` (`:237`); `secret_file` | `test_relay_private_config :52` | `:172` |
| `detent-agent.json` | agent, `detent get` | `load_config` (`detent_agent/config.cc:64`); `main_file` | `test_agent_private_config :49` | `:170` |
| `managed.json` | agent | `detent_delivery/configuration.cc:60` (`managed_host.cc:182`); `secret_file` | `test_agent_private_config :50`; `test_managed_config`; `test_agent_secrets_mode` | `:171` |

Each private-config test refuses every loose mode class, a second link, a final symlink and three ACL entries
(macOS write, read, deny; Linux `rw`, `r`, `---`) and accepts the passing mode. CAs and certificates are public.

### 2. Class sweep

1. Code. No main, secrets or key file is opened outside `read_private_configuration`: the calls above are the
   only ones, and no `ifstream`, `fopen` or `::open` in `src/` or `include/` reads configuration (the rest are
   state files). Each key is opened again by path by `reactor::tls::configure`, the listed deviation.
2. `--status`. The authority (`authority/main.cc:224-236`) and the relay (`relay/main.cc:108-121`) load
   `load_status_target`, the one loader under `main_only`: the whole main file validates, and the secrets file,
   the keys and the server TLS contexts are never opened (`service_options.cc:262-263,335-339`;
   `relay/configuration.cc:130-131,184-201`); the probe's client context takes only the public CA. The agent's
   `--status` reads no `managed.json` (`detent_agent/main.cc:130-152,388-391`). `relay_status_mutant.sh`
   (261201-161016-2d848a) flips only the relay's `main_only`: `test_status_unreadable` passes the authority and
   fails at the relay, "relay secrets ownership, permissions or size"; the slot was rebuilt at 4feffaf7 after.
3. ACL by platform. `acl_remove.sh` (261201-160652-9556b7): a deny-only entry (macOS) and an empty entry
   (Linux) are refused alike; removing all entries (`chmod -N`, `setfacl -b`) is accepted on both. One rule.
   Removing the last entry differs by tool (N23).
4. Docs. `check_closed.py` (261201-160642-e080d6, exit 1) runs the head's own `rule_findings` on fresh
   sentences, after checking that the head's self-test is clean and all 34 `RULE_CASES` are refused: 12 of 12
   numeral sentences and 6 of 6 ACL sentences pass (F11, F12), as do 6 of 6 access phrases (F13). On the real
   tree, two paragraphs that state the private reader's ACL rule pass (F12). A table that moves `managed.json`
   to `main_file` passes (F14). RULE_LINES: F15.

### 3. The two departures (journal, Rulings, round 13)

1. ACL words refused only in a paragraph that names a main, secrets or key file: not closed (F12).
2. Seven exact command lines keep `chmod`: closed against page drift, since a changed or new command line
   leaves the list and meets `MODE`, and a listed line missing from its page is refused
   (`check_docs.py:532-536`). Its two weaknesses are F15, neither blocking.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1-F5, F7, O1 | no | as before | F1-F4 and F7 fixed, F5 moved (D174), O1 resolved, at round 4. Nothing since changes them: `descriptors.hh` is unchanged since 4b302a82. | round 4; 729ade | |
| F6 | no (superseded) | gap | Partly fixed: round 4's 29 sentences are refused, outside the table and accepted inside it. The class is open again where D179 promised a closed check: F11 (numerals), F12 (ACL). | 93ed1e; 84cd76; e080d6 | F11, F12 |
| F8 | no (fixed) | defect | Fixed. The head's docs check is clean. `SHARED_LIBRARY_DECISIONS.md:90` links the table, and its old sentence is a RULE_CASES case. docs.yml runs on every scanned page on push and pull_request (`docs.yml:5-31`), which `workflow_findings` enforces. | 93ed1e; dfb080 | |
| F9 | no (fixed) | defect | Fixed. `--status` validates the whole main file and opens no secrets file, key or server TLS context (class sweep 2). | 729ade; 6ffd83; 2d848a; CI 46769140723 | |
| F10 | no (fixed) | defect | Fixed. Any extended access ACL is refused: Linux by the presence of `system.posix_acl_access` (`config_trust_internal.hh:75-81`), macOS any `ACL_TYPE_EXTENDED` ACL (`:22-42`), deny-only included, tested per kind on both. The table states it once (`configuration.md:182-185`); its two restatements are F12. | 729ade; 0a3dfa; 5a426a; 9556b7 | |
| F11 | yes | defect | The check does not refuse a mode numeral "in any spelling" (`check_docs.py:252`; D179, A6: "any mode numeral"). 12 of 12 fresh sentences pass: <br>1. A leading-zero numeral before a period or comma: "Keep `managed.json` at 0640.", "Set `managed.json` to 0640, then restart the agent.", "The relay secrets file may be 0644." <br>2. A bare `640`: "Keep `managed.json` at 640.", "Its mode bits may be 640 on `managed.json`." <br>3. `0o640`, twice (one in `os.fchmod(fd, 0o640)`); a nine-character `rw-r-----`; `g+r` and `u=rw,g=r` with no `chmod`. <br>4. Any Markdown heading: "### chmod 640 managed.json", "## Keep `managed.json` at `0640`". <br>Causes: the numeral's lookahead refuses a following `.` or `,` (`:255`); `mode` must touch its digits (`:256`); no pattern for `0o`, nine characters or a symbolic mode; `paragraphs()` drops every line starting with `#` outside a fence (`:398`), so headings are never scanned. Round 4's set passes only because it backticks its numerals or says "mode". | e080d6; `check_docs.py:252-257,398` | Scan headings, and refuse on every line: an octal numeral with a leading `0` or `0o`, before any punctuation; nine- and ten-character rwx strings; symbolic modes (`[ugoa]*[-+=][rwxXst]+`, comma lists) in code spans; `fchmod`; in a paragraph naming a reader file, any bare 3- or 4-digit octal numeral. Test: these 12 sentences in RULE_CASES, refused outside and accepted inside; the self-test fails at 4feffaf7. |
| F12 | yes | gap | Departure (a) does not keep the ACL check closed. D179 (1) and (3): no other page states an ACL rule, and the rule is one sentence in the table. ACL words are refused only in a paragraph that names a reader file (`check_docs.py:435-444`), so: <br>1. Two scanned paragraphs restate the private reader's ACL rule per platform and pass: `docs/USAGE.md:238`, rewritten in d1a87274 ("On Linux, the configuration reader reads the POSIX access ACL attribute ... FreeBSD accepts a successfully inspected trivial ACL ..."), and `docs/mechanisms/server-composition.md:125-128` ("Linux refuses ..., macOS refuses ..., FreeBSD accepts only a trivial one"). Both are right today; neither is checked. <br>2. 6 of 6 fresh ACL sentences pass: no file named ("On Linux, Detent accepts a read-only ACL entry on the daemons' settings."), the file named in the paragraph before, "The relay's token file may carry an ACL.", `nfs4_setfacl -a ...`, `chacl ...`, "Add an ACE for the deploy user to `managed.json`." | e080d6 (its real-tree list marks both paragraphs PRIVATE); `check_docs.py:254,261-269,435-444` | Recommended, closed: refuse the ACL words (ACL, ACE, access control list or entry) and every ACL tool (`setfacl`, `getfacl`, `nfs4_setfacl`, `chacl`; `chmod +a` is `chmod`) on every scanned page outside the table, except an explicit list: exact lines, or the pages that describe the generation readers (e080d6 lists their 13 paragraphs). USAGE.md:238 and the note's paragraph then link to the table; the note may keep its mechanism sentence as a listed line. Alternative, the lead's: narrow D179 (1) and A6 to the departure, and say that ACL prose outside such paragraphs is not checked. Test: the 6 sentences in RULE_CASES; the real tree refuses USAGE.md:238 at 4feffaf7. |
| F13 | no | gap | The note says a paragraph naming a reader file "states no phrase of who else may use it either" (`server-composition.md:139-140`). 6 of 6 fresh phrases pass: "read permission", "Let the detent group read", "are allowed to read", "Group read ... is fine", and two whose file the name list misses ("The publisher's key may be group-readable.", "The authority's credentials may be world-readable."). A phrase list is open; D179 did not ask for one, and round 4's six phrases are refused. | e080d6; `check_docs.py:261-269` | Say in the note and the check's comment which phrases (`ACCESS`) and names (`READER_FILES` and the table's) it knows, and that other prose is not checked. Best with F12, which rewrites that paragraph. |
| F14 | no | gap | The check compares each rule's bits, not which file follows which rule. A table that moves `managed.json` to `main_file` at root-owned `0644` passes `table_findings` and the self-test, though the agent reads it at `secret_file` (`detent_delivery/configuration.cc:60`). The table is right today. | e080d6 | Let `test_private_config.hh` take each kind's passing modes from its file's row, so a row its loader refuses fails the suite. |
| F15 | no | nit | Departure (b)'s two weaknesses. (1) Each listed line's rules are named by hand in RULE_LINES, not derived from the rows its file names match: a listed `chmod 644 managed.json` naming `main_file` passes; owners (`-o`) are not compared. (2) A listed line is left out of its paragraph's name match (`check_docs.py:421,435`), so "# the detent group may read it too" beside `chmod 600 managed.json` passes, while the same block with an unlisted line naming the file is refused. | e080d6 | Derive each listed line's rules from `file_names`' rows; match names over every line of the paragraph. |
| N2, N4-N6, N10, N15, N16, N21 | no | as before | Journal follow-ups, outside these mechanisms. | round 4 | |
| N17-N20, N22 | no (fixed) | nit | N18 (rc.d name), N19 (test_daemon.sh claim) and N20 (`detent-agent.json` row) are done; CI is green at 1e18f721, bindings-macos-15 included (N22). | CI 46769140723 | |
| N23 | no | nit | Removing the last ACL entry differs by tool: macOS `chmod -a` leaves no ACL and the file is accepted; Linux `setfacl -x` leaves a mask entry, an extended ACL (`ls -l` shows `+`), so the file stays refused until `setfacl -b`. Both follow "no extended ACL", but the refusal says "ownership, permissions or size" and names no ACL. | 9556b7 | Name the failed check in the refusal, or `setfacl -b` and `chmod -N` in the table's sentence. |
| N24 | no | nit | `configuration.md:163` calls the table "the one place the docs state a file's owner and mode"; the check covers modes, not owners: `USAGE.md:161` states `managed.json`'s owner, and "Keep `managed.json` owned by root." passes. D179 names modes, `chmod` and ACLs only. | e080d6 | Say "mode" there, or check owner words. |
| N25 | no | nit | `configuration.md:186-188`: "run it as an account that can read the main file". Root can read a service-account-owned `0600` main file and is refused by the owner check (`config_trust_internal.hh:100`). | by the code | "the main file's owner, or any account that can read a root-owned one". |

## Not run

- Another account or root: the owner check (N25) is by the code; `test_status_unreadable` stands in for another
  uid with mode 0000, as A7 allows.
- FreeBSD (CI skips it) and Linux NFSv4 mounts: the note says an NFSv4 ACL is not checked, which D179 (3)'s
  mechanism, the access ACL's presence, leaves out.
- A5: `campaign status` shows it pending, since its fails-without 7be2de reverts code that has changed; a fresh
  A5 mutant is the lead's.
- The suite, CI and the F4 survey 12c384: reused, not rerun.
- This review ran as a subagent, not as a titled session of its own.
