# Operator-input freeze

Release 1 freezes every operator input of detent-authority, detent-relay, detent-agent and detent
by its effective value (PLAN D235, D236): a later release given release 1's flags, variables and
files produces the same parsed configuration and the same acts release 1 names. This note is the
converged design (PLAN D242, D244 and D281, the architecture reviews at Detent:de35bb27, Detent:68de23ef, Detent:01591c31 and Detent:13fa4056):
today's table made complete and proved so by a door census, a dump no host state reaches, the parse
through `main`'s own calls, and the launch recorded from the shipped binary. Closure against readers a
later edit adds (an opaque argument type, one environment door, an import list per image) and `main`'s
use of the parsed values (`run(configure(host, args))`) are quest operator-input-doors, not this one.

## Boundary

One derivation: every line of the freeze is what the shipped program's own call yields, named as that
call names it. Two holders, each with its own kind of line:

- **The dump holds the parse**: what `process::load` or `parse` and the loaders return, each through a
  call `main` also makes, with no argument of the dumper's own beyond the four the table below names
  (D3, D4).
- **The shipped binary's record holds an act**: a launch, a refusal, a location that is found, a line
  printed. Release 1 freezes the acts A4 and the rulings name: locations and precedence, `detent get`'s
  output and exit codes, `--status`, and the launch: whether get starts the agent, the program, the
  arguments, the environment, and get's answer when the start fails (D5).
- **Neither holds** host capacity (RLIMIT_NOFILE through `fit_clients`, CPU features, CPU count), runtime
  state (a running pid, a store's contents), the platform libraries' own inputs that Detent neither
  reads nor documents (OpenSSL's OPENSSL_CONF and SSL_CERT_*, libc's locale and resolver; Q1), or what
  `main` and the libraries do with a parsed value beyond those acts: the census of consumers below, and
  operator-input-doors.

The boundary is over fields, closed by the census of fields below (PLAN D245):

- **In the freeze**: a field that `parse`, `load`, `managed_run` or a loader writes for an input PREV
  could give, each a dump line read from that very value, and an act the record names.
- **Outside**: a field none of them writes (a constant: no input reaches it), and the census's other
  three criteria (run code's, entropy, held through another line).
- **The census decides which.** A new site is a field the census lacks, and counting a struct's
  definition finds it. A mutant of a line that only uses such a value is a row of the census of
  consumers, noted and not blocking. Value domains stay one value per input (correctness r1 F5, design
N1: the owner's call).

## Decisions

- **D3 One parse per program, called with a Host.** Each program's `process::parse` (authority,
  relay) and `process::load` (detent-agent, detent) take the `detent_cli::Host` its main() built,
  and the dumper calls the same function with its own. The managed loader's arguments come from one
  function, `process::managed_run(settings, args)`: the managed file, the store directory, its open
  mode, `--system` and the daemon's `ManagedSettings` (detach, shutdown timeout). `run_agent` calls
  it and hands its result to `run_managed`; the dumper's managed role parses detent-agent's own
  arguments (`managed - --managed FILE [ARGS...]`) with `process::load`, calls it, and passes its
  result to `load_managed_options`, printing the loader's `directory` and `open_mode` beside its
  options. The agent role calls `managed_run(p, args)` once, as `run_agent` does, and prints its
  `settings` (`process.detach`, `process.shutdown_timeout_ms`) and `default_store`
  (`process.managed_run.default_store`); without a managed source `main` refuses there, and the role
  prints that refusal (`process.managed_run=refused: ...`) in place of the three lines. `process.daemonize` stays load's field, which `main`'s own refusals read. Nothing else
  of the loaders changes: the role loaders stay where the runtime calls them, and the dumper's `inputs ROLE` stays
  the flag and variable list coverage reads (the registry that replaces it is operator-input-doors').
- **D4 Hermetic dump: one host seam.** `detent_cli::Host{root, uid, account, executable}` in
  host.hh: `root` prefixes every system location (`root / "etc/detent"`), `uid` is the effective
  UID (the runtime leaf `detent-UID`, the publisher default), `account(name)` resolves a user name to
  its UID or throws `cannot resolve publisher user: NAME`, `executable` is argv[0]. `Host::live(argv0)` (root `/`, `::geteuid()`, agent config.cc's getpwnam_r loop moved
  as is) is host.cc's, its own library `detent_cli_host`, which the four programs link and
  release_config_dump does not: what the dumper links, not a define, keeps it off the host, and its
  imports list no `getpw*` or `getgr*` (`nm -u`, test_release_dumper_hermetic). The dumper's Host: root
  `$RELEASE_DUMP_ROOT` (config_dump.py sets `ROOT/system`), uid 60123, an account table (the system
  publisher `_detent` and `detent` 60124, `detent-row-user` 60125, every other name unresolved),
  executable `detent`, which no dump reads. No row value is 60123, 60124 or 60125, so the UID
  placeholder and the `account`/`unresolved` masks go; `process.system_publisher` stays keyed, as it
  is the platform's name (`_detent` on macOS), not the host's.
- **D5 The launch is recorded from the shipped detent.** `launch_plan(agent, args)` in detent-agent's
  process namespace returns the program (AGENT, the `detent-agent` beside detent's own resolved
  executable, D261) and its arguments (`--daemonize
  --quiet`, then get's arguments except `--hash`, `--switch`, `--default` and their values);
  `start(plan)` is the fork, execv (no PATH search) and wait, the child inheriting the whole environment.
  The dumper calls neither: it starts no process (its imports list no `fork`, `execv*` or
  `posix_spawn*`, test_release_dumper_hermetic). tests/release/compat/launch.sh runs the shipped
  `detent get` under a closed environment (`env -i`, a PATH naming only directories under the root)
  beside a compiled stand-in `detent-agent` (launch_recorder.c, built by the script, as cross_version.sh
  builds PREV's consumer.c) that appends one start to its record, then fails its start as an agent
  does: one line on its stderr (`detent-agent: launch_recorder: startup failed`) and exit 3, so get
  does not wait. The record freezes D244's acts and nothing wider (D246), each by value in a case:
  1. Whether get starts the agent (`started yes` or `started no`; a second start is a second
     `start` line).
  2. The program: the file that runs, from the platform's own record of the image, resolved
     (`_NSGetExecutablePath`, `KERN_PROC_PATHNAME`, `/proc/self/exe`, never argv[0]).
  3. argv.
  4. The whole environment, sorted bytewise: no filter, no list of names (a shell stand-in adds
     `PWD`, `SHLVL` and `_`).
  5. The working directory.
  6. get's answer when the start fails: its exit, stdout and stderr, with the stand-in's startup
     error as get passes it on (every starting case).

  The rest of the process state an exec carries is runtime state outside the freeze: the signal mask
  and dispositions, the session and process group, resource limits, the nice value, the umask, and
  which file each descriptor is. The record also prints the umask and the kind of each descriptor
  below 64, and the goldens hold those lines, but the freeze claims only the list above. Each case
  runs from the root under launch.sh's own umask, with only descriptors 0-2 open and stdin
  `/dev/null`, so the printed fields are the case's, not the host's. operator.sh runs it twice,
  against `operator/detent-launch.txt` and, beside the store it publishes,
  `operator/detent-launch-store.txt`; in D9 the script, the stand-in and the goldens are PREV's and
  only `detent` is HEAD's.

| Case | Holds |
|---|---|
| sibling-every-flag | get starts the sibling of its resolved executable by absolute path; every flag get takes but `--hash`, `--switch`, `--default` reaches the agent, in order |
| sibling-relative-default | a relative argv[0] starts the same sibling; `--default` is not forwarded and answers the failed start |
| path-bare | a bare argv[0] starts the sibling of the resolved executable, not a `detent-agent` found through PATH |
| path-no-sibling | a detent with no agent beside it starts nothing, though a `detent-agent` is on `PATH`: get's failure names the missing sibling |
| environment | the managed source and directories from `DETENT_*`, the file from `XDG_CONFIG_HOME`, and `CANARY`, a variable no list names, reach the agent |
| file-under-home | `managed_path` in the user file `HOME` locates starts the agent |
| no-start-system, no-start-no-managed | a system read, and a read with no managed source, start nothing |
| sibling-symlinked | argv[0] through a symlink into another directory starts the sibling in the target's directory |
| sibling-dotted | a dotted argv[0] reaches the agent as the executable's resolved path, with no dot |
| forwarded-relative-config | a relative `--config` reaches the agent as written, in get's working directory |
| every starting case | get's answer to a failed start: its exit, stdout and stderr, the stand-in's startup error on stderr as get passes it on |
| no-start-invalid-name | a read of an invalid name, with a managed source, starts nothing |
| no-start-invalid-argument, no-start-untrusted | an open the reader refuses (a mapping cap below its floor; a world-writable generation directory) starts nothing |
| store-value, store-missing, store-other-namespace | beside the published store with a managed source set: a read that finds its value, or the store without the knob, starts nothing; a namespace with no generation starts the agent |

  The record does not hold the read after a start that succeeds (the stand-in fails on purpose): that
  path needs an agent that publishes, and goes with D239's quests.

  The inputs of get's start decision (main.cc `cmd_get`: the read's status is `DETENT_UNAVAILABLE`, not
  `--system`, a managed source) and of each launch field, each with its case or why it is outside:

| Input | Values | Case, or outside |
|---|---|---|
| the read's result | an open the reader refuses: `invalid_argument`, `untrusted` | no-start-invalid-argument, no-start-untrusted (get exits before any read) |
| | an open refused as `source_failure` (`selected` without `change`), `no_memory`, `io` | outside: the same refusal path as the two above, before the read; `no_memory` and `io` need a failing host |
| | a read: `ok`, `missing`, `unavailable`, `invalid_name` | store-value, store-missing, store-other-namespace and every starting case, no-start-invalid-name |
| | a read: `not_opened` | outside: get opens the reader with its name's own namespace, so the read never names another |
| | a read: `source_failure`, `untrusted`, `no_memory`, `io` (a published namespace whose generation fails to attach) | outside: they need a damaged generation or a failing host; each is a status other than `unavailable`, like `invalid_name`, which no-start-invalid-name holds |
| `--system` | set, unset | no-start-system; every other case |
| the managed source | `--managed`, `managed_path` in `--config`, in the user file under `XDG_CONFIG_HOME` or `HOME`, `DETENT_MANAGED_CONFIG`; none | sibling-every-flag, environment, file-under-home, no-start-no-managed |
| argv[0] | bare, relative, absolute, symlinked, dotted | path-bare, sibling-relative-default, sibling-every-flag, sibling-symlinked, sibling-dotted |
| `PATH` | never searched for the agent | path-bare, path-no-sibling (a `detent-agent` on PATH, none beside the executable) |
| get's flags | each one get takes; `--hash`, `--switch`, `--default` not forwarded | sibling-every-flag, sibling-relative-default |
| the environment | `DETENT_*`, `XDG_*`, `HOME`, `TMPDIR`, a variable no list names | environment (whole, by `CANARY`) |
| the working directory | the root; a relative path forwarded | every case's `cwd` line; forwarded-relative-config |
| the umask, the descriptors | inherited from get's parent | outside the freeze (D246); every case's `umask` and `fd` lines print them |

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
| sibling agent | `g_executable` | `sibling_agent()`: the platform's record of the image | none: not argv[0] |
| `run_managed`'s arguments | in `run_agent` | `process::managed_run(settings, args)` | the same file, directory, open mode, `--system`, detach and shutdown timeout |

The order of each program's checks and loads stays main's. "No behavior change" is shown by main's
and HEAD's binaries on the same argument vectors and environments: correctness r3's differential.sh
(207 vectors through the four binaries, the stand-in agent's record among them, and the dumpers' process
lines), rerun at the round's head.

## The dumper's own derivations

Every product call of release_config_dump takes the host, the row's arguments or a field of the parse
result, except these, read from all of config_dump.cc:

| Site | The dumper's own | Why it stays |
|---|---|---|
| `terminal_policy`, `put_logging` | the pinned logger's mapping of color mode and depth, restated from logger.cc, and `true` for a terminal | `term_color::resolve` and the timestamp are the library's own calls; the two enum mappings are a copy until the logger exports them |
| `dump_host` | the host | D4's seam |
| `inputs` | `--system` and `PATH` as literals, the `reader_*` names built from `reader_fields` | D242 moved the registry out; `PATH` is an exclusion that names the launch record |
| `get` | the knob name get's arguments start with | a fixed row input |

## Census of main's consumers

Each line of the three `main.cc` that names a parsed setting or calls a `process` function outside the
namespace the dumper compiles (the architect's consumers.sh: 23 in the agent's, 17 in the authority's,
12 in the relay's at this round's head), by what it does with the value and what holds it. A line held
by nothing is operator-input-doors' (`run(configure(host, args))`), not a gap in this freeze.

| Consumer | What it does with the parsed value | Held by |
|---|---|---|
| agent `cmd_get`'s start | the launch and its condition (unavailable, not `--system`, a managed source) | launch.sh's record (D5) |
| agent `cmd_get` after a start that succeeds | the read that waits for the first generation | nothing: D239's quests (the record's stand-in fails on purpose) |
| agent `run_agent`'s `run_managed` call | the file, directory, open mode and `--system`, which `managed_run` returns | the values by `managed_run` (D3): the dump's managed rows; the open mode also operator.sh's `--initialize-managed` starts |
| managed_host.cc's own `load_managed_options` call inside `run_managed` | the four arguments, handed on to the loader | nothing: run code outside the namespace the dumper compiles (design r5 N1); operator-input-doors |
| agent `run_agent`'s `run_daemon` and the stop bound | `managed_run`'s `settings.detach` and `settings.shutdown_timeout` | the agent role's `process.detach` and `process.shutdown_timeout_ms`, read from `managed_run(p, args).settings`: agent/--daemonize, agent/--shutdown-timeout-ms, agent/key:shutdown_timeout_ms |
| managed_host.cc's provisioning under `--system` | the store directory's permission bits | nothing found: operator-input-doors |
| agent `cmd_get`'s reader | the directory, the publisher, the mapped bytes | operator.sh's get cases and detent-get.txt (directory, bytes); the publisher by the dump's `process.publisher_uid` |
| agent `cmd_status` | the reader's capacity and publisher | operator.sh's `--status` cases |
| authority `run`, relay `run_host` | the loader on the parsed configuration path | the dump, by `main`'s argument |
| authority and relay `--status` | the target and the probe | operator.sh's authority and agent `--status` cases |
| authority and relay `fit_clients` | the client limit against RLIMIT_NOFILE | outside: host capacity |
| each program's `ProcessLock` | the pid file and its lock, by `--system` | the directory by operator.sh's pid-file and `--status` cases; the lock's permission bits by nothing found |
| authority's HTTP limits and stop timing | `min(kShutdownGrace, shutdown_timeout)` | nothing found: operator-input-doors |
| each program's `detent_logging::Session` | the logging session from the parsed settings | the dump restates the logger's reading (`put_logging`); the session's copy by nothing found |
| authority `process::merged`'s no-file refusal (docs/mechanisms/state-door.md) | the effective UID and the state directory's entry, owner and mode: root gets release 1's 64 with R1's line; an `S` that opens and is not the caller's own exits 78 naming it; an `S` that cannot be located or searched gets release 1's 64; an own `S`, or none, is founding's | test_state_door (ctest) and rpm.yml's state-door job, as root and as a second login user; no dump line: every authority row has a file |
| authority `run`'s founding (docs/mechanisms/authority-founding.md) | the lookup made again, `S/authority`, `S/authority.history` and `S/founded` by entry: runs from a main file, founds `S/founded` (then `process::settings(host, request)` reads it with the same words and runs from it), or exits 78 naming the entry; a start running from `S/founded` syncs `S` first | test_founding (ctest) and rpm.yml's founding job, as the system account and with a planted `S`; no dump line: founding runs in `run`, which the dumper does not compile |
| authority `run`'s certificate expiry warning | the publisher certificate's notAfter against reactor's 14 days: a log line | test_founding's expiry case; a log line, not a setting |
| agent `run_agent` and `main`'s refusals | `--system` with `--daemonize`, `--status` with `--daemonize` | the cli goldens (cli_flags.sh's exit codes), not line by line |
| agent `process::load`'s managed default (D3, docs/mechanisms/agent-store.md) | with neither `--managed` nor `--generation-dir` named, `S/founded/managed.json` when `S` opens as the caller's own and holds that entry, else release 1's "no source configured" | test_agent_default_source (ctest) and rpm.yml's agent-default-source job; no dump line: the dumper's `Host` uid owns no `S` |
| agent `run_managed`'s store (D4) | an absent or empty store directory, not as root, initializes (`FreshEmpty`): the default user store through `provision_state_dir`'s descriptor, any other by path; exits 1 naming `S` when the door refuses, or `managed store differs from provisioned root`; root, and a store holding anything, open as release 1's | test_agent_default_source and rpm.yml's agent-default-source job, as root and with a planted `S`; the dump's `process.default_store` and `process.managed_run.default_store` lines hold which store it is |
| agent `cmd_set`, run as `detent-agent set` by detent's `exec_set` (D5, D252, docs/mechanisms/producer-state.md) | `check_set_args`: NAME and DEFINITION, the two words that start no flag, with `--system` and `--config PATH` before, between or after them; root refused with R1's line before any read; no credential: the three sources and, under `--system`, `sudo -u` the account; the credential `load_set` finds, through `load_credential`, to `producer::set`: a request over the authority's default `request_bytes` (262144) refused before `S`, exit 1 naming it; `S/producer/<cluster>` through `provision_state_dir`'s descriptor, the request in flight sent first; exits 0, 1 or 75 | the set and producer roles' dump lines; operator.sh's detent-set.txt (exits and messages by value); test_set's kill, lost-state, deadline, planted, answers and bound cases; test_set_bound; rpm.yml's producer job (root, `--system`, a second user's S) |

## Census of fields

Each struct that `main`'s own calls return, its fields from its definition and each loader's writes
from its body (architecture r3, Detent:76e42429, section 3.2). Every field is a dump line read from
that value or is outside by one of four criteria:

1. **A constant**: `parse`, `load` and the loaders never write it, so no input reaches it.
2. **Run code's**: code the census of consumers lists fills it after the load, or rebuilds it from a
   printed field.
3. **Entropy**: host state.
4. **Held through another line**: the loader refuses any value other than a printed one, or a printed
   result depends on it.

| Root (main's call) | Printed | Outside, by criterion |
|---|---|---|
| authority `process::parse` (main.cc:51-61: 14 members, logging's 3: 16 values) | all 16, `process.max_clients_explicit` included | none |
| relay `process::parse` (main.cc:44-49: 6 fields; `HostSettings`, host.hh:10-16: 7; logging's 3: 14 values) | all 14, `process.max_clients_explicit` included | none |
| agent `process::configure`: `Status` and `Daemon` (`host`, `settings`), `Settings<AgentInputs>` (main.cc: 12 members, logging's 3: 14 values) | `config_path` and 10 more, `process.default_store` included | 4: `words` and `config`, which only the namespace reads (`setting`), whose results are lines; `host`, the dumper's own |
| get `process::configure`: `Get` (`host`, `name`, `settings`, `launch`), `Settings<GetInputs>` (the DETENT_READER flavor of the same body) | `config_path`, `system`, `managed`, `generation_dir`, `default_store`, `runtime_dir` (the get role) | 4: `daemonize`, `status` and `initialize_managed`, false: check_get_args refuses their flags; `words` and `config`, as for the agent; `name` and the read's own words (`--hash`, `--switch`, `--default`), operator.sh's get cases; `launch`, `launch_words`' `Forwarded`, held whole by launch.sh's record (D5): `start` runs it after the agent's path, and the stand-in's `start` line names the file that runs |
| set `process::configure`: `Produce` (`host`, `name`, `definition`, `settings`), `SetSettings` (4 fields) | `process.system`, `process.credential`, `process.state_dir`, `process.config_path` (the set role) | 4: `name` and `definition`, operator.sh's detent-set.txt |
| `producer::load_credential`: `Credential` (producer.hh: 9 fields) | `cluster`, `group`, `epoch`, `token`, `address`, `port`, `hostname`, `ca` (the producer role) | 4: `path`, the set role's `process.credential` |
| agent `process::managed_run` (main.cc:268-273: 6 fields; `ManagedSettings`, config.hh:11-14: 2) | `settings.detach`, `settings.shutdown_timeout`, `default_store` (the agent role) | 4: `configuration`, `directory`, `mode` and `system`, through the managed role's loader call (mutants managed_run_ignores_system, managed_run_ignores_initialize, managed_run_other_directory) |
| `load_service_options`: `ServiceOptions` (service.hh:36-58), `NodeOptions` (node.hh:13-30), consensus's `FixedConfiguration` and `Timing` (consensus types.h:43-48, :113-123), `PeerOptions`, `Credential` and the limit structs | every field the loader writes, `node.configuration.configuration` as `configuration` included | 1: `requests`, `queued_bytes`, `reply_bytes`, `seal_after`, `timeout`, `waiters`; `Timing`'s `snapshot_timeout`, `quiesce` and `lease_drift`; `storage`'s two scalars beside its three printed pools (the loader writes only the pools); `delivery` but `bytes` and `namespaces`: `string_bytes`, `records`, `overrides_per_definition`, `definition_bytes`, `storage_bytes`, `storage_page_bytes`, `storage_allocate`, `storage_release`, `storage_account`; `consensus`'s `voters` (the loader reads it as a bound), `command_bytes`, `control_entries`, `rpc_bytes`, `rpc_entries`, `reads`, `uncommitted_entries`, `members`; `scheduling`'s `foreground_burst`, `scan_entries`, `async_appends`, `follower_batch_bytes`, `follower_batch_entries`, and `flow`'s `pipeline`, `window_bytes`, `frame_bytes`; PeerOptions but `tls`, `listen`, `addresses`, `pins` and `fetch_bytes`: `incoming_bytes`, `outgoing_bytes`, `queued_messages`, `handshakes`, `pipeline_frames`, `window_bytes`, `deadline`, `resolve_deadline`, `stagger`, `resolver`, `fetches`, `fetch_deadline`; tls::Options' `system_roots` and `strict`, of `peer_tls` and `publisher_tls`. 2: `Credential::grants`, which Service rebuilds from the printed namespaces (service.cc:79); `peers->refused`, `main`'s hook; `peers`' `reader`, `wake` and `clock` and `scheduling.async_storage` (service_runtime.cc:951-975); `application.layout.log_entries` and `.log_bytes`, which node.cc:346-347 fills from the printed consensus limits. 4: `node.configuration.cluster`, which `validate_node_options` refuses unless it equals the printed `context.cluster` (node.cc:93) |
| `load_host_options`: `HostOptions` (configuration.hh:14-25), `MirrorServiceOptions`, `HttpUpstreamOptions`, `ConfiguredCredential` | every field the loader writes | 1: `mirror.service.idle` and `.maximum_wait_ms`, `mirror.upstream.maximum_bytes` and `.range_bytes`. 4: each credential's grants, printed as `allows` for each mirrored namespace |
| `load_managed_options`: `ManagedOptions` (configuration.hh:5-10), `CoordinatorOptions`, `ClientOptions`, `ViewLimits`, `DiskStoreOptions` | every field the loader writes, `view_limits.records`, `.namespaces`, `.strings` and `.overrides` included | 1: `source.request_bytes` and `source.connections`; `source.limits.storage_page_bytes`, `.storage_allocate` and `.storage_release`. 2: `source.limits.storage_account` (coordinator.cc:1197); `view_limits.retirement_domain` and `.mapping_account`, `disk.recovery_limits`, `disk.residency` and `source.scheduler` (managed_host.cc's `run_managed`). 3: `coordinator.reconnect_seed` (`RAND_bytes`) |

The agent's other `process` results are printed whole: `runtime_dir`, `prepared_reader`, `publisher`,
`mapping_bytes` and `ReaderCapacity`'s nine limits. Printing that the compiler checks against each
struct (a field without its dump line fails to compile) is operator-input-doors A5's, for `configure`'s
result and each struct inside it (Args item 4). The loader structs (`ServiceOptions`, `NodeOptions`,
`HostOptions`, `ManagedOptions`, `Credential` and theirs) are printed field by field with no binding:
this table and the golden hold them, not the compiler.

## Door census at the head

Every door through which a shipped image reads operator input: the import list's doors and their
owner objects (imports.txt, which test_release_imports checks against every object of the four images
and the dumper) and the sources that reach them. Each own read has a row.

| Door | Reader (own objects) | Inputs | Rows |
|---|---|---|---|
| `getenv` | detent_cli config.cc's location functions (`ConfigInputs::locations`) | XDG_CONFIG_HOME, HOME, XDG_STATE_HOME, XDG_RUNTIME_DIR | */env:* |
| `getenv` | detent_cli config.cc's `Environment::read`, through `Args::environment(Variable<Table>)` | each table's `variables`: the authority's DETENT_AUTHORITY_RUNTIME_DIR, _PORT, _REACTORS and DETENT_AUTHORITY_WORKERS (removed: refused by name); detent-agent's and detent's DETENT_RUNTIME_DIR, DETENT_MANAGED_CONFIG, DETENT_GENERATION_DIR, DETENT_READER_*; set's DETENT_PRODUCER_CONFIG (D5) | authority/env:*, agent/env:*, get/env:*, set/env:*; operator.sh's refusal case |
| `getenv` | authority main.cc's test hooks | DETENT_AUTHORITY_STOP_AT, _STOP_SIGNAL, _HOLD_AT, _HOLD_FILE (compiled only into the twin, excluded by name) | none: no shipped image holds them |
| `getenv` | agent managed_host.cc `hold_at` | DETENT_AGENT_HOLD_AT, DETENT_AGENT_HOLD_FILE (test hooks compiled only into test_agent_default_source, excluded by name) | none: no shipped image holds them |
| `getenv` | agent producer.cc `stop_at`, `hold_at`, `deadline` | DETENT_SET_STOP_AT, DETENT_SET_HOLD_AT, DETENT_SET_HOLD_FILE, DETENT_SET_DEADLINE_MS (test hooks compiled only into test_set, excluded by name) | none: no shipped image holds them |
| `getenv` (pinned logger) | logger.cc, logger_timestamp.cc, term_color | NO_COLOR, COLORTERM, TERM, TZ, TERM_PROGRAM, LC_TERMINAL | */env:* (LOGGER_SOURCES match) |
| `temp_directory_path` | detent_cli config.cc | TMPDIR, TMP, TEMP, TEMPDIR | */env:TMPDIR... |
| `execv`, `canonical` of `_NSGetExecutablePath`, `/proc/self/exe` or `KERN_PROC_PATHNAME` | agent main.cc (detent) `start` (get, D261) and `exec_set` (D252) | detent's own executable, links resolved, never PATH or argv[0]; forwarded flags (get) or set's arguments, the environment, the cwd, the umask, the descriptors, forwarded to the `detent-agent` beside it | launch.sh's record (D5) for get; test_agent_lookup's PATH decoy for both; test_set's sibling cases |
| `absolute` (cwd) | agent config.cc | the cwd under a relative path or `--config` | launch.sh's forwarded-relative-config |
| `getpwnam_r` | `Host::live` (host.cc, detent_cli_host: the programs only) | `--publisher-user`, `publisher_user`, the system account | agent/--publisher-user, agent/--system-config |
| `geteuid` | `Host::live` (host.cc) | the runtime leaf, the publisher default | every runtime_dir line (`detent-60123`) |
| `geteuid` | ownership refusals: config_trust_internal.hh (config files), agent_store.cc (generation files, the store directory), relay host.cc (runtime directory), mirror.cc (mirror directory) | none: compared with a file's owner, never a value | no row: a refusal, not a dumped value |
| `open`, `fstat`, `lstat` | detent_cli config.cc's state door (`read_state_dir`, `provision_state_dir`) | the state directory's entry, owner and mode, compared with `Host::uid`; its location through the `getenv` row above | no row: the authority reads it only on the no-file refusal (census of consumers); test_state_door and rpm.yml's state-door job hold its exits |
| `symlink_status` | detent_cli config.cc's lookup, the authority's last candidate `S/founded/detent-authority.json` | whether `S/founded` is a directory holding that regular file, in an `S` the door reads as the caller's own, never for root | no row: every authority row has a main file in its configuration directory; test_founding's second start and copy-in-C cases hold the order |
| `lstat` | authority main.cc's no-file refusal | whether an `S` that did not open exists (release 1's 64) or is absent (founding's) | no row, as the door's |
| `openat`, `fstatat`, `mkdirat`, `renameat`, `unlinkat`, `fdopendir` | authority founding.cc, relative to the door's descriptor | the entries of `S/authority`, `S/authority.history`, `S/founded` and `S/.founding` | no row: test_founding's refusal, kill, leftover and planted cases |
| `openat`, `fstatat` | agent main.cc's `founded_managed` (D3), relative to the door's descriptor (`read_state_dir`) | whether `S/founded/managed.json` is present | no row: the dumper's `Host` uid owns no `S`; test_agent_default_source's no-source and neither-named cases |
| `openat`, `fstatat` | agent main.cc's `founded_file` for detent set (D5), relative to the door's descriptor (`read_state_dir`) | whether `S/founded/producer.json` is present | no row: the dumper's `Host` uid owns no `S`; test_set's no-credential cases |
| `mkdirat`, `openat`, `fstat`, `fstatat`, `flock`, `pread`, `unlinkat`, `renameat`, `umask` | agent producer.cc (D5), relative to `provision_state_dir`'s descriptor | `S/producer` and `S/producer/<cluster>`: the session, the last sequence, the open and the request in flight | no row: state, not a setting; test_set's kill, lost-state and planted cases |
| `connect`, TLS | agent producer.cc's publisher | the credential's `address`, `port`, `hostname` and `ca` | producer/key:address, key:port, key:hostname, key:ca |
| `open`, `fdopendir`, `readdir` | agent managed_host.cc `uninitialized` (D4) | whether the store directory is absent, empty or holds an entry | no row: test_agent_default_source's D4 and A2 cases; the container's root rows |
| `mkdirat`, `openat`, `fchmodat`, `fstat` | agent managed_host.cc `DefaultStore` (D4), relative to `provision_state_dir`'s descriptor | `S/agent`'s entry and identity | no row: test_agent_default_source's swap and planted cases |
| `geteuid` | completion's `PosixIO`, inlined into founding.cc | none: compared with the staging directories' owner, never a value | no row: a refusal, not a dumped value |
| `absolute` (cwd) | authority founding.cc | the cwd under a relative `HOME`: the founded `directory` and `settle`'s comparison | no row: founding runs only where no main file is; test_founding's fresh case holds the absolute `directory` |
| argv | detent_cli's one main object (detent_cli/main.cc), through the image's `program` and `start`'s `Args<Table>` | every flag | the per-program flag rows |
| files | `load_config`, the role loaders | each key; the config locations | key rows; */--system-location, */user-location |

Doors no image opens today, or platform doors (Q1): `setenv`, `putenv`, `unsetenv`, `environ`,
`setlocale`, `SSL_CTX_set_default_verify_paths` (dormant), `getaddrinfo` (no name resolved).

## Doors of operator input

Every route by which operator input reaches program code passes one check that the toolchain runs
where the input is delivered (operator-input-doors, the architecture reviews at Detent:01591c31,
section 2, and Detent:13fa4056, section 3). A line that takes input directly from where it is delivered (a parameter the runtime
passes, a value a detent_cli or platform interface returns, a file a string literal names) outside
its program's table is a defect, refused by the compiler, the linker or the import list. A named
limit is a route that reaches the line only through one of these classes, each a reason no check of
it can be sound:

- C1, access the language cannot refuse: an explicit specialization of any detent_cli template for
  the program's own type, a cast or `memcpy` of an object's representation, an ODR violation.
- C2, a name made at run time: characters or numbers assembled into a name, fragments joined at run
  time, `dlsym`, `syscall` and inline assembly, a sysctl MIB, `read(0, ...)`.
- C3, a second process or a channel the code wired: running a program and reading its output,
  status or files, or reading back the program's own output.
- C4, code or configuration outside the checked objects: toolchain objects (crt, the compiler
  runtime), the platform's shared libraries (Q1), the image's entry point and link flags, and the
  build's own flags and definitions (the top CMakeLists.txt's `add_compile_definitions` and
  `CMAKE_CXX_FLAGS`, which reach every compile, detent_cli's main included).
- C5, inside an owner: a door's owner object reads more than its row names; the list's unit is the
  object.
- C6 (D272), a spelling crafted to defeat the lexical source reader, in the import list's `file`
  and `init` rules only: no other check reads a spelling. main's route is the build's shape, a
  name is a type rule the compiler runs after the preprocessor, and the table is the image's own
  record.

| Route | Door and owner | Check | Test |
|---|---|---|---|
| argv to `main` | detent_cli's one main object (`detent_cli_main`, an OBJECT library of detent_cli/main.cc alone: compiled once, from main.hh and what it includes, with no image's text or definition), which makes the process's `Argv` and hands it to the image's `program(Argv)` | link: a program's own `main` is a duplicate symbol; the import list's `defines main` names `detent_cli_main:detent_cli/main.cc.o` in every image of src/ | args_probes.sh's link check, its list of main's sources and the macro image that captures no word; mutants defines_main, main_per_image, main_includes_image |
| argv and envp to initializers | none; an `init NAME OWNER...` line for a listed exception | import list rule 4: a constructor attribute or an init section's name in an own or pinned source | mutants p1b_constructor (relay main.cc), logger_constructor (the pinned logger.cc); test_release_imports_names |
| the words after argv[0], compared, indexed, matched by character or named at run time (X1-X4) | `Args<Table>`, made only by `start` from the `Argv`, which is opaque to the image's `program` (tests: `detent_cli_testing`, which no image links) | access: no word, index or iterator leaves Args or the Argv | args_probe shapes 1-4, 21, 23, 41 |
| an entry made beside the table, copied out of it or spelled at run time | `Entry`: its table's `consteval` constant, never copied | access, `consteval` | shapes 5, 6, 13 |
| an entry outside the table's lists (unlisted, a member template, a flag as a positional, a variable as a flag) or of another kind (the word after a refused flag, a refused variable's value, a live entry read as removed) | `Flag`, `Positional`, `Variable`, `Removed` tokens: each `consteval`, from an entry of its list and of its kind, found through `detail::each` | `consteval` membership and kind | shapes 15-19, 26, 31, 32, 38 |
| a list that holds another kind or name (a value entry in `variables` or in `commands`, a name that is no POSIX variable's or is a location's, a name that is not one graphic word) | `ListedTable`, required by every maker of an `Args` (`start`, `testing::args`, `Args::as`), by `census` and asserted by `Args<Table>` | compile, where the table is named | shapes 33-37, 39, 40, 42 |
| the table an image starts | `start<Table>`, which leaves the census of the table it runs in the image (`__TEXT,__detent_census`, `.detent_census`); `start` requires `ProgramTable` (hands to `ConfigInputs`) | compile; each built image's record equals the dumper's `inputs ROLE` (census_read.py, config_dump.py); the packaged binaries' records against inputs.txt (packaging/rpm/build.sh) | shape 30; args_probes.sh's record through -O2, a link that drops unreferenced sections and strip; mutants image_table_spy, image_only_entry, dumper_table_other, record_dropped |
| a location variable (`XDG_CONFIG_HOME`, `HOME`, `XDG_STATE_HOME`, `XDG_RUNTIME_DIR`) | `ConfigInputs::locations`, read only by config.cc's location functions (C5); no token accepts the list, and a table's `variables` holds only names of `[A-Za-z_][A-Za-z0-9_]*` that are no location's, so `HOME=` (getenv reads to the first `=`) names no entry | `consteval`, and the lists' rule | shapes 27-29, 33-37; test_state_census |
| the words under a table the program does not name | `as<Other>()` requires `lists<hands_to, Other>`, over `detent_cli::Tables<...>` only | compile | shapes 12, 20 |
| a command's positionals | `Split::positional(Positional<Table>)`; a table without positionals has no `split` | access | shapes 7-9 |
| a forwarded argv | `Forwarded`, read only by `exec`, a function | access | shapes 10, 14 |
| argv[0] | nothing: `Argv` drops it, `Host` has no executable, detent finds its sibling from the platform's record of the image | access | shape 11 |
| a refusal's text | `Refused` (no `std::exception`), its text private, printed only by `start` as `PROGRAM: TEXT` | access | shape 22; the control's refusal passes `catch (const std::exception&)` |
| the logging words | `take_logging` requires `LoggingInputs` in `hands_to` and returns named fields | compile | shapes 24, 25 |
| the environment | `Args<Table>::environment(Variable<Table>)` and, for a removed variable's presence, `given(Removed<Table>)`, through `Environment::read` (config.cc); `getenv` owned by config.cc, the pinned logger's two objects and the dumper | compile, and the import list's owner rule | shapes 19, 32, mutants census_environment_object, imports_getenv_outside_owner, imports_x8_config_from_env |
| the C runtime's argv and environment (`_NSGetArgv`, `_NSGetArgc`, `environ`, `__environ`, `_NSGetEnviron`, `secure_getenv`, `setenv`, `putenv`, `unsetenv`, `clearenv`) | doors with no owner; `program_invocation_name`, `__progname` and `__libc_stack_end` fail as unclassified | import list | mutants imports_nsgetargv, imports_x10_dependency_environ |
| `getauxval`, `__getauxval` (`AT_EXECFN`) | doors, their owners the objects CI's Linux census names | import list | mutant imports_getauxval (relay main.cc) |
| a library call that reads the environment: a shell (`system`), `popen`, a named locale (`setlocale`, `newlocale`, `std::locale(name)`), the time zone (`localtime`, `tzset`) | doors with no owner; `popen` unlisted | import list | mutants imports_x7_launch_shell, imports_x9_setlocale |
| running a program | `execv` (detent_cli's args.cc), `detent_cli::exec` (detent's main.cc); the other `exec*` and `posix_spawn*` with no owner | import list | mutant p6_exec_shell (the relay's object) |
| host state read like an input: the uid, the user database, the cwd, the temporary directory, the terminal, the resolver, TLS default paths, code loaded by name | doors with owners, each owner a row of the door census | import list | mutant imports_getenv_outside_owner (the owner rule) |
| `/proc` (cmdline, environ, auxv, stat, mem, maps; `/proc/<pid>/*`; under an opened `/proc`), `/dev/fd`, `/dev/stdin`, `/dev/tty` as files | `file` lines, owners the sources that spell the path (`/proc`: detent's main.cc, `/proc/self/exe`) | import list rule 3: string literals as written | mutants imports_proc_self_files, imports_proc_pid_environ, imports_proc_self_auxv, imports_proc_unlisted, imports_dev_fd, p3a_proc_tail, p3_proc_directory, p3_proc_path_join, p3_proc_root_join, p3_proc_append; test_release_imports_names |
| stdin | `stdin`, `__stdinp`, `std::cin` doors with no owner | import list | mutant imports_stdin |
| configuration files | `Location` through `ConfigInputs`; the strict loaders refuse a key their schema lacks | the golden, the census of fields | test_release_config_effective |
| a dependency's own reads | the same rules over its objects and sources, at its pin | import list | mutants imports_x10_dependency_environ, logger_constructor |
| a configure result's fields | `fields()` beside each struct, which every TU that defines it compiles | compile, in every flavor | binding_probes.py |
| coverage | the image's census: every entry of every list of its table and of each table its `hands_to` reaches, unfiltered, written through `detail::each`, the enumeration the tokens read; `inputs ROLE` prints the same generator's lines, and inputs.txt names each by a row or excludes it with its reason | the golden, config_dump.py on the image's record | test_release_config_effective; mutant removed_entry |

Named limits, each with its class and why no check of the route can be sound:

| Limit | Class | Why no check is sound |
|---|---|---|
| a specialization of any detent_cli template for the program's own type (`Args<T>`, `start`, the tokens, `lists`, `detail::each`, `census`); an object's bytes by cast or `memcpy` | C1 | the language admits a specialization for a new type, as a friend of whatever befriends the template, and access control does not cover representation. A specialization of `census` or of `each` writes the same false record into the image and the dumper; one of `start` alone is caught, its record differing from the dumper's table or missing |
| a name built from characters, numbers or fragments at run time; `dlsym`; `syscall` and assembly; a sysctl MIB; `read(0, ...)` | C2 | the name exists only in run-time values: no symbol, literal or type carries it |
| another program run to read for the caller (an `exec` by an owner); the program's own output read back | C3 | the reading line reads a pipe or a file like any other data; telling them apart needs flow analysis across processes |
| toolchain objects, the platform's shared libraries (Q1), the entry point and link flags; the build's own flags and definitions (`add_compile_definitions` and `CMAKE_CXX_FLAGS` in the top CMakeLists.txt: a `-D` or `-include` there reaches main's compile as it reaches every other) | C4 | outside the objects and sources the build checks; their symbols are still classified. They are build configuration, one reviewed file, and no image's target property reaches main's compile. The census record depends on the link keeping its section, and fails safe: an image with no record FAILs |
| a door's owner object reading more than its row (a second `getenv` in config.cc, `getauxval`'s other entries in its owner) | C5 | the list's unit is the object; a function-level unit (-ffunction-sections) is a cost choice, not soundness |
| a spelling crafted to defeat the lexical source reader: a literal made by `#` (`STR(/proc/self/auxv)`), a macro's literal joined with the next (`ROOT "oc/self/stat"`), an attribute pasted by `##` (`CAT(constr, uctor)`) | C6 (D272), the import list's `file` and `init` rules only | the reader reads tokens as written, and only the preprocessor knows what a macro makes: a macro can build any spelling from pieces no lexical rule tells from ordinary tokens, so a lexical check of it is a pattern, never a rule. A literal or attribute spelled as written, after any token and at any offset, is read (test_release_imports_names). No other door reads a spelling: a variable's name is checked by the compiler after `#`, `##` and joined literals, main is compiled apart from every image, and the table is read from the built image |

Out of scope, not limits: FreeBSD, which runs no list.

## Args and the environment door

A reader outside a program's table does not compile, and only detent_cli holds argv (operator-input-doors,
the architecture review at Detent:01591c31, sections 3.1-3.3 and 3.6):

1. detent_cli owns the process's one `main` (src/detent_cli/main.cc), compiled once:
   `detent_cli_main` (src/CMakeLists.txt) is an OBJECT library of that file alone, which links
   nothing and takes no image's property, so its text is main.hh and what main.hh includes
   (args.hh, census.hh, host.hh) and no image's source, include path or definition reaches it. It
   makes the move-only `Argv` (main.hh; its one maker in an image is `::main`, and it drops
   argv[0]) and calls `detent_cli::program(Argv)`, which each image defines below its settings
   part as `start<TABLE>(std::move(argv), configure, run, refuse)` (detent-agent's `AgentInputs`,
   detent's `GetInputs`, each daemon's `process::Inputs`). `program` can only hand the Argv on: it
   is opaque to it, and `start` is its one reader. `detent_cli_main(TARGET ROLE)` gives an image
   the object and records `TARGET=ROLE` in `DETENT_CLI_MAINS`, which the census test reads. A
   program's own `main` is a duplicate symbol at link time, and the import list's `defines main`
   names `detent_cli_main:detent_cli/main.cc.o` in every executable of src/. `start` requires a
   table that hands its words to `ConfigInputs` (`ProgramTable`: the location variables print in
   every program's census), leaves that table's census in the image (below), builds
   `Host::live()` and the program's one `Args<Table>` from the Argv, and calls
   `run(configure(host, args))`. The dumper keeps its own `main`, links no main object and names
   each role's table itself; the equality of its `inputs ROLE` with the image's record is what
   ties the two. Tests make their words with `detent_cli_testing` (`testing::args`,
   `testing::argv`, `testing::text`), non-inline in testing.cc, which no image links.
2. `detent_cli::Args<Table>` (src/detent_cli/args.hh) holds the words; no word, index or iterator
   leaves it but through a reader, and its constructor is private to `start`, the readers that
   hand words on (`as`, `split`) and the test library. Every reader takes a token, and each token
   takes only its kind: `Flag<Table>` a mode or value entry of `all`, or of `commands` (the words
   configure reads before `check`: help, version, detent's and detent-agent's commands);
   `Positional<Table>` a positional entry of `positionals`; `Variable<Table>` a variable entry of
   `variables`; `Removed<Table>` a refused entry of `all` or `variables`, which only `given`
   reads, for presence. Each token's constructor from an entry is `consteval` and fails unless
   the entry's address is in its list and its kind is the token's, so an entry in no list, a
   member-template entry, a flag read as a positional, a variable read as a flag, the word after
   a refused flag or a refused variable's value does not compile. Each list holds only its kinds
   (`detail::admits`: `all` mode, value and refused entries; `commands` mode entries;
   `positionals` positional entries; `variables` variable and refused entries named
   `[A-Za-z_][A-Za-z0-9_]*` and no location; `locations` the four location variables; every name
   one graphic ASCII word), a rule every maker of an `Args` requires of its table (`ListedTable`)
   and `Args<Table>` asserts, so a table that breaks it is refused where it is named. The tokens,
   that rule and the census read a table only through `detail::each`, its one enumeration: an
   entry a token takes is a line of the census, which prints each list's (`flag`, `removed-flag`,
   `command`, `positional`, `env`, `removed-env`) and which inputs.txt names by a row or excludes
   with its reason. The entry itself is its table's `consteval` constant, never copied.
3. The tables: detent-authority's and detent-relay's `process::Inputs` (their main.cc), detent-agent's
   `AgentInputs`, detent's `GetInputs` and detent set's `SetInputs` (src/detent_agent/config.hh),
   `detent_cli::ConfigInputs` (`--config`, `--system` and the location variables) and
   `detent_cli::LoggingInputs` (the logging group). A table names the tables its words reach,
   `using hands_to = detent_cli::Tables<...>`, and `as<Other>()` requires
   `lists<hands_to, Other>`, a fold over `Tables<...>` only: each program's table lists
   `ConfigInputs`; the relay's, the authority's and detent-agent's also `LoggingInputs`, and
   detent-agent's `SetInputs` (its set mode).
   `take_logging` requires `LoggingInputs` listed and returns `LoggingWords`'s named fields.
4. The readers keep each program's grammar: `present`, `first_of`, `first`, `required`, `command`
   and `after` (detent's commands, detent-agent's `set` mode), `take_logging`, `check` (each word in
   order against `all`, with the table's value rule and unknown-word prefix), `split` (get's and
   set's positionals, and a word past them refused by name), `environment`, and `forward` (another
   program's argv, a `Forwarded` only `detent_cli::exec` reads: it has no comparison, and
   test_set_sources reads the launch's and set's words from a recorder run as the agent). argv[0] is
   read by nothing: `Host` has no executable, and the sibling agent is found from the own executable
   (`_NSGetExecutablePath`, `/proc/self/exe`).
5. A refusal of the words (`check`, `check_positionals`, `unknown_command`) throws
   `detent_cli::Refused`, which derives from no `std::exception` and keeps its text private: `start`
   prints it as `Table::kProgram: TEXT` and returns `Table::kRefusedStatus` (EX_USAGE for the relay
   and the authority, 1 for detent-agent, detent and detent set), the texts, order and statuses of
   release 1. A removed option (`detent_cli::RemovedOption`, the authority's `--workers` and
   `DETENT_AUTHORITY_WORKERS`) is a `Kind::refused` entry of `all` and of `variables`: configure
   reads whether each is given (`given(Removed<Table>)`: the word among the words, the variable
   set and not empty) and `reject_removed` refuses it. No reader answers a refused entry's word or
   value, and `check` refuses its word.
6. The environment door is `Args<Table>::environment(Variable<Table>)`: its one reader is
   `detent_cli::Environment::read`, private, defined in config.cc (getenv's one owner among the
   shipped images' own objects), friend of `Args`. Unset and empty both answer none. Each table lists
   its `variables` (the authority's three and its removed one, detent-agent's and detent's runtime,
   managed, generation and reader variables, set's `DETENT_PRODUCER_CONFIG`). `XDG_CONFIG_HOME`,
   `HOME`, `XDG_STATE_HOME` and `XDG_RUNTIME_DIR` are `ConfigInputs::locations`, a list no token
   accepts: only config.cc's location functions read them, through a file-static reader in the same
   object (C5). `Variable`'s `consteval` constructor and the lists' rule admit in `variables` only
   a name of `[A-Za-z_][A-Za-z0-9_]*` that is none of those (`kLocationVariables`, args.hh): the
   name getenv reads is exactly the entry's on every libc (no `=`, which macOS's getenv reads up
   to, no NUL, no empty name), and the compiler checks it after `#`, `##` and joined literals
   (args_probe shapes 27-29, 33-37, 39, 40). configure stores each variable's
   value in its result (detent-agent's and detent's `Settings::variables`, the authority's
   `Request::variables`), so `run` receives values, not the door; setenv, putenv, unsetenv and
   clearenv are doors with no owner, so the environment does not change within the process. The
   pinned logger's reads are its own (listed at their pin), and the test hooks
   (DETENT_AUTHORITY_*_AT, DETENT_SET_*, DETENT_AGENT_HOLD_*) are compiled only into the twins.
7. `run` receives only configure's result: a `detent_cli::Answer` (help, version, usage) or the
   program's settings. The relay's are `process::Settings`; the authority's `process::Configured`
   (the host, the `Request`: the checked words, location, modes, logging words, each value flag's
   word and each variable's value; and the settings they give), and after founding `run` calls
   `process::settings(host, request)`, which reads the main file the lookup finds then and merges
   the same words over it. detent-agent's and detent's are one struct per mode, each with the host:
   `ExecSet` and `Get` (`Settings<GetInputs>`, the launch's words); `Produce` (`SetSettings`),
   `Status` and `Daemon` (`Settings<AgentInputs>`). A `Settings` holds each value flag's first word
   and each variable's value, so `setting`, `publisher`, `mapping_bytes`, `prepared_reader` and
   `managed_run` read the struct, and run calls each where it did before. `refuse` maps what else
   either throws to the exit status.
8. Each result struct, and each struct inside one, has `fields()` beside it, in the header or file
   that defines it: an inline function that binds the struct whole and returns its members as a
   tuple of references. Every TU that defines the struct compiles it (a struct template's through
   `settings_fields`), so a member no binding names does not compile in any flavor that compiles the
   member, and the dumper prints through it (a bound field may still print no line: get's modes,
   `Forwarded`, the host). No result struct has a member under a flavor's condition:
   `Settings<Table>::logging` is in detent's flavor too, which never reads it. binding_probes.py
   adds a member to each struct with a `fields()`, plain and under each flavor's condition
   (DETENT_READER, DETENT_WITH_PRODUCER, DETENT_WITH_MANAGED_AGENT, !DETENT_PROCESS_SETTINGS_ONLY),
   and compiles a TU of a flavor that compiles it: each must fail on the struct's binding.

The test-only input observer reports only a strict loader's key lists (the configuration-key
channel's holder). The other channels have their own: the logging spellings are `LoggingInputs`,
which `take_logging` matches and `inputs ROLE` lists; the pinned logger's variables are its sources'
getenv calls, which config_dump.py's coverage reads; each location and the configuration path the
lookup searched (`ConfigFile::searched`, each program's `config_path`) are dump lines, and the
location variables are rows (inputs.txt names those a program's lookup never reads).

## The census an image carries

The table an image starts is read from the image, not from a list beside it (the architecture
review at Detent:13fa4056, section 3.2):

1. `census<Table>()` (src/detent_cli/census.hh, `consteval`) writes the record of a table: the
   frame `DETENT-CENSUS 1`, `table PROGRAM`, one `KIND NAME` line for every entry of every list
   of the table and of each table its `hands_to` reaches, and `end`. It filters nothing and reads
   the table through `detail::each`. `LoggingInputs`' lines are its spellings as `take_logging`
   matches them (`-v` to `-vvv`, each value flag alone and with `=`).
2. `start<Table>` holds that record in the image's `__TEXT,__detent_census` (Mach-O) or
   `.detent_census` (ELF) section and references it from its code, so the record is of whatever
   table the image's own compile instantiates `start` with, under the image's own definitions,
   and a link that drops unreferenced sections (`-dead_strip`, `--gc-sections`) or a strip keeps
   it. An image that starts two tables carries two records. The record's attribute takes the
   section's name as a literal on Clang, which accepts nothing else, and on GCC as a constant
   that depends on `Table`: GCC before 14 drops the section of an object a template makes unless
   the attribute is dependent (GCC PR 70435 and PR 88061).
3. tests/release/compat/census_read.py reads the section of a built file (Mach-O and ELF, no
   tool but the standard library): the records' programs and the union of their lines. A file with
   no section, no record or a malformed one is an error, never an empty census.
4. test_release_config_effective passes every `DETENT_CLI_MAINS` image (the four programs and
   the tests' twins, each with its role) as `--image ROLE=IMAGE`, and config_dump.py holds each
   image's lines equal to the dumper's `inputs ROLE`, line by line in both directions, and set's
   lines within the agent image's, before it reads coverage from them. get's `env PATH` is the
   exec door's line, no table entry, added after the equality. A census that differs or is
   missing fails and ends the run before coverage.
5. packaging/rpm/build.sh extracts the RPMs it built and runs `config_dump.py census` on the four
   packaged binaries against inputs.txt: every line of a shipped binary's record has a row or an
   exclusion, with the package's own compiler and flags and no dumper.

A forged record in the section can only add lines, each of which needs a row. Main's object
carries no record.

## Import list

The linker and the sources hold the environment and the platform's other doors (operator-input-doors,
the architecture review at Detent:01591c31, sections 3.1, 3.4 and 3.5): an object that reads a door
imports its symbol, however the read is spelled, and a file or an initializer is spelled in a source.
test_release_imports checks each shipped image (detent, detent-agent, detent-authority, detent-relay:
every executable of src/, whichever object gives it its main) and release_config_dump against
tests/release/imports/imports.txt. A `defines NAME OWNER...` line names the only objects that may
define a symbol: `main` is detent_cli_main's object and the dumper's.

1. Every symbol the image leaves undefined (`nm -u`; ELF: its dynamic symbols) has a line: `c NAME`
   or `c++ NAME`, a symbol that is no door, or `door NAME OWNER...`. An unlisted one fails, so a
   new door is refused by default: the list is the complement of the doors, not a list of them.
2. Every object in the image (the linker map of the image's own link command, run again by
   imports.py) that references a door's symbol is one of its owners. A door with no owner may be
   referenced by none. A door may be a function the build defines (`detent_cli::exec`): the rule
   reads each object's references, not the image's imports.
3. Files: a `file PATH OWNER...` line's path, or a path under it, is spelled in a string literal of
   no source but its owners'. The sources of an object are the files Ninja's deps log records for
   it (its translation unit and every header the compiler read; an archive member's through the
   archive's inputs), own and pinned; the toolchain's and the platform's headers are C4. imports.py's
   `lex` reads them as C++ tokens: comments, character literals and `#include` header names are
   skipped, escapes and raw strings read as the compiler reads them, and adjacent literals joined.
   A literal spells `/proc` when it holds `proc` after no identifier character and before a `/` or
   its end (`"/proc/self/environ"`, `path("/") / "proc"`, `"--proc/self/environ" + 2`,
   `"/pr" "oc"`), and likewise `dev/fd`, `dev/stdin` and `dev/tty`. Owners are source files:
   `file /proc src/detent_agent/main.cc` (`/proc/self/exe`).
4. Initializers: no source spells a constructor attribute (any `constructor` or `__constructor__`
   token: `__attribute__((constructor))`, `[[gnu::constructor]]`, a macro's argument or definition)
   or an init section's name in a literal (`.init_array`, `.ctors`, `.preinit_array`, `.init`,
   `__mod_init_func`), but an `init NAME OWNER...` line's owners. glibc and dyld pass argc, argv and
   envp to such initializers; a C++ dynamic initializer takes no parameters. The rule reads sources,
   not the objects' init entries: GCC aggregates a TU's initializers and constructors into one
   entry, so an entry does not name its initializer.

Names. A C symbol is its name without the Mach-O underscore or the ELF version. A C++ symbol is
demangled, without inline namespaces (`__1`, `__cxx11`, `__fs`), ABI tags, template arguments,
parameters and return type, so libc++ and libstdc++ share most lines; a constructor keeps its
parameters, so `std::locale::locale(char const*)` (a named locale, which reads the environment)
is not the default one. An object is `TARGET:OBJECT` (a target's own object), `LIBRARY:MEMBER` (an
archive member), `DEP@PIN/LIBRARY:MEMBER` for a pinned dependency, with the first 12 digits of its
revision in cmake/dependencies.json, and `toolchain:FILE` outside the build. A source is its path in
the checkout, `DEP@PIN/PATH` in a pinned dependency's sources, `build:PATH` for a generated one. A
shared library the image loads is no object of it: its reads are the platform's (Q1). A pin bump
changes the dependency's names, so its lines are read again with it. An operator's name keeps its
symbol (`std::locale::operator=`).

The test needs Ninja's link commands and deps log and runs where no sanitizer instruments the image
(the sanitizer's runtime is no shipped image's). `imports.py census` prints the lines a list lacks
and, per symbol, the objects that reference it: a new platform's or toolchain's symbols are added
from it. test_release_imports_names tests the reader by value: P3's fourteen ordinary spellings of a
`/proc` path (each spelled but characters one at a time, C2), the literal forms, the words that are
not the path, and each initializer spelling.

| Shape | What the list refuses | Mutant (test_release_imports) |
|---|---|---|
| X7 a launch through the shell | `system` is a door with no owner; `popen` is unlisted | imports_x7_launch_shell |
| X8 a library reading the environment for the caller | `getenv` referenced by an object outside its owners | imports_x8_config_from_env |
| X9 the locale from the environment | `setlocale` is a door with no owner | imports_x9_setlocale |
| X10 a dependency's `environ` scan | `environ` is a door with no owner, in a pinned dependency's object | imports_x10_dependency_environ |
| a `getenv` outside its owners | the reference's object | imports_getenv_outside_owner |
| argv outside main's parameters, `_NSGetArgv` | `_NSGetArgv` is a door with no owner | imports_nsgetargv |
| argv and envp to a constructor, in the relay and in the pinned logger | rule 4: `constructor` in src/detent_relay/main.cc, in the logger's logger.cc | p1b_constructor, logger_constructor |
| another program run from the relay (`detent_cli::exec` of a shell) | `detent_cli::exec` referenced by the relay's object | p6_exec_shell |
| the auxiliary vector through `getauxval` | `getauxval` is a door, the relay's object no owner | imports_getauxval (Linux, CI's) |
| stdin | `stdin` (`__stdinp`) is a door with no owner | imports_stdin |
| argv and the environment read as files, `/proc/self/cmdline` and `/proc/self/environ` by fopen | `file /proc` in src/detent_relay/main.cc | imports_proc_self_files |
| the environment under a computed name, `/proc/%d/environ` | `file /proc` in src/detent_relay/main.cc | imports_proc_pid_environ |
| the auxiliary vector (AT_EXECFN) as a file, in an archive member | `file /proc` in src/detent_cli/config.cc | imports_proc_self_auxv |
| `openat` of `environ` under an opened `/proc/self`; `/proc/self/stat` | `file /proc` in src/detent_relay/main.cc | imports_proc_unlisted |
| the environment through `/dev/fd/..` | `file /dev/fd` in src/detent_relay/main.cc | imports_dev_fd |
| P3's spellings GCC writes into immediates: `"--proc/self/environ" + 2`, `char directory[] = "/proc"` then `openat`, `path("/proc") / "self" / "environ"`, `path("/") / "proc"`, `"/proc"` then `+= "/self/environ"` | `file /proc` in src/detent_relay/main.cc | p3a_proc_tail, p3_proc_directory, p3_proc_path_join, p3_proc_root_join, p3_proc_append |

The named limits of the doors table are this list's stated misses: a second use inside an owner
object (C5), a name built at run time, `dlsym`, `syscall` and `read(0, ...)` (C2), another program's
reads (C3), a read inside a shared library the image loads (Q1) and the toolchain's objects (C4).

## Fixes and what each ends

| Fix | Ends | Proof (job) |
|---|---|---|
| D4 host seam | correctness r2 F1 (golden by host account), F2 (host system file), F7 (UID collisions); design r3 N2 | the golden passes with and without the system account (r2's account_probe.sh); `nm -u` lists no `getpw*` (test_release_dumper_hermetic); rows agent/ and get/--publisher-user-name (60125); mutant system_publisher |
| authority/ and relay/--system-location rows, a user and a system file under the root | correctness r2 F3 | mutants authority_system_location, relay_system_location |
| D5 the launch recorded from the shipped detent (launch.sh), the dumper's launch removed | correctness r2 F4; design r3 F3, N1; design r4 F1 (start checked only in four rows, with two variables kept), F2 (whether get starts is held by nothing) | test_release_operator; mutants get_launch_no_path, launch_drops_generation_dir, launch_sibling_ignored, start_scrubs_environment, launch_reader_validation_dropped, start_unsets_locations, start_unsets_managed_config, start_drops_generation_dir, get_never_starts, get_starts_under_system, get_starts_without_managed, get_starts_with_value, get_starts_on_missing; dumper_starts (test_release_dumper_hermetic) |
| D3's `managed_run`: the managed loader through `run_agent`'s call | design r4 F3, r3 N11 (`--system` never reached the dumped loader) | rows managed/--system (the artifact default under `--system`) and managed/--initialize-managed (`open_mode`); mutants managed_system_default, managed_run_ignores_system, managed_run_ignores_initialize, managed_run_other_directory, managed_settings_drops_timeout; differential.sh at the head |
| The agent role reads `managed_run(p, args).settings` (its own `managed_settings` call gone); `process.max_clients_explicit` for the authority and relay; the loaders' copies `view_limits.records`, `.namespaces`, `.strings`, `.overrides` and `configuration` as lines; the census of fields | design r5 F1 (detach and the timeout read beside `managed_run`), F2 (`max_clients_explicit` printed nowhere); architecture r3's five copies | rows agent/--daemonize (`process.detach`), authority/ and relay/--max-clients:minimal, the four managed/key:image_limits rows and authority/key:group keyed on the copies; mutants managed_run_default_settings, managed_settings_ignores_daemonize, authority_max_clients_implicit, relay_max_clients_implicit, managed_view_records_copy, managed_view_namespaces_copy, managed_view_strings_copy, managed_view_overrides_copy, authority_configuration_group_copy |
| `scratch_root` (tests/release/services/scratch.sh): every harness root by its physical path, the twelve `mktemp` sites of tests/release | correctness r3 F1 (a symlinked start directory changed the golden) | test_release_config_selftest runs the golden check and the launch cases from a symlinked start directory; mutant scratch_root_logical |
| D7 carry on equal minimal/ leaf paths | correctness r2 F5 | config_selftest.sh case `minimal_key_added`; carry_default.sh (cross_version.sh's effective()): a 1.1 corpus adding `mirror.interval_ms` to minimal/ is refused, and a 1.2 whose default became 500 ms shows as `minimal/detent-relay.json: mirror.interval_ms: 250 became 500` with or without that key |
| D6 `temp_directory()` reverted | correctness r2 F6; design N7 | behavior.sh: main's dumper and detent-agent, built from main's tree, print the head's runtime and generation directories and `--status` answers over 25 environments (TMPDIR, TMP, TEMP, TEMPDIR each chosen by value), and main's logging.cc the head's levels over 48 argument vectors |
| Door census at the head | the table names every door open today | imports.sh 261221-214725-258809 and doors.sh 261221-214731-55da8c at 11a4b0a2: own reads getenv 10 (main's six in config.cc, D6's TMP-family loop gone), execvp 1, geteuid 6, getpwnam_r 1, each with a row above; doors.sh's B-own-env expectation is the architect's eleven, which counted that loop |
| A8 family mutants `--for A8` | A8 had no cited job | the nine family mutants as `--fails-without` |
| Every target compiling a program's `main.cc` links `detent_cli_host` (detent-agent, detent-reader, detent-relay, detent-authority, detent-authority-stop-hooked); release_config_dump does not | `Host::live` undefined at the stop-hooked twin's link | the suite builds and runs test_authority_daemon_stop; test_release_dumper_hermetic |
| The dumper refuses to run without `RELEASE_DUMP_ROOT` | a dump that would read the host's own system files at `/` | test_release_dumper_hermetic's four role cases; mutant dump_root_default |
| The corpus's `@UID@` renders as 60123, the dumper host's UID | a golden that changes with the recording account | the golden with and without the publisher account; mutant corpus_uid_host |
| get/--reader-validation is a KEYS `-` row: accepted, changing nothing of get's own; its forwarding is launch.sh's sibling-every-flag | a row keyed by a value get no longer prints (the flag is the agent's, forwarded) | mutants get_validation_refused (the row does not load), launch_reader_validation_dropped (the record) |
| Round 3 (the architecture review at Detent:01591c31): detent_cli's one `main` and `Argv`; `Flag`, `Positional`, `Variable` tokens and `lists`; `Args::environment` and `Refused`; `LoggingInputs`; `fields()` beside each struct; the import list's source reader and rule 4; doors `detent_cli::exec`, `getauxval`, `stdin` | design r2 D5-D12, row 310, A1; D8 is a C3 limit | args_probes.sh on Clang and GCC 16 (26 shapes and the duplicate `main`); binding_probes.py (74 probes in five flavors); test_release_imports_names; mutants p1b_constructor, logger_constructor, p6_exec_shell, imports_stdin, imports_getauxval (Linux), p3a_proc_tail, p3_proc_directory, p3_proc_path_join, p3_proc_root_join, p3_proc_append, and round 2's import mutants at the round's code |
| Round 5 (D281, the architecture review at Detent:13fa4056), three changes: (1) each image carries the census of the table it starts, read from the built image and held equal to the dumper's table; (2) main is compiled once, an OBJECT library that calls the image's `program(Argv)`; (3) each token takes only its kind and each list holds only its kinds, all through one enumeration, `detail::each` | by construction, the classes of design r4 D23-D27: D14's (D23: an entry a reader takes is a census line, since tokens and census share the enumeration and the census filters nothing), D18's (D24: a variable's name is a whitelist the compiler checks), D16's (D25: no image's text or definition reaches main's compile) and D15's (D26, D27: the table checked is the one in the image, made by the image's own compile, with no role-to-table list). The named limits stay C1-C6, none added | args_probes.sh on Clang and GCC 16 (shapes 31-42, main's sources, the macro image, the record through `-O2`, dropped sections and strip); test_release_config_effective on seven images; mutants commands_added, image_table_spy, image_only_entry, dumper_table_other, record_dropped, removed_entry, main_per_image, main_includes_image, defines_main; rpm.yml's census of the packaged binaries |

Superseded by the architecture reviews: design r3 F1 and F2 (rules over text), the structural test,
the registry (D1, D2, D8) and its S mutants; the dump's launch rows, their `argv0:` and `exec:` tokens
and the shell stand-in (D244). Design r3 N7 and N9 fall with the rules; r3 N11 is D3's `managed_run`.

## Derived values the dump adds

Beside round 1's lines: `process.config_path` (every role, each program's `config_path`),
`process.system_publisher` (`kSystemAccount` when a `--system` read names no publisher user: the
dumper's own reading of `publisher_uid`'s condition), `process.publisher_uid` as the UID the
seam resolved (60123, 60124, 60125, or the numeric value given), the managed role's `directory`
and `open_mode`, the loader's own fields, and its `view_limits.*` copies; the agent role's
`process.detach` and `process.shutdown_timeout_ms` from `managed_run`, or `process.managed_run` with
`main`'s refusal; the authority's and relay's `process.max_clients_explicit`; the authority's
`configuration`, the consensus configuration's copy of the group.

Row tokens (release 1's grammar, frozen with the table, design N6): `place:SET/FILE:DIR` (DIR under
`@ROOT@/system` for a system file).

## Lifecycle of an input

| State, event | Edit | Checks that watch it | What the dump answers |
|---|---|---|---|
| absent; an input added (release N) | reader, a row, `--record` | coverage demands the row (from `inputs ROLE` and the parsers' reports); the row must change its KEYS | the row's KEYS lines |
| listed in N; N+1 drops its reader | code | the row's dump returns to base (E at N+1, D9's PREV check) | `KEY: VALUE became BASE` |
| listed; N+1 renames it | new reader beside the old | carry needs the old row; the old row keeps changing the dump (D9) | both rows' lines |
| listed; removed (a major release only, D210) | refusal | cli_flags_removed and operator's refusal cases, carried by D9 | the refusal text |
| any; a default moves | code | the minimal/ dump line; D7 keeps minimal/ keys equal, so the default stays visible | `minimal/F: KEY: OLD became NEW` |
| any; a derived value (location, logger, a loader argument) changes | code | its `process.*` or loader line (E, D9) | the line |
| any; the launch changes (whether, program, arguments, environment) | code | launch.sh's record against PREV's golden (operator.sh, D9) | the case's lines |
| a release is tagged | goldens and corpus at the tag; the door census at the tag (rc5-release-candidate) | D9 runs PREV's config_dump.sh on PREV's corpus against HEAD's dumper, and carry(PREV, HEAD) | PREV's lines |

The chain is transitive: each release's D9 checks its predecessor, so release 1's rows hold for the
life of release 1. A reader added without a row is caught by the census at the next tag, and by
construction once operator-input-doors lands.

## Checks for the criteria

- A4: the suite at the round's commit (test_release_config_effective, _config_selftest,
  _config_strict, _operator, _cli_flags and the rest), the golden with and without the system
  account (account_probe.sh), carry_default.sh, the door census, and differential.sh.
- A8: the nine family mutants and the fixes' mutants as `--fails-without` jobs, each killed on a
  value or coverage line, never a setup line.

## Open questions

- Q1 Platform libraries' own inputs: outside, by the criterion of whose contract the variable is
  (architecture review section 3), one PLAN row; the owner's call.
- Q2 The empty TMP-family value: refused by the library. No row (a later release may accept it,
  which honors more), with the value domains.
