# operator-input-doors: journal

State: waiting on jobs 261227-005216-1e1167 261227-005220-e0206a 261227-005223-db0672 261227-005226-403275 261227-005229-ebf57f 261227-005232-e24cda 261227-005234-df7e2c 261227-005237-a4b3c3 261227-005240-9b3157 261227-005243-9a42e1 261227-005247-12dbb2 261227-005250-4ec0b1 261227-005252-21bf36 261227-005255-013aab 261227-005258-15f94f 261227-005301-e4265c 261227-005303-15085d 261227-005306-bf8c61 261227-005308-9e3613 261227-005311-f6fe82 261227-005314-68c874 261227-005317-5f503f 261227-005320-1d6b0b 261227-005322-7f84a0 261227-005325-ffbd93 261227-005328-617901 261227-005330-fe6665 261227-005333-5c183f
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

## Next

1. Round 3's evidence at Detent:67063e9f (Evidence, once queued). CI run 52067834015 at
   Detent:8913e3e6: Linux x86_64 gcc and clang green; arm64 failed only test_release_imports on
   getauxval's owners, now listed (Detent:67063e9f). imports_getauxval's kill is Linux's only (no
   getauxval on macOS): CI's arm64 job, not a local job.
2. Local runs at the round's tree (not evidence): args_probes 29 of 29 PASS on clang++ and g++-16,
   binding_probes 74 of 74, the import census clean (no initializer spelled; `file /proc` only by
   src/detent_agent/main.cc; `detent_cli::exec` referenced only by detent's main.cc), 16 targeted
   tests passed (config_effective, imports, operator, state_census, authority_daemon_stop...).
3. For the lead: about 45 mutant patches of landed quests no longer apply (round 2's note).

## Blocked on

Nothing. msg-1614 and msg-1616 (the lead widened the set by tests/docs/check_docs.py and
tests/detent_agent/test_state_census.py): both edits are Detent:67063e9f; check_docs reports 27 of
27 gaps listed, 0 stale, and the state census passes over 139 objects. getauxval's owners came from
CI's Linux arm64 census, as review 3.4 says. msg-1 (lead, test_set.py's case root): fixed in round
2, Detent:57ac9fc5. msg-1607 and msg-1573: answered earlier.

## Evidence

Jobs prove criteria by their tags (`--for A1`); a row cites only what proves its criterion.

| Criterion | Evidence |
|---|---|
| A1 | at Detent:67063e9f (pending): 261227-005216-1e1167 (clang++), 261227-005220-e0206a (g++-16); suite 261227-005333-5c183f |
| A2 | at Detent:67063e9f (pending): suite 261227-005333-5c183f; fails without: 261227-005229-ebf57f (imports_x7_launch_shell), 261227-005232-e24cda (imports_x8_config_from_env), 261227-005234-df7e2c (imports_x9_setlocale), 261227-005237-a4b3c3 (imports_x10_dependency_environ), 261227-005240-9b3157 (imports_getenv_outside_owner), 261227-005243-9a42e1 (imports_proc_self_files), 261227-005247-12dbb2 (imports_proc_pid_environ), 261227-005250-4ec0b1 (imports_proc_self_auxv), 261227-005252-21bf36 (imports_proc_unlisted), 261227-005255-013aab (imports_dev_fd), 261227-005258-15f94f (imports_nsgetargv), 261227-005301-e4265c (p1b_constructor), 261227-005303-15085d (logger_constructor), 261227-005306-bf8c61 (p6_exec_shell), 261227-005308-9e3613 (imports_stdin), 261227-005311-f6fe82 (p3a_proc_tail), 261227-005314-68c874 (p3_proc_directory), 261227-005317-5f503f (p3_proc_path_join), 261227-005320-1d6b0b (p3_proc_root_join), 261227-005322-7f84a0 (p3_proc_append), 261227-005325-ffbd93 (census_environment_object); imports_getauxval is CI arm64's |
| A3 | at Detent:67063e9f (pending): suite 261227-005333-5c183f (the golden); fails without 261227-005328-617901 (logging_flag_added); msg-1: test_set 261227-005330-fe6665 |
| A5 | at Detent:67063e9f (pending): 261227-005223-db0672 (binding probes, five flavors), 261227-005226-403275 (differential.sh) |
| A4 | CI on the push of the branch head (code at Detent:67063e9f) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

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
- Rulings of rounds 1-2: operator-input-doors-history.md.
