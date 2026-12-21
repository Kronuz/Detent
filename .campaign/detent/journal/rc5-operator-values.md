# rc5-operator-values: journal

State: ready for review at 4e8b61e8 (fix round 1)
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
- Fix round 1 (9b02d9ac and the working tree): observer lists, TMP/TEMP/TEMPDIR, -vvv, system mode,
  carry, UID by key; then D236's logger environment (logging.cc kLoggerVariables, LOGGER_SOURCES
  match, rows for all six per daemon), stale exclusions of unlisted inputs dropped, SITE lines refreshed.
- Committed 6747dd8a (logger environment, goldens; record probe 261221-164324-c9df3c recorded
  them, probe 261221-164558-eb2181 passed config_effective at that tree and killed
  logger_variable_unlisted); merged main 4e8b61e8 (site docs and tests/docs only).

## Next

1. Submit the round at 4e8b61e8: `campaign verify --for A4`; nine A8 fails-without; one fails-without
   per class mutant in the table below. Then State "waiting on jobs".
2. When they pass: `campaign accept` correctness and design with the suite job; Result.

## Fix round 1 (reviews at b45ee559: correctness C-F1..F5, design D-F1..F3, N1..N5)

Classes, invariant and sites; each site's value-checking test and the mutant that reintroduces it:

| Class (invariant) | Site | Test (value) | Mutant (fails-without) |
|---|---|---|---|
| 1. coverage from the parsers' own lists (D-F3, C-F1) | loader key lists (fields(), every loader) | coverage: every listed key in the corpus | loader_key_shared_name (P3a) |
| | logging flags (logging.cc kSpellings) | rows -vvv, -v -v per daemon role | logging_flag_added (P4a), verbose_not_repeated |
| | location variables (config.cc lists) | rows env:TMP/TEMP/TEMPDIR + TMPDIR precedence per role | location_variable_added (P4b), tmp_fallbacks |
| | process schema keys (detent_cli::load_config) | coverage, through the same observer | (as P3a) |
| | the pinned logger's environment (logging.cc kLoggerVariables = the logger's and term_color's getenv calls, LOGGER_SOURCES) | rows per daemon: NO_COLOR (`process.color_terminal`), COLORTERM, TERM (`process.color_tier`), TZ (`process.log_timestamp`), TERM_PROGRAM, LC_TERMINAL (KEYS `-`) | logger_variable_unlisted |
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
COLORTERM, TERM_PROGRAM, LC_TERMINAL: listed and rowed (ruling below).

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

- Probes are unversioned jobs, never evidence (`campaign job submit --quest rc5-operator-values
  --unversioned --cwd <worktree> --minutes 40 -- bash <script>`): `.scratch/probe/build.sh [print]
  [ctest:NAME]` (configure, build dumper + 4 binaries in `.scratch/build`), `.scratch/probe/record.sh`
  (records config-effective.txt with LOGGER_SOURCES, cli, operator goldens, then the release ctests),
  `.scratch/probe/round.sh`. mutant.sh applies its patch in the worktree: commit nothing while one runs.
- Fix round 1 code is in the working tree through the logger-environment rows; record probe
  261221-164324-c9df3c passed (342 rows, 350 inputs named, 12/12 release ctests). Probe
  261221-164558-eb2181: timestamp trim (golden edited by hand to match) + logger_variable_unlisted kill.
- The round's jobs are listed under Next; A8 commands: `campaign job submit --quest rc5-operator-values
  --for A8 --fails-without -- bash tests/release/compat/mutant.sh tests/release/compat/mutants/P.patch
  test_release_config_effective` for the nine (config_key_renamed, ignored_application_keys,
  flag_dropped, ignored_authority_flag, ignored_system, ignored_mapping_bytes, env_dropped,
  ignored_reader_env, ignored_runtime_dir).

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
- D236 (every variable the shipped binaries honor): the pinned logger's six reads are Detent inputs.
  logging.cc lists them (kLoggerVariables, observed as `env logging`); config_dump.py check/record
  matches that list to the getenv calls in the logger's and term_color's top-level sources
  (LOGGER_SOURCES, set by tests/CMakeLists.txt from FetchContent), so an upgrade reading another
  fails. The dumper resolves term_color's policy as the logger does (`resolve(mode, target, true)`):
  NO_COLOR -> `process.color_terminal`, COLORTERM/TERM -> `process.color_tier`; TZ ->
  `process.log_timestamp` (logger_detail::default_timestamp at 1e9 s; dumps run with TZ=UTC0, the
  row sets EST5, both POSIX, no tzdata). TERM_PROGRAM and LC_TERMINAL change nothing: Detent sets
  `Logging::config.iterm2 = false` (logging.cc:83); rows with KEYS `-` prove they are accepted.
  Limit: the dumper calls term_color and the timestamp formatter itself, so a term_color or logger
  upgrade that changes their effect fails, but a Session that stopped passing the mode does not.
- `process.publisher_uid` and `process.system_publisher` are masked by key; the system account's
  UID prints as `account` (host-dependent).

- The table lives in the corpus (`tests/release/fixtures/config/inputs.txt`): D9 runs PREV's
  config_dump.sh on PREV's corpus, so PREV's rows and PREV's dumper make the reference and HEAD's
  dumper is checked against it with no new cross_version case (`--later` marks HEAD's extra
  inputs as new, not gaps).
- Agent dump drops the raw file values (`--flag=` lines) for effective ones; adds the mode flags,
  publisher UID, reader heap, mapping and owner limits (owners by what the retirement domain
  admits). TLS contexts dump by digest (certificate, SPKI, trusted CAs), so a ca, certificate or
  key file the loader keeps only inside a context is checked by value.
- The agent's config path comes from the observer's `config path` value (`process.config_path`).
- A8 families: renamed key = config_key_renamed (refusal: a strict loader can only show a rename
  as refusing PREV's key) + ignored_application_keys (key read under no name: a value line);
  flag = flag_dropped, ignored_authority_flag, ignored_system, ignored_mapping_bytes; env =
  env_dropped, ignored_reader_env, ignored_runtime_dir. All nine run as fails-without.
- Mutants regenerated in their shapes: env_dropped (variable renamed in kVariables),
  ignored_system (accepted into a dummy), ignored_mapping_bytes (read under another name); new
  ignored_authority_flag (--reactors dropped by the loop, key still read) and ignored_reader_env
  (DETENT_READER_STRING_BYTES not read).
