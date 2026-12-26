# operator-input-doors: journal

State: working (round 3: the agent and the seam are done; probe 261226-172747-00fded, then the round's jobs, Next 1)
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

## Next

1. Probe 261226-172747-00fded (the agent at Detent:b93108e2: build, agent/set/get/release/census/
   cli/state_door/authority/relay tests). Then a probe at the head (the seam, Detent:81e95515,
   mutants 7cd..., doc d14576b1) with test_release_config_effective (the golden: config_path is a
   field now, printed for every role; a set row with HOME and XDG_CONFIG_HOME unset would now
   print `process.config_path=` where it printed nothing) and binding_probes.py.
2. Round jobs at the head: suite `--for A2,A3` (`campaign verify`); A1 probes (clang, g++-16); A2
   mutants `--fails-without` (x7, x8, x9, x10, getenv_outside_owner: test_release_imports);
   census_environment_object `--fails-without` with test_state_census; A5: binding_probes.py
   (configure with CMAKE_EXPORT_COMPILE_COMMANDS=ON, build release_config_dump, run it) and
   differential.sh, `--for A5`. Then push (`GH_TOKEN=$(gh auth token --user Kronuz) git push`), CI (A4).
3. For the lead: about 45 mutant patches of landed quests no longer apply (round 2's note); a rerun
   gives 126, never a kill. tests/detent_authority/test_founding_mutant_parse_lookup.patch (outside
   the set) is one: it names run(host, vector) and process::parse. Of release/compat's, this round
   regenerated census_environment_object, imports_getenv_outside_owner, system_publisher and
   logging_flag_added; get_*/launch_*/managed_run_*/start_* name the old g_settings, launch_plan
   and vector shapes and stay stale.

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
| A1 | at Detent:2327590b (pending): 261226-160312-835d73 (clang), 261226-160316-25ae83 (g++-16) |
| A2 | at Detent:2327590b (pending): suite 261226-160308-6db9e9; fails without, regenerated: 261226-160319-0aa229 (X7), 261226-160322-62faac (X8), 261226-160326-6b8b91 (X9), 261226-160330-f241e7 (X10), 261226-160334-db8477 (getenv outside its owner). Round 1, at Detent:75ab0175: suite 261226-151432-209d68 (passed); fails without (hold until imports.py changes): 261226-102355-035b2c (X7), 261226-102358-a6f871 (X8), 261226-102400-1da972 (X9), 261226-102403-be029b (X10), 261226-102405-4994cc (getenv outside its owner) |
| A3 | at Detent:2327590b (pending): suite 261226-160308-6db9e9 (the golden is test_release_config_effective in it); msg-1 at Detent:75ab0175: suite 261226-151432-209d68 (passed), test_set in slot detent-operator-input-doors-refused 261226-151420-b4f778 (passed); fails without at Detent:90f1fe5c: 261226-153618-a8551d (message_identity, 16 checks fail), 261226-153625-b951e8 (run_raw: 3, set_then_get, no_credential, sibling), 261226-153632-c4f7b1 (finish_raw: planted_state); probe 261226-153520-44700d (the base in the refused slot: 8 checks fail, as relay's suites did) |
| A5 | round 3; probes (not evidence): 261226-163152-721222 (the relay, at Detent:09877ac4: 42/43) and 261226-164632-2d8f84 (the authority, at Detent:d6d986fa: 104/105), each failing only test_state_census on a stale environment.cc.o left in the slot's build dir (the source went at 7fe202c3); 261226-171432-49fec8 deleted that one object and the census passed (1/1); probe differential.sh at round 2 vs main 261226-160336-2d6759 (not evidence); control probe 261226-102407-c65b6e (BASE=main, not evidence, passed) |
| A4 | CI at the round 1 increment (pushed) |

Cancelled by the tool: 261226-164433-4ff9b5 (the authority probe at 0da6271e, superseded as I committed past it uncited; resubmitted as 2d8f84), 261226-151415-6e6617 (base fails-without; its test is the fix, see Doing).
Examined: 261226-102352-a17dfd (suite at Detent:64f2f889, passed; superseded by the list's change),
CI run 51974915713 (failed: test_release_imports only, folded in).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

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
