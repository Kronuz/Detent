# rc5-operator-values review: correctness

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

Re-review of fix round 1 (b45ee559..3dec6c78) as the whole mechanism. The round closes most of what
blocked. Coverage now comes from the parsers' own lists through one observer, and each of the 22
fails-without jobs is killed by a value or coverage line. logging.cc behaves as main's on 48 argument
vectors, and carry holds release 1's rows, exclusions and corpus keys through cross_version.sh's own
effective(). Five findings block, three of them in classes earlier rounds on this lens had:

1. The golden depends on host state outside the dump root: the system publisher account (F1, a
   failing probe) and the system configuration file (F2).
2. Nothing PREV runs freezes the system-mode file location of the authority and the relay (F3).
3. Nothing PREV runs freezes `detent get`'s agent start: PATH, the sibling binary and the settings it
   forwards (F4).
4. Carry lets a minimal/ file gain a key, which takes a default out of every later D9 run (F5, a
   failing probe).

## Evidence I relied on

- Suite 261221-172621-9f97d1 at 3dec6c78: 257 tests, 100% passed (test_local_trusted_paths skipped).
  Among them are test_release_config_effective, test_release_config_selftest, cli_flags,
  cli_flags_removed, config_corpus, config_strict, operator, peers, fixtures and fixtures_mutated. The
  shipped daemons' own tests sit beside my differential for risk 5.
- The 22 fails-without jobs at 3dec6c78, logs read whole. Each `MUTANT KILLED` names its test and a
  value or coverage FAIL line, never a setup or harness one. By test_release_config_effective:
  config_key_renamed 261221-172624-fb9552 (`unknown field "publisher_name"`), ignored_application_keys
  172627-29ea69 (row authority/key:application_limits.keys), flag_dropped 172630-3552cd
  (`process.idle_timeout_ms: 70000 became 75000`), ignored_authority_flag 172633-863dcf
  (`process.reactors: 3 became 4`), ignored_system 172637-ad5a94 (`process.system: true became false`),
  ignored_mapping_bytes 172640-c47e1d (`process.mapping_bytes: 536870912 became 0`), env_dropped
  172644-f06138 (`process.port: 40023 became @PORT@`), ignored_reader_env 172647-f442ce (row
  agent/env:DETENT_READER_STRING_BYTES), ignored_runtime_dir 172650-59480d (`process.runtime_dir:
  @ROOT@/authority-run became @ROOT@/run/detent`). The class mutants: loader_key_shared_name
  172654-9e4f3b (`accepts namespaces, which no corpus file holds`), logging_flag_added 172658-4a48fb
  (`flag --log-format has no row`), verbose_not_repeated 172703-dbd1dc (`process.log_level: 8 became
  7`), location_variable_added 172707-9fe9aa (`env DETENT_CONFIG_HOME has no row`), tmp_fallbacks
  172711-1d032b (`process.runtime_dir: @ROOT@/tmp/@RUNTIME_LEAF@ became /tmp/@RUNTIME_LEAF@`),
  logger_variable_unlisted 172715-d5176e (`the pinned logger reads TZ, which authority's logging list
  does not name`), excluded_flag_dropped 172718-67475b (`exclude get flag --hash names no input`),
  quiet_refused 172723-feec46 and get_validation_refused 172727-47262e (their KEYS `-` rows `does not
  load`), system_dir 172730-105f21 (`none:agent: process.config_path: @SYSTEM_CONFIG@/detent-agent.json
  became ...`), system_publisher 172734-bb75f5 (row agent/--system-config, `process.system_publisher`).
  By test_release_config_selftest: carry_disabled 172737-e5306f (`carry the TMPDIR rows dropped:
  expected a refusal`) and uid_whole 172741-ce6255 (`UID 0: process.color_depth=0 -> @UID@`).
- CI at 22fc416d, which is 3dec6c78 plus a journal commit. CI run 50925376742 passed on Linux x86_64
  gcc and clang, arm64 gcc, macOS x86_64 and arm64, ASan/UBSan and TSan; ci/freebsd-x86_64 was
  skipped. Docs run 50925376293 passed. The golden holds on Linux runners, which have no `detent`
  account and no /etc/detent.

## What I checked myself

The scripts are in `.scratch/detent/review-rc5-operator-values-correctness-r2/` of the home checkout.
Rerun each with `campaign job submit --quest rc5-operator-values --slot detent-review-opv -- bash
<script>`: build.sh first, the others `--after` it (same slot, same build directory).

- build.sh 261221-175031-81a6a7: mutant.sh's configuration, the four binaries and release_config_dump.
- behavior.sh 261221-175033-6b6ca6 (risks 5 and 1).
  - A: main's logging.cc against this commit's in the dumper, on 48 argument vectors (24 accepted):
    identical.
  - B: main's config.cc against this commit's, in 22 environments, through the dumper and the shipped
    `detent-agent --status`. Every set variable, precedence and relative value gives the same runtime
    directory. An empty TMP-family value and the error text differ (F6). With no file, the dumper
    searches `/Library/Application Support/Detent/detent-agent.json` (F2).
  - C: the four binaries' imports and variable-like strings. Each imports getenv; detent and
    detent-agent import getpwnam_r; only detent imports execvp (F4); detent-agent and
    detent-authority dlopen two fixed macOS frameworks (completion's posix_volume.h:177-178); the relay
    imports sysctlbyname. No variable-like string is outside inputs.txt except DETENT_AUTHORITY_WORKERS
    (refused, operator.sh) and http-parser's HPE_ names.
  - D: the parsers' reports in config_dump.sh's print run: the authority's 12 fields() lists and its
    schema, the relay's 6 and its schema, managed's 3, the agent's schema, and the location,
    logging-flag and logger lists per role. Every fields() call site of the three loaders
    (service_options.cc, relay/configuration.cc, delivery/configuration.cc) runs on the corpus.
  - E: `detent get svc:feature --managed M --generation-dir G`, run by bare name, starts the
    detent-agent PATH names, with `--daemonize --quiet --managed M --generation-dir G`. With none on
    PATH it prints `cannot execute detent-agent: No such file or directory` (F4).
- carry_e2e.sh 261221-175035-e36c67 (risk 3) extracts cross_version.sh's effective() and runs it, PREV
  this commit. HEAD unchanged passes. Each of these HEAD changes fails with its carry line: dropping
  the TMPDIR rows, the `--hash` exclusion, the corpus key application_limits.keys or
  minimal/managed.json; changing authority/--port's value; narrowing authority/--color-equals's KEYS;
  turning authority/--reactors into an exclusion. A chain on the authority's reactors default fails as
  it must, since full/detent-authority-voter.json shows that default too.
- carry_default.sh 261221-180823-e7d798 (risk 3), exit 1. The relay mirror's interval_ms default, 250
  (src/detent_relay/configuration.cc:100), shows only in minimal/detent-relay.json, because full/ sets
  100. Release 1.1 writes `"interval_ms": 250` there: its own test_release_config_effective passes, and
  so does 1.1 after 1.0. Release 1.2 makes the default 500: 1.2 after 1.1 passes with no FAIL line,
  while 1.2 after 1.0 fails at `minimal/detent-relay.json: mirror.interval_ms: 250 became 500` and at
  every relay row on that base (F5).
- account_probe.sh 261221-175357-0eb665 (risk 4), exit 1. The committed golden, checked as
  test_release_config_effective checks it, passes on this host. It fails when a getpwnam_r shim
  (DYLD_INSERT_LIBRARIES, on the dumper only) makes `_detent` resolve: `row agent/--system-config ...
  process.publisher_uid: unresolved became account`, and the same for get/--system-config (F1). Its
  placeholder lines show F7's collision.
- mutants.sh 261221-175037-61398d, exit 1: all 4 runs survived. authority_system_location.patch makes
  the authority's parse pass load_config its arguments without --system. In the shipped
  detent-authority, with a user file holding `{"frobnicate": 1}`, `--status` refuses the file at this
  commit; `--system --status` does not read it (`not reachable: health endpoint failed`), while the
  mutant's refuses it (`unknown field "frobnicate"`). The patch survives
  test_release_config_effective, test_release_operator and test_release_cli_flags (F3).
  get_launch_no_path.patch (execv for execvp) survives test_release_operator (F4). Each run's log
  shows the patch applied, the binaries built and the test passed.
- launch_mutant.sh 261221-181911-337391: run by bare name with a stand-in detent-agent on PATH, this
  commit's detent starts it. The get_launch_no_path mutant prints `cannot execute detent-agent: No
  such file or directory` and starts nothing (F4).
- By reading:
  - json_fields_internal.hh and src/detent_agent/config.cc add only branches on `input_observer`,
    null in every binary.
  - config_dump.sh's per-platform values (config_dump.sh:42-52) match config.cc's for macOS, Linux and
    FreeBSD (src/detent_cli/config.cc:38-110).
  - Ports are fixed (config_dump.sh:53-55), and the dumper binds none.
  - Risk 2: an exclusion must name an input a parser reports, or a corpus leaf (config_dump.py:349-353).
    Every authority, relay and agent dump passes `--config`. operator.sh requires each of get's
    `--hash`, `--switch` and `--default` to change the answer (detent-get.txt:3-6). cli_flags.sh
    holds `-h` and detent's `help` by exit code.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | Whether the host has the system publisher account changes the golden. Rows agent/--system-config and get/--system-config record `process.publisher_uid=unresolved` (config-effective.txt:908,1030). The dumper prints `account` once `_detent` (macOS) or `detent` (elsewhere) resolves (tests/release/compat/config_dump.cc:377-383), so test_release_config_effective fails on a host with the account. Such hosts include Detent's own VMs, which log in as `detent` (tests/release/platform/vm/seed/linux-user-data:3, freebsd-user-data:3), hosts with the RPM installed, which creates the account (packaging/rpm/scriptlets/pre.sh:4), and hosts where lifecycle.sh ran, since it creates either account and never removes it (tests/release/services/lifecycle.sh:53-80). | 261221-175357-0eb665: passes as is; with `_detent` resolving, both rows fail with `unresolved became account`. | Print `account` whenever the system publisher is chosen, before resolving it: release 1 fixes the name (`process.system_publisher`), and whether it resolves is the host's business. Fails-without: a config_selftest.sh case that checks the two rows under a getpwnam_r preload shim (DYLD_INSERT_LIBRARIES on macOS, LD_PRELOAD on Linux and FreeBSD; account_probe.sh builds the macOS one) and must pass. | placeholders are deterministic on every host (C-F3's class: opens the converge item) | fix round 1 |
| F2 | yes | defect | this branch | The none:agent and none:get sets and both --system-config rows read the host's system configuration file. With no user file, the search ends at system_config_dir()/detent-agent.json (src/detent_cli/config.cc:123,126), outside the dump root, and load_config loads that file when it exists (:160). Detent's RPM installs /etc/detent/detent-agent.json holding managed_path (packaging/rpm/config/detent-agent.json, packaging/rpm/cpack.cmake:53). That file turns `none:agent: process.managed=none` (config-effective.txt:593) into its path, so test_release_config_effective fails on such a host. On the same host, cross_version.sh's effective() reads the file into PREV's print and HEAD's run alike, so those defaults go unchecked with no FAIL. | file:line; 261221-175033-6b6ca6 (B: with no file, the dumper reports `process.config_path=/Library/Application Support/Detent/detent-agent.json`) | config_dump.py refuses to run, with a setup FAIL naming the file, when the SYSTEM_CONFIG directory holds a file a none: set or a --system-config row would read; or a test-only seam for the system directory. Fails-without: a config_selftest.sh case whose SYSTEM_CONFIG names a directory holding detent-agent.json and that expects the refusal. | placeholders are deterministic on every host | "" |
| F3 | yes | gap | this branch | C-F2(a) is closed for the agent and get only. `--system` makes detent-authority and detent-relay read system_config_dir()/FILE and ignore the user file (src/detent_authority/main.cc:95 and src/detent_relay/main.cc:74, through src/detent_cli/config.cc:123). Every authority and relay dump passes `--config`; the `--system` rows' base is minimal/ (inputs.txt:18,146). So none of A4's tests sees the location, and a mutant whose `--system` reads the user file passes all three. | 261221-175037-61398d: the shipped authority with and without the mutant; authority_system_location.patch survives test_release_config_effective, test_release_operator and test_release_cli_flags. | An operator.sh case per daemon, which D9 runs from PREV: a user file holding an unknown key; `--status` refuses it by name, and `--system --status` does not read it. Fails-without: authority_system_location.patch (in the probe directory) killed by test_release_operator, plus a relay twin. | system-mode operator values frozen by value (C-F2's class: opens the converge item) | "" |
| F4 | yes | gap | this branch | Nothing PREV runs freezes `detent get`'s agent start. Without `--system`, with managed set and no generation, get starts `detent-agent` from argv[0]'s directory, or through PATH when detent runs by bare name (execvp, src/detent_agent/main.cc:299-320). It passes `--daemonize --quiet` and its own flags except `--hash`, `--switch` and `--default`. The CLI reference documents this: "`get` starts the agent (a sibling `detent-agent` binary, or one on `PATH`) with the given startup settings" (site/src/content/docs/reference/cli/detent.md:46-48). The dumper never runs launch_agent, PATH is in no list the parsers report, and operator.sh starts the agent itself (tests/release/compat/operator.sh:93,124). | 261221-175033-6b6ca6 (E); 261221-175037-61398d (get_launch_no_path.patch survives test_release_operator); 261221-181911-337391 (the mutant starts nothing) | An operator.sh case: the agent stopped, no generation, and `detent get KNOB --managed ... --generation-dir ... --runtime-dir ...` run by bare name with PATH naming the bindir must start the agent and print the value; one run by path for the sibling. Fails-without: get_launch_no_path.patch (probe directory) and a patch that stops forwarding `--generation-dir`, each killed by test_release_operator. Or the owner rules the start (PATH, sibling, forwarding) outside A4 in PLAN.md, which closes it without a test. | every honored operator input has a by-value row (C-F1's class: opens the converge item) | "" |
| F5 | yes | gap | this branch | carry() lets a PREV corpus file gain keys: it checks only that PREV's leaves are a subset of HEAD's (tests/release/compat/config_dump.py:399-407). The minimal/ files are where the authority's, relay's and managed defaults show, and for some only there: the relay's mirror.interval_ms, mirror.reconnect_maximum_ms and max_in_flight, managed's retry_interval_ms and reconnect_maximum_ms, the authority's port. A release that writes such a default into minimal/ passes its own test and D9 unchanged. The release after it can then change that default with every D9 run green. | 261221-180823-e7d798: 1.2 after 1.1 passes, 1.2 after 1.0 fails. | carry requires each PREV minimal/ file's leaf paths to equal HEAD's. minimal/ holds required keys only, and no release can add a required key, because HEAD's load of PREV's corpus would fail. Fails-without: a config_selftest.sh carry case that adds a key to minimal/detent-relay.json and expects a refusal naming the file and key; carry_default.sh is the end-to-end probe. | the freeze carries release to release (D-F1's class) | fix round 1 |
| F6 | no | defect | this branch | temp_directory() (src/detent_cli/config.cc:26-36) does not match libc++'s or libstdc++'s temp_directory_path on empty values. Those take the first TMP-family variable that is set, even an empty one, and refuse it: `filesystem error: in temp_directory_path: path "" is not a directory`. This commit skips an empty value and goes on to the next variable or /tmp. It also no longer checks /tmp, and its error text differs. With TMPDIR empty, main's `detent-agent --status` exits 1 with that error; this commit's reports `not running`. No test freezes either behavior, and the journal's ruling claims parity. | 261221-175033-6b6ca6 (B) | Owner's call. Keep it (an empty value counts as unset, as XDG_RUNTIME_DIR's already does) and add a row `env:XDG_RUNTIME_DIR= env:TMPDIR= env:TMP=@ROOT@/tmp`; or restore first-set-wins. | the shipped programs behave as main's | fix round 1 |
| F7 | no | defect | this branch | publisher_uid is masked by key wherever it equals the host's UID. On a host whose UID is 4242, the rows agent/--publisher-user and get/--publisher-user print `@UID@`, as their base does, and fail. 4243 does the same to the key:publisher_user rows. | 261221-175357-0eb665 (`UID 4242: process.publisher_uid=4242 -> @UID@`) | Give the rows UIDs no account plausibly has, and add them to the selftest's UID list (0 to 2002 today). | placeholders are deterministic on every host | fix round 1 |

Status of the previous findings (correctness C- and design D- at b45ee559):

| Finding | Status | Evidence |
|---|---|---|
| C-F1 inputs outside the lists | Closed for (a) TMP, TEMP and TEMPDIR, with rows per role and the TMPDIR precedence row; (b) `-vvv` and `-v -v`, with rows per daemon; (c) NO_COLOR, through `process.color_terminal`, within the limit in the notes. The class's sweep missed exec's PATH: F4. | tmp_fallbacks 172711-1d032b, location_variable_added 172707-9fe9aa, verbose_not_repeated 172703-dbd1dc, logging_flag_added 172658-4a48fb, logger_variable_unlisted 172715-d5176e |
| C-F2 system mode | (a) The configuration location is closed for the agent and get (`process.config_path` in every dump, the --system-config rows) and open for the authority and relay: F3. (b) The publisher is closed by name; its UID line depends on the host: F1. | system_dir 172730-105f21, system_publisher 172734-bb75f5; 261221-175037-61398d |
| C-F3 UID placeholder | Closed, masked by key; the selftest's UIDs are 0, 500, 501, 1000, 1001 and 2002. A collision remains: F7. | uid_whole 172741-ce6255 |
| C-F4 accepted without effect | Closed by KEYS `-` rows. | quiet_refused 172723-feec46, get_validation_refused 172727-47262e |
| C-F5 value domains | Open, the owner's call (unchanged). | |
| D-F1 carry | Closed for rows, exclusions and corpus keys. Defaults are still open: F5. | carry_disabled 172737-e5306f; carry_e2e.sh 261221-175035-e36c67 |
| D-F2 excluded inputs held by nothing | Closed: each exclusion names an input a parser reports and is held as risk 2 above says. | excluded_flag_dropped 172718-67475b |
| D-F3 coverage not from the parsers' lists | Closed for flags, location variables, key lists and the pinned logger's reads. Outside the lists: F4. | 261221-175033-6b6ca6 (C, D) |

Notes, non-blocking:

- The `exclude get key ...` lines are checked for naming an agent corpus leaf (config_dump.py:349-353)
  but never consulted: coverage takes the agent's rows for those keys (config_dump.py:334).
- logger_environment reads only the top-level .h, .hh and .cc files of LOGGER_SOURCES and matches only
  a literal `getenv("NAME")` (config_dump.py:364-367). A read in a subdirectory, through a variable,
  or through secure_getenv passes.
- The logger rows go through the dumper's own term_color::resolve and default_timestamp calls
  (config_dump.cc:93-114), the journal's stated limit: a Session that stops passing the mode passes.
- The TLS daemons' system OpenSSL 3 loads its configuration by default (OPENSSL_CONF, or
  OPENSSLDIR/openssl.cnf), and no list names it. The table cannot hold an exclusion for a name no
  parser reports. A PLAN.md line ruling the platform libraries' own inputs outside D236 would make
  this explicit, along with exec's PATH if F4 is ruled that way.
- `campaign status` reads "criteria without evidence at 22fc416dd36d: A8": no passing job is tagged
  `--for A8`. That is the lead's bookkeeping.
- This review ran as a subagent of the lead's session, not in a session titled `detent · reviewer
  rc5-operator-values correctness`.

## Not run

- FreeBSD: ci/freebsd-x86_64 was skipped at 22fc416d, and this diff does not trigger
  release-platforms.yml. I checked config_dump.sh's FreeBSD values by reading only.
- A Linux or FreeBSD host with the `detent` account or /etc/detent/detent-agent.json. F1 is shown on
  macOS with a shim and F2 by file:line; the fixes' selftest cases are their probes.
- The forwarded-settings mutant that F4's fix proposes: not written or run.
- D9's other cases (fixtures, round trip, consumer, peers): outside this quest's diff.
