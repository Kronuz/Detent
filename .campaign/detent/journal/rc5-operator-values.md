# rc5-operator-values: journal

State: working (round 2: doc, D6, D7 committed; D4 next)
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 2 (D242, architecture review de35bb27 sections 3-4): table first. The revised
  docs/mechanisms/operator-input-freeze.md drops D1, D2, D8, the structural test and its S mutants,
  keeps D3 (parse/load take a Host), D4-D7, the launch environment, and carries the door census
  table and the fix table ("Fixes and what each ends": fix, what it ends, the job that proves it).

## Next

1. D4 Host seam. config.hh: `struct Host { std::filesystem::path root{"/"}; std::uint32_t uid;
   std::function<std::uint32_t(const std::string&)> account; std::filesystem::path executable;
   static Host live(std::filesystem::path argv0); }`, `live` defined inline under `#ifndef
   DETENT_PROCESS_SETTINGS_ONLY` with agent config.cc's getpwnam_r loop moved as is (message
   `cannot resolve publisher user: NAME` kept). config.cc: the location functions and load_config
   take `const Host&` (system dirs `host.root / "etc/detent"`, runtime leaf `host.uid`);
   agent config.cc publisher_uid(host, user, system) uses host.uid / host.account; callers:
   authority main.cc:95,138, relay main.cc:74,117, agent main.cc:118,127,133,159 (each process
   parse/load gains `const detent_cli::Host&`; main() builds `Host::live(argv[0])`), tests
   test_reader_capacity.cc:25-37, test_private_config.cc:30. config_dump.cc: move
   `#define DETENT_PROCESS_SETTINGS_ONLY 1` above the first include; its Host: root
   getenv("RELEASE_DUMP_ROOT"), uid 60123, account table (_detent/detent 60124, detent-row-user
   60125, else throw), executable getenv("RELEASE_DUMP_ARGV0") or "detent"; publisher_text's
   masks go. config_dump.py run(): env RELEASE_DUMP_ROOT=ROOT/system; KEYED keeps only
   process.system_publisher. config_dump.sh: system_* values under $root/system, drop UID,
   RUNTIME_LEAF (golden prints detent-60123). Re-record the golden (`.scratch/probe/record.sh`).
   test_release_dumper_hermetic (committed, `config_selftest.sh dumper`) fails until this lands.
2. Rows authority/--system-location, relay/--system-location: user file placed under
   @ROOT@/home/@USER_CONFIG@ and system file under @SYSTEM_CONFIG@, `--system`, KEYS
   process.config_path; mutants from r2's authority_system_location.patch (home
   .scratch/detent/review-rc5-operator-values-correctness-r2/) and a relay twin.
3. D5 per the doc: launch_plan/start in agent main.cc's process region (compiled without
   DETENT_READER, so the dumper has it); tokens argv0: (RELEASE_DUMP_ARGV0) and exec: (stand-in
   script in config_dump.py writing $0, args, DETENT_*/PATH env); `env PATH` in `inputs get`;
   rows get/launch-sibling, -sibling-relative, -path, -env; mutants get_launch_no_path (r2's
   patch), launch_drops_generation_dir, launch_sibling_ignored, start_scrubs_environment.
4. Census: architect's imports.sh and doors.sh (home .scratch/detent/rc5-operator-values-architecture/)
   at the head, `--slot detent-review-opv` per review Notes; every own read in the doc's census
   table has a row.
5. Commit, State "ready for review", submit: suite --for A4; account_probe.sh and carry_default.sh
   (need r2's build.sh first, same slot); behavior.sh; mutants --for A8 --fails-without (the nine
   family + loader/logging/location/... class mutants + minimal_key_added on
   test_release_config_selftest + the D4/D5/system-location ones). Then State "waiting on jobs", push.

## Blocked on

Nothing.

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

- Round 2: tmp_fallbacks.patch and uid_whole.patch deleted: the code they mutated is gone (D6's
  hand loop; D4 removes the UID placeholder). The env:TMP-family rows freeze the library's order by
  value. minimal_key_added.patch (config_dump.py) is D7's mutant, killed by config_selftest.sh.
- Round 2: `Host::live` is inline in config.hh under `#ifndef DETENT_PROCESS_SETTINGS_ONLY` rather
  than in a new .cc: a new detent_cli source needs src/CMakeLists.txt (outside the file set), and the
  macro makes naming it from the dumper a compile error; `nm -u` (test_release_dumper_hermetic)
  proves nothing links it.
- Round 2: the dumper's command line is release 1's frozen surface, so its Host and argv[0] arrive as
  RELEASE_DUMP_ROOT and RELEASE_DUMP_ARGV0 (set by config_dump.py), not new arguments.
- Round 2: `process.system_publisher` stays keyed: `_detent` on macOS, `detent` elsewhere is the
  platform's name, not host state.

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
