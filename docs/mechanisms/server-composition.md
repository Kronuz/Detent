> Status: DRAFT (2026-12-01), detent-authority, detent-relay and detent-agent adopted at the quest
> branch head, with the deviations listed below. Follows cpp-libraries `docs/server-composition.md` at
> cpp-libraries:0579a1a and task:f937bc2 (`lifecycle.hh`, `process.hh`).

# How Detent's mains follow the server composition

The note fixes eight steps for every Kronuz daemon. This page states, per Detent daemon, what its
`main` does at each step, and each place it differs with the reason (Detent D82: a difference in
a value is not a deviation, a different code path is).

## detent-authority (`src/detent_authority/main.cc`)

| Step | What `main` does |
| :---- | :---- |
| Options | `load_config(args, "detent-authority.json", ..., role_fields)` reads the process settings from the one file (`--config`, else the platform directory); `load_service_options` reads the same file for the role's (`cluster`, `directory`, `voters`, TLS, limits), skipping the process fields, and the credentials from the private file `secrets` names ([File Permissions](../../site/src/content/docs/reference/configuration.md#file-permissions); a missing file or a credential in the main file is refused). `--authority` is gone. Environment overrides; flags override both. One name per limit, flag and key alike: `--max-clients` (1024), `--max-in-flight` (1024, per reactor), `--idle-timeout-ms` (75000), `--shutdown-timeout-ms` (35000), `--upstream-ca` (the CA `--status` verifies against, else the publisher's). A bad value exits `EX_USAGE`. |
| Process | `run_daemon` and `ProcessLock` from task's `process.hh`, re-exported by `src/detent_cli/daemon.hh`. The lock is taken inside `run`, after the fork. |
| Signals | `task::stop_signals`, the first object after the fork, before the pidfile. The first SIGINT or SIGTERM stops, the second hurries, the third flushes and dies. Under `--daemonize` a `pthread_atfork` child handler, armed only for `run_daemon`'s fork, starts the child with SIGINT and SIGTERM blocked; `main` unblocks them once `stop_signals` holds them, so a stop before the handlers stays pending and is taken by them. The parent's mask is unchanged. |
| Limits and descriptors | `http::Limits` carries `max_clients`, `max_in_flight`, the idle and request timeouts and the 5 s grace. Before the fork, `detent_cli::fit_clients` calls `reactor::raise_open_files(max_clients + reserve)`, the reserve sized from the daemon's own descriptors (see Descriptor budget): an explicit `--max-clients` (flag or file) the limit cannot hold exits `EX_CONFIG`, and the default (1024) shrinks to fit with a warning (on stderr under `--daemonize`, and in the log), or exits `EX_CONFIG` when not one connection fits. |
| TLS | `reactor::tls::configure` for the publisher and the peers, after the one private-file reader checks each key (see Private files and the `server_context` deviation). |
| Loop and components | An `asio_scheduler` on the main thread runs the lifecycle. Components in order: `AuthorityComponent` (stop: `begin_shutdown`; drain: `Service::drain`), `HttpComponent` (start: bind and log the listening line; drain: http's stop), `LeaderComponent` (start: a lone quorum waits for its own leader). |
| `lifecycle` | `task::lifecycle(loop, signals, {shutdown_timeout, min(5 s, bound)}, ready, ...)`. `ready` is `run_daemon`'s callback: it reports readiness to a waiting parent. A stop before ready under `--daemonize` reports "stopped before startup completed"; a runtime failure before a leader reaches the parent with its cause. After the loop returns, `main` drains the authority (idempotent: the runtime runs from `Service`'s construction, so a stop before the lifecycle starts a component still finds its storage I/O in flight), then closes and destroys every scheduler's roots with every `io_context` alive (D15). A stop that leaves unfinished work exits `EX_TEMPFAIL`. |
| Housekeeping | None in `main`. |

### Where a `--daemonize` startup ends

The child's steps, in order: fork (`setsid`, the log), handlers (`stop_signals`), pidfile (`ProcessLock`),
service (`Service` and `HttpAsioService` constructed), authority (the first component), listening (http
bound), leader (a lone voter's wait for its own leader), ready (`ready()` writes "R"). The parent prints
"R" as status 0, "E<what>" as status 1 with `<what>`, and EOF as status 1, "daemon exited without
reporting readiness". "Stop" below is status 1, "stopped before startup completed".

| Row | Event | Parent and daemon | Pinned by |
| :---- | :---- | :---- | :---- |
| T1 | SIGINT or SIGTERM between the fork and the handlers | stop: the block keeps it pending until the handlers | `test_daemon_stop.sh` fork rows (SIGTERM and SIGINT) |
| T2 | SIGTERM between the pidfile and the handlers | none: the handlers come first | the handlers and pidfile rows |
| T3 | SIGTERM between the handlers and the first component | stop: the teardown drains the runtime before it stops its owner | the pidfile and service rows |
| T4 | SIGTERM with the authority started, http not | stop | the authority row |
| T5 | SIGTERM between listening and the leader wait | stop | the listening row |
| T6 | SIGTERM in the leader wait | stop | the leader row |
| T7 | a runtime failure in the leader wait | 1, "authority stopped before a leader was elected: <reason>" | `test_authority_leader_wait` |
| T8 | the worker fences on restart (its election's append refused past RLIMIT_FSIZE) | 1, "authority stopped before a leader was elected: authority worker fenced: storage fenced outside worker", or, when replay's check sees the fence first, "authority recovery application fenced: storage fenced outside worker" | `test_daemon_stop.sh` restart half |
| T9 | SIGTERM after the lifecycle's ready check | 0, then a clean stop | the ready row |
| T10 | a startup failure before the lifecycle (configuration, storage, recovery) | 1, the cause | the startup tests |
| T11 | SIGKILL, or a third stop signal after the handlers | EOF: `run_daemon` drops the child's wait status | none (task's) |
| T12 | a second stop signal | as one stop before ready; at ready, 0, then a clean stop; before the handlers several signals are one pending stop | none |
| T13 | SIGHUP, or another signal with no handler (SIGQUIT, SIGUSR1, SIGUSR2, SIGALRM) | EOF at every phase; after ready the daemon dies without its teardown | none |
| T14 | SIGPIPE | EOF at fork, handlers and pidfile (the default action); from service on it is ignored | none |
| T15 | http cannot bind (port in use) | 1, "bind: Address already in use"; the log shows the teardown | none |
| T16 | the pidfile is held by a running daemon | 0, nothing on the terminal; "already running" goes to the log; the first daemon keeps serving | none |
| T17 | the parent is killed during startup | the parent exits 143; the daemon reaches ready, logs "report daemon readiness: Broken pipe", tears down and exits | none |
| T18 | startup takes over 30 s | 1, "daemon startup timed out"; the child gets SIGTERM, then SIGKILL 1 s later | task's `process_test` |
| T19 | a stop during `Service`'s constructor (journal open or recovery) | taken once the constructor returns, then T3; past 30 s, T18 | none |

`detent-authority-stop-hooked`, a test-only twin of `main.cc` built with `DETENT_AUTHORITY_STOP_HOOK`
and never installed, sends itself the signal at the phase `DETENT_AUTHORITY_STOP_AT` names (SIGTERM, or
SIGINT with `DETENT_AUTHORITY_STOP_SIGNAL=INT`) and, once its handlers exist, waits until the stop is
requested, so each row is exact.

### Deviations that remain

| Deviation | Reason | Ends with |
| :---- | :---- | :---- |
| The authority's owner loop keeps its own thread; `main`'s loop only runs the lifecycle | `OwnerLoop` (`include/detent/owner_loop.hh`) has no `run()`; the note's Settled 4 adds one | the owner-loop quest |
| `LeaderComponent` waits on a 5 ms `sleep_for` | `Service` has no wake when it learns a leader (`service.cc` is loop-idle-waits' file) | loop-idle-waits: `Service::leader_known` event |
| `reactor::tls::configure`, not `server_context` (authority and relay) | each key passes the one private-file reader first (D175), so the key rule is the note's; `server_context` also refuses an expired certificate and sets `strict` | adopting `server_context` |
| The main file is bounded at 64 KiB by `load_config`, before `load_service_options` (1 MiB) | `load_config` reads the process settings first and has one bound | one bound for both readers |
| `--upstream-ca` only feeds `--status` | the authority dials no one over client TLS (voters use `peer_tls`) | not a deviation (note, C9) |
| `AuthorityComponent::drain` blocks the control loop | `Service::drain` is synchronous; the stop bound is enforced by http's grace and the owner waits' truthful end at `begin_shutdown` | loop-idle-waits, or an async drain |

## detent-relay (`src/detent_relay/main.cc`, `host.cc`, `configuration.cc`)

| Step | What `main` does |
| :---- | :---- |
| Options | `load_config(args, "detent-relay.json", ..., role_fields)` reads the process settings (`log_level`, `verbosity`, `color`, `runtime_dir`, `max_clients`, `max_in_flight`, `idle_timeout_ms`, `shutdown_timeout_ms`) from the one file that also holds the role settings; `load_host_options` reads the role's and skips the process ones. Flags override the file. The limits have the authority's names and defaults, except `max_clients` and `max_in_flight` default to the role file's admission bound (1024). A bad value exits `EX_USAGE`. `secrets` names the one private file ([File Permissions](../../site/src/content/docs/reference/configuration.md#file-permissions)) that holds `upstream_token` and the downstream `credentials`. |
| Process | `run_daemon` and `ProcessLock` from `daemon.hh`; the lock is taken inside `run`, after the fork. |
| Signals | `task::stop_signals`, the first object after the fork (the same one-two-three stop, hurry, flush). |
| Limits and descriptors | `http::Limits` as the authority's; the same `fit_clients` budget runs in `main` before the fork with the relay's 2 reactors and no peers, the default being the role file's 1024. |
| TLS | `http::tls_connection_factory` from the role file's certificate, after the one private-file reader checks `private_key` (see Private files and the `server_context` deviation). |
| Loop and components | The control loop (`asio_scheduler`) runs the lifecycle on the main thread; the relay's owner loop keeps its own thread. Components in order: `StateComponent` (stop: `shutdown` on the owner thread, which closes the runtime and the mirror; drain: the owner's turn found every request drained), `ListenerComponent` (start: bind; drain: http's stop, then tells the owner the listener is done), `ReadyComponent` (start: waits for the owner's turn to announce the mirror ready, or for the stop). |
| `lifecycle` | As the authority's. A mirror failure or a turn that throws goes to `signals.fail`, which stops with that cause. A stop before ready under `--daemonize` reports "stopped before startup completed". An owner that does not drain by the bound's abandon is reported unfinished: exit `EX_TEMPFAIL`. |
| Housekeeping | The owner's turn (requests, health, mirror readiness) keeps its own timer and wake. |

## detent-agent (`src/detent_agent/main.cc`, `managed_host.cc`, `config.cc`)

| Step | What `main` does |
| :---- | :---- |
| Options | `load_config(args, "detent-agent.json")` as before, now with `shutdown_timeout_ms` (`--shutdown-timeout-ms`, default 35000). `managed_path` names the private secrets file (`managed.json`) that `load_managed_options` already reads under the private-file rule. |
| Process | `run_daemon` and `ProcessLock`; the lock is taken inside `run`. |
| Signals | `task::stop_signals`, the first object after the fork. |
| Limits and descriptors | None: the agent serves no listener. |
| TLS | The managed source's, from the secrets file. |
| Loop and components | The agent's single `asio_scheduler` loop runs the lifecycle. Components: `CoordinatorComponent` (start: spawns the coordinator's `run` and the readiness monitor; stop: `coordinator->close()`; drain: the coordinator's drain, or the bound's abandon), `ReadyComponent` (start: waits for the monitor to announce readiness, or for the stop). |
| `lifecycle` | As the authority's. A coordinator that fails goes to `signals.fail`. |
| Housekeeping | `monitor`'s 20 ms status loop (logging and the readiness check). |

### Deviations that remain

| Deviation | Reason | Ends with |
| :---- | :---- | :---- |
| The relay's `ListenerComponent::drain` blocks the control loop (http's `stop` is synchronous) | as the authority's | an async http stop |
| The relay and the authority keep their owner loop on its own thread | `OwnerLoop` has no `run()` (the note's Settled 4; `include/detent/owner_loop.hh`, held by multi-voter-idle-wake) | the owner-loop change |
| The agent's `monitor` polls the coordinator every 20 ms | `Coordinator` has no status wake (loop-idle-waits) | a coordinator status event |
| The relay has no `--upstream-ca` | the relay's upstream CA is the role file's `mirror.ca` | |
| The agent's role settings (namespaces, upstreams) stay in `managed.json`, the secrets file; `detent-agent.json` holds only process settings | the agent's role file already is its private configuration (`load_managed_options`) | the owner's ruling on D125's split for the agent |
| Process settings have no environment overrides | the relay and agent had none | |
| `max_clients` for the relay is set by flag, file, or the role file's default | one name; the role file's range 1 to 65,536 applies | |

## Descriptor budget

A listening daemon holds one descriptor per connection beside what it opens itself. Measured on macOS
at idle after 200 transactions (lsof, job 261201-064901-4740c4), a single-voter authority holds 25,
34, 70 and 214 descriptors at `--reactors` 1, 4, 16 and 64, so 22 plus 3 a reactor:

| What (lsof type) | Count | Each |
| :---- | :---- | :---- |
| Standard streams (CHR, REG) | 3 | stdin, stdout and stderr |
| pid file (REG) | 1 | `ProcessLock` |
| Store (DIR 3, REG 2) | 5 | the directory (twice), the history directory, `owner.lock`, the journal |
| Listener (IPv4) | 1 | one shared acceptor (no `SO_REUSEPORT`) |
| Loops besides the reactors (KQUEUE 6, PIPE 6) | 12 | the control loop, the owner loop and the service's other loops |
| Each reactor (KQUEUE 1, PIPE 2) | 3 | asio's kqueue and wake pipe; on Linux epoll, eventfd and timerfd |
| Each peer voter (IPv4) | 2 | one link in, one out |
| Fixed voters: the peer listener (+1), the history directory twice (+1), one loop fewer (-3) | -1 | |

Fixed voters fit the same terms: 3 voters hold 27, 37 and 72 at 1, 4 and 16 reactors, and 5 and 7
voters hold 40 and 45 at 4 reactors. The relay (2 reactors) holds 22 ready and after load: 16 fixed,
its upstream link among them.

`detent_cli::descriptor_reserve(reactors, peers)` is 32 + 4 x reactors + 4 x peers: 10 over the fixed
count for transient files (journal rotation, checkpoints, history fetches), and one over each reactor's
and two over each peer's count. The authority passes its `--reactors` and the voters it dials; the relay
its 2 reactors and no peers. Under an open files limit of 200 the default shrinks to 164, 152 and 104 at
1, 4 and 16 reactors, and at 64 (reserve 288) not one connection fits, so the daemon exits `EX_CONFIG`.
`tests/detent_authority/test_descriptor_budget.py` holds each shrunk value's connections at once and
serves every one, and refuses one more given explicitly.

## Private files

Every main, secrets and TLS key file a daemon reads, and where its rule is checked (D175, D179). One
reader, `detent::internal::read_private_configuration(path, forbidden)`
(`include/detent/config_trust_internal.hh`), opens the file with `O_NOFOLLOW` and checks the
descriptor it reads: a regular file with one link, owned by root or the effective user, none of the
`forbidden` mode bits, `no_extended_acl`, 1 byte to 1 MiB, unchanged while read. The `forbidden`
bits are the reader's rules, `main_file` and `secret_file` in that header. The docs state each
file's owner and mode only in the [File Permissions](../../site/src/content/docs/reference/configuration.md#file-permissions) table, whose rows name the rule each file follows.
`load_config` (`src/detent_cli/config.cc`) reads each main file through the reader for the process
settings, then bounds it at 64 KiB; every field is checked alike. Each TLS key passes the reader
before `reactor::tls::configure` opens it by path. Certificates and CAs are public and get no check.

| File | Daemon | Holds | Reader rule | Check |
| :---- | :---- | :---- | :---- | :---- |
| `detent-authority.json` | authority | process and role settings, the `secrets` path | `main_file` | `load_config`, `service_options.cc` (`load_service_options`, `load_status_target`) |
| `detent-relay.json` | relay | process and role settings, the `secrets` path | `main_file` | `load_config`, `relay/configuration.cc` (`load_host_options`, `load_status_target`) |
| `detent-agent.json` | agent | process settings, `managed_path`, the reader settings | `main_file` | `load_config` |
| authority `secrets` | authority | `credentials` | `secret_file` | `service_options.cc` |
| relay `secrets` | relay | `upstream_token`, `credentials` | `secret_file` | `relay/configuration.cc` |
| `managed.json` (`managed_path`) | agent | the role settings, the token, the CA path | `secret_file` | `detent_delivery/configuration.cc` (`load_managed_options`) |
| TLS `private_key` | authority, relay | the key of `peer_tls`, `publisher_tls` or the relay's listener | `secret_file` | `service_options.cc` (`tls`), `relay/configuration.cc` |

`no_extended_acl` is one rule on every platform, stated once in the [File Permissions](../../site/src/content/docs/reference/configuration.md#file-permissions) table. Each platform's inspection (Linux's access attribute, macOS's extended entries, FreeBSD's triviality test) is in the header's `no_extended_acl` and `acceptable_acl`. The reader for generation files keeps its own policy.

`--status` reads only the main file, through `load_status_target` in each daemon: it validates the
whole file under the one config shape (`load_service_options` and `load_host_options` with
`main_only`, so an invalid file or a relay with `voters` is refused as at startup) and takes the
address it probes, the CA and the name it verifies. It never opens the secrets file or a TLS key, so
an operator needs only the main file to probe a daemon whose service account alone holds the rest.

`tests/docs/check_docs.py` checks the [File Permissions](../../site/src/content/docs/reference/configuration.md#file-permissions) table against the readers, file by file: each row that names a rule states that rule's bits, every rule has a row, no row's mode has a bit its rule refuses, and each file sits on the row of the rule its reader applies (`READS` names every call in `src/`, and the check reads the rule from it). It also refuses a fixed list of spellings on every page it scans (`README.md`, `QUICKSTART.md`, `CHANGELOG.md`, `docs/*.md`, `docs/mechanisms/*.md`, the site), headings included, outside that table and the lines `tests/docs/rule_exceptions.txt` lists. A paragraph's lines are joined before matching, so a phrase wrapped across two lines is one match. The spellings are the `PATTERNS` table's, one pattern each with its description and its cases, and this list is checked against it on every run (D181):

<!-- spellings -->
- the commands and calls that change a mode or a file's extra-user list, by any prefix or case
- an octal mode written with a leading zero or the letter o, of any length, before any punctuation
- a number after the word mode or umask, or after a mode flag such as the one of find or install
- a symbolic mode: who, an operator and the bits, or the operator and bits alone after a plus or equals sign
- a listing's permission string, with or without its type letter
- the words for an extra-user list or its entries, in any case or hyphenation and across a line break
- a bare three- or four-digit octal number, not followed by a unit, in a paragraph about modes or naming a reader's file
- the wording that says who is allowed to use a file, in a paragraph that names a main, secrets or key file
<!-- /spellings -->

The listed spellings and phrases are all it covers (D180): a sentence that states a rule in other words is a review matter. The only command lines it lets through are those `RULE_LINES` lists, whose files, modes and owners it checks against the rows their file names match. A command line it lets through must parse as one of the two shapes `RULE_LINES` shows (a mode command with a mode and files, or an install with `-m`, optional `-o` and `-g`, files and a directory); any mode, owner, flag or argument it cannot parse is refused. Every run first checks each pattern's cases (reviews r4 to r6's sentences and one per spelling), each refused by its own pattern outside the table and accepted inside it, the sentences a pattern names as out of scope with their reasons, `LINE_CASES`, which no row allows, and that a table or a reader that disagrees with the other is refused. `.github/workflows/docs.yml` runs it when any scanned
page changes. `tests/detent_authority/test_private_config_reader.cc` drives the reader itself, and
`tests/detent_authority/test_private_config.cc`, `tests/detent_relay/test_private_config.cc` and
`tests/detent_agent/test_private_config.cc` load each file kind through its daemon's loader: each
requires every refused mode bit class, a second link, a symlink and three extended entries (another
account's write, its read, and one that grants nothing) refused, and the passing mode accepted.
`tests/detent_relay/test_status_unreadable.py` runs `--status` of a running authority and relay
with the caller locked out of their secrets file and TLS key, and requires each to refuse an invalid
main file in that state.

## Tests

`tests/detent_authority/test_daemon_sigterm.sh BINARY [BOUND_MS]` starts the authority, runs eight
clients of health requests, sends SIGTERM, and requires exit 0 within the bound with no response
cut short. `tests/detent_system/test_relay_sigterm.py AUTHORITY RELAY TLS_FIXTURE [BOUND_MS]` does
the same to a relay over TLS. `tests/detent_system/run_agent_sigterm.py` stops an agent under a
stream of rewrites, requires exit 0 within the bound, restarts it on the store it left and has the
independent oracle accept every value. `tests/detent_authority/test_service.cc` covers the
authority's single file and secrets rule (a secrets file that breaks its rule, a missing one, and a
credential in the main file are refused) and `test_daemon.sh` shows the daemon refusing a secrets
file that breaks its rule and, under `ulimit -n`, an explicit `--max-clients` the limit cannot hold
(exit 78) and a default that shrinks; `test_relay_sigterm.py` shows the
relay's exit 78. `tests/detent_relay/test_relay_config.cc` covers the
single file and the secrets rule: a secrets file that breaks its rule, a link or no file is refused,
a configuration that breaks its rule is refused, and the upstream token in the configuration is
refused.
