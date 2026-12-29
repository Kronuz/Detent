# operator-input-doors: journal

State: waiting on jobs 261229-135841-da05a1 261229-135847-ad85f2 261229-135854-32d9dd 261229-135900-f23950 261229-135905-691c6c 261229-135910-6f033d 261229-135916-fd43f7 261229-135922-6e1db8 261229-135927-51f530 261229-135932-036f04 261229-135938-a3a296 261229-135942-3405ac 261229-135948-b5f923 261229-135953-c62ca3 261229-135959-5c560f 261229-140004-470e42 261229-140009-06bd1c 261229-140014-cdeeec 261229-140018-0fb86d 261229-140023-c0375f 261229-140027-60884b 261229-140031-d20f23 261229-140036-dc79c6 261229-140040-bccb49 261229-140045-4630ac 261229-140049-389df0 261229-140053-ec5e92 261229-140058-4ef3e3 261229-140102-f6d08d 261229-140107-b09dd0 261229-140111-36f72f 261229-140115-b5d98c 261229-140119-07be90 261229-140123-2da442 261229-140127-bfcb1c 261229-140132-50eace 261229-140136-89ed5c 261229-140141-ddc20d 261229-140146-97f7b5 261229-140150-4989e9
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 4 (D272, owner option A; review reviews/operator-input-doors-design.md at Detent:553244bc).
  Merged main (Detent:3e811910). Done: D19 and D20 (Detent:89027ffa), D17 1-4 and D16 2
  (Detent:818225e9), D13 and D16 1 (Detent:7e9659ef), C6 in freeze.md's limits (Detent:1b350242).
  - C6 classification (a part is C6 only where no lexical check is sound):
    | Part | Route | Ruling |
    |---|---|---|
    | D16 1 own main | an ordinary definition | defect, fixed: `defines main` |
    | D16 2a `CAT(constr, uctor)` (s8) | `##` pasting | C6: only the preprocessor makes the token |
    | D16 2b `mod_init_funcs` (s7) | a literal as written | defect, fixed: INIT_SECTION matches the type |
    | D17 1 `return"..."`, `EMPTY"..."` (s1, s2) | a literal as written | defect, fixed: lex reads a literal after any token |
    | D17 2 `"xproc/self/environ" + 1` (s3) | a literal as written | defect, fixed: any offset before a /proc entry; /dev's fd, stdin, tty anywhere |
    | D17 3 `"/proc\0"` (s4) | a literal as written | defect, fixed: a NUL ends each C string |
    | D17 4 `/dev/./fd/0`, `/dev//stdin` (s9, s10) | a literal as written | defect, fixed: `//`, `/./` collapse; `NAME/..` read folded and as written |
    | D17 5a `STR(/proc/self/auxv)` (s5) | `#` | C6 |
    | D17 5b `ROOT "oc/self/stat"` (s6) | a macro's literal joined | C6 |
    | D18 1 `*ConfigInputs::variables[2]` (m3) | an ordinary read | defect, to fix (Next 2) |
    | D18 2 entry named by `#x` (m6) | `#`, but the type can refuse the name after it | defect, to fix by the type (Next 2), not C6 |
    | D18 3 sources outside src/ | an ordinary read | defect, to fix (Next 2) |
  - D13 class, invariant: a function detent_cli befriends to hand out a private word is defined
    only by its owner object. Sites: main.hh:26 `::main` (argv), args.hh:182 `exec` (Forwarded),
    args.hh:142 `testing::text` (a refusal), main.hh:27 `testing::argv` and testing.hh:20-21
    `words`, `args` (a test's words). Each a `defines` line (imports.txt, after `_NSGetArgc`);
    the testing functions are also doors only the dumper references. Not sites: `start`
    (main.hh:29; a TU that can name Argv includes its definition, a redefinition; a specialization
    is C1), the class friends (args.hh:67, 106, 122, 141, 154, 346, 377; C1), config.hh:77
    `read_state_dir` and `Environment::read` (receive a Host or a name, no operator word).
    Tests: test_path_pattern's DEFINES cases; mutants defines_exec, defines_testing_text,
    defines_main (expect `defines (main|detent_cli::exec|detent_cli::testing::text) by`).
  - D19: mutant.sh PATCH TEST [EXPECT]: every FAIL line must match EXPECT, else no verdict. The
    five patches insert a `[[gnu::used]]` block after `#include <vector>` (no getenv, no
    unclassified symbol). Generator: home .scratch/detent/operator-input-doors/make_mutants.py
    (rerun it after any relay main.cc change: `python3 make_mutants.py WORKTREE [NAMES]`).
  - Probes 261229-125308-6ea944 and 261229-131152-d03648 were cancelled unrun (head moved, not
    cited in Evidence); 261229-131615-92c714 at Detent:e325e3a7 replaces them (build, args_probes clang++, imports, imports_names,
    config_effective, config_selftest, state census, agent_cli).
  - D14 (Detent:6a308682): inputs ROLE prints `command` and `positional` entries; inputs.txt
    excludes each answer, command word and positional by reason. Sites: relay, authority, agent,
    get commands; get's and set's (and agent's, via SetInputs) positionals. Tests: mutants
    commands_value, positional_added (test_release_config_effective).
  - D18 (Detent:4c2a395a): ConfigInputs::locations (no token accepts it); Variable's consteval
    ctor refuses a location name or a NUL in any table (kLocationVariables, args.hh); census
    objects from the deps log, sources incl. pinned (`_deps`), args.hh a door source (it spells
    the names). Tests: args_probe shapes 27 (m3, by index), 28 (m6, `#x`), 29 (NUL).
  - D15 (Detent:bec19066): program() goes; detent_image (src/CMakeLists.txt) names each image's
    main.cc, namespace, table once; detent_cli_main compiles detent_cli/main.cc into the image,
    which includes the process part and calls start<TABLE>(Argv, NS::configure, NS::run,
    NS::refuse); run/refuse are declared in each process namespace. The dumper's DETENT_TABLE_*
    come from the same function. Site 2: start requires ProgramTable (hands_to lists
    ConfigInputs). Tests: shape 30, mutant image_table_spy. Not more than the per-image main
    object: no new mechanism (D272 holds).
  - Mutants (Detent:d78d3fc3): the 9 program()-hooked relay mutants rehooked into run (home
    .scratch/detent/operator-input-doors/rehook.py); make_mutants.py also writes the D14/D15
    mutants, five imports.py reverts and reader_shapes (m4 less s5, s6, s8). D22 census rows and
    freeze.md row 310 refreshed; D21 by the census's deps-log objects.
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

1. Read probe 261229-131615-92c714 whole: a build or args_probe error is fixed first; a
   `defines main` or door FAIL on `IMAGE:detent_cli/main.cc.o` (the main object compiles the process
   part) names an owner key to add to imports.txt; a coverage FAIL names an inputs.txt exclusion.
2. Commit State "ready for review", then the round's jobs at that head (each its own build dir):
   args_probes clang++ and g++-16 (A1); binding probes and `differential.sh` with
   `--ref BASE=/Users/kronuz/code/Kronuz/Detent@b3286931d9ee` (A5); `campaign verify` suite (A1-A3);
   test_set (A3); every A2 mutant with EXPECT (mutant.sh PATCH TEST EXPECT):
   - imports_stdin `door (stdin|__stdinp) referenced by`; p3_proc_path_join, p3_proc_root_join
     `file /proc spelled by src/detent_relay/main.cc`; p6_exec_shell `door detent_cli::exec
     referenced by`; p1b_constructor `init constructor spelled by src/detent_relay/main.cc`;
   - defines_exec, defines_testing_text, defines_main `defines (main|detent_cli::exec|detent_cli::testing::text) by`;
   - commands_value `coverage: relay's command --review-secret has no row`; positional_added
     `positional EXTRA has no row`; image_table_spy `coverage: relay's flag --spy has no row`
     (all test_release_config_effective);
   - reader_* (test_release_imports_names): literal_after_identifier `(return|EMPTY)"/proc`;
     offset_anchor `in '.*x(proc|dev)/`; nul_split `"/proc\\0`; separator_collapse
     `/dev/(fd|stdin) in`; mod_init_funcs `FAIL init in .*mod_init_funcs`; reader_shapes
     (test_release_imports) `(file /proc|init mod_init_funcs) spelled by src/detent_relay/main.cc`;
   - round 3's other 16 as before (Evidence A2). Then commit State "waiting on jobs", push (CI, A4).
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
| A1 | round 4 at Detent:5d0f6985 (code d0d845b5), pending: 261229-135841-da05a1 (args_probes clang++), 261229-135847-ad85f2 (g++-16); suite 261229-140150-4989e9 |
| A2 | pending, mutant.sh with EXPECT: imports_stdin 261229-135916-fd43f7, p3_proc_path_join 261229-135922-6e1db8, p3_proc_root_join 261229-135927-51f530, p6_exec_shell 261229-135932-036f04, p1b_constructor 261229-135938-a3a296, defines_exec 261229-135942-3405ac, defines_testing_text 261229-135948-b5f923, defines_main 261229-135953-c62ca3, commands_value 261229-135959-5c560f, positional_added 261229-140004-470e42, image_table_spy 261229-140009-06bd1c, reader_literal_after_identifier 261229-140014-cdeeec, reader_offset_anchor 261229-140018-0fb86d, reader_nul_split 261229-140023-c0375f, reader_separator_collapse 261229-140027-60884b, reader_mod_init_funcs 261229-140031-d20f23, reader_shapes 261229-140036-dc79c6; round 3's: x7 261229-140040-bccb49, x8 261229-140045-4630ac, x9 261229-140049-389df0, x10 261229-140053-ec5e92, getenv_outside_owner 261229-140058-4ef3e3, proc_self_files 261229-140102-f6d08d, proc_pid_environ 261229-140107-b09dd0, proc_self_auxv 261229-140111-36f72f, proc_unlisted 261229-140115-b5d98c, dev_fd 261229-140119-07be90, nsgetargv 261229-140123-2da442, logger_constructor 261229-140127-bfcb1c, p3a_proc_tail 261229-140132-50eace, p3_proc_directory 261229-140136-89ed5c, p3_proc_append 261229-140141-ddc20d, census_environment_object 261229-140146-97f7b5; suite 261229-140150-4989e9; imports_getauxval is CI arm64's |
| A3 | pending: suite 261229-140150-4989e9 (the golden); fails without 261229-135910-6f033d (logging_flag_added); test_set 261229-135905-691c6c |
| A5 | pending: 261229-135854-32d9dd (binding probes), 261229-135900-f23950 (differential, --ref BASE=Detent@b3286931d9ee) |
| A4 | CI on the push of the branch head |

Probe 261229-131615-92c714 at Detent:e325e3a7 (no criterion): built; args_probes clang++ 30 of 30
shapes, the control and the two-mains link pass; test_release_imports (defines main's new owners, no
door FAIL on a main object), _names, config_effective, config_selftest, agent_cli pass;
test_state_census timed out at 120 s (it now lexes pinned sources), bound raised to 600 s at
Detent:d0d845b5; probe 261229-135341-feb063 there: the census passes in 109 s.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Round 4: a part of D16-D18 cites C6 only where its spelling exists only after the preprocessor
  (`#`, `##`, a macro's literal joined); a literal or token as written is read, so its misses are
  fixed. D18 2 (`#x`) is fixed by the type, which the compiler checks after `#`.
- Round 4: the `defines` line is the import list's existing per-object rule over defined symbols
  (the review's D13 fix), not a new mechanism; it reads weak definitions too.
- Round 4: `/dev/fd`, `/dev/stdin` and `/dev/tty` are matched at any offset, so the test case
  `"xdev/fd"` now is spelled (a stricter check, D152). `NAME/..` is read both folded and as
  written: the kernel folds `..` after a symlink (`/dev/fd/..` is `/proc/self`).
- Round 4: the reviewer's C6 shapes (s5, s6, s8) are test_path_pattern cases asserting the miss, so
  the limit is stated by value.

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
