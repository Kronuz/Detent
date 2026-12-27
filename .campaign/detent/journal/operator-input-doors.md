# operator-input-doors: journal

State: working (round 3: CI run 52067834015 at Detent:8913e3e6 names getauxval's Linux owners)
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

1. CI run 52067834015 at Detent:8913e3e6: read its Linux jobs' test_release_imports FAIL lines
   (`door getauxval referenced by X`), add the owners to imports.txt, fix anything else Linux finds,
   commit, State "ready for review", then .scratch/operator-input-doors/submit.sh (A1 args probes on
   both compilers, A2 the 21 import mutants and the suite, A3 logging_flag_added and msg-1's
   test_set, A5 binding probes and differential.sh), then State "waiting on jobs". The first queue
   (261227-001605 to -001707) was cancelled at once to wait for CI; 261227-001605-794c20 (A1
   clang++) had passed at 8913e3e6.
2. Local runs at the round's tree (not evidence): args_probes 29 of 29 PASS on clang++ and g++-16,
   binding_probes 74 of 74, the import census clean (no initializer spelled; `file /proc` only by
   src/detent_agent/main.cc; `detent_cli::exec` referenced only by detent's main.cc), 16 targeted
   tests passed (config_effective, imports, operator, state_census, authority_daemon_stop...).
3. For the lead: about 45 mutant patches of landed quests no longer apply (round 2's note).

## Blocked on

- msg-1614 (check_docs.py, D12c) and msg-1616 (test_state_census.py's LITERALS onto the source
  reader): edits outside the file set; Docs CI stays red until the first lands.
- getauxval's owners: Linux only. The doors have no owner at the round's head; CI's Linux jobs name
  each referencing object (crc32c's inline `cpu_has_hardware` and sha256_arm.cc on arm64, libgcc's
  lse-init for `__getauxval`), and a follow-up commit lists them. imports_getauxval's kill is Linux's
  too (no getauxval on macOS); a local mutant.sh run gives no kill.

Earlier: msg-1 (lead, test_set.py reads the case root's path): fixed as the class, Detent:57ac9fc5;
its fails-without at the base and the run at the head in the slot named "refused" are in Evidence.
msg-1607 (lead: widen the set by tests/detent_agent/test_private_config.cc): sent, open. msg-1573:
answered by using it.

## Evidence

Jobs prove criteria by their tags (`--for A1`); a row cites only what proves its criterion.

| Criterion | Evidence |
|---|---|
| A1 | at Detent:f47f9d0b (passed): 261226-210314-1b2a78 (clang++), 261226-210317-10fe5a (g++-16) |
| A2 | at Detent:f47f9d0b (passed): suite 261226-210404-ebc2c1; fails without: 261226-210319-1c5ffe (X7), 261226-210321-6e710f (X8), 261226-210323-ced786 (X9), 261226-210325-9f5868 (X10), 261226-210328-105fdd (getenv outside its owner), 261226-210330-a1f994 (proc_self_files), 261226-210332-cd356f (proc_pid_environ), 261226-210334-6eef23 (proc_self_auxv), 261226-210336-f29a4d (proc_unlisted), 261226-210338-f3aebd (dev_fd), 261226-210340-df4291 (nsgetargv), 261226-210343-410696 (census_environment_object) |
| A3 | at Detent:f47f9d0b (passed): suite 261226-210404-ebc2c1 (the golden, test_release_config_effective); fails without 261226-210345-3c57b4 (logging_flag_added); msg-1: test_set in slot detent-operator-input-doors-refused 261226-210402-0d9c2c; fails without at Detent:90f1fe5c: 261226-153618-a8551d, 261226-153625-b951e8, 261226-153632-c4f7b1 |
| A5 | at Detent:f47f9d0b (passed): 261226-210358-78d82b (binding probes, both flavors), 261226-210400-eb08ea (differential.sh against the branch base 3d6ca952) |
| A4 | CI on the push of the branch head (code at Detent:f47f9d0b; journal commits after it) |

Superseded by round 2 (examined, passed at Detent:d29c6948): suite 261226-200617-8829ce, A1
6574ac/17b81f, A2 7a5c82 16b3b4 fc8bef 516ff4 1d2564 efbdcd 6f47b9 2a5409 09295c, A3 251e1c
a09456, A5 7f07e2 29dd4d; 261226-200709-b0c896 (probe, failed: the correctness reviewer's
vectors, only --version lines differ). The design review's probes at d29c6948: 83f244 (failed),
966c69 (survived), 812edd (failed): the findings, D1-D4. Older: see the history file.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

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
