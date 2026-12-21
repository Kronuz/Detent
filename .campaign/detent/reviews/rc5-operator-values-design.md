# rc5-operator-values review: design

Commit: b45ee559bae23de1c5c63e70489515fd1a5bcbfd
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The shape is right for one release step: the dumper compiles each binary's own `process` namespace
and calls the role loaders, every row must change its dump at PREV, and D9's `effective()` needs no
per-release case. Three things keep it from holding over the life of release 1: the chain from
release to release is not transitive (F1), excluded inputs that the parsers accept are checked by
nothing (F2), and coverage, which decides what each release's table names, is not taken from the
parsers' own lists at five sites (F3). Probe job 261221-152245-a72193 shows each by a run, with a
control that fails beside each gap: 16 of 16 probes as expected.

## The four questions

1. **Shape (Q1).** Yes for one step. A default change fails, because the `minimal/` and `none:` dump
   sets print every default and a changed line fails (config_dump.py:373-378, as P1d's rows do).
   A later release's rows reach the next D9 through PREV's table with no new case
   (cross_version.sh:219-228). The shape cannot see:
   1. A later release that drops an earlier row or corpus key: the next D9 no longer checks it
      (F1). A renamed key with an alias is this case once the corpus moves to the new name.
   2. An excluded input dropped (F2).
   3. An input its own table misses (F3): a new loader file, a key named like another object's
      key, a new logging flag or location variable.
   4. A value of an input: aliases, enumerations, relative paths, numeric forms (N1).
   5. Anything after the parsed settings, such as `fit_clients` (N2). D5's "a key added in K+1 is
      optional, and its absence keeps K's behavior" holds for the parsed values, since every PREV
      line must match; what the new key's default does after the parse is not seen, and the dump
      shows the key only as new.
2. **The dumper changing (Q2).** Sound in that direction, and fail-closed. PREV's driver calls
   HEAD's dumper through PREV's command line and compares PREV's lines, so a renamed role, key or
   value format fails D9 (P5a) and an added key is a NOTE (P5b). Fidelity rests on the dumper
   compiling the binaries' code (config_dump.cc:18-21), except the `get` role's build flavor (N4).
   That makes the dumper's interface a frozen surface too, which nothing states (N3). What is
   unsound is the table and corpus changing between releases (F1), not the dumper.
3. **Reading sources (Q3).** It does not hold as code evolves.
   1. It is name-level: 8 authority names, 5 relay names and 3 managed names already sit in two or
      more objects, and a new key with any of those names passes (P3a, static_coverage.py).
   2. It depends on the shape of the code: a list hoisted into a named constant is not read (P3c).
   3. It reads only the files `SOURCES` lists.

   Coverage runs from HEAD's tree, so it decides each release's table, and so what the next D9
   freezes. The file-set limit the journal names does not force the regex: every JSON loader calls
   the one shared check, so an observer there reports each loader's allowed lists without editing
   service_options.cc or either configuration.cc. What it needs instead is
   `include/detent/json_fields_internal.hh`, `src/detent_cli/logging.*`, `src/detent_cli/config.*`
   and `src/detent_agent/config.cc`. The file set is the lead's scheduling tool; keeping the regex
   ships a second mechanism in the release tree, and the daemons' `process::schema()`, already
   compiled into the dumper, is read by regex today. I recommend one mechanism (F3's fix).
4. **One place to add an input (Q4).** No. A daemon flag with a key is listed in seven places,
   eight with a variable (`kVariables`): `kValueFlags`, `schema()`, the read in `parse()`,
   `Settings`, the dumper's `put()`, the corpus and the table, and then the golden is re-recorded.
   - **Caught:** drift between most of them. Coverage checks the parser lists against the table,
     the corpus against the table, and the source names against the corpus. The row self-check
     covers the read and `put()`.
   - **Not caught:** the logging flags (the dumper's copy), the location variables (the table
     only), the loader keys at path level and the loader registry (F3).
   - **The achievable shape:** the table cannot be the one place, because it carries values,
     bases and exclusions. Each parser has one list that the parser runs on and that `inputs ROLE`
     prints, and the table is checked against it. The daemons' flags and variables already work
     this way (authority main.cc:100-120, agent `check_args` main.cc:78-88).

## Evidence I relied on

None for a criterion: the round's jobs at this code are the correctness lens's and land's. When I
wrote this, suite 261221-150117-919ad5 had passed (exit 0) and the nine fails-without
261221-150121-ddd589 to 261221-150155-aae371 had each exited 1, which is mutant.sh's "killed"; I
did not read their logs. For how the mechanism behaves I read the contributor's unversioned
probes:

- 261221-143045-695d6d: record and the release ctests pass.
- 261221-143801-25a0eb: all nine mutants are killed. env_dropped's first FAIL comes from coverage,
  not from a value, and config_key_renamed's from a load refusal.

## What I checked myself

- **Read.** The quest file, the journal at d5877864 (Rulings), PLAN D210, D235 and D236, the
  release design's D5 and D9 (Detent:91ab11c0), rc5-freeze's architecture review and its design
  review's F8 and F10, and `git log main..b45ee559` with its diffs. Then inputs.txt,
  config_dump.cc, .py and .sh, cross_version.sh, cli_flags.sh, config_corpus.sh and operator.sh,
  the three `process` namespaces, the loaders' `fields()` lists, json_fields_internal.hh,
  logging.cc and config.cc.
- **Path-level coverage by hand.** I compared every `fields()` list with the corpus at its path
  (service_options.cc:84-339, relay configuration.cc:85-201, delivery configuration.cc:66-176,
  agent config.cc:44-63 and the process schemas). Every key is present at this commit, so A4's
  coverage clause holds today. The findings are about what the check can see.
- **The CLI goldens.** The four `release-1/cli/*.flags` and `*.exits` files at b45ee559 (F2).
- **`static_coverage.py`.** It runs config_dump.py's own `source_keys`, `key_names` and `template`
  on b45ee559's sources (it reads files and builds nothing). Rerun: `sh
  .scratch/detent/review-rc5-operator-values-design/static.sh . b45ee559
  .scratch/detent/review-rc5-operator-values-design/static` from the home checkout.
  - As is: coverage passes.
  - P3a, `subscription_limits` accepting `namespaces`: passes.
  - P3b, the same list accepting `frobnicate_bytes`: fails, naming it.
  - P3c, `frobnicate_bytes` in a list hoisted into a named constant: passes.
  - It also counts the names already held by two or more objects: authority `namespaces`, `port`,
    `certificate`, `key`, `ca`, `log_bytes`, `log_entries`, `control_bytes`; relay `address`,
    `port`, `hostname`, `ca`, `namespaces`; managed `namespaces`, `address`, `port`.
- **Probe job 261221-152245-a72193** (`probe.sh`): done, exit 0 in 433 s, "PROBES DONE: 16 of
  16 as expected", checkout clean after. It builds release_config_dump once at b45ee559, then runs
  config_dump.sh with the real dumper, with wrappers that stand in for a later release's dumper,
  and with source edits that coverage reads. Each probe prints `PROBE ID: EXPECT x, GOT y`.
  - P0 pass: the committed golden holds (576 effective values, 298 rows, 299 inputs named).
  - P1, the chain of three releases. 1.1 is this commit with its four `env:TMPDIR` rows dropped
    and its golden re-recorded; 1.2 stops honoring TMPDIR.
    - P1a-record and P1a pass: 1.1 records 294 rows and passes its own test, still "299 inputs
      named".
    - P1b pass: 1.1's D9 against 1.0 ("0 inputs named": `--later` runs no coverage).
    - P1c pass: 1.2's D9 against 1.1, the gap.
    - P1d fail, the control: 1.2 against 1.0's table fails the four TMPDIR rows,
      `process.runtime_dir: @ROOT@/tmp/@RUNTIME_LEAF@ became /tmp/@RUNTIME_LEAF@`.
  - P2, a dumper that refuses `--quiet` and get's `--reader-validation`:
    - P2a pass: D9.
    - P2b pass: its own test, "297 inputs named"; the two exclusions that now name no listed
      input pass silently.
    - P2c fail, the control: a dumper that refuses `--publisher-user` fails row
      `agent/--publisher-user`.
  - P3a pass, P3b fail (`accepts frobnicate_bytes, which no corpus file of the authority holds`),
    P3c pass: the edits above, through the real test.
  - P4a pass: logging.cc accepts `--log-format`.
  - P4b pass: config.cc honors `DETENT_CONFIG_HOME`.
  - P4a and P4b edit sources without a rebuild, and a rebuild would not change them. `inputs`
    prints the dumper's own kLoggingFlags, no list names config.cc's variables, and `SOURCES`
    names neither file.
  - P5a fail: a dump key renamed, 179 FAIL lines.
  - P5b pass: a dump key added, 15 NOTE lines.
  - P6: the rows and corpus give `color` `always`, `256` and `never`; `log_level` `debug`,
    `warning` and `info`; `storage_backend` `fallback` and `auto`; `publisher_user` digit strings
    only. The corpus files hold 0 relative paths (P6), and so do the table's rows (a grep of
    inputs.txt).

  Rerun: `campaign job submit --quest rc5-operator-values --commit <fixed> --fresh --level light
  --minutes 45 -- bash
  /Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-rc5-operator-values-design/probe.sh`.
  At a fixed commit the same cases, adapted to the fix's interface, must fail: P1c, P2a and P2b,
  P3a and P3c, P4a and P4b.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch (the table); the corpus half predates it, in main's `effective()` | D9 does not carry the freeze from release to release. `effective()` runs on PREV's corpus and table only, and nothing requires HEAD's to keep PREV's rows, exclusions and keys. Coverage asks only for the inputs the parser lists name, the corpus's leaves and the source names, and it takes any exclusion. So a 1.1 can drop, with no failure: the location rows (20) with their `place:` inputs, the precedence rows (6), any row turned into an exclusion, and a key whose name another object of its loader holds (F3), with its row. Re-recording the golden, which any added row requires, drops them there too. 1.0→1.1 still checks them; 1.1→1.2 does not, so 1.2 may stop honoring them. The byte fixtures under `release-1/` are written once (`--record`, record-guarded) and no later release needs to rewrite them. The configuration golden sits there too, but every release that adds a row re-records it, and the corpus and table sit outside it. | cross_version.sh:219-223 (only `$prev/tests/release/fixtures/config`); config_dump.py:292-321 (coverage), 349 (`--later` skips it), 384-391 (a recorded row needs a table row and a table row a recorded one, so adding a row re-records the golden); config_corpus.sh:6-7, 16-17 (restricts HEAD's corpus to PREV's keys and never requires them); probe P1a-P1d | (a) In `--later`, PREV's driver also reads HEAD's table and corpus and requires each PREV row (ID, BASE, INPUTS), each exclusion and each corpus leaf there. It runs from PREV's tree, so it must ship in release 1's driver to hold 1.0→1.1, and each release's then holds the next step, which makes the chain transitive. Or (b) anchor to release 1 as the byte fixtures do: release 1's table and corpus under `release-1/`, which `effective()` runs besides PREV's own; (b) could also land at 1.1 from the tag's files, as one added case, where (a) cannot. An append-only `--record` alone guards the re-record path, not a hand edit. Test (fails-without): P1c, 1.2's D9 against a 1.1 without the TMPDIR rows, must fail | freeze carried from release to release | |
| F2 | yes | gap | this branch | Four inputs release 1 accepts are excluded and held by nothing in D9, so a release that refuses them passes. (1) detent-agent's `--quiet`, excluded as "accepted and without effect" (`detent get` passes it to the agent it starts): not in `release-1/cli/detent-agent.flags`. (2) detent get's `--reader-validation prepared`: not in `detent.flags`; only test_agent_cli.cmake:66, HEAD's own test, runs it. (3) `detent -h` and `detent help`, excluded "as --help": `detent.flags` lacks `-h`, and detent's exit cases are `--help` and an unknown flag. (4) `-h` of the other three binaries: held by `--help` text only, which the architecture review ruled is not the source (rc5-freeze-architecture.md:157). That review named these exclusions (:153-156); what is missing is a check that holds each one. D5's "PREV's flags are a subset of HEAD's, which `cli_flags.sh` checks" cannot see a flag that `--help` does not name. | inputs.txt:328, 336, 340, 342, 344-345, 347; release-1/cli/detent.flags and detent-agent.flags; cli_flags.sh:29-32 (flags from `--help`), 52-55 (exit cases); config_dump.py:349, 294-299 (inputs checked against exclusions, never exclusions against inputs); probe P2a, P2b ("297 inputs named", no failure; P2c the control) | Add a row kind "accepted, changes nothing" (KEYS `-`: the run loads and its dump equals its base's) for `--quiet` and get's `--reader-validation prepared`, and give cli_flags `-h` for all four binaries and `detent help` as exit cases. Or record each role's `inputs` lines in the golden and have `--later` require HEAD's dumper to list each. Test (fails-without): a dumper or binary that refuses each one must fail | every accepted input has a check that holds it | |
| F3 | yes | gap | this branch | Coverage, which decides what each release's table names and so what the next D9 can freeze, is not taken from the parsers' own lists at five sites. (i) Loader keys are found by regex over a hard-coded file list, by name: a key named like another object's key passes (P3a; with a fresh name it fails, P3b), and a list hoisted into a named constant is not read (P3c). (ii) The daemons' `process::schema()` is compiled into the dumper yet read as text. (iii) The logging flags are the dumper's own copy (P4a). (iv) No list names the location variables (P4b). (v) The loader registry (`FILES`, `LOADER_OF`, `SOURCES`, `MINIMAL`) is kept by hand. A4's "the corpus covers every key the loaders' key tables accept" holds today (by hand, above), but its test cannot fail for (i)-(v). | config_dump.py:30-64, 279-289, 314-320; config_dump.cc:404-405 against logging.cc:13-22; config.cc:18-58 (TMPDIR through `temp_directory_path`, :44); static_coverage.py; probe P3a-P3c, P4a, P4b | One mechanism: `release_config_dump inputs ROLE` lists keys as it lists flags and variables, from the lists the parsers run on. The shared strict check (json_fields_internal.hh:3, 59-80, "the one object-field check every JSON loader and request parser shares") reports each call's loader prefix, allowed list and the members the corpus object holds, through a test-only observer (when unset, a null-pointer test per call, the request path's included); coverage requires every allowed key in the union of members per list, which is path-level because each list belongs to one object kind. The loaders' local `fields` wrappers pass their lists through, so the three loaders need no edit. The dumper lists `schema()` directly and an exposed agent schema; logging.cc and config.cc expose the flags and variables they read. The shared header, logging.cc, config.cc and agent config.cc change. Where those are outside the quest's file set, the lead widens it or rules that the regex stays (two mechanisms). Test (fails-without): P3a, P3c, P4a and P4b must each fail coverage | coverage from the parsers' own lists | |
| N1 | no | gap | this branch | Each input has one value, so a later release that stops accepting another value release 1 accepted passes. (1) Color: the rows and corpus give `always`, `256` and `never`; `auto`, `on`, `off`, `truecolor`, `24bit`, `256color`, `16`, `ansi` and `stacked` are unchecked. (2) Five of the eight log levels: `emergency`, `alert`, `critical`, `error`, `notice`. (3) `storage_backend` `native`, which only Linux and FreeBSD accept. (4) `publisher_user` as a JSON number or an account name, which USAGE.md:213 documents; the rows give digit strings only. (5) Config-relative paths, which the authority's and the agent's `--help` document (authority main.cc:243, agent main.cc:425); the corpus holds none (P6) and nor do the rows (a grep of inputs.txt). (6) `-vvv`, the private-file rules and the size bounds. D235 says one row per input, so the scope is the owner's call. A row added after the tag first guards 1.1→1.2. | logging.cc:13, 29, 42-51; service_options.cc:229-235 (`storage_backend`), 243-252 (relative paths); config.cc:159-160 (a numeric `StringOrUint64`), 174-175 (a relative `Path`); USAGE.md:213; usage texts authority main.cc:225 and agent main.cc:401 (`--color` auto, always, never, truecolor, 256, 16); docs/LOGGING.md:21 (the eight levels); probe P6 | Before the tag, add rows for the documented values: `--color` `auto`, `truecolor` and `16`, the five unchecked log levels, a numeric `publisher_user` and a config-relative path. Or keep the per-input scope | the value domain of an input | |
| N2 | no | note | this branch | The freeze stops at the parsed settings. The client cap a daemon uses is `fit_clients(max_clients, max_clients_explicit, reserve)`, computed after parse, and `max_clients_explicit` is not dumped. A change there, or a daemon that stops passing a parsed field on, is invisible. The outcome says "parsed configuration", which matches; D236 says "effective". | config_dump.cc:138-151; authority main.cc:349, 396-418; relay main.cc:180 | State that A4 stops at the parse, or dump the fitted values under a fixed descriptor limit | where effective stops | |
| N3 | no | nit | this branch | The dumper's command line, key names and value formats are part of release 1's frozen surface, because PREV's driver calls HEAD's dumper and compares lines. A rename fails D9 (P5a); an addition is a NOTE (P5b). Nothing says so. | cross_version.sh:219-223; config_dump.py:371-382 | Say so in config_dump.cc's header and the README row | | |
| N4 | no | nit | this branch | The `get` role compiles main.cc's detent-agent flavor (no `DETENT_READER`), while `detent` is built with `DETENT_READER=1`. So the dumper's `load` also runs `detent_logging::parse` on the file's `log_level`, `verbosity` and `color`, which `detent` skips: a `color` outside logging.cc's list would fail the `get` dump and not `detent get`. | config_dump.cc:18-21; src/CMakeLists.txt:114-115; agent main.cc:120-122; logging.cc:51 | Compile the `get` role's namespace with `DETENT_READER`, or note the difference | | |
| N5 | no | nit | this branch | config_dump.sh passes `CONFIG` twice (`full/` and `minimal/`). Both directories print as `@CONFIG@`, and `@CONFIG@` renders as `minimal/`, so a value that moves between the two directories prints the same. | config_dump.sh:62-63; config_dump.py:119-124 | Give the two directories their own names | | |

## Not run

- **A three-checkout `cross_version.sh`.** P1 runs `effective()`'s two config_dump.sh calls
  directly, with a wrapper standing in for 1.2's dumper.
- **A daemon run for N2, and `detent get` against the dumper for N4.**
- **CI, sanitizers and other platforms,** which are not this lens's. The round's suite and
  fails-without jobs were not read here.
- **My session.** I ran as a subagent of the lead, not as a session titled
  `detent · reviewer rc5-operator-values design`.
