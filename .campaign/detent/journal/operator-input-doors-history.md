# operator-input-doors: journal history

Doing entries trimmed from the journal, oldest first.

- Round 1, the import list (A2's linker half): tests/release/imports/imports.py relinks each image
  (`ninja -t commands TARGET`, last line) into the build's imports/ with a linker map (ld64
  `-map`, GNU ld/lld `-Map`), names each object in it (`TARGET:OBJECT`, `LIB:MEMBER`, a pinned
  dependency's as `DEP@PIN12/LIB:MEMBER`, `toolchain:` outside the build), and checks the image's
  `nm -u` (ELF `-D`) against tests/release/imports/imports.txt: `c NAME`, `c++ NAME` (demangled,
  inline namespaces, ABI tags, templates, parameters and return type stripped; constructors keep
  parameters), `door NAME OWNER...`. Probe 261226-084307-eaf114 (unversioned, census.sh in the
  worktree's .scratch) harvests macOS's list from an empty one.

- The census (261226-085942-ceec0f) named `std::exception_ptr::operator=` as `const`: imports.py's
  operator pattern took `=(...` as the name. Fixed (OPERATOR: symbolic operators, new/delete,
  conversions), census rerun locally on the job's build (~/.scratch/detent/operator-input-doors/
  census2): 355 C, 194 C++ symbols, 52 doors (write_list.py beside it); `check` passes on all five
  images at Detent:13b94079 (185/461/550/494/367 undefined, 51/108/63/81/55 objects).

- The control 261226-085224-65981b: auth-none's one mismatch was not a race: the vector starts the
  authority's service, a host process (cliproxyapi) holds 127.0.0.1:8317 here, so both sides end at
  bind, printing a fresh authority id and timestamps. differential.sh now holds 8317 itself for
  section A and normalizes the id and timestamps (auth-none.m/.h of that job compare identical
  under the new sed). Merged main (canonical-digest-removal: removals only in src).

- Round 1's jobs at Detent:64f2f889 ended: suite a17dfd passed; the five mutants 035b2c, a6f871,
  1da972, be029b, 4994cc each failed as they should (exit 1); the control c65b6e passed (section A
  identical). CI at Detent:64f2f889 (run 51974915713) failed only test_release_imports, the
  branch's own: Linux gcc/clang/arm64 and macOS x86_64 named 171 symbols the arm64 census lacked,
  and gcc's builds reference geteuid from five more objects. Folded in (Detent:7773ae1c); macOS
  arm64 was cancelled with 0 steps (runner starvation).

- msg-1 (Detent:57ac9fc5): test_set.py's checks read the case root's path. Class: a check reads only
  the words the program wrote, never a path the run chose. Sites: Case.run and sibling's three
  bare runs (now run()), planted_state's held Popen (now finish()), the four expectations naming a
  path (:202 set_then_get, :299 no_credential, :337 planted_state, :1154 sibling, now message()).
  message() replaces the scratch root with SCRATCH and the programs' directories with BIN; the
  root is named `set.refused.applied.*`, so any check that still reads a path fails on every run.
  Per-site value tests: the exact checks at :299 (run), :337 (finish), :1154 (sibling's run) fail
  unless their site normalizes, the expectation being message()'s; :594/:759/:794 and the
  "applied" negatives fail unless run() does. Checked, outside the class: test_set_container.sh
  (fixed container paths), test_agent_default_source.sh (anchored or whole-phrase matches).

- Round 1's increment jobs ended: suite 209d68 passed (270/270), test_set at the head in the slot
  named "refused" b4f778 passed. The base fails-without 6e6617 was cancelled by the tool: "the
  code its mutation reverts, or its test, changed by 75ab0175" (the fix is in the test itself, so
  a revert-the-fix run cannot hold). In its place, one mutant per site, run `--fails-without` at
  the head (Detent:cbc4ada5): message_identity (every path reaches the checks: the scratch root's
  "refused"/"applied" fail them), run_raw (run() unnormalized: no_credential, sibling,
  set_then_get), finish_raw (the held Popen unnormalized: planted_state); and probe 44700d, the
  base itself in the refused slot (must fail, as relay's 261226-093333-d807cf and
  261226-121004-56e9ec did).

- Round 2 stage A (Detent:7d881bdc): the environment door. detent_cli::Variable (22 values),
  environment(Variable) (unset and empty both nullopt), name(Variable), in environment.cc; every
  shipped read but the pinned logger's goes through it; imports.txt names environment.cc as
  getenv's owner. Probe 261226-152028-aac8b3 (build, the release tests, capacity, set,
  state_door, default_source): 21/21 passed.

- Round 2 stage B (Detent:8f2fea7c): Args (docs/mechanisms/operator-input-freeze.md, "Args and the
  environment door"). Tables: authority's and relay's process::Inputs, AgentInputs, GetInputs,
  SetInputs (src/detent_agent/config.hh), ConfigInputs; check() keeps each program's value rule,
  refusal type and unknown-word prefix. detent_cli::main<Table> is each main; detent_cli::exec
  (args.cc) is execv's one owner. A1 probes: tests/detent_cli/args_probe/args_probes.sh CXX OUT
  (control runs and refuses --bogus; X1-X4, an entry beside the table and a copied entry fail,
  each with its first error inside its block). Probe 261226-154927-be6af7: build clean, 26/26
  tests, all probes PASS on clang and g++-16 (261226-153835-d6e350 and 261226-154244-be5b6c were
  earlier attempts: -k went to cmake, then two test files to fix).

- Round 2's suite 6db9e9 failed test_state_census: environment.cc's name table holds
  XDG_STATE_HOME, which the census lets only config.cc's object hold (probe 261226-162416-d8fe62
  at the head: "FAIL src/detent_cli/environment.cc ... XDG_STATE_HOME", 138 objects, 1 outside;
  main 261226-162425-9090ac passed: the branch introduced it). Fix (Detent:7fe202c3): the door's table, name() and
  environment() move into config.cc, environment.cc goes, imports.txt's getenv owner is
  detent_cli:config.cc.o. Mutant census_environment_object (Detent:f7c0ba15) puts the door back in
  its own object; it runs `--fails-without` with test_state_census at round 3's head (config.cc
  changes in round 3). Merged main (Detent:8117109f: benchmarks and site only).

- Round 3, the relay (Detent:09877ac4): `detent_cli::main(argc, argv, configure, run, refuse)`
  (main.hh): Host::live and Args outside the try as before, `run(configure(host, args))` inside,
  REFUSE maps what either throws (the relay's usage_error 64, config_error 78, else 1, each
  "detent-relay: " prefixed). `detent_cli::Answer` (args.hh: help, version, usage) is what a
  program answers before reading; `detent_cli::answer` prints it. The relay's
  `process::configure` (parse's body after first_of) returns `variant<Answer, Settings>`; serve
  takes the Settings. The dumper's relay role binds Settings and HostSettings whole, one
  structured binding each, lines unchanged. `std::get_if`, not `std::get`, so no
  bad_variant_access import. main.hh keeps the interim `main(argc, argv, run)` for the agent and
  the authority until each moves (then it goes). Probe 261226-163152-721222 (build, ctest -R
  relay|release|state_census|cli|state_door).

- Round 3, the authority (Detent:0da6271e, doc 2e28658f): `process::configure` returns
  `variant<Answer, Configured>`, Configured = {Host, Request, Settings}. Request: Location
  (--config, --system), detach, status, LoggingWords, each value flag's word. `merged(host,
  request, file, logging)` is parse's body after check; `settings(host, request)` = load + logging
  parse + merged, run's call after founding (both founding's lookup and the reread). configure
  keeps parse's refusal order (--workers, --config's word, the file, logging words, other words,
  values). `detent_cli::load_config` takes a `Location`; `detent_cli::location(Args<ConfigInputs>)`
  reads it (the relay and detent_agent::load_config call it). Settings lost system/detach/status
  (Request holds them). Dumper binds Configured, Request, Location, LoggingWords, Settings;
  test_state_door calls configure. X7-X9 regenerated (Detent:6d77bbab). Probe
  261226-164632-2d8f84 (build, ctest -R authority|founding|relay|release|state_census|cli|state_door).


- Fix round 1 of the correctness review (Detent:e7826b56; F1-F3), after merging main.
  F1 "no word and no argv[0] is read outside the table": sites `split().positionals` (now
  `Split::positional(entry)` over `Table::positionals`, `check_positionals`; no `split` without
  positionals), `Forwarded == vector` (gone; test_set_sources reads words from a recorder run as
  the agent), `Host::executable` (gone). Tests: args_probe shapes 7-11; test_set_sources.
  F2 "argv and the environment are read only through a door": sites /proc/self/cmdline, environ,
  computed /proc/%d/environ, /proc/self/auxv: imports.txt `file` lines, imports.py scans own and
  pinned objects; the check, not a stated miss (getauxval, syscall, run-time names, toolchain
  objects are named misses). F3 "each configure result's struct is bound whole": sites logging
  Settings, Host, ExecSet, ManagedRun, ManagedSettings, in binding_probes.py. N2 reworded; N1, N3
  not folded; N4, N5 pre-existing on main (hunt candidates, the lead's). Probe
  261226-195256-b6b44e passed but ran a stale test_reader_capacity (fixed, Detent:b3a7c672).

## Rulings of the rounds before the correctness review (moved from the journal)

- The agent (Detent:b93108e2): one `configure` overload per table, `DetentConfiguration` (Answer,
  ExecSet, Get) and `AgentConfiguration` (Answer, Produce, Status, Daemon); Settings is
  `Settings<Table>` and holds each value flag's first word (`Args::first`'s answer, after the
  logging words go, as setting() read it). Refusals keep their order: set's checks and root, then
  help/version, load, check, --status with --daemonize, --system with --daemonize, all in
  configure; no source (`managed_run`, the get's) and the reader limits stay in run, where they
  were, so the dumper still prints a row without a source and --status still prints its pid line
  before a limit's refusal. A get's publisher and mapping bytes were the Reader's two arguments
  (unspecified order); run evaluates them as before.
- `exec(program, words)` runs PROGRAM with argv PROGRAM then WORDS, so configure builds the launch's
  and set's `Forwarded` before run knows the agent's path; LaunchPlan goes (`launch_words`, `start(agent,
  words)`); test_set_sources checks the words without argv[0].
- The dumper binds `words` and `config` but prints neither: each is read only by `setting()`, whose
  results are lines, and printing words would break row get/--reader-validation (KEYS `-`).
  ExecSet is no dump role's result (detent set's words reach the agent's set mode, which the set
  role runs).
- The seam (Detent:81e95515): the observer keeps the key lists (the review's configuration-key
  holder); the flag, env and value reports go. Logging spellings are LoggingWords' table, listed
  by `inputs ROLE`; the logger's variables come from LOGGER_SOURCES' getenv calls into coverage
  (logger_environment goes with the hand list it checked); location variables are held by their
  dump lines (the review's "Locations: values"), a stated miss in the doc. config_path is a field
  (ConfigFile::searched); process.system_publisher is the dumper's reading of publisher_uid's
  condition with kSystemAccount, now in config.hh once (it was in config.cc and main.cc).

- Shared libraries the linker map lists (macOS: libssl, libcrypto, liblz4, libzstd dylibs) are no
  objects of the image: their getenv is the platform's (Q1), and listing them would tie owners to
  the host's OpenSSL build. The doc's stated misses already said so; imports.py now does it.
- Doors: the review's families plus owner-less entries for what no object may use (environ,
  setenv/putenv/unsetenv, _NSGetArgv, exec* but execv, system, getpw* but getpwnam_r, setlocale,
  a named std::locale, localtime/tzset, gethostbyname, getcwd, realpath). popen stays unlisted
  (the doc's X7 row). Host reads (sysconf, getrlimit, getpid, fork, sysctlbyname) are `c`.
- geteuid is a door with its 17 owners today: it names the runtime directory and the publisher.
- msg-1's proof is three per-site mutants run `--fails-without` at the head plus a probe of the base
  in the slot named "refused"; the tool cancels a fails-without at the base, since its fix is in
  the test it runs.
- The agent's tables live in src/detent_agent/config.hh: inputs.hh is outside the file set, and
  D2's "lost" option had rejected a separate header anyway.
- Args has public constructors from words (a vector, a braced list): building Args reads nothing;
  the dumper, tests and test_private_config.cc (outside the set) build them. Forwarded compares to
  a vector for tests; detent_cli::exec is its only other reader.
- The reader limits are AgentInputs::reader (key, entry, variable); reader_limits is gone.
- The test hooks (DETENT_AUTHORITY_*_AT, DETENT_SET_*, DETENT_AGENT_HOLD_*) keep std::getenv:
  they are compiled only into the twins, which ship in no image the list checks.
- The reporting seam moves to round 3 (Next 3), so round 2's coverage and golden stay comparable.
- test_state_census (D152, outside the set) stays as it is: the environment door moves into
  config.cc's object, the one it lets spell XDG_STATE_HOME. Stated miss: an object outside
  config.cc may name Variable::xdg_state_home, which no object check sees (the enum value is an
  immediate); today only config.cc names the four location variables.
- A program's answers before it reads (help, version, usage) are configure's result too
  (`detent_cli::Answer`), so configure stays Args' one reader.
- The authority's run needs the words again after founding (N17's lookup can answer a main file
  placed by anyone, whose process fields apply), so its result carries them: a Request, and the
  Host run founds on. The dumper prints the Request's words as new `request.*` lines (the golden
  check reports them as new, never a failure; its recorded lines are unchanged; no authority row
  with KEYS `-` has words). The Host is bound, not printed: it is the dumper's own dump_host().
- load_config takes a Location, not Args<ConfigInputs>, so settings() reads plain data;
  detent_cli::location keeps the reads (required --config, present --system) in their order.

## Rulings of rounds 1-2 and round 2's superseded jobs (moved in round 3)

- F1: positionals are `Entry<Table>`s of `Kind::positional` (their flag is the usage name), listed
  in `Table::positionals`, never in `all` (a static_assert); one entry type, not a second class.
  A flag entry passed to `positional` throws logic_error (a program bug, not an input).
- F1: Host loses `executable`; tests/detent_agent/test_private_config.cc (outside the set) drops its
  fourth initializer, the one edit there; msg-1607 asks the lead to widen the set.
- F1: args_escape's shapes 4 (take_logging's map by a computed key) and 5 (a refusal's text) are
  outside the class: the map holds only LoggingWords' own spellings, and a refusal is the
  program's answer.
- F2: the scan skips `toolchain:` objects (crt, compiler runtime), as shared libraries are the
  platform's (Q1); a stated miss in the doc.
- F3: the class's sites include what run derives from the result and the dumper prints
  (ManagedRun, ManagedSettings) and the dumper's own Host; a bound field may print no line (N2).

- Rulings of the rounds before the correctness review: operator-input-doors-history.md.
- Round 2 (D4): the ruling's "every struct the dumper prints is bound whole" narrows to
  configure's result and each struct inside it (the review's recommendation); ServiceOptions,
  NodeOptions, HostOptions, ManagedOptions and Credential stay the census's and the golden's.
- Round 2 (D3): the leaf lines `/cmdline`, `/environ`, `/auxv` go: every route they held runs
  through `/proc` or `/dev/fd`, which the path lines hold; a bare `proc` under a descriptor of `/`
  is a named limit (debug information spells identifiers so). getauxval/__getauxval stay `c` lines
  (named limit): an owner door holds callers, never the entry (AT_HWCAP vs AT_EXECFN), and its
  Linux callers are uncensused here.
- Round 2 (D2): Forwarded's constructor is public (building one from words reads nothing); its
  one friend is `exec`. Refusal text stays the program's answer (named limit).
- Round 2: the Python files keep their own widths (imports.py 100, binding_probes.py 110) under
  ruff format, so the diff holds only the doors.
- Stale mutants regenerated: only those this quest's criteria cite (imports_getenv_outside_owner,
  imports_x7, x8, x9); x10 patches the logger's _deps source and still applies.

Superseded by round 2 (examined, passed at Detent:d29c6948): suite 261226-200617-8829ce, A1
6574ac/17b81f, A2 7a5c82 16b3b4 fc8bef 516ff4 1d2564 efbdcd 6f47b9 2a5409 09295c, A3 251e1c
a09456, A5 7f07e2 29dd4d; 261226-200709-b0c896 (probe, failed: the correctness reviewer's
vectors, only --version lines differ). The design review's probes at d29c6948: 83f244 (failed),
966c69 (survived), 812edd (failed): the findings, D1-D4. Older: see the history file.

- Round 2's entry: operator-input-doors-history.md.

- Round 3 (reviews/operator-input-doors-architecture.md at Detent:01591c31, adopted Detent:b0f80de5).
  Invariant (its section 2): every route by which operator input reaches program code passes one
  check the toolchain runs where the input is delivered; a named limit cites one of C1-C5.
  3.7 (D12) Detent:ca89ed07: `c bzero`; the authority's table takes the removed worker flag from
  detent_cli (kRemovedWorkers); freeze.md says Clang and GCC 16. check_docs.py (D12c) is outside the
  file set: msg-1614 asks the lead to widen it.
  3.1-3.6 and 3.4's lines in one commit (below). Each class, its invariant and its sites:
  - 3.1 argv and envp reach only detent_cli's main: detent_cli_main (main.cc, OBJECT, linked whole) in
    detent, detent-agent, detent-authority, detent-relay and the twins (detent-authority-stop-hooked,
    test_set's, test_agent_default_source's); `Argv` (main.hh) made only by `::main` and
    `testing::argv`; initializers by rule 4 over every own and pinned source (census: none at the
    head). The dumper keeps its own main (no image links it).
  - 3.2 a reader takes only a listed entry of its own table: `present`, `first_of`, `first`,
    `required`, `after`, `command`, `check`'s visit, `forward`'s except (Flag); `split`'s
    `positional` (Positional); `environment` (Variable); `as` and `take_logging` (`lists`).
  - 3.3 the environment and refusals go through the program's Args: the authority's three variables
    and DETENT_AUTHORITY_WORKERS (refused), detent-agent's and get's 13, set's
    DETENT_PRODUCER_CONFIG, ConfigInputs' four (config.cc's file-static reader); refusals of `check`,
    `check_positionals`, `unknown_command` are `Refused`, printed by `start`.
  - 3.5 a file is spelled only by its owner sources: `file /proc`, `/dev/fd`, `/dev/stdin`,
    `/dev/tty` over every own and pinned object's sources (Ninja's deps log). A second site of A1's
    class, test_state_census's LITERALS, is outside the set: msg-1616.
  - 3.6 every configure-result struct is bound whole beside it: Location, LoggingWords, Host,
    logging Settings, ManagedSettings; the relay's Settings and HostSettings; the authority's
    Request, Settings, Configured; the agent's Settings<Table> (both tables, settings_fields),
    SetSettings, ManagedRun, ExecSet, Get, Produce, Status, Daemon. reader_bindings.cc and the hand
    lists go: binding_probes.py finds the structs by their fields().
  - 3.4 running a program, getauxval, stdin: `door detent_cli::exec` (detent's main.cc, its one
    reference by the census), `door getauxval` and `__getauxval` with no owner until CI's Linux
    census names them, `door stdin`, `__stdinp`, `std::cin`, `file /dev/stdin`, `file /dev/tty`.

## Round 2's design-review probes (moved from the journal in round 4)

Design-review probes (r2 at Detent:f47f9d0b), each the finding it shows:

| Job | Finding |
|---|---|
| 261226-222033-123377 | D5: main's argv and envp, an initializer's (relay mutant survived) |
| 261226-220540-6ff674 | D6 (shapes 3-4), D7 (shape 5), D11 (shapes 1-2 take_logging), N7 (shape 6) |
| 261226-220541-a7a757 | D8: a shell through detent_cli::exec reading HOME (survived) |
| 261226-220542-7cd495 | D9: proc/self/environ as a literal's tail (survived) |
| 261226-220543-42a644 | N2: /proc/self/environ from two literals joined at run time (C2) |
| 261226-220544-e3fe6b | D11: the relay reads DETENT_RUNTIME_DIR (config_effective passes) |
| 261226-220545-a66567 | D11: the same, through test_release_imports (passes) |
| 261226-220546-6b33b0 | D10: a field under a shipped flavor's flag, against both bindings |
| 261226-223715-c301b1 | the architect's first P-probe run at Detent:2f367ba1 (superseded by 224209, 224212, 224221) |

## Round 3's rulings (moved in round 4)

- Round 3 (msg-1614): Docs CI builds nothing, so check_docs reads the closure's keys from the
  schema entries that name each key's flag (`flag(Inputs::x)` or `"--x"`), not from `inputs ROLE`.
- Round 3 (msg-1616): test_state_census's door sources are config.cc and config.hh (ConfigInputs,
  the variable's table, which every includer reads): a source reader cannot tell a header's
  constant from its use, so naming the `xdg_state_home` entry outside them is refused instead.
- Round 3: `commands` (help, version, detent's and detent-agent's commands) is a table list beside
  `all` that `Flag` accepts: the review's "help, version, set are in all already" does not hold
  (they are read before `check`, which must refuse them). GetInputs' daemonize, status and
  initialize_managed entries were unlisted (D6's shape): they go, and load reads them for
  AgentInputs only (check_get_args already refused them).
- Round 3: Argv and the `int main(int, char**)` declaration live in main.hh, not args.hh: a TU that
  includes args.hh and defines `int main()` (tests/detent_authority's, outside the set) would
  otherwise not compile.
- Round 3: p1b's main half is args_probes.sh's link check (a program's own main beside detent_cli's:
  `duplicate symbol '_main'`), not a mutant.sh job, which scores a build failure as no verdict.
  p4's patch is args_probe shape 19 (`Variable<Agent>` against `Args<Probe>`).
- Round 3: `fields(const S&)` returns `std::tie` of the bound members (the review's `fields(s,
  visit)`): the dumper binds the tuple, so its arity is checked twice and no visitor is written.
- Round 3: rule 4 refuses every `constructor`/`__constructor__` token outside comments and
  literals, not only inside `__attribute__`: an attribute built by a macro's argument is caught; the
  census found none at the head.
- Round 3: inputs.txt excludes the closure's four entries no lookup reads (authority and relay
  XDG_STATE_HOME, set's XDG_RUNTIME_DIR, the agent's DETENT_PRODUCER_CONFIG, set's own row).
- Round 3: the cited round-2 mutants are regenerated at the round's code (their hook is
  `detent_cli::program`); census_environment_object moves the door and S's variable read into
  environment.cc.
