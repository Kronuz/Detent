# rc5-operator-values: journal

State: ready for review (design round: docs/mechanisms/operator-input-freeze.md at ae7ed922, lens design)
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Converge (ruling 2026-12-21): design round, no code. ae7ed922 docs/mechanisms/operator-input-freeze.md:
  D1-D8 (registry of Input entries per program, regions in main.cc/config.cc/logging.cc/agent
  config.cc; the dumper calls each program's load and role loaders; Host{root, uid, account,
  executable}; launch as a value through libc's execvp and a stand-in; temp_directory_path back;
  carry freezes minimal/ keys; SITE by entry), the site table (58 sites: shared 20, authority 10,
  relay 8, detent-agent 12, detent 8, each with entry, row, mutant), rules R1-R12 of
  test_release_inputs_structure, the lifecycle table, findings map, Q1-Q2. Census probe
  261221-184606-35e024 (.scratch/census/census.py): 11 getenv, 92 flag-literal lines, 30 loader
  lines, 9 system paths in src/include; 7 dependency getenv (logger 3, term_color 4).

## Next

1. Design review (lens design) of docs/mechanisms/operator-input-freeze.md at ae7ed922; the lead
   extends the file set (Blocked on) before code.
2. After an APPROVE: code in the doc's "First buildable steps" order, table first in inputs.txt.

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

Lead: the code round needs files outside the file set (`campaign get rc5-operator-values files`):
1. src/detent_cli/config.hh: `Input`, `Host`, `environment`, the location and `load_config`
   signatures on Host.
2. src/detent_cli/logging.hh: logging's entries and `configure(settings)`.
3. src/detent_agent/config.hh: `publisher_uid` on Host's account resolver and UID.
4. src/detent_agent/reader_capacity.hh, reader_capacity.cc: ReaderCapacity reads by field index;
   `is_reader_option` and the names move to the registry (R3).
5. src/detent_relay/host.hh, host.cc: HostSettings carries the registry's role loader; host.cc:140
   calls it (R5).
6. src/detent_agent/managed_host.hh, managed_host.cc: run_managed takes the registry's loader;
   managed_host.cc:210 calls it (R5).
7. tests/detent_agent/test_reader_capacity.cc, tests/detent_agent/test_private_config.cc: their
   calls follow 3-4 and the Host parameter.
Recommendation: extend the set with these ten; the alternative (leave host.cc, managed_host.cc and
ReaderCapacity as they are) keeps design F3 (e) and the reader-name copy open.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A4 | suite 261221-172621-9f97d1 (pending) at 3dec6c78: test_release_config_effective (HEAD loads PREV's corpus, every key, defaults and row by value; coverage from the parsers' own lists, logger environment matched to LOGGER_SOURCES), test_release_config_selftest (carry, UID placeholders), test_release_config_strict, test_release_cli_flags, test_release_operator; goldens `tests/release/fixtures/release-1/config-effective.txt`, `cli/*.exits`, `operator/detent-get.txt` |
| A8 | fails-without at 3dec6c78 (pending), `mutant.sh PATCH test_release_config_effective`: config_key_renamed 261221-172624-fb9552, ignored_application_keys 172627-29ea69, flag_dropped 172630-3552cd, ignored_authority_flag 172633-863dcf, ignored_system 172637-ad5a94, ignored_mapping_bytes 172640-c47e1d, env_dropped 172644-f06138, ignored_reader_env 172647-f442ce, ignored_runtime_dir 172650-59480d; class mutants: loader_key_shared_name 172654-9e4f3b, logging_flag_added 172658-4a48fb, verbose_not_repeated 172703-dbd1dc, location_variable_added 172707-9fe9aa, tmp_fallbacks 172711-1d032b, logger_variable_unlisted 172715-d5176e, excluded_flag_dropped 172718-67475b, quiet_refused 172723-feec46, get_validation_refused 172727-47262e, system_dir 172730-105f21, system_publisher 172734-bb75f5; `test_release_config_selftest`: carry_disabled 172737-e5306f, uid_whole 172741-ce6255 |

Examined, review r2 probes (correctness, failing by design: each shows a finding): mutants.sh
261221-175037-61398d (F3, F4), account_probe.sh 261221-175357-0eb665 (F1), carry_default.sh
261221-180823-e7d798 (F5); the design doc's map names where each ends.

Examined, superseded at b45ee559: suite 261221-150117-919ad5 and its nine A8 jobs (passed, other code).

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Resume (for a fresh contributor)

- Design round: the doc is docs/mechanisms/operator-input-freeze.md; code waits for a design-lens
  APPROVE and the file-set extension (Blocked on). Then follow its "First buildable steps".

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

- Design round (ae7ed922) supersedes three round-1 rulings below: config.cc's own TMP-family loop
  (D6: temp_directory_path again), masking publisher_uid and system_publisher by key (D4: the
  dumper's Host), and `inputs ROLE` with file:line SITEs (D3, D8). The registry stays in main.cc's
  process namespaces (D2) rather than new inputs.hh headers.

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
