# server-composition-adoption review: correctness

Commit: Detent:99f9aeaed4d01d00a1f304a26c113cd97aee4e2e (quest/detent/server-composition-adoption; round 6, a
narrow re-review of the docs check under D180. The head f7c21492 changes only the journal)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- Docs 261201-162651-a5e837 (at 7bec16b1, code 99f9aeae): `check_docs.py` clean, so its self-test (RULE_CASES,
  HEADING_CASES, PLAIN_CASES, LINE_CASES, the table and reader swaps) and the real tree pass; site 60 pages, 0
  broken links. GitHub Docs 46778904268 at 99f9aeae: success.
- Probe 261201-162639-65a5eb at 99f9aeae: round 5's e080d6 sentences on the new API, 0 numeral or ACL sentences
  missed; the moved `managed.json` table refused; the F15 (2) block refused.
- Fails-without 261201-162655-1bb28b (mutant 7db4114e): the new RULE_CASES at the previous check, exit 1, 29
  SELFTEST misses (log read whole).
- Suite 261201-162435-393a01 at 7faa667b: 92 of 92; 99f9aeae changes only `check_docs.py` since.
- Not relied on: CI 46778904821 at 99f9aeae is still queued.

## What I checked myself

Script: `.scratch/detent/review-server-composition-adoption-correctness-r6/probe_d180.py` in the home checkout,
run as 261201-164745-7a4ab0 at 99f9aeae. It calls the head's own `rule_findings`, `line_findings`,
`table_findings` and `reader_reads`.

1. Spellings (question 1). 68 fresh sentences, each stating a listed spelling: 46 refused, 22 missed (F16).
   Refused: leading-zero numerals before `.`, `;`, `:`, `!`, `?`, `)`, quotes, `/` and `-`; `mode:0640`;
   `0o600`, `0o0640`; `-m640`; `is 600` on a mode line; `o+r`, `ug+rw,o-rwx`, `a-w`, `g+rX`, `=rw`; ten- and
   nine-character `-` strings with `+` or `@`; `os.chmod`, `CHMOD`, `SETFACL`, `chmod +a`; ACL, ACLs, Access
   Control List; and every carrier: headings, table rows, HTML comments, indented and `~~~` code, front matter,
   list items, quotes.
2. Ordinary text (question 2). 31 plain sentences: all commands pass (`curl -s`, `-sS -o -w`, `-so`, `tar -xzf`,
   `tar -x -C`, `ls -l`, `ls -la`, `grep -rw`, `rsync -av`, `cp -a`, `sed -i -e`, `gcc -o`, `make -j4`,
   `nice -n 19`, `python3 -m venv`, `docker -p 8080:8080`, `ssh -p 2222`), as do versions (0.6.40, 1.0.640,
   v0.640), ports, `0.0.0.0:8318`, dates, `+0700`, `1,000`, a commit hash and `count=640`. Two configuration
   values on a line naming `managed.json` are refused (N27).
3. Exceptions (question 3). Every one of the 17 lines trips a listed spelling, so each is needed: 13 the
   generation readers' ACL words, 3 counts or sizes after a preposition (`to 256` twice, `is 320`), 1 the
   CHANGELOG's `000...007` bound. Each is an exact stripped line with a reason; none states a main, secrets or
   key file's rule (the one that names a reader file, RELAY_ARCHITECTURE's "private file reader's 1 MiB
   limit", trips only `to 256`).
4. F14 (question 4). Seven table edits are refused: `detent-agent.json` on `secret_file`, `detent-relay.json`
   moved to the secret row, the TLS key row on `main_file` at `0644`, the authority's `secrets` file moved to the
   main row, `managed.json` on no row, `managed.json` also on a rule-less row, an unbackticked `secrets` cell.
   On the reader side, a source copy whose `managed.json` reader applies `main_file` is refused, and a ninth
   call, direct or through a using-declaration, is refused by the count.
5. F15 (question 5). Listed lines take their file's row: `chmod 640 managed.json`, `--mode=0644` on
   `managed.json`, `chmod 640 detent-agent.json` and an unknown `server.key` are refused; the seven real lines
   pass. Modes `line_findings` cannot parse pass (F17).
6. Honesty (question 6). The note (`docs/mechanisms/server-composition.md:133`) is accurate about the bare
   numeral: "after at, to, be, is, as or of on a line about modes or a reader's file". The check's header,
   which the note defers to ("the check's header lists each spelling"), is not (F16). Both say prose in other
   words is a review matter (`check_docs.py:255-256`), which closes F13.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1-F10, O1 | no | as before | As at round 5: fixed, moved (F5, D174) or superseded (F6 by F11-F12). Nothing since 1e18f721 touches code. | round 5 | |
| F11 | no (fixed) | defect | Confirmed fixed. All 12 round-5 sentences are refused, headings included, and are RULE_CASES that fail at the previous check. The class keeps the gaps in F16. | 65a5eb; a5e837; 1bb28b; 7a4ab0 | |
| F12 | no (fixed) | gap | Confirmed fixed. ACL words and every `*facl` tool and `chacl` are refused on every line, with no file named ("An Access Control List on the key."); the 6 round-5 sentences are refused; `USAGE.md:238` and the note's paragraph now link to the table. The lowercase, hyphenated and line-wrapped spellings are in F16. | 65a5eb; 7a4ab0; 1bb28b | |
| F13 | no (closed) | gap | Closed by D180. The header and the note say that the check covers its listed spellings and WHO_MAY phrases only, and that other prose is a review matter. | `check_docs.py:255-256`; note `:133` | |
| F14 | no (fixed) | gap | Confirmed fixed. Each file's row must carry the rule its reader's call applies (`READS`, `check_docs.py:268-317,508-525`). 7 table moves and 3 reader-side changes are refused. | 7a4ab0; 65a5eb; a5e837 | |
| F15 | no (fixed in part) | nit | (2) Confirmed fixed: names match over every line of a paragraph, listed lines included (65a5eb). (1) Fixed for numeric modes and `-o OWNER`: a listed line's file takes its row's rule and modes (7a4ab0). The rest is F17. | 65a5eb; 7a4ab0 | F17 |
| F16 | yes | defect | The documented list is wider than the patterns. A6 and the header (`check_docs.py:246-251`) say these are refused, and 22 of 68 fresh sentences pass: <br>1. `ls` strings with a type letter: `drwxr-x---` and any `l...` string. The lookahead `(?=-*[rwxsStT])` (`:337`) rejects the `d` or `l` that the next class allows. <br>2. Bare numerals. The header says "where the line or its paragraph ... names a reader's file", but `:622` passes the line's own match: "Restart after editing `managed.json`.\nKeep it at 640." and the hard-wrapped "Keep `managed.json`\nat 640." pass (the site wraps its pages). The header also omits AFTER's six prepositions (`:322`), so "Set the permissions 640 on the key.", "Permissions: 640.", "Use 640 for `managed.json`.", "`managed.json`: 640", "Use modes 640 and 600.", `find -perm 644` and `mkdir -pm 700` pass. <br>3. Leading-zero octal: `find /etc/detent -perm -0044` (the lookbehind refuses `-`, `:321`), five digits `02750` and `00640` (`[0-7]{2,3}`), and `0O640`. <br>4. Symbolic: `go=`, `+t`, and `-w` without a who. Requiring a who with `-` is round 15b's deliberate choice, but D180's text (`[ugoa]*[+-=][rwx]+`, PLAN.md) and the header do not say so. <br>5. `fchmodat` (`\w*chmod\b`, `:328`). <br>6. Lowercase "acl", "access-control list", and "access control\nlist" split by a wrap (`:339`, matched per line). | 7a4ab0 | Make the header's list match the patterns item by item. Either refuse a shape: 1 and 5 are regex fixes; 2 can use the paragraph flag `context` that `:616` already computes; 6 and the wrapped cases can match over the paragraph's joined text. Or name the shape in the header and the note as not covered (for example, `-w` without a who, the six prepositions, line scope). Test: each newly refused shape is a RULE_CASE that fails at 99f9aeae. A documented exclusion needs no test; the next review compares the header with the patterns. The lead updates D180's regex in PLAN.md. |
| F17 | yes | defect | Listed command lines skip the spellings (`:617`), and `line_findings` checks only the numerals NUMERAL finds and `-o X`, so a listed line with a mode it cannot parse passes against a row whose rule refuses that mode: `chmod g+r managed.json`, `chmod u=rw,g=r managed.json`, `install -m640 -o detent managed.json /etc/detent/` (NUMERAL's lookbehind refuses the `m`, `:351`), and `--owner=root` is not read. Today's 7 lines are right. | 7a4ab0 | Fail closed: refuse a listed line where any SPELLINGS pattern matches something other than the numerals it parsed, where a `chmod`/`-m`/`--mode` line has no parsed mode, or where an owner flag (`-o`, `--owner`) is not parsed. Test: these 4 lines in LINE_CASES. |
| N23, N25 | no | nit | As at round 5. `configuration.md:186-188` still says "an account that can read the main file". | round 5 | |
| N24 | no | nit | Still open: `configuration.md:163` calls the table "the one place the docs state a file's owner and mode"; owners are not checked. | 65a5eb ("Keep `managed.json` owned by root." passes) | Say "mode", or check owners. |
| N26 | no | nit | `line_findings` checks mode and owner separately, not as the Mode cell pairs them: `install -m 0600 -o root detent-authority.json` passes, although the row says `0600` owned by the service account and the paragraph below the table says the service cannot open a root-owned `0600` file. | 7a4ab0 | Pair them, or say that they are checked apart. |
| N27 | no | nit | AFTER refuses a configuration value on a line naming a reader file: "Set `retry_interval_ms` in `managed.json` to 200." and "The `heap_bytes` default in `managed.json` is 256 MiB." Two of the 17 exceptions are such counts. | 7a4ab0 | Accept a numeral followed by a unit, or leave it to the exceptions list. |
| N28 | no | nit | An exception is reported stale only when its line leaves the page, not when it no longer trips a spelling. All 17 trip one today. | 7a4ab0 | Report an exempt line that trips nothing. |
| N29 | no | nit | Unscanned pages still state old reader rules (`docs/dev/docs-site-audit.md:361,585`: "`authority.json` has no link-count or ACL check"). D180 scopes the check to the scanned pages. | grep at 99f9aeae | Outside the quest. |

## Not run

- CI 46778904821 at 99f9aeae (queued when I read it); the suite at 99f9aeae (393a01 ran 7faa667b, whose code
  differs only in `check_docs.py`).
- The C++ readers, `--status` and the ACL tests: unchanged since round 5, not re-reviewed.
- This review ran as a subagent, not as a titled session of its own.
