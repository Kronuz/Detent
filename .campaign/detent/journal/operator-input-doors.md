# operator-input-doors: journal

State: working (round 3, A5: the relay and the authority are done; the agent and the reporting seam remain, Next 1-3)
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

1. The agent (main.cc run, both builds): `variant<Answer, ...>` with one struct per mode: detent's
   get (GetArgs' flags as a Request, Settings, and prepared_reader/publisher/mapping_bytes computed
   on today's conditions only: the publisher only for a prepared read, review r2 section 4),
   detent set's exec (the Forwarded words), detent-agent's set (SetArgs), --status, the daemon
   (managed_run). g_host/g_settings go: run's functions read the struct (the Host in it, as the
   authority's Configured). Keep the order of refusals (the authority's configure shows how). Then
   main.hh's interim form goes. The authority's probe passed but the stale object (Evidence, A5 row).
2. The reporting seam: observe_inputs and input_observer (json_fields_internal.hh), its calls in
   logging.cc (kSpellings, kLoggerVariables), detent_cli/config.cc (kConfigVariables,
   kStateVariables, kRuntimeVariables, searched_path), agent config.cc's "value" report; the
   dumper's `observed` and config_dump.py's coverage read the tables' `all` and Variable instead.
   With kStateVariables gone, config.cc still holds XDG_STATE_HOME through the door's table.
3. Jobs at the round's head: the suite `--for A2,A3` (`campaign verify`); A1 probes (clang,
   g++-16); the A2 mutants as `--fails-without` (x7, x8, x9 regenerated at Detent:6d77bbab; check
   each still applies, `git apply --check`, after the agent and the seam) and getenv/x10;
   census_environment_object `--fails-without` with test_state_census (applies at 6d77bbab;
   regenerate if config.cc moves); A5: a compile probe per struct (a field added without its dump
   line fails, like tests/detent_cli/args_probe: relay Settings/HostSettings, authority Request,
   Location, LoggingWords, Settings, the agent's) and differential.sh `--for A5`; then push and CI (A4).
4. For the lead: about 45 mutant patches of landed quests no longer apply (see round 2's note);
   a rerun gives 126, never a kill. tests/detent_authority/test_founding_mutant_parse_lookup.patch
   (outside the set) is one: it names run(host, vector) and process::parse.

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
