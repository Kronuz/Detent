# rc5-operator-values review: design

Commit: 3dec6c78febde701860b03b9207a58daa1672d9e
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 2 reviews fix round 1 (b45ee559..3dec6c78; the branch head 22fc416d changes journal files
only) as one mechanism. The carry closes F1 and the KEYS `-` rows close F2: a 1.1 that turns rows
into exclusions fails its D9, and a dumper that refuses agent `--quiet` or get's
`--reader-validation` fails both checks. F3 is closed wherever a parser runs on the list it
reports: the loaders' key lists, the process schemas, logging's value flags, TMPDIR to TEMPDIR and
the pinned logger's variables. It stays open where a reader sits beside a hand-kept list: a later
release that reads a new variable, flag or switch the way this code reads its own passes the check
and is honored (D4, which is round 1's P4b unchanged, D5 and D6). F3's class is round 1's, so this
round opens a converge item. Probe job 261221-175121-23dbc8: 16 of 16 as expected.

## The three questions

1. **One place to add an input (Q1).** Not yet. Where a parser runs on the list it reports, the
   list entry is the one edit and coverage then demands the row: the JSON keys (fields() reports
   the list it checks and the members present, json_fields_internal.hh:81-87; D2 and D3 fail), the
   daemons' flags and variables (authority main.cc:65-72, 100-120; agent main.cc:78-88, 122-125),
   logging's value flags (logging.cc:12, 33), TMPDIR to TEMPDIR (config.cc:24-34) and the pinned
   logger's variables (config_dump.py:357-376). Elsewhere the read and its list are two edits, and
   coverage sees only the list (F3):
   1. The XDG and HOME reads are literals beside kConfigVariables and kStateVariables, as is
      XDG_RUNTIME_DIR beside kRuntimeVariables (config.cc:21-24 against 40, 43, 62, 79, 82). D4
      adds a read and it is honored.
   2. Logging's switches: kSpellings is a copy beside `verbose_flag` and `arg == "--no-color"`
      (logging.cc:13-15, 19-20, 34-37); it names `-v`, `-vv` and `-vvv` of a family verbose_flag
      takes at any length, and its static_assert counts the value flags only. D6 adds
      `--quiet-log` and it is honored.
   3. The agent's `setting()` reads any variable its caller names (main.cc:68-73); three callers
      pass `nullptr` today (137, 146, 159). D5 names one and it is honored.
   4. get's mode flag is a literal (main.cc:96) and `inputs get` prints a copy
      (config_dump.cc:472), beside a copy of ReaderCapacity's naming rule (config_dump.cc:478-484
      against reader_capacity.cc:12-17, 25-28). D5 adds `--quiet` beside `--system`; get accepts it.
   5. A new loader. One the dumper runs reports its lists, but the dumper calls each role's
      loaders itself, mirroring main() (config_dump.cc:201 against authority main.cc:347;
      config_dump.cc:338 against managed_host.cc:210), on the files config_dump.py names (38-66),
      so a loader only the binary calls reports nothing. This is round 1's site (v), which the
      journal's class table drops.

   A new logger variable fails when the upgraded logger reads it as a literal `getenv("NAME")` in
   a top-level source file (logger_variable_unlisted), and passes otherwise (N9).
2. **The carry (Q2).** Yes, for the life of release 1, with no per-release case. In `--later`,
   PREV's config_dump.py requires HEAD's table and corpus to keep each PREV row (ID, BASE, INPUTS,
   KEYS a subset), each exclusion (or a row naming its input) and each corpus leaf
   (config_dump.py:379-407, 437-440), and D9 runs PREV's scripts (cross_version.sh:15, 219-223).
   Each release checks its predecessor the same way, so the chain is transitive: a 1.1 that turns
   its TMPDIR rows into exclusions fails its D9 (B1b), and only a 1.1 that skipped its D9 would let
   a 1.2 stop honoring TMPDIR (B1c passes; the control B1d fails). config_selftest.sh:49-54 holds
   each carry rule. The dumper changing:
   1. `--later` compares dump lines and skips coverage (config_dump.py:514), so a HEAD dumper that
      reports nothing passes D9 (B2a) and fails its own check (B2b). The observe protocol stays
      HEAD's own; the command line and dump lines are frozen, which config_dump.cc:8-10 now says.
   2. The carry adds release 1's table grammar to that frozen surface: PREV's parser reads HEAD's
      table, so a later column, token kind or exclusion kind fails D9 at setup (B3; N6).
   3. The carry holds while HEAD's cross_version.sh passes HEAD's corpus (:222), as all of D9 holds
      while HEAD's driver runs it.
3. **The observer (Q3).** Small, and inert in production: one null function pointer tested per
   report (json_fields_internal.hh:21-31, 81-87), set only by the dumper (config_dump.cc:495), the
   shape round 1 proposed. All 951 lines of b45ee559's golden are in this commit's 1065, so the
   parse rewrites changed no recorded value. Two qualifications:
   1. One production change: `temp_directory()` skips an empty TMPDIR, TMP, TEMP or TEMPDIR, where
      std::filesystem::temp_directory_path stops at it and fails (E1), and no row pins either (N7).
   2. The header's contract, "each parser reports the list it runs on"
      (json_fields_internal.hh:21-22), does not hold at Q1's five sites: there the reported list
      is a second copy, and `inputs ROLE` carries two more. That is F3, not a second mechanism: the
      observer is the one way, fed by copies at those sites.

   The `value` kind exports two choices the dumper cannot see otherwise, the config path searched
   and the system publisher (config.cc:126-134; agent config.cc:22-23), through the same channel.

## Class closure (the journal's "Fix round 1" table)

| Class | Site | Fails-without job (killed) | My probe | Status |
|---|---|---|---|---|
| 1. coverage from the parsers' own lists (D-F3, C-F1) | loader key lists | loader_key_shared_name 261221-172654-9e4f3b | D2 fails (round 1's P3c, a hoisted list) | closed |
| | process schema keys | none ("as P3a") | D3 fails (a key in the authority's schema) | closed; D3 can serve as its mutant |
| | logging flags | logging_flag_added 261221-172658-4a48fb, verbose_not_repeated 261221-172703-dbd1dc | D6 passes (a switch) | value flags closed; switches open (F3 b) |
| | location variables | location_variable_added 261221-172707-9fe9aa (edits the list and the read), tmp_fallbacks 261221-172711-1d032b | D4 passes (the read alone) | TMPDIR to TEMPDIR closed; XDG and HOME open (F3 a) |
| | the pinned logger's environment | logger_variable_unlisted 261221-172715-d5176e | none | closed, with N9 |
| | agent variables, get's mode flags (new sites) | none | D5 passes | open (F3 c, d) |
| | loader calls (round 1's (v)) | none; not in the table | none (file:line) | open (F3 e) |
| 2. every accepted input checked (D-F2, C-F2) | exclusions name an input | excluded_flag_dropped 261221-172718-67475b | none | closed |
| | agent --quiet | quiet_refused 261221-172723-feec46 | C1a and C1b fail | closed |
| | get --reader-validation prepared | get_validation_refused 261221-172727-47262e | C1a and C1b fail | closed |
| | -h, detent help | none ("(record)") | read: cli_flags.sh:95-103 against `-h 0` and `help 0` in release-1/cli/*.exits | closed; no fails-without of its own |
| | system config location | system_dir 261221-172730-105f21 | none | closed |
| | system publisher default | system_publisher 261221-172734-bb75f5 | none | closed |
| 3. freeze carried release to release (D-F1) | rows, exclusions, corpus keys | carry_disabled 261221-172737-e5306f | B1b fails; B1d the control | closed |
| placeholders deterministic on every host (C-F3) | UID | uid_whole 261221-172741-ce6255 | none | closed |

## Evidence I relied on

- Suite 261221-172621-9f97d1 at 3dec6c78: done, exit 0 in 845 s, 257 of 257, the nine release
  ctests among them (test_release_config_effective, _config_selftest, _config_corpus,
  _config_strict, _cli_flags, _cli_flags_removed, _operator, _fixtures, _record_guard).
- The nine A8 fails-without, 261221-172624-fb9552 to 261221-172650-59480d at 3dec6c78: each exited
  1, mutant.sh's "killed". I took them by exit status.
- The thirteen class mutants in the table, 261221-172654-9e4f3b to 261221-172741-ce6255 at
  3dec6c78: each exited 1 and its log says MUTANT KILLED; I read each first FAIL line (for
  example loader_key_shared_name: `the authority loader's list at (top level) accepts namespaces,
  which no corpus file holds`). They show what each site's test kills; my probes cover the reads
  they do not edit.

## What I checked myself

- **Read.** The quest file, PLAN D235 and D236, the journal at 3dec6c78 (Fix round 1, Rulings),
  `git log main..3dec6c78` (a3e68a0c, 9b02d9ac, 6747dd8a, 4e8b61e8, 3dec6c78) with its diffs, the
  observer (json_fields_internal.hh), logging.cc, config.cc, agent main.cc, config.cc and
  reader_capacity.cc, authority main.cc's process namespace, config_dump.cc, .py and .sh,
  cross_version.sh, cli_flags.sh, config_selftest.sh, inputs.txt and the release-1 CLI goldens.
- **Static.** Every `getenv` in src/: authority main.cc:101 runs on kVariables, agent main.cc:71
  reads what `setting()` is given, config.cc:28, 40, 43, 62, 79, 82 and 151, and the STOP hooks
  (authority main.cc:206, 208). The pinned logger's and term_color's six reads, each a literal in
  a top-level file. b45ee559's golden against this commit's: 0 lines gone. `site_check.py`
  compares each row's SITE line with its inputs (N8).
- **Probe job 261221-175121-23dbc8** (`probe.sh`): done, exit 0 in 731 s, "PROBES DONE: 16 of 16
  as expected", checkout clean after. It builds release_config_dump at 3dec6c78, then runs
  config_dump.sh with edited tables, wrapped dumpers and rebuilt source edits. Each probe prints
  `PROBE ID: EXPECT x, GOT y`, and each DEMO one direct dumper run.
  - S0: round 1's static.sh exits 1 (`config_dump` has no `SOURCES`): the regex is gone.
  - A0 pass: the committed golden holds (615 effective values, 342 rows, 350 inputs named).
  - B1, three releases. 1.1 is this commit with its eight TMPDIR rows (env and precedence, four
    roles) turned into exclusions and its golden re-recorded; 1.2 stops honoring TMPDIR.
    - B1a-record and B1a pass: 1.1 records 334 rows and passes its own check.
    - B1b fail: 1.1's D9 against 1.0, `carry: row authority/env:TMPDIR (env:XDG_RUNTIME_DIR=
      env:TMPDIR=@ROOT@/tmp) is gone from HEAD's inputs.txt`, and the other seven.
    - B1c pass: 1.2 against a 1.1 that got through, which B1b now prevents.
    - B1d fail, the control: 1.2 against 1.0, `process.runtime_dir: @ROOT@/tmp/@RUNTIME_LEAF@
      became /tmp/@RUNTIME_LEAF@`.
  - B2, a HEAD dumper that prints no observe lines: B2a passes under `--later`; B2b fails its own
    check (`the authority loader reported no key list`, and each other loader).
  - B3 fail: a HEAD table with an exclusion kind release 1 lacks (`bad exclusion: exclude
    authority value process.config_path`).
  - C1a and C1b fail: a dumper refusing agent `--quiet` and get's `--reader-validation` fails D9
    and its own check (`row agent/--quiet (--quiet) does not load`, and get's).
  - D2 fail: `frobnicate_bytes` in a consensus list hoisted into a named constant (`the authority
    loader's list at (top level) accepts frobnicate_bytes, which no corpus file holds`).
  - D3 fail: `frobnicate_ms` in the authority's process schema (`the authority loader's list at
    detent-authority.json accepts frobnicate_ms, which no corpus file holds`).
  - D4 pass: round 1's P4b as written, `std::getenv("DETENT_CONFIG_HOME")` first in
    `user_config_dir` with kConfigVariables unchanged. U4 before: `process.config_path` is the
    default; D4-honored after: `process.config_path=OUT/demo-config/detent-agent.json`.
  - D5 pass: `setting(..., "--shutdown-timeout-ms", "DETENT_SHUTDOWN_TIMEOUT_MS")` at agent
    main.cc:146, and `arg == "--system" || arg == "--quiet"` at :96. D5a-honored:
    `process.shutdown_timeout_ms=12345` (U5a: 35000); D5b-honored: `get - --quiet` loads (U5b:
    `unknown argument: --quiet`).
  - D6 pass: a `--quiet-log` branch written as `--no-color`'s is (logging.cc:36), kSpellings
    unchanged. D6-honored: `process.log_level=3` (U6: `unknown argument: --quiet-log`).
  - E1: std::filesystem::temp_directory_path with TMPDIR empty and TMP set throws (`path "" is
    not a directory`); this commit's default_runtime_dir uses TMP
    (`process.runtime_dir=OUT/demo-tmp/detent-501`). macOS, libc++.

  Rerun: `campaign job submit --quest rc5-operator-values --commit <fixed> --fresh --level light
  --minutes 75 -- bash
  /Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-rc5-operator-values-design-r2/probe.sh`.
  At a fixed commit D4, D5 and D6 must fail (the script then prints `EXPECT pass, GOT fail` for
  them), adapted where an edit no longer applies; the rest as now.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | gap | this branch | Closed. `--later` runs `carry` from PREV's scripts: HEAD's table keeps each PREV row (ID, BASE, INPUTS, KEYS a subset), each exclusion or a row naming its input, and each corpus leaf. Each release runs the same check on its predecessor, so the freeze is transitive with no per-release case. | config_dump.py:379-407, 437-440; cross_version.sh:15, 219-223; config_selftest.sh:49-54; carry_disabled 261221-172737-e5306f; probe B1b (eight carry FAIL lines), B1d the control | | freeze carried release to release | |
| F2 | no | gap | this branch | Closed. Agent `--quiet` and get's `--reader-validation prepared` are rows with KEYS `-` (the run loads and dumps its base's values), each exclusion must name an input the parsers list, and `-h` and `detent help` are cli_flags exit cases. `-h` and `help` have no fails-without of their own (the journal's "(record)"); the comparison is direct. | quiet_refused 261221-172723-feec46, get_validation_refused 261221-172727-47262e, excluded_flag_dropped 261221-172718-67475b; probes C1a, C1b; config_dump.py:349-353; cli_flags.sh:52-55, 95-103 with `-h 0` in each release-1/cli/*.exits and `help 0` in detent.exits; inputs.txt:370-374 | Optional: a mutant whose binary refuses `-h` | every accepted input has a check that holds it | |
| F3 | yes | gap | this branch | Partly closed (the class table). Coverage reads what each parser reports, but at five sites the reader does not run on the list it reports, so a later release adds an input with no row and nothing fails; the table, and so the next D9, then never holds it. (a) config.cc's XDG and HOME reads are literals beside kConfigVariables and kStateVariables, XDG_RUNTIME_DIR beside kRuntimeVariables; location_variable_added edits the list with the read, so it tests the list. (b) Logging's switches and the `-v` family: kSpellings is a copy beside the matchers, and its static_assert counts the value flags. (c) The agent's `setting()` reads any variable its caller names. (d) get's mode flag is a literal with a copy in `inputs get`, beside a copy of ReaderCapacity's naming rule. (e) The dumper calls each role's loaders itself, mirroring main(), so a loader only the binary calls reports nothing (round 1's (v), not in the journal's class table). Each breaks the observer header's "each parser reports the list it runs on". | probe 261221-175121-23dbc8: D4 passes and DETENT_CONFIG_HOME is honored; D5 passes, DETENT_SHUTDOWN_TIMEOUT_MS is honored (12345) and `get --quiet` loads; D6 passes and `--quiet-log` is honored (`process.log_level=3`); each was ignored or refused before its edit (U4 to U6). (a) config.cc:21-24 against 40, 43, 62, 79, 82; (b) logging.cc:13-15, 19-20, 34-37; (c) agent main.cc:68-73, 137, 146, 159; (d) agent main.cc:96 and config_dump.cc:472, 478-484 against reader_capacity.cc:12-17, 25-28; (e) config_dump.cc:186-201, 337-338 against authority main.cc:347 and managed_host.cc:210, config_dump.py:38-66; json_fields_internal.hh:21-23 | Each reader runs on the list it reports, so a new input is a list entry or nothing. (a) The location reads take their names from their lists. (b) The switches match from a list kSpellings is built from. (c) `setting()` reports the variable it reads through the observer, or takes it only from a listed pair. (d) One get mode-flag list that check_get_args and `inputs get` share, and the reader names from one function both call. As a backstop, the logger rule (config_dump.py:357-376) over Detent's own src/: each literal `getenv("NAME")` names a listed variable. (e) The dumper calls each role's own load function, or the lead rules loader calls outside A4 with N2. Test (fails-without): probe.sh's D4, D5 (each half) and D6 edits as mutants under tests/release/compat/mutants/, each failing test_release_config_effective. Converge item: this Class was round 1's F3, so the lead rules before another round: close the five sites (my recommendation for (a) to (d): small edits in config.cc, logging.cc, agent main.cc and config_dump.cc), or narrow A4's coverage claim to the inputs release 1.0 reads, which all hold their rows today (A0, and no unlisted read at sites (a) to (d)) | coverage from the parsers' own lists | |
| N1 | no | gap | this branch | Open, the owner's call (the journal keeps D235's per-input scope). Each input has one value: the other `--color` names, five of the eight log levels, `storage_backend` `native`, a numeric `publisher_user`, config-relative paths, and now an empty location variable (N7). | round 1's N1; inputs.txt:55-59 | As round 1: rows for the documented values before the tag, or keep the scope | the value domain of an input | |
| N2 | no | nit | this branch | Open (the journal: not folded, "the outcome says parsed"). The freeze stops at the parsed settings (`fit_clients`) and at what main() does outside the process namespace, where F3 (e) sits. | config_dump.cc:186-201; authority main.cc:347 | State the boundary in config_dump.cc's header beside N3's sentence | where effective stops | |
| N3 | no | nit | this branch | Closed: config_dump.cc's header names the command line, key names and value formats as release 1's frozen surface. | config_dump.cc:8-10 | | | |
| N4 | no | nit | this branch | Open by the contributor's ruling (one TU cannot compile main.cc twice): the get role still compiles detent-agent's flavor, and the dumper drops its logging reports. | config_dump.cc:126-127; agent main.cc:119-121 | Accept, or a second dumper TU for get | | |
| N5 | no | nit | this branch | Open, not folded: config_dump.sh passes CONFIG twice, and both directories print as `@CONFIG@`. | config_dump.sh:69-70 | As round 1 | | |
| N6 | no | nit | this branch | The carry freezes release 1's table grammar beside the dumper's interface: PREV's parser reads HEAD's inputs.txt, so a later column, token kind or exclusion kind fails D9 at setup. Fail-closed, and unstated. | config_dump.py:82-83, 110, 381-382; probe B3 | Say so with N3's sentence (config_dump.cc:8-10) and in config_dump.py's docstring | freeze carried release to release | fix round 1 |
| N7 | no | gap | this branch | `temp_directory()` changes the binaries' behavior. It skips an empty TMPDIR, TMP, TEMP or TEMPDIR, where std::filesystem::temp_directory_path, which b45ee559 called (config.cc:44 there), stops at the first one set and fails on an empty value. The new behavior is wider (an error becomes a fallback), and no row pins either, so a later release may move either way. | config.cc:23-35; probe E1-old (`path "" is not a directory`) and E1-new (`process.runtime_dir=OUT/demo-tmp/detent-501`); every TMPDIR to TEMPDIR row sets a value (inputs.txt:55-59 and each other role's) | The owner's call: keep it and add a row per role (`env:XDG_RUNTIME_DIR= env:TMPDIR= env:TMP=@ROOT@/tmp`), or stop at the first set variable as the library does | the value domain of an input | fix round 1 |
| N8 | no | nit | this branch | 25 rows' SITE names a line this round's edits moved. The 12 location rows cite config.cc:18, 39 and 55 (a blank line, user_config_dir's observe call, an `#ifdef` in default_runtime_dir) for reads at 40, 62, 79 and 82; 13 agent key rows cite agent config.cc:48-56, three lines above their schema entries (51-59). Nothing checks SITE, and carry ignores it. | inputs.txt (get/env:XDG_STATE_HOME cites config.cc:55); config_dump.py:388; site_check.py | Re-point them, or cite the list or schema entry by name | | fix round 1 |
| N9 | no | nit | this branch | The logger rule sees a new variable only as a literal `getenv("NAME")` in a top-level file of each LOGGER_SOURCES directory; a read through `secure_getenv`, a computed name or a subdirectory passes. Each of the six reads in the two pinned libraries is such a literal today. | config_dump.py:364-367 | Match `(secure_)?getenv` and walk the subdirectories other than tests and benchmarks, or name the limit in the upgrade rules | coverage from the parsers' own lists | fix round 1 |

## Not run

- **A three-checkout cross_version.sh.** B1 to B3 run effective()'s two config_dump.sh calls
  directly, with wrappers standing in for a later dumper.
- **F3 (e) by a run, and `-h` or `detent help` by a mutant:** read only.
- **Linux.** libstdc++'s temp_directory_path for N7 (whether it too stops at an empty value, and
  whether it reads through secure_getenv), and every probe: macOS only.
- **A later corpus that changes a base file's values.** The carry compares leaf paths only
  (config_dump.py:405); each row's own requirement to change its dump should catch a neutralized
  row. Not probed.
- **The correctness lens's round-2 jobs** (261221-175031-81a6a7 and the four after it): not read.
- **CI and sanitizers,** which are not this lens's.
- **My session.** I ran as a subagent of the lead, not as a session titled
  `detent · reviewer rc5-operator-values design`.
