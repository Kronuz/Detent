# rc5-operator-values: journal

State: fixing C-F1 C-F2 C-F3 D-F1 D-F2 D-F3 (fix round 1)
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Input table (the first artifact): `tests/release/fixtures/config/inputs.txt`, one row per
  input of detent, detent-agent, detent-authority, detent-relay and the managed file: ID, BASE
  dump set, INPUTS (flag, `env:`, `key:`, `place:`), the dump KEYS it changes, and the parser
  site file:line. Built from the parsers (main.cc process namespaces, logging.cc, config.cc
  location functions, reader_capacity.cc, the loaders' `fields()` lists), not `--help`.
  Exclusions are `exclude ROLE KIND NAME: reason` lines at its end (--config, --help/-h,
  --version, removed --workers/DETENT_AUTHORITY_WORKERS, the STOP_AT/STOP_SIGNAL hooks,
  agent --quiet, get's --hash/--switch/--default lookups and --reader-validation, the
  detent-agent keys detent get never reads).
- Mechanism (0485c9d3, unbuilt): each process namespace exposes the flag and variable lists its
  parser runs on; `release_config_dump ROLE FILE|- [ARGS...]` dumps flags, variables and keys
  (roles authority, relay, managed, agent, get) and `inputs ROLE` lists them; config_dump.sh
  reads CORPUS/inputs.txt, dumps each row, requires each KEYS line to differ from the BASE dump
  and the role's minimal dump, records `row/ID: key=value` lines in config-effective.txt
  (`--record`), and checks HEAD's row dump against PREV's base overlaid with the row's lines.

## Next

1. Read probe 261221-160008-9bf076 (build + print at a3e68a0c, `.scratch/probe/print.txt`): fix
   build errors and coverage FAILs (which flags/env each role now reports; add rows or reasoned
   exclusions), then re-record goldens with `.scratch/probe/record.sh` (config-effective.txt and
   release-1/cli via `cli_flags.sh --record`, for the -h/help cases).
2. Probe each new mutant (unversioned, `mutant.sh PATCH TEST`), then the round: commit, State "ready
   for review", A4 suite, the nine A8 fails-without and one per class test (table below).

## Fix round 1 (reviews at b45ee559: correctness C-F1..F5, design D-F1..F3, N1..N5)

Classes, invariant and sites; each site's value-checking test and the mutant that reintroduces it:

| Class (invariant) | Site | Test (value) | Mutant (fails-without) |
|---|---|---|---|
| 1. coverage from the parsers' own lists (D-F3, C-F1) | loader key lists (fields(), every loader) | coverage: every listed key in the corpus | loader_key_shared_name (P3a) |
| | logging flags (logging.cc kSpellings) | rows -vvv, -v -v per daemon role | logging_flag_added (P4a), verbose_not_repeated |
| | location variables (config.cc lists) | rows env:TMP/TEMP/TEMPDIR + TMPDIR precedence per role | location_variable_added (P4b), tmp_fallbacks |
| | process schema keys (detent_cli::load_config) | coverage, through the same observer | (as P3a) |
| | NO_COLOR (pinned logger) | rows env:NO_COLOR, `process.color_terminal` | none: Detent does not read it (ruling) |
| 2. every accepted input checked (D-F2, C-F2) | exclusions name an accepted input | coverage: `exclude ... names no input` | excluded_flag_dropped |
| | agent --quiet | row KEYS `-` (dump equals base) | quiet_refused |
| | get --reader-validation prepared | row KEYS `-` | get_validation_refused |
| | -h, detent help | cli_flags.sh exit cases | (record) |
| | system config location | `process.config_path` in every dump; agent/get --system-config | system_dir |
| | system publisher default | `process.system_publisher` (agent/get --system-config) | system_publisher |
| 3. freeze carried release to release (D-F1) | rows, exclusions, corpus keys | config_selftest.sh carry cases; --later runs carry | carry_disabled |
| placeholders deterministic on every host (C-F3) | UID | config_selftest.sh UIDs 0,500,501,1000,1001,2002 | uid_whole |

Non-blocking: C-F4 folded (class 2). C-F5, D-N1 (value domains): not folded, the quest's per-input
scope (D235); owner's call. D-N2 (stops at the parse): not folded, the outcome says parsed. D-N3
folded (config_dump.cc header). D-N4: the get role skips the logging scope's reports; the flavor
difference stays (one TU cannot compile main.cc twice). D-N5: not folded (cosmetic).
C notes: `exclude get key` now checked (names an agent corpus leaf); TMPDIR SITE fixed; TZ, TERM,
COLORTERM, TERM_PROGRAM, LC_TERMINAL: the logger's, not listed (ruling below).

## Blocked on

Nothing. The table is ready for the design lens (architecture review section 3 asks the design
review to read it before code); I continue with the code meanwhile and fold in its findings.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A4 | suite 261221-150117-919ad5 (pending) at b45ee559: test_release_config_effective (HEAD loads PREV's corpus, every key, defaults and row by value; coverage of loader key tables, flags and variables), test_release_config_strict (PREV refuses a HEAD-only key, naming it), test_release_cli_flags (flag and variable subsets, STOP_AT/STOP_SIGNAL excluded), test_release_operator (locations, precedence, detent get golden, --status); goldens `tests/release/fixtures/release-1/config-effective.txt`, `operator/detent-get.txt` |
| A8 | fails-without, `mutant.sh PATCH test_release_config_effective` (pending): renamed key config_key_renamed 261221-150121-ddd589, ignored_application_keys 150125-89035c; flag flag_dropped 150129-709263, ignored_authority_flag 150133-3cf058, ignored_system 150137-1079d4, ignored_mapping_bytes 150142-f90370; env env_dropped 150146-9fca54, ignored_reader_env 150150-f7862c, ignored_runtime_dir 150155-aae371. Probe 261221-143801-25a0eb (unversioned) killed all nine |

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Resume (for a fresh contributor)

- Iteration probes are unversioned jobs, never evidence: `.scratch/probe/build.sh print` (configure,
  build dumper + 4 binaries in `.scratch/build`, print to `.scratch/probe/print.txt`) and
  `.scratch/probe/record.sh` (full build, `config_dump.sh --record` into
  release-1/config-effective.txt, operator.sh --record into release-1/operator, then the release
  ctests except fixtures_mutated; logs in `.scratch/probe/`). Submit with
  `campaign job submit --quest rc5-operator-values --unversioned --cwd <worktree> --minutes 40 -- bash <script>`.
- Done: print mode passes at the working tree (job 261221-142850-888f75: 951 lines, 375 row lines,
  coverage clean, no host path leaks). Fixes since 0485c9d3 (committed with this entry): dumper
  `publisher_text` (ADL ambiguity), owner probe uses `struct Owner : RetirementNode`, row values for
  retained_state.*, image_bytes, replacement_bytes raised (full corpus is at the floor), compression
  row on minimal/managed.json, SITE lines refreshed (computed names keep their old lines).
- Pending: job 261221-143045-695d6d (record + release ctests). Read its log whole
  (`/Users/kronuz/.scratch/campaign/jobs/261221-143045-695d6d/a1/log`, then `.scratch/probe/ctest.log`
  and `operator-record.log`). If green: inspect `git diff tests/release/fixtures/release-1` (the
  operator golden gains the overridden/--switch/--hash cases), commit goldens.
- Then the probe-before-gate (D232): as unversioned jobs, `tests/release/compat/mutant.sh PATCH
  test_release_config_effective` per patch in tests/release/compat/mutants/ (flag_dropped,
  env_dropped, config_key_renamed, ignored_system, ignored_mapping_bytes, ignored_runtime_dir,
  ignored_application_keys, ignored_authority_flag, ignored_reader_env); each must print killed by
  the row's value line. Read each log whole.
- Then the round: commit State "ready for review"; `campaign job submit --quest rc5-operator-values
  --for A8 --fails-without <patch> -- <test>` per family (renamed key: config_key_renamed; flag:
  flag_dropped + ignored_authority_flag + ignored_system + ignored_mapping_bytes; env: env_dropped +
  ignored_reader_env + ignored_runtime_dir); `campaign verify rc5-operator-values --for A4`; commit
  State "waiting on jobs <ids>"; push the branch; `campaign wait` in background.
- Open: cross_version's effective() now passes `--later` (PREV is head at release 1, so head vs
  head). The A4 "PREV's loader refuses a key only HEAD has" and flag/env subset clauses are the
  existing config_strict/cli_flags tests; cite them in Evidence.

## Rulings I made

- Round 1: one mechanism for coverage, `detent::internal::input_observer` (json_fields_internal.hh):
  fields() reports each list with the members present, detent_cli::load_config its schema, logging
  parse its spellings, config.cc each location's variable list, and two chosen values (the config
  path searched, the system publisher). The dumper prints them; config_dump.py groups key lists by
  their names (one object kind each, so path-level) and unions the members the corpus gave. The
  regex over sources and SOURCES are gone. logging.cc includes the header by relative path (the
  detent_logging target links no detent target; src/CMakeLists.txt is outside the file set).
- config.cc reads TMPDIR, TMP, TEMP, TEMPDIR itself (the order and directory check of libc++'s and
  libstdc++'s temp_directory_path) so the list it reports is the one it runs on.
- Carry: option (a), the one table at HEAD is the one place to add an input; PREV's config_dump.py
  `--later` requires HEAD's table and corpus to keep each PREV row (ID, BASE, INPUTS, KEYS a subset),
  exclusion (or a row naming its input) and corpus key. cross_version.sh passes HEAD's corpus.
- NO_COLOR, TERM, COLORTERM, TERM_PROGRAM, LC_TERMINAL, TZ are the pinned logger's reads: NO_COLOR
  gets rows through term_color::colorize; the terminal conventions get no row (no doc lists them).
- `process.publisher_uid` and `process.system_publisher` are masked by key; the system account's
  UID prints as `account` (host-dependent).

- The table lives in the corpus (`tests/release/fixtures/config/inputs.txt`): D9 runs PREV's
  config_dump.sh on PREV's corpus, so PREV's rows and PREV's dumper make the reference and HEAD's
  dumper is checked against it with no new cross_version case (`--later` marks HEAD's extra
  inputs as new, not gaps).
- Coverage of the role loaders' keys: no loader exposes its `fields()` lists (service_options.cc,
  relay and delivery configuration.cc are outside the file set), so config_dump.py reads them from
  the sources (F10's "checked against their key tables"), and each must be a corpus key; each
  corpus leaf needs a row. Flags and variables come from the process namespaces' own lists through
  `release_config_dump inputs`; detent_logging's flags are a list in the dumper (logging.cc is
  outside the file set).
- Agent dump drops the raw file values (`--flag=` lines) for effective ones; adds the mode flags,
  publisher UID, reader heap, mapping and owner limits (owners by what the retirement domain
  admits). TLS contexts dump by digest (certificate, SPKI, trusted CAs), so a ca, certificate or
  key file the loader keeps only inside a context is checked by value.
- The agent has no config-path output (detent_agent::load_config drops it, outside the file set):
  its location rows use base `none:agent` and place a file.
- A8 families: renamed key = config_key_renamed (refusal: a strict loader can only show a rename
  as refusing PREV's key) + ignored_application_keys (key read under no name: a value line);
  flag = flag_dropped, ignored_authority_flag, ignored_system, ignored_mapping_bytes; env =
  env_dropped, ignored_reader_env, ignored_runtime_dir. All nine run as fails-without.
- Mutants regenerated in their shapes: env_dropped (variable renamed in kVariables),
  ignored_system (accepted into a dummy), ignored_mapping_bytes (read under another name); new
  ignored_authority_flag (--reactors dropped by the loop, key still read) and ignored_reader_env
  (DETENT_READER_STRING_BYTES not read).
