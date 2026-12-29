# operator-input-doors: journal

State: working (round 4, D272: D13-D20; D14, D15, D18 and the jobs remain)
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
  - Probe (not evidence) 261229-125308-6ea944 at Detent:7e9659ef: test_release_imports and _names,
    to check the `defines` owner keys and `nm -g --defined-only` before the round's jobs.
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

1. Read probe 261229-125308-6ea944 whole: a `defines` FAIL at the head means an owner key is wrong
   (fix imports.txt by the FAIL's key); a setup FAIL means nm's flags. Then D14: config_dump.cc's
   closure() (:605-633) prints `commands` and `positionals` entries too; inputs.txt excludes by
   reason the answers (help, -h, --version) and each command word or positional it does not
   freeze. Sites: every table with `commands` (relay main.cc:80, authority main.cc:103, the agent's
   and detent's) and with `positionals` (SetInputs, GetInputs). Tests: the review's
   m2_commands_value and a positional-read patch, each through test_release_config_effective.
2. D18 (type, then census): ConfigInputs (config.hh:108-112) moves the four location variables
   out of `variables` into a list the closure prints and no token accepts (`locations`);
   Variable's consteval constructor (args.hh:130) refuses any table's entry whose name is a
   location variable. m3 and m6 become args_probe must-not-compile shapes (clang++, g++-16).
   test_state_census.py reads every own and pinned source of each object from Ninja's deps (as
   imports.Sources), not src/ only (:105), and its objects from the deps log (D21).
3. D15 site 1, the design I recommend: program() goes. Each image compiles detent_cli/main.cc
   itself with its namespace (`target_compile_definitions(IMAGE PRIVATE
   DETENT_IMAGE=detent::relay::process DETENT_IMAGE_HEADER=...)`), and main is
   `start(Argv(argc, argv), NS::configure, NS::run, NS::refuse)`; run and refuse move into NS with
   external linkage. The dumper deduces each role's table from `&NS::configure`'s parameter
   (`Args<T>`), the role-to-NS list generated once by CMake for both. An overloaded configure is
   ambiguous in both. `defines main`'s owners become each image's main object; regenerate every
   relay mutant after (make_mutants.py; defines_main calls program()). Site 2: start
   static_asserts that Table's closure lists ConfigInputs, since the location functions' callers
   (founding.cc, producer.cc, managed_host.cc, outside the set) run after configure, where A5
   forbids Args. Test: m2b as a must-not-compile shape or killed mutant; a table without
   ConfigInputs as an args_probe shape. If this needs more than the per-image main object, it is
   a new mechanism: write Blocked on and stop (D272).
4. Reader-revert mutants (patches of imports.py, through test_release_imports_names, each with its
   EXPECT): the literal-after-identifier guard, the any-offset anchor, the NUL split, the
   separator collapse, mod_init_funcs; and the review's m4 relay patch minus s5, s6, s8 through
   test_release_imports.
5. The round's jobs at one head: args_probes (clang++, g++-16; A1), binding probes and
   `differential.sh --ref BASE=/Users/kronuz/code/Kronuz/Detent@$(git merge-base main HEAD)` (A5;
   b3286931d9ee now), the suite and test_set (A3), every A2 mutant with EXPECT: imports_stdin
   `door (stdin|__stdinp) referenced by`, p3_proc_path_join and p3_proc_root_join `file /proc
   spelled by src/detent_relay/main.cc`, p6_exec_shell `door detent_cli::exec referenced by`,
   p1b_constructor `init constructor spelled by src/detent_relay/main.cc`, the defines_* above,
   plus round 3's other 16. Then push (CI, A4).
6. Nits D21 (mutant.sh `ninja -t cleandead`) and D22 (freeze.md:247-284, :310; main.hh:12, :27).
7. For the lead: about 45 mutant patches of landed quests no longer apply (round 2's note).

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
| A5 | round 3 at Detent:67063e9f: 261227-005223-db0672 (binding probes, passed); 261227-005226-403275 failed in setup (no --ref BASE, D20); the review's 261227-011718-e33fbc against 2e7ad344 passed. Round 4: Next 5 |
| A4 | CI on the push of the branch head (code at Detent:67063e9f) |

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
