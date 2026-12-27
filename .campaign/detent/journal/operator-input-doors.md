# operator-input-doors: journal

State: working: fix round 2 of the design review (D1-D4), probe 261226-205540-b81c28 at Detent:5f01aa80
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix round 2 (design review Detent:d29c6948, D1-D4; the class, not the instance). Table first:
  freeze.md "Doors of operator input" (Detent:8673060d), every route x what stops it or a named
  limit. Then Detent:cfebf6fe, 5f01aa80. Classes and sites:
  D1 "the program's words reach only the tables it names": `as<Other>()` requires
  `Table::hands_to::holds<Other>` (sites: relay, authority Inputs, AgentInputs {Config, Set},
  GetInputs, SetInputs, all {Config}); `Entry`'s constructor consteval (a run-time entry in any
  table). Shapes 12 (as<Spy>), 13 (run-time entry).
  D2 "no template a file can specialize reads words": Forwarded's one friend is `exec`; shape 14.
  Refusal text, specializations of detent_cli templates, an Args' bytes: named limits in the table.
  D3 "a /proc path in any spelling": `file PATH` lines are paths (path_pattern: after `/` or at a
  string start, to `/` or NUL; a bare one-word name is an identifier); `file /proc` (owner
  detent-reader main.cc), `file /dev/fd`; the leaf lines go. Sites: absolute, `//`, `/dev/../proc`,
  relative to `/`, a /proc dir for openat, /dev/fd/..: test_release_imports_names (26 values);
  mutants imports_proc_unlisted (the reviewer's), imports_dev_fd, imports_nsgetargv.
  `__getauxval` joins getauxval as a named limit.
  D4 narrowed: the compiler binds configure's result and its inner structs; loader structs are
  the census's and the golden's (freeze.md census note). Flavor: reader_bindings.cc (OBJECT lib,
  every build) binds Get, Settings<GetInputs>, ExecSet with DETENT_READER; binding_probes.py
  probes a READER_ONLY field in each (first error a binding's in reader_bindings.cc).

## Next

1. Read probe 261226-205540-b81c28 whole; fix; then the round's evidence at the head (A1 probes
   both compilers, A2 mutants incl. the three new, names test in the suite, A5 binding probes and
   differential), State "ready for review", push, State "waiting on jobs".
2. For the lead: about 45 mutant patches of landed quests no longer apply (round 2's note); a rerun
   gives 126, never a kill. Of release/compat's, get_*/launch_*/managed_run_*/start_* name the old
   g_settings, launch_plan and vector shapes and stay stale.

Per finding, its confirming job: F1 261226-200634-6574ac (clang++) and 261226-200636-17b81f (g++-16),
args_probe shapes 7-11, with test_set_sources in suite 261226-200617-8829ce; F2
261226-200652-efbdcd (the reviewer's patch as mutant), 261226-200654-6f47b9, 261226-200657-2a5409;
F3 261226-200705-7f07e2 (binding_probes.py, 18 structs). Before the fix: 261226-193106-53de94 (F1
compiles), 261226-193022-cd1cc8 (F2 survives), 261226-193013-eea82c (F3 compiles).
Probe (not evidence): 261226-200709-b0c896, the reviewer's differential vectors at the fix.

## Blocked on

Nothing. msg-1 (lead, test_set.py reads the case root's path): fixed as the class, Detent:57ac9fc5
(Doing, msg-1 entry); its fails-without from a checkout named "refused" at the base and the run
at the head in the same slot are in Evidence. msg-1607 (lead: widen the set by tests/detent_agent/test_private_config.cc, F1's one-line Host edit): sent, open. msg-1573 (file set extension): answered by using it; tests/detent_authority/CMakeLists.txt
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
| A1 | at Detent:d29c6948 (pending): 261226-200634-6574ac (clang++), 261226-200636-17b81f (g++-16) |
| A2 | at Detent:d29c6948 (pending): suite 261226-200617-8829ce; fails without: 261226-200639-7a5c82 (X7), 261226-200641-16b3b4 (X8), 261226-200644-fc8bef (X9), 261226-200646-516ff4 (X10), 261226-200649-1d2564 (getenv outside its owner), 261226-200652-efbdcd (imports_proc_self_files), 261226-200654-6f47b9 (imports_proc_pid_environ), 261226-200657-2a5409 (imports_proc_self_auxv), 261226-200700-09295c (census_environment_object, test_state_census) |
| A3 | at Detent:d29c6948 (pending): suite 261226-200617-8829ce (the golden is test_release_config_effective in it); fails without 261226-200702-251e1c (logging_flag_added); msg-1: test_set in slot detent-operator-input-doors-refused 261226-201030-a09456 (pending; rerun of 261226-151420-b4f778); fails without at Detent:90f1fe5c: 261226-153618-a8551d, 261226-153625-b951e8, 261226-153632-c4f7b1; probe 261226-153520-44700d |
| A5 | at Detent:d29c6948 (pending): 261226-200705-7f07e2 (binding_probes.py: 18 structs), 261226-200708-29dd4d (differential.sh against the branch base 3d6ca952) |
| A4 | CI on the push of Detent:d29c6948 |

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
