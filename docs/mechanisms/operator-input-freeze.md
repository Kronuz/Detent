# Operator-input freeze

Release 1 freezes every operator input of detent-authority, detent-relay, detent-agent and detent
by its effective value (PLAN D235, D236): a later release given release 1's flags, variables and
files produces the same parsed configuration and derived values. This note is the converged design
(PLAN D242, the architecture review at Detent:de35bb27): today's table made complete and proved so
by a door census, a dump no host state reaches, and every derived value in the dump. Closure against
readers a later edit adds (an opaque argument type, one environment door, an import list per image)
is quest operator-input-doors, not this one.

## Boundary

Frozen: each flag, environment variable, configuration key, configuration and runtime location,
argv[0] and the agent launch of `detent get` (its program, arguments and environment), each through
what the program derives from it: the parsed settings, the role options its loader returns, pid and
log paths, the logger's configuration, the launch.

Outside: host capacity (RLIMIT_NOFILE through `fit_clients`, CPU features, CPU count), runtime state
(a running pid, a store's contents), and the platform libraries' own inputs that Detent neither
reads nor documents (OpenSSL's OPENSSL_CONF and SSL_CERT_*, libc's locale and resolver; Q1). Value
domains stay one value per input (correctness r1 F5, design N1: the owner's call).

## Decisions

- **D3 One parse per program, called with a Host.** Each program's `process::parse` (authority,
  relay) and `process::load` (detent-agent, detent) take the `detent_cli::Host` its main() built,
  and the dumper calls the same function with its own. Nothing else of the loaders changes: the role
  loaders stay where the runtime calls them, and the dumper's `inputs ROLE` stays the flag and
  variable list coverage reads (the registry that replaces it is operator-input-doors').
- **D4 Hermetic dump: one host seam.** `detent_cli::Host{root, uid, account, executable}` in
  host.hh: `root` prefixes every system location (`root / "etc/detent"`), `uid` is the effective
  UID (the runtime leaf `detent-UID`, the publisher default), `account(name)` resolves a user name to
  its UID or throws `cannot resolve publisher user: NAME`, `executable` is argv[0] (the launch's
  sibling). `Host::live(argv0)` (root `/`, `::geteuid()`, agent config.cc's getpwnam_r loop moved
  as is) is host.cc's, its own library `detent_cli_host`, which the four programs link and
  release_config_dump does not: what the dumper links, not a define, keeps it off the host, and its
  imports list no `getpw*` or `getgr*` (`nm -u`, test_release_dumper_hermetic). The dumper's Host: root
  `$RELEASE_DUMP_ROOT` (config_dump.py sets `ROOT/system`), uid 60123, an account table (the system
  publisher `_detent` and `detent` 60124, `detent-row-user` 60125, every other name unresolved),
  executable `$RELEASE_DUMP_ARGV0` or `detent`. No row value is 60123, 60124 or 60125, so the UID
  placeholder and the `account`/`unresolved` masks go; `process.system_publisher` stays keyed, as it
  is the platform's name (`_detent` on macOS), not the host's.
- **D5 The launch is a value.** `launch_plan(host, args)` in detent-agent's process namespace
  returns the program (`absolute(dirname(executable))/detent-agent` when argv[0] has a directory,
  else the bare `detent-agent` for execvp's PATH lookup) and its arguments (`--daemonize --quiet`,
  then get's arguments except `--hash`, `--switch`, `--default` and their values); `start(plan)` is
  the fork, execvp and wait moved as is, the child inheriting the environment. The dumper prints
  `process.launch.program` and `process.launch.argv` for every get dump (the program under a relative
  argv[0] is cwd-dependent: `absolute()` reads the cwd, which config_dump.py sets to ROOT). A row
  with `exec:` runs `start(plan)` against a stand-in `detent-agent` that writes `$0`, its arguments
  and its environment's `DETENT_*` and PATH lines; the dumper prints them as
  `process.launch.started`, `process.launch.started_argv` and `process.launch.env.NAME`. PATH's lookup
  and the sibling are libc's own execvp's, frozen by value; the inherited environment (design r3 F3)
  is frozen by the env rows.
- **D6 temp_directory back to the library.** config.cc's runtime fallback calls
  `std::filesystem::temp_directory_path()` again, as main does: the first set TMP-family variable
  wins, an empty one is refused. The TMP-family reports stay (`kRuntimeVariables`): they name the
  library's order, which the rows freeze. No row pins the empty value's refusal (Q2).
- **D7 Carry freezes minimal/ keys.** carry() requires each PREV `minimal/` file's leaf paths to
  equal HEAD's, not to be a subset. minimal/ holds required keys only and a release cannot add a
  required key (HEAD's load of PREV's corpus would fail), so equality costs nothing and keeps every
  default visible in a minimal dump (correctness r2 F5).

Design r2 F3's five sites (lists reported beside their readers: config.cc's location lists, logging
spellings, the agent's and authority's flag and variable arrays) stay as they are: their lists agree
with their readers today, which the census below checks. A reader a later edit adds is
operator-input-doors'.

## The host seam in production

| Call | Before | After | Production value |
|---|---|---|---|
| system config, runtime, state, agent state dirs | literals in config.cc | `host.root / literal` | `/` / `etc/detent` = `/etc/detent` (each platform's) |
| runtime leaf `detent-<uid>` | `::geteuid()` in config.cc | `host.uid` | `::geteuid()`, once in main() |
| publisher default (no user, not system) | `::geteuid()` in agent config.cc | `host.uid` | the same |
| publisher by name | getpwnam_r in agent config.cc | `host.account(name)` | the same loop and message |
| sibling agent | `g_executable` | `host.executable` | argv[0] |

The order of each program's checks and loads stays main's. "No behavior change" is shown by main's
and HEAD's binaries on the same argument vectors and environments (review r2's behavior.sh,
rerun at the head).

## Door census at the head

Every door through which a shipped image reads operator input, from the images' own imports (the
architect's imports.sh, `nm -u` per object of the four images and the dumper) and the compiler's
census of own code (doors.sh), both rerun at the round's head. Each own read has a row.

| Door | Reader (own objects) | Inputs | Rows |
|---|---|---|---|
| `getenv` | detent_cli config.cc | XDG_CONFIG_HOME, HOME, XDG_STATE_HOME, XDG_RUNTIME_DIR | */env:* |
| `getenv` | detent_cli config.cc `reject_removed_options` | DETENT_AUTHORITY_WORKERS (removed: refused by name) | operator.sh's refusal case; inputs.txt's exclusion |
| `getenv` | authority main.cc | DETENT_AUTHORITY_RUNTIME_DIR, _PORT, _REACTORS; _STOP_AT, _STOP_SIGNAL (test hooks, excluded by name) | authority/env:* |
| `getenv` | agent main.cc | DETENT_RUNTIME_DIR, DETENT_MANAGED_CONFIG, DETENT_GENERATION_DIR, DETENT_READER_MAPPING_BYTES, DETENT_READER_* (reader_capacity.cc) | agent/env:*, get/env:* |
| `getenv` (pinned logger) | logger.cc, logger_timestamp.cc, term_color | NO_COLOR, COLORTERM, TERM, TZ, TERM_PROGRAM, LC_TERMINAL | */env:* (LOGGER_SOURCES match) |
| `temp_directory_path` | detent_cli config.cc | TMPDIR, TMP, TEMP, TEMPDIR | */env:TMPDIR... |
| `execvp` | agent main.cc (detent) | PATH, argv[0], forwarded flags, the environment | get/launch-* |
| `absolute` (cwd) | agent main.cc, config.cc | the cwd under a relative argv[0] or path | get/launch-sibling-relative |
| `getpwnam_r` | `Host::live` (host.cc, detent_cli_host: the programs only) | `--publisher-user`, `publisher_user`, the system account | agent/--publisher-user, agent/--system-config |
| `geteuid` | `Host::live` (host.cc) | the runtime leaf, the publisher default | every runtime_dir line (`detent-60123`) |
| `geteuid` | ownership refusals: config_trust_internal.hh (config files), agent_store.cc (generation files, the store directory), relay host.cc (runtime directory), mirror.cc (mirror directory) | none: compared with a file's owner, never a value | no row: a refusal, not a dumped value |
| argv | each main() | every flag | the per-program flag rows |
| files | `load_config`, the role loaders | each key; the config locations | key rows; */--system-location, */user-location |

Doors no image opens today, or platform doors (Q1): `setenv`, `putenv`, `unsetenv`, `environ`,
`setlocale`, `SSL_CTX_set_default_verify_paths` (dormant), `getaddrinfo` (no name resolved).

## Fixes and what each ends

| Fix | Ends | Proof (job) |
|---|---|---|
| D4 host seam | correctness r2 F1 (golden by host account), F2 (host system file), F7 (UID collisions); design r3 N2 | the golden passes with and without the system account (r2's account_probe.sh); `nm -u` lists no `getpw*` (test_release_dumper_hermetic); rows agent/ and get/--publisher-user-name (60125); mutant system_publisher |
| authority/ and relay/--system-location rows, a user and a system file under the root | correctness r2 F3 | mutants authority_system_location, relay_system_location |
| D5 launch as a value, its environment, `absolute()` | correctness r2 F4; design r3 F3, N1 | mutants get_launch_no_path, launch_drops_generation_dir, launch_sibling_ignored, start_scrubs_environment |
| D7 carry on equal minimal/ leaf paths | correctness r2 F5 | config_selftest.sh case `minimal_key_added`; carry_default.sh (cross_version.sh's effective()): a 1.1 corpus adding `mirror.interval_ms` to minimal/ is refused, and a 1.2 whose default became 500 ms shows as `minimal/detent-relay.json: mirror.interval_ms: 250 became 500` with or without that key |
| D6 `temp_directory()` reverted | correctness r2 F6; design N7 | behavior.sh: main's dumper and detent-agent, built from main's tree, print the head's runtime and generation directories and `--status` answers over 25 environments (TMPDIR, TMP, TEMP, TEMPDIR each chosen by value), and main's logging.cc the head's levels over 48 argument vectors |
| Door census at the head | the table names every door open today | imports.sh 261221-214725-258809 and doors.sh 261221-214731-55da8c at 11a4b0a2: own reads getenv 10 (main's six in config.cc, D6's TMP-family loop gone), execvp 1, geteuid 6, getpwnam_r 1, each with a row above; doors.sh's B-own-env expectation is the architect's eleven, which counted that loop |
| A8 family mutants `--for A8` | A8 had no cited job | the nine family mutants as `--fails-without` |
| Every target compiling a program's `main.cc` links `detent_cli_host` (detent-agent, detent-reader, detent-relay, detent-authority, detent-authority-stop-hooked); release_config_dump does not | `Host::live` undefined at the stop-hooked twin's link | the suite builds and runs test_authority_daemon_stop; test_release_dumper_hermetic |
| The dumper refuses to run without `RELEASE_DUMP_ROOT` | a dump that would read the host's own system files at `/` | test_release_dumper_hermetic's four role cases; mutant dump_root_default |
| The corpus's `@UID@` renders as 60123, the dumper host's UID | a golden that changes with the recording account | the golden with and without the publisher account; mutant corpus_uid_host |
| get/--reader-validation keys `process.launch.argv` | a row keyed by a value get no longer prints (the flag is the agent's, forwarded) | the row's golden line; mutants get_validation_refused, launch_reader_validation_dropped |

Superseded by the architecture review: design r3 F1 and F2 (rules over text), the structural test,
the registry (D1, D2, D8) and its S mutants. Design r3 N7 and N9 fall with the rules; N1, N2, N6, N8
and N10-N11 ride with D4-D7 and the grammar below.

## Derived values the dump adds

Beside round 1's lines: `process.config_path` (every role), `process.publisher_uid` as the UID the
seam resolved (60123, 60124, 60125, or the numeric value given), and for get dumps
`process.launch.program`, `process.launch.argv`, and in `exec:` rows `process.launch.started`,
`process.launch.started_argv`, `process.launch.env.NAME`.

Row tokens (release 1's grammar, frozen with the table, design N6): `argv0:VALUE` (detent's argv[0]),
`exec:` (run `start(plan)` against the stand-in), `place:SET/FILE:DIR` (DIR under `@ROOT@/system`
for a system file).

## Lifecycle of an input

| State, event | Edit | Checks that watch it | What the dump answers |
|---|---|---|---|
| absent; an input added (release N) | reader, a row, `--record` | coverage demands the row (from `inputs ROLE` and the parsers' reports); the row must change its KEYS | the row's KEYS lines |
| listed in N; N+1 drops its reader | code | the row's dump returns to base (E at N+1, D9's PREV check) | `KEY: VALUE became BASE` |
| listed; N+1 renames it | new reader beside the old | carry needs the old row; the old row keeps changing the dump (D9) | both rows' lines |
| listed; removed (a major release only, D210) | refusal | cli_flags_removed and operator's refusal cases, carried by D9 | the refusal text |
| any; a default moves | code | the minimal/ dump line; D7 keeps minimal/ keys equal, so the default stays visible | `minimal/F: KEY: OLD became NEW` |
| any; a derived value (location, launch, logger) changes | code | its `process.*` line (E, D9) | the line |
| a release is tagged | goldens and corpus at the tag; the door census at the tag (rc5-release-candidate) | D9 runs PREV's config_dump.sh on PREV's corpus against HEAD's dumper, and carry(PREV, HEAD) | PREV's lines |

The chain is transitive: each release's D9 checks its predecessor, so release 1's rows hold for the
life of release 1. A reader added without a row is caught by the census at the next tag, and by
construction once operator-input-doors lands.

## Checks for the criteria

- A4: the suite at the round's commit (test_release_config_effective, _config_selftest,
  _config_strict, _operator, _cli_flags and the rest), the golden with and without the system
  account (account_probe.sh), carry_default.sh, and the door census.
- A8: the nine family mutants and the fixes' mutants as `--fails-without` jobs, each killed on a
  value or coverage line, never a setup line.

## Open questions

- Q1 Platform libraries' own inputs: outside, by the criterion of whose contract the variable is
  (architecture review section 3), one PLAN row; the owner's call.
- Q2 The empty TMP-family value: refused by the library. No row (a later release may accept it,
  which honors more), with the value domains.
