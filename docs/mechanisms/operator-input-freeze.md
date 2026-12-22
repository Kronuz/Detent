# Operator-input freeze

Release 1 freezes every operator input of detent-authority, detent-relay, detent-agent and detent
by its effective value (PLAN D235, D236): a later release given release 1's flags, variables and
files produces the same parsed configuration and derived values. This note is the design the
converge ruling of 2026-12-21 asks for: one registry per program, a dump that no host state reaches,
and every derived value in the dump. It is written before the code; line numbers cite the tree at
quest/detent/rc5-operator-values 22fc416d.

## Boundary

Frozen: each flag, environment variable, configuration key, configuration and runtime location,
argv[0] and the agent launch of `detent get`, each through what the program derives from it (the
parsed settings, the role options its loader returns, pid and log paths, the logger's
configuration, the launch's program and arguments).

Outside: host capacity (RLIMIT_NOFILE through `fit_clients`, CPU features, CPU count), runtime state
(a running pid, a store's contents), and the platform libraries' own inputs that Detent neither
documents nor depends on (OpenSSL's OPENSSL_CONF and SSL_CERT_*; Q1). Value domains stay one value
per input (C-F5, D-N1: the owner's call, unchanged).

## Decisions

- **D1 One registry per program: inputs are data.** Each input is one named constant
  `constexpr detent_cli::Input kName{flag, variable, arity, source}` (arity: mode, value, count,
  command, removed, hook, platform; source: `detent`, or the library that reads the variable).
  Each program has one table, `kInputs`, of pointers to its entries, shared entries included
  (`--config`, `--system`, the location variables, logging's), and its `load()` reports that table
  through `detent::internal::input_observer` before it parses anything. Every reader takes an
  entry, never a name: `flag_value(args, kPort)`, `environment(kPort)`, `setting(settings, args,
  kShutdownTimeout)`. The `-v` family is one count entry; its report lists `-v`, `-vv` and `-vvv`
  (the clamp and one past it), the spellings the matcher accepts from that entry.
  Lost: lists reported beside hand-written matchers (round 1, the five sites of D-F3); observe on
  read (a path the dumper does not run reports nothing).
- **D2 The registry's place.** The registry regions are the `process` namespaces at the top of
  the three main.cc files (the part `DETENT_PROCESS_SETTINGS_ONLY` keeps), src/detent_cli/config.cc
  (the live host, locations, removed options, `load_config`), src/detent_cli/logging.cc and
  src/detent_agent/config.cc. detent-agent and detent share agent/main.cc's region with a table
  each (`kAgentInputs`, `kGetInputs`). Lost: new `inputs.hh` headers (more files, the same
  contents; main.cc's region is what the dumper already compiles).
- **D3 The dumper calls the program's loader.** Each program's region exports `load(args, host)`,
  the call its main() makes, and the role loader as a callable the runtime invokes:
  `authority::process::role_options(settings)` (main.cc:347 today), the relay's
  `settings.host.load` (host.cc:140 calls it on its worker), the agent's
  `managed_loader(settings)` (managed_host.cc:210 calls it on its worker). The dumper calls the same
  three, and every accessor taking `const Settings&` (R7). Production stays lazy: an accessor runs
  where it runs today, so no input main ignores in a mode starts being refused in it. The dumper's
  `inputs ROLE` and its reader-name copy (config_dump.cc:458-488) go: coverage reads the reports.
- **D4 Hermetic dump: one host seam.** `detent_cli::Host{root, uid, account, executable}`:
  `root` prefixes every system location (`root / "etc/detent"`), `uid` is the effective UID,
  `account(name)` resolves a user to its UID, `executable` is argv[0]. Each main() builds
  `Host::live(argv[0])` (root `/`, `::geteuid()`, the getpwnam_r loop of agent config.cc:34-44
  moved as is) and passes it to `load`. The dumper builds its own: root `$ROOT/system`, uid 60123,
  an account table (the system publisher `_detent` or `detent` 60124, `detent-row-user` 60125,
  every other name unresolved), executable from the row. The environment is not injected: the
  dumper's runs already get a clean one (config_dump.py:160-167), now with `PATH=@ROOT@/no-bin`
  and `OPENSSL_CONF=@ROOT@/system/openssl.cnf` (empty) in place of the host's PATH and OpenSSL file.
  Lost: masking host values by key (`publisher_text`'s `account` and `unresolved`,
  config_dump.cc:377-383; the UID placeholder, F7's collisions); refusing to run when the host has
  a system file (F2's first option: a host with the RPM could not run the test).
- **D5 The launch is a value.** `launch_plan(host, args)` returns the program (the sibling
  `dirname(executable)/detent-agent` when argv[0] has a directory, else the bare name) and its
  arguments (`--daemonize --quiet` and get's arguments except `--hash`, `--switch`, `--default`);
  `starts_agent(settings)` is main.cc:358's `!system && managed`; `start(plan)` is
  main.cc:316-331's fork, execvp and wait, moved as is. The dumper prints the plan for every get
  dump, and a row with `exec:` runs `start(plan)` against a stand-in `detent-agent` script that
  records `$0` and its arguments, so PATH's lookup and the sibling are libc's own execvp's, frozen
  by value. Lost: resolving PATH in Detent (an execvp behavior change); an operator.sh case alone
  (no row, so nothing carries it).
- **D6 temp_directory back to the library.** config.cc's runtime fallback calls
  `std::filesystem::temp_directory_path()` again, as main does: the first set TMP-family variable
  wins, an empty one is refused (C-F6, D-N7 reverted). TMPDIR, TMP, TEMP and TEMPDIR are platform
  entries (source `libc++/libstdc++ temp_directory_path`) with their rows; no row pins the empty
  value's refusal, a value domain (Q2).
- **D7 Carry freezes minimal/ keys.** carry() requires each PREV `minimal/` file's leaf paths to
  equal HEAD's (config_dump.py:399-407 checks only a subset). minimal/ holds required keys only,
  and a release cannot add a required key (HEAD's load of PREV's corpus would fail), so equality
  costs nothing and keeps every default visible (F5).
- **D8 SITE names the entry.** inputs.txt's SITE column names the registry entry
  (`authority:kPort`), which config_dump.py checks against the reports; file:line SITEs go (D-N8).

## The host seam in production

| Call | Today | After | Production value |
|---|---|---|---|
| system config dir | config.cc:92-100 literals | `host.root / kSystemConfig` | `/` / `etc/detent` = `/etc/detent` (each platform's) |
| system runtime, state, agent state | config.cc:53-60, 70-77, 102-110 | `host.root / ...` | the same strings |
| runtime leaf `detent-<uid>` | config.cc:67 `::geteuid()` | `host.uid` | `::geteuid()`, once in main() |
| publisher default (no user, not system) | agent config.cc:15 `::geteuid()` | `host.uid` | the same |
| publisher by name | agent config.cc:34-44 getpwnam_r | `host.account(name)` | the same loop; not found and errors keep the message `cannot resolve publisher user: NAME` |
| sibling agent | agent main.cc:300-303 `g_executable` | `host.executable` | argv[0] |
| environment | 11 getenv sites | `detent_cli::environment(entry)`: set and nonempty, else none | every Detent read today tests `value && *value` |

The order of each program's checks and loads stays main's: detent's `check_get_args` before
`load`, detent-agent's `check_args` after it, the authority's status target or role options after
`parse`. The evidence for "no behavior change" is a differential probe (step 6): main's and the
round's four binaries on the same argument vectors and environments, stdout, stderr and exit code
compared, as review r2's behavior.sh did for logging.cc and config.cc.

## Site table

Every place a shipped program reads an operator input today. Registry: the entry the round reads
it through. Test: the row (inputs.txt ID) whose dump line freezes the value, checked by
test_release_config_effective at HEAD and by D9's config-effective case from PREV. Mutant: the
patch that reintroduces a reader outside the registry, or drops the input, and the check that
kills it (S: test_release_inputs_structure, the structural test; E: test_release_config_effective;
O: test_release_operator; C: test_release_config_selftest). Existing mutants keep their names.

### Shared (src/detent_cli, linked into all four)

| Site | Input | Registry | Test | Mutant |
|---|---|---|---|---|
| config.cc:21, 40 | XDG_CONFIG_HOME | `kXdgConfigHome` | */env:XDG_CONFIG_HOME | location_literal_read (D4's `getenv("DETENT_CONFIG_HOME")`): S R1; location_variable_added: E |
| config.cc:21, 43 | HOME (config) | `kHome` | */env:HOME | home_literal_read: S R1 |
| config.cc:22, 79, 82 | XDG_STATE_HOME, HOME (state) | `kXdgStateHome`, `kHome` | agent/env:XDG_STATE_HOME | state_literal_read: S R1 |
| config.cc:24, 62 | XDG_RUNTIME_DIR | `kXdgRuntimeDir` | */env:XDG_RUNTIME_DIR | ignored_runtime_dir: E |
| config.cc:24, 26-35 | TMPDIR, TMP, TEMP, TEMPDIR | platform entries, `temp_directory_path` (D6) | */env:TMPDIR, TMP, TEMP, TEMPDIR | tmp_fallbacks: E; tmp_library_bypassed (a getenv loop again): S R1 |
| config.cc:67 | effective UID (runtime leaf) | `host.uid` | every runtime_dir line (`detent-60123`) | uid_direct (`::geteuid()` back): S R12, E |
| config.cc:53-110 | system locations | `host.root` | */--system, */--system-config, none:* | system_dir: E; system_literal (`"/etc/detent"`): S R10 |
| config.cc:116-121 | `--config` | `kConfig` | every dump (`process.config_path`) | config_flag_literal: S R3 |
| config.cc:123 | `--system` (location) | `kSystem` | authority/--system-location, relay/--system-location, agent/--system-config | authority_system_location, relay_system_location (F3): E |
| config.cc:124-126 | user file present, else system | `host.root`, HOME | authority/user-location, agent/place rows | system_dir: E |
| config.cc:141-153 | `--workers`, DETENT_AUTHORITY_WORKERS (removed) | `kWorkers` (removed) | cli_flags_removed, operator removed cases | removed_unread: O |
| config.cc:156-219 | process schema keys | each program's schema table | coverage (keys), key:* rows | D3's `frobnicate_ms`: E |
| config.cc:167 | configuration file read | loader list (R5) | every dump | new_loader_file: S R5 |
| logging.cc:12-13, 30-46 | `--log-level`, `--verbosity`, `--color` (and `=`) | `kLogLevel`, `kVerbosity`, `kColor` | */--log-level, -equals rows | logging_flag_added: E |
| logging.cc:14, 36 | `--no-color` | `kNoColor` (mode) | */--no-color | logging_switch_literal (D6's `--quiet-log`): S R3 |
| logging.cc:14, 19-20, 34-35 | `-v`, `-vv`, `-vvv` | `kVerbose` (count, clamp 2) | */-v, -vv, -vvv, -v -v | verbose_not_repeated: E |
| logging.cc:18; collapse.hh:76, 81, 87, 249 | NO_COLOR, COLORTERM, TERM | `kNoColorEnv`... (source term_color) | */env:NO_COLOR, COLORTERM, TERM | logger_variable_unlisted: E; dep_computed_getenv: S R8 |
| logging.cc:18; logger_timestamp.cc:82 | TZ | `kTz` (source logger) | */env:TZ | dep_secure_getenv (N9): S R8 |
| logging.cc:18; logger.cc:400, 404 | TERM_PROGRAM, LC_TERMINAL | entries (source logger) | KEYS `-` rows | dep_subdirectory_getenv (N9): S R8 |
| logging.cc:77-86 | the logger's configuration (Session) | `configure(settings)` | `process.logger.*` lines | session_drops_color: E |

### detent-authority (src/detent_authority/main.cc)

| Site | Input | Registry | Test | Mutant |
|---|---|---|---|---|
| :65, 103-113 | `--system`, `--daemonize`, `--status` | `kSystem`, `kDaemonize`, `kStatus` | authority/--system... | ignored_system: E |
| :66-67, 114-117, 121-139 | nine value flags | `kPort`... | authority/--port... | flag_dropped, ignored_authority_flag: E; authority_flag_literal (`value("--frobnicate")`): S R3 |
| :68-72, 100-102 | DETENT_AUTHORITY_RUNTIME_DIR, _PORT, _REACTORS | `kPort.variable`... | authority/env:* | env_dropped: E; authority_env_literal: S R1 |
| :73-89, 95 | process schema keys | `schema()` | key:detent-authority.json:* | config_key_renamed: E |
| :93 | removed options | `kWorkers` | cli_flags_removed | (as shared) |
| :206, 208 | DETENT_AUTHORITY_STOP_AT, _STOP_SIGNAL (test twin only) | `kStopAt`, `kStopSignal` (hook) | excluded by name (A4) | hook_literal: S R1 |
| :332, 358 | pid and log paths | `pid_path(settings)`, `log_path(settings)` | `process.pid_path`, `process.log_path` | pid_name_changed: E |
| :336 | status target (--status) | `load()`'s status target | authority/--status (`status.*`) | status_target_unread: E |
| :347 | role options | `role_options(settings)` | every authority dump | loader_in_run (main.cc:347 back): S R5 |
| :463-472 | `--help`, `-h`, `--version` | `kHelp`, `kH`, `kVersion` (command) | cli_flags exits | main_argv_literal: S R3 |

### detent-relay (src/detent_relay/main.cc, host.cc)

| Site | Input | Registry | Test | Mutant |
|---|---|---|---|---|
| :53, 78-83 | `--system`, `--daemonize`, `--status` | shared and own mode entries | relay/--system... | relay_system_location: E |
| :54-55, 84-108 | six value flags | entries | relay/--max-clients... | relay_flag_literal: S R3 |
| :56-69, 74 | process schema keys | `schema()` | key:detent-relay.json:* | (as shared) |
| :113-117 | config required, runtime default | `load()` | relay/user-location, relay/--system-location | (as shared) |
| :164, 186 | pid and log paths | `pid_path`, `log_path` | `process.pid_path`, `process.log_path` | pid_name_changed: E |
| :167 | status target | `load()`'s status target | relay/--status (`status.*`) | status_target_unread: E |
| host.cc:140 | role options | `settings.host.load` | every relay dump | loader_in_host (host.cc:140 back): S R5 |
| :207-216 | `--help`, `-h`, `--version` | command entries | cli_flags exits | main_argv_literal: S R3 |

### detent-agent (src/detent_agent/main.cc, config.cc, reader_capacity.cc, managed_host.cc)

| Site | Input | Registry | Test | Mutant |
|---|---|---|---|---|
| main.cc:33, 115-117 | five mode flags (`--quiet` changes nothing) | entries | agent/--status, --quiet (KEYS `-`)... | quiet_refused: E |
| main.cc:34-35, 78-88 | seven value flags | entries | agent/--managed... | agent_flag_literal: S R3 |
| main.cc:36-40, 68-74, 122-125 | DETENT_RUNTIME_DIR, DETENT_MANAGED_CONFIG, DETENT_GENERATION_DIR | entries | agent/env:* | env_dropped: E |
| main.cc:137, 146, 159 | `--reader-validation`, `--shutdown-timeout-ms`, `--publisher-user` (no variable) | entries | agent/--reader-validation... | setting_literal (D5a's DETENT_SHUTDOWN_TIMEOUT_MS): S R3 |
| reader_capacity.cc:11-19, 24-28 | ten `--reader-*` flags and DETENT_READER_* variables | ten entries, static_assert'd against `reader_fields` | agent/--reader-*, env:DETENT_READER_* | ignored_reader_env: E; reader_name_built (`"--reader-" + suffix` back): S R3 |
| config.cc:47-66 | schema keys, reader_* keys | the schema table | key:detent-agent.json:* | (as shared) |
| config.cc:14-24 | publisher default: this UID or the system account | `host.uid`, `kSystemPublisher` | agent/--system-config (`process.publisher_uid=60124`) | system_publisher: E |
| config.cc:34-44 | publisher by name | `host.account` | agent/--publisher-user (detent-row-user, 60125) | getpw_direct: S R2; host_account (a getpwnam_r shim): C |
| main.cc:126-127 | default generation dir | `load()` | agent/--managed (`process.generation_dir`) | (as shared) |
| main.cc:229, 253 | pid and log paths | `pid_path`, `log_path` | `process.pid_path`, `process.log_path` | pid_name_changed: E |
| managed_host.cc:210 | managed options (mode, system) | `managed_loader(settings)` | managed sets, agent/--initialize-managed | loader_in_managed_host: S R5 |
| main.cc:455-456 | `--help`, `-h`, `--version` | command entries | cli_flags exits | main_argv_literal: S R3 |

### detent (the same main.cc with DETENT_READER)

| Site | Input | Registry | Test | Mutant |
|---|---|---|---|---|
| main.cc:449-461 | `get`, `help`, `--help`, `-h`, `--version` | `kGetInputs` command entries | cli_flags exits | main_argv_literal: S R3 |
| main.cc:91-109 | knob name, `--system`, ten value flags, `--reader-validation prepared` only | entries | get/--system, get/--hash..., get/--reader-validation (KEYS `-`) | get_mode_literal (D5b's `--quiet`): S R3; get_validation_refused: E |
| main.cc:44, 164-173 | DETENT_READER_MAPPING_BYTES | the agent's entry, shared | get/env:DETENT_READER_MAPPING_BYTES | ignored_mapping_bytes: E |
| main.cc:340, 348 | `--default`, `--hash`, `--switch` | entries | operator detent-get golden (the answer) | excluded_flag_dropped: E |
| main.cc:446, 300-303 | argv[0]: sibling or bare name | `host.executable` | get/launch-sibling, get/launch-path | launch_sibling_ignored: E |
| main.cc:304-311 | forwarded flags | `launch_plan` | `process.launch.argv` in every get dump | launch_drops_generation_dir: E |
| main.cc:320 | PATH (execvp, source libc) | platform entry `kPath` | get/launch-path (`process.launch.started=@ROOT@/path-bin/detent-agent`) | get_launch_no_path (execv): E |
| main.cc:358 | launch condition | `starts_agent(settings)` | get/--system (`process.launch=none`) | launch_when_system: E |

Size: shared 20 sites, authority 10, relay 8, detent-agent 12, detent 8: 58 sites. The census
probe 261221-184606-35e024 (`.scratch/census/census.py` in the worktree) lists every getenv, host
call, flag literal, argv use, loader call and system path in src/ and include/ (177 lines: 11
getenv, 92 flag-literal lines in 7 files, 30 loader lines, 9 system paths) and the dependencies'
getenv calls (7: the logger's 3, term_color's 4); each is a row above or a definition (service.hh,
configuration.hh). The geteuid calls in mirror.cc, agent_store.cc, host.cc:166,
config_trust_internal.hh and the dependencies are trust checks, not inputs.

## The structural test

tests/release/compat/inputs_structure.py, ctest test_release_inputs_structure, over src/ and
include/ and the dependency sources in the shipped targets' link closure (tests/CMakeLists.txt
walks the four targets' LINK_LIBRARIES and passes each target's SOURCE_DIR, which replaces
LOGGER_SOURCES). A registry region is a file D2 names, or a main.cc above
`#ifndef DETENT_PROCESS_SETTINGS_ONLY`; a table span is the initializer of a `constexpr Input` or
of a registry table or schema.

| Rule | Refuses | Kills |
|---|---|---|
| R1 | `getenv`, `secure_getenv`, `environ`, `_NSGetEnviron` anywhere but `detent_cli::environment` | location_literal_read, home_literal_read, state_literal_read, tmp_library_bypassed, authority_env_literal, hook_literal |
| R2 | `getpw*`, `getgr*` outside `Host::live`; `execvp`, `execlp`, `posix_spawnp` outside `start`; `temp_directory_path` outside config.cc's runtime location | getpw_direct, execvp_outside |
| R3 | a flag-shaped literal (`"-{1,2}[A-Za-z][A-Za-z0-9-]*=?"`) outside a table span; a string literal argument to `environment`, `setting`, `flag_value` | config_flag_literal, logging_switch_literal, authority_flag_literal, relay_flag_literal, agent_flag_literal, setting_literal, reader_name_built, get_mode_literal, main_argv_literal |
| R4 | `argv` outside main(), and in main() anything but building `args` and `Host::live(argv[0])` | main_argv_index |
| R5 | `read_private_configuration` outside the four loader files (config.cc, service_options.cc, relay and delivery configuration.cc); a loader entry (`load_config`, `load_service_options`, `load_status_target`, `load_host_options`, `load_managed_options`) called outside a registry region or its own file | loader_in_run, loader_in_host, loader_in_managed_host, new_loader_file |
| R6 | a `constexpr Input` its program's `kInputs` does not hold; a `kInputs` its `load()` does not report | unreported_entry |
| R7 | a registry function taking `const Settings&` that config_dump.cc does not call | undumped_accessor |
| R8 | in a dependency source: a getenv or secure_getenv call whose name is not a literal, or a literal no entry of that source names; an entry of that source no call reads | dep_computed_getenv, dep_secure_getenv, dep_subdirectory_getenv, logger_variable_unlisted |
| R9 | a shipped binary importing `secure_getenv`, `getpw*` (but detent and detent-agent), `execvp` (but detent) (`nm -u`) | import_execvp_agent |
| R10 | a string literal starting `/etc`, `/run`, `/var`, `/Library`, `/usr` in src/ or include/ | system_literal |
| R11 | config_dump.cc naming `Host::live` | dumper_live_host |
| R12 | `geteuid`, `getuid` in a registry region outside `Host::live` | uid_direct |

The rules' own test is config_selftest.sh's: each S mutant applied to a copy of the tree must fail
inputs_structure.py with its rule's line, and the clean tree must pass. Each S mutant is also a
`--fails-without` job (mutant.sh PATCH test_release_inputs_structure).

## Derived values the dump adds

Per program, beside today's lines: `process.pid_path`, `process.log_path`, `process.config_path`
(every role), `status.*` in `--status` rows (the authority's and relay's status target), the
role options through the program's loader (D3), `process.logger.*` (level, color, depth, tint,
gradient, iterm2, max_pending, from `configure`), and for detent `process.launch` (`none` or the
plan), `process.launch.program`, `process.launch.argv`, and `process.launch.started` in `exec:`
rows. `process.publisher_uid` prints the UID the seam resolved (60123, 60124, 60125, or the
numeric value given); the KEYED masks and the UID placeholder go.

New row tokens (release 1's grammar, frozen with the table, D-N6): `argv0:VALUE` (detent's
argv[0]: `detent`, or `@ROOT@/sibling/detent` beside a stand-in), `exec:` (run `start(plan)`),
and `place:` into `@SYSTEM_CONFIG@`, now under `@ROOT@/system`.

## Lifecycle of an input

| State, event | Edit | Checks that watch it | What the dump answers |
|---|---|---|---|
| absent; a reader added without an entry | code only | R1-R5 refuse the literal or the call (S) | nothing: the build's test fails first |
| absent; an entry added (release N) | entry in `kInputs`, a row, `--record` | coverage demands the row; the row must change its KEYS (E) | the row's KEYS lines |
| listed in N; N+1 drops its reader | code | R6 keeps the entry reported, so coverage keeps its row; the row's dump returns to base (E at N+1, D9's PREV check) | `KEY: VALUE became BASE` |
| listed; N+1 renames it | new entry beside the old | carry needs the old row; the old row keeps changing the dump (D9) | both rows' lines |
| listed; deprecated but honored | entry gains a warning, keeps its reader | as listed; the row may not become an exclusion (carry) | the row's lines, unchanged |
| listed; removed (a major release only, D210) | arity `removed`, refusal | cli_flags_removed and operator's refusal cases, carried by D9 | the refusal text |
| any; a default moves | code | the minimal/ dump line (E); D7 keeps minimal/ keys equal, so the default stays visible (carry) | `minimal/F: KEY: OLD became NEW` |
| any; a derived value (path, launch, logger) changes | code | its `process.*` line (E, D9); R7 keeps every accessor dumped | the line |
| a release is tagged | goldens and corpus at the tag | D9 runs PREV's config_dump.sh on PREV's corpus against HEAD's dumper, and carry(PREV, HEAD) | PREV's lines |

The chain is transitive: each release's D9 checks its predecessor, so release 1's rows hold for
the life of release 1 (review r2 design, Q2).

## Review findings, where each ends

| Finding | Ends by |
|---|---|
| correctness F1 (system account host-dependent) | D4: the dumper's account table; host_account selftest under a getpwnam_r shim |
| F2 (host system file) | D4: system locations under `$ROOT/system`; R10 |
| F3 (authority and relay `--system` location) | rows */--system-location with user and system files placed; authority_system_location, relay_system_location |
| F4 (get's launch) | D5; launch rows; get_launch_no_path, launch_drops_generation_dir, launch_sibling_ignored |
| F5 (minimal/ keys) | D7; carry selftest case minimal_key_added |
| F6, design N7 (empty TMP value) | D6, reverted |
| F7 (UID collisions) | D4: injected UID, no masks |
| design F3 (a)-(d) | D1 and R1, R3 (sites by mutant above) |
| design F3 (e) | D3 and R5 |
| N2 | the Boundary section, and config_dump.cc's header names it |
| N6 | the grammar sentence above, and config_dump.py's docstring |
| N8 | D8 |
| N9 | R8 |
| N4 | get's region shares no DETENT_READER branch: `load(args, host, program)` parses logging only for detent-agent, so the get role runs detent's path |
| correctness note: `exclude get key` unconsulted | get key exclusions go; get reads the agent's file, whose keys the agent rows hold |

## Checks for the criteria

- A4: the suite at the round's commit (test_release_config_effective, _config_selftest,
  _inputs_structure, _operator, _cli_flags, _cli_flags_removed and the rest), plus the account
  probe and correctness r2's carry_default.sh rerun at the commit, each expected to pass.
- A8: the nine family mutants and every mutant above as `--fails-without` jobs, each killed on a
  value, coverage or structure line, never a setup line.
- No behavior change: the differential probe of step 6.

## Open questions

- Q1 Platform libraries' own inputs (OpenSSL's OPENSSL_CONF and SSL_CERT_*, libc's locale): outside
  D236, written as a PLAN line, the dump neutralizing OPENSSL_CONF; or entries with rows. Recommend
  outside: their behavior is the host's OpenSSL's, which Detent does not pin.
- Q2 The empty TMP-family value: refused by the library today. Recommend no row (a later release
  may accept it, which honors more), with the value domains (C-F5).

## First buildable steps

1. `Input`, `Host`, `environment` in config.hh and config.cc; the location functions on entries
   and `host.root`; D6's revert.
2. logging.cc's entries and `configure`; the three programs' `kInputs`, `load(args, host)`,
   `role_options`, `managed_loader`, the relay's `HostSettings::load`; ReaderCapacity on field
   indices; detent's `launch_plan`, `starts_agent`, `start`.
3. config_dump.cc on `load` and the loaders, its Host, the new lines; `inputs ROLE` and the masks
   removed; config_dump.py: coverage from reports only, SITE by entry, the tokens, D7's carry.
4. inputs_structure.py, its CMake link-closure walk, its selftest cases; the mutants above.
5. inputs.txt rows (system and user locations, launch, logger), `--record`.
6. The differential probe: main's and HEAD's binaries on 48 argument vectors and 22 environments
   per program (r2's behavior.sh matrix plus the launch and system cases), outputs identical.
