# operator-input-doors: journal

State: ready for review
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

- Fix round 1 of the correctness review (Detent:e7826b56, CHANGES; F1-F3 blocking), at
  Detent:d6ba6414 after merging main. F1, invariant "no word and no argv[0] is read outside the
  table": sites (1) `split().positionals` (now `Split::positional(entry)` over `Table::positionals`,
  `Kind::positional` entries GetInputs::name, SetInputs::name/definition, `check_positionals`
  refuses a word more by name; no `split` without positionals), (2) `Forwarded == vector` (gone;
  test_set_sources reads launch and set words from a recorder run as the agent), (3)
  `Host::executable` (gone; `Host::live()`). Tests: args_probe.cc shapes 7-11 (split without
  positionals, split's words compared, bound and indexed, Forwarded compared, host.executable),
  test_set_sources' positional and recorder checks. F2, invariant "argv and the environment are
  read only through a door": sites /proc/self/cmdline, /proc/self/environ, computed /proc/%d/environ,
  /proc/self/auxv (AT_EXECFN): imports.txt `file` lines, imports.py scans own and pinned objects
  for the NUL-terminated name; mutants imports_proc_self_files (the reviewer's patch),
  imports_proc_pid_environ, imports_proc_self_auxv (archive member). Chosen: the check, not a
  stated miss; getauxval, syscall, run-time-built names and toolchain objects are named misses in
  the doc. F3, invariant "a configure result's struct, and each inside one, is bound whole": sites
  detent_logging::Settings (put_logging), Host (dump_host), ExecSet (set_configured), ManagedRun
  and ManagedSettings (agent role); each added to binding_probes.py (18 structs). N2: doc line
  reworded. N1, N3: not folded (outside the findings' classes). N4, N5: pre-existing on main, left.
  Probe 261226-195256-b6b44e (passed, but test_reader_capacity built stale: its `host.executable` read, fixed at Detent:b3a7c672).

## Next

1. Read the round 3 jobs at Detent:e7826b56 (Evidence) whole; fold in any failure; paste
   `campaign brief`'s table. CI on the push (A4).
2. For the lead: about 45 mutant patches of landed quests no longer apply (round 2's note); a rerun
   gives 126, never a kill. tests/detent_authority/test_founding_mutant_parse_lookup.patch (outside
   the set) is one: it names run(host, vector) and process::parse. Of release/compat's, round 3
   regenerated census_environment_object, imports_getenv_outside_owner, system_publisher and
   logging_flag_added; get_*/launch_*/managed_run_*/start_* name the old g_settings, launch_plan
   and vector shapes and stay stale.

Round 3's probes (not evidence): 261226-172747-00fded (the agent at Detent:b93108e2: 119/119);
261226-173807-a656e1 (the build stopped at test_reader_capacity.cc, so its 34 passes ran stale
binaries; load_file split, Detent:ab699e64); 261226-175907-2e6abb (built, 39/39 with the golden;
binding probes 8/13, five misfired on brace initializers, fixed at Detent:0b2e7051).

## Blocked on

Nothing. msg-1 (lead, test_set.py reads the case root's path): fixed as the class, Detent:57ac9fc5
(Doing, msg-1 entry); its fails-without from a checkout named "refused" at the base and the run
at the head in the same slot are in Evidence. msg-1573 (file set extension): answered by using it; tests/detent_authority/CMakeLists.txt
is in the set since canonical-digest-removal landed.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

Probes examined (not evidence): 261226-085942-ceec0f, the macOS census (passed; its names had
the operator= bug, rerun locally); 261226-085224-65981b, the control (failed: auth-none, see
Doing). Cancelled: 261226-084307-eaf114, 261226-085200-449594 (head moves), 261226-085238-89ce4b
(ran an imports.py without --image).

| Criterion | Evidence |
|---|---|
| A1 | at Detent:e7826b56 (pending): 261226-182134-1f6a54 (clang), 261226-182136-38cfa8 (g++-16) |
| A2 | at Detent:e7826b56 (pending): suite 261226-182120-a1a0a9; fails without: 261226-182138-cb2cb8 (X7), 261226-182140-f2d352 (X8), 261226-182142-c4ca00 (X9), 261226-182145-abf325 (X10), 261226-182147-a9e87c (getenv outside its owner), 261226-182149-f59ab0 (census_environment_object, test_state_census) |
| A3 | at Detent:e7826b56 (pending): suite 261226-182120-a1a0a9 (the golden is test_release_config_effective in it); fails without 261226-182151-fdb286 (logging_flag_added: coverage lists LoggingWords); msg-1 at Detent:75ab0175: suite 261226-151432-209d68 (passed), test_set in slot detent-operator-input-doors-refused 261226-151420-b4f778 (passed); fails without at Detent:90f1fe5c: 261226-153618-a8551d, 261226-153625-b951e8, 261226-153632-c4f7b1; probe 261226-153520-44700d |
| A5 | at Detent:e7826b56 (pending): 261226-182153-025a4a (binding_probes.py: 13 structs), 261226-182155-1cdae0 (differential.sh against main) |
| A4 | CI at the round 1 increment (pushed) |

Cancelled by the tool: 261226-164433-4ff9b5 (the authority probe at 0da6271e, superseded as I committed past it uncited; resubmitted as 2d8f84), 261226-151415-6e6617 (base fails-without; its test is the fix, see Doing).
The correctness review's probes at Detent:e7826b56 (examined): 261226-193013-eea82c (failed: F3,
logging Settings with a field more compiles), 261226-193021-8672f2 (failed: only the version line's
commit differs, 6 of 146; the reviewer's reading), 261226-193022-cd1cc8 (F2's survivor),
261226-193106-53de94 (F1's shapes compile).
Examined: 261226-102352-a17dfd (suite at Detent:64f2f889, passed; superseded by the list's change),
CI run 51974915713 (failed: test_release_imports only, folded in).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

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
- Stale mutants regenerated: only those this quest's criteria cite (imports_getenv_outside_owner,
  imports_x7, x8, x9); x10 patches the logger's _deps source and still applies.
