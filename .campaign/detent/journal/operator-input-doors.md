# operator-input-doors: journal

State: waiting on jobs 270101-183142-d93153 270101-183148-89aa61 270101-183154-f2d915 270101-183159-10050f 270101-183203-cc9f6e 270101-183209-3313be 270101-183213-2b16b0 270101-183218-90255e 270101-183223-49de1f 270101-183229-28574a 270101-183235-8ad154 270101-183242-b71e35 270101-183249-26e9c4 270101-183255-307ddd 270101-183302-8457ea 270101-183308-6a2211 270101-183314-63cd04 270101-183319-513188 270101-183324-0e6ae3 270101-183330-af382a 270101-183335-146b67 270101-183340-669fc0 270101-183346-e009bf 270101-183352-8ebada 270101-183357-372e30 270101-183403-ced7be 270101-183408-ea320c 270101-183413-cd2af7 270101-183418-6820f1 270101-183424-2db055 270101-195911-64e504
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 5 (D281, owner: one holistic fix on reviews/operator-input-doors-architecture.md; design
  review D23-D28 at Detent:d0d845b5). Merged origin/main (Detent:b581389e, no conflict, pushed).
  Rounds 1-4: operator-input-doors-history.md.
- The three changes (each named by its number in the tables below):
  1. **Census record.** `detail::each<Table>` (args.hh) is the one enumeration of a table's lists.
     `census<Table>()` (census.hh, consteval) writes every entry of every list of the closure over
     `hands_to`, unfiltered, through it; `start<Table>` holds that record in the image's
     `__TEXT,__detent_census` / `.detent_census` section with a code reference;
     `inputs ROLE` prints the same generator's lines; census_read.py reads the section of each built
     image and test_release_config_effective compares it with `inputs ROLE`, then runs coverage on
     the image's record.
  2. **OBJECT main.** `detent_cli_main` is an OBJECT library of detent_cli/main.cc alone (it
     includes main.hh, links nothing, takes no image's property) and calls `detent_cli::program(Argv)`,
     which each image defines outside its settings part. `detent_image`, the DETENT_IMAGE* defines
     and the dumper's DETENT_TABLE_* go.
  3. **Token kinds.** Each list holds only its kinds (asserted by `Args<Table>` and by `census`);
     `Flag` takes mode and value entries of `all` or `commands`, `Positional` positional entries,
     `Variable` variable entries named `[A-Za-z_][A-Za-z0-9_]*` and no location, `Removed` refused
     entries, read only by `given`. The tokens find their entry through `detail::each`, so an entry a
     token takes is a census line.

### Sites, table first (D281): classes D14, D15, D16, D18

D14, invariant: every entry a reader can take is a line of the image's census.

| Site | Closed by |
|---|---|
| `Flag` over an entry of any Kind in `all` or `commands` (args.hh:102; D23) | 3: mode and value only; a refused entry is `Removed`'s |
| `Variable` over any Kind in `variables` (args.hh:134; D23) | 3: `Kind::variable` only |
| `Positional` over `positionals` (args.hh:117) | 3: list holds positional entries only; 1 prints them |
| `Flag::Found` in `check` (args.hh:306), `find` in `split` (:373): entries of `all` by word | 3: `check` refuses a refused entry before the token; 1 prints `all` whole |
| Readers of a `Flag`: present, first_of, first, required, after, command, forward (args.hh:213-341) | 3, through the token |
| `environment(Variable)` (args.hh:264) | 3, through the token |
| A refused entry's presence: the authority's `present(workers)` and `environment(workers_variable)` (authority main.cc:215) | 3: `given(Removed)`; 1 prints it as `removed-flag`, `removed-env` |
| Entries by index: agent `first_words` (`*Table::all[I]`, main.cc:95), `variables` (`*Table::variables[I]`, :107) | 3: value entries by `if constexpr`; get's nine refused flags make no `Flag` |
| `take_logging` (args.hh:279): LoggingInputs' entries, matched by Args itself | 1: the generator writes its spellings (`-v`..`-vvv`, `FLAG`, `FLAG=`) |
| `as<Other>()` (args.hh:271): another table's readers | 1: the closure walks `hands_to`; `lists` refuses any other table |
| The census's Kind filter (config_dump.cc:625, :636): a second enumeration | 1: `closure<Table>` goes; the dumper prints `census<T>()` |
| The 11 refused entries (authority 2, get 9) | 1: printed; inputs.txt excludes each by reason |
| `testing::args<T>`, `testing::argv` | unchanged: doors only detent_cli_testing defines (imports.txt `defines`) |

D15, invariant: the table the image starts, as its own compile made it, is the table the census checks.

| Site | Closed by |
|---|---|
| `program()` starting another table (D15, round 3) | 1: the record is of whatever `start<T>` the image instantiates |
| main.cc's `start<DETENT_IMAGE_TABLE>`, the name redefined by the process part (D26) | 2 (no such name, no include) and 1 |
| An entry under a define only the image's compile has (D27): DETENT_IMAGE_TABLE, DETENT_READER (src/CMakeLists.txt:160; agent main.cc:249), DETENT_WITH_PRODUCER, DETENT_WITH_MANAGED_AGENT, REACTOR_TRACE_HEADER, the build type's, and the dumper-only DETENT_PROCESS_SETTINGS_ONLY | 1: the record comes from the image's compile |
| The dumper's role-to-table mapping (DETENT_TABLE_*, config_dump.cc:651-659; tests/CMakeLists.txt:121) | 1: the dumper names each table; equality with the image's record is the tie |
| A second `start<T>` in the image (another table, moved-from Argv) | 1: the image's census is the union of its records |
| The twins' hook defines (DETENT_AUTHORITY_STOP_HOOK, DETENT_AGENT_HOLD_HOOK, DETENT_SET_HOOK) | 1 for a table entry; their `getenv` is the import list's (unshipped images, not in its list) |
| The test's image list and the import test's (two hand lists, tests/CMakeLists.txt:121, :148) | 2: the import test lists every executable of src/ (BUILDSYSTEM_TARGETS), so an image with a main of its own is still read; `detent_cli_main(TARGET ROLE)` records TARGET=ROLE in DETENT_CLI_MAINS, which 1's census test reads (twins included) |
| A link that drops the record (-dead_strip, --gc-sections, strip) | 1: no section or no record FAILs; the code reference keeps it (architecture A7) |
| A forged record in the section | 1: it can only add lines |
| `configure` differing under DETENT_PROCESS_SETTINGS_ONLY | not an input route (architecture 3.6): both read table entries; A5's differential and the golden hold it |
| A specialization of `census` or `start` for the program's table | C1, wording widened to any detent_cli template (architecture A9) |
| The shipped RPM's binaries (gcc-toolset-14, its own flags) | 1's reader, run by packaging/rpm/build.sh on the RPM's payload after cpack (`config_dump.py census`) |

D16, invariant: main's parameters reach only `Argv`, in a TU no program text reaches.

| Site | Closed by |
|---|---|
| The image's process part included before main (main.cc:8-9): its macros rewrite `Argv`, `detent_cli`, `start` (D25) | 2: main.cc includes main.hh alone |
| A define of the image's target reaching main's compile (detent_cli_main's target_sources, src/CMakeLists.txt:109-114) | 2: an OBJECT library takes no consumer's PRIVATE property and links nothing |
| A program's own `main` (D16 1) | 2: duplicate symbol; imports.txt `defines main` names detent_cli_main's object and the dumper's |
| `program(Argv)` in program code | 2: Argv is opaque and move-only, program is no friend; it can only hand it to `start` (shape) |
| Argv's friends: `::main`, `testing::argv`, `start` (main.hh:26-29) | unchanged: `defines` lines; a specialization of `start` is C1 |
| argv and envp to initializers (constructor attribute, init sections) | unchanged: import list rule 4; `##` is C6 |
| The C runtime's argv (`_NSGetArgv`, /proc, getauxval) | unchanged: import list doors |
| A definition the whole build sets (CMakeLists.txt:25, :58, CMAKE_CXX_FLAGS) | no change closes it: Blocked on, recommendation C4 |

D18, invariant: a table entry reads only the input it names; every token kind, by kind:

| Token | Site | Closed by |
|---|---|---|
| `Variable` | an exact location name, by index or by `#` (m3, m6) | unchanged: the name refused after the preprocessor (shapes 27, 28) |
| `Variable` | `"HOME="`, `"XDG_STATE_HOME="`: getenv reads to the first `=` (D24) | 3: the POSIX-name whitelist |
| `Variable` | a NUL, a dot, a digit first, an empty name | 3: the same whitelist |
| `Variable` | a location name in `variables` never made a token | 3: `Args<Table>` and `census` assert the list's names |
| `Removed` | a refused entry of `variables`: `given` reads getenv for presence | 3: the same list assertion (POSIX name, no location) |
| `Removed` | a live entry read through `given` | 3: refused entries only |
| `Flag` | a variable or positional entry in `all` or `commands`; a refused entry | 3: the lists' kinds |
| `Positional` | a flag entry as a positional (shape 18) | unchanged, and 3 |
| none | `ConfigInputs::locations`, read by config.cc's `location_variable` | unchanged (C5); 1 prints them as `env` for every program |
| none | `Environment::read`'s callers: `environment`, `given` | private to Args |
| none | get's `env PATH` line (the exec door's, no table entry) | config_dump.py adds it after the equality check (architecture A8) |

## Next

Done and committed: the sites table; change 3 (Detent:df7b4069, Detent:7134b649); change 2
(Detent:26a076a3, Detent:14dbc884); change 1 (Detent:25b8783c, Detent:0ab0a5d2), its mutants
(Detent:5fd428ad); freeze.md and the compat README (Detent:25ab9f4f); main_per_image refreshed
(Detent:69ca433a); shape 42 and commands_added (Detent:9567e955). Contributors take no holds: every
compile is a job.

1. Read the State's 31 jobs whole (`campaign job show ID`, then its log): the import-list mutants
   (A2) and main_includes_image 270101-195911-64e504 (A1). Names by id: the home's
   .scratch/detent/operator-input-doors/round5_jobs.txt (submit_round5.sh there resubmits). A
   fails-without job counts only with its `MUTANT KILLED` line; a `NO VERDICT` (exit 126) is a
   failed job: fix its cause (a mutant that no longer builds under the lists' rule becomes a shape,
   as commands_value did), never the EXPECT. The 15 jobs read so far are in Evidence.
   main_includes_image's first form failed (126): with change 1 the mutant leaves three true FAIL
   lines, not two (main's object then carries the image's census: `FAIL detent_cli's main object:
   the reader answered: env ARGS_PROBE_HOME`); the resubmitted job requires exactly those three.
   The failed job 270101-183135-45cae8 is tagged A1: if brief holds A1 on it, tell the lead.
2. When `campaign brief` shows A1-A3 and A5 met: paste its Evidence table below, commit State
   "ready for review", then "waiting on jobs" for what remains (A4: CI on the pushed head).
3. CI on the pushed head (A4). Not pushed since Detent:c55532db: the later commits are
   journal-only and a push cancels the queued CI and RPM runs (53223879079, 53223878674), whose
   ELF build is the signal still missing. Push with the round's last State commit. The first ELF
   run of test_release_config_effective's census equality (GCC 13 and clang) is CI's: if a record
   is missing or differs there, fix census.hh's attributes (architecture A7 names `retain`) or
   census_read.py's ELF reader. rpm.yml already passed at Detent:6e2f64fa (Evidence).
4. Merge main (`git -C <worktree> merge main`: site docs and campaign files only, no code) once the
   jobs are read, then `campaign verify operator-input-doors --for A1,A2,A3` if brief asks.

## Blocked on

Nothing.

- For the lead: 53 of the 130 patches in tests/release/compat/mutants no longer apply at this head
  (7 of 92 on main). None is cited by this quest's criteria; they are landed quests' mutants of
  code this quest moved (history, round 2's note). Refreshing them is a quest of its own.
- freeze.md's environment row named a mutant, p4_relay_agent_variable, that no file has: the name
  is dropped (shape 19 is the row's compile test).
- msg-1: fixed at Detent:57ac9fc5; A3's test_set job reruns it at this head.
- `campaign brief` lists tests/detent_cli/test_state_door.cc as outside the file set: an earlier
  round's change, held by hunt-provision-directory-walk, left as it is (assignment p-doors-r5e).
- I run as a subagent of the lead's session, so the session carries no
  `detent · contributor operator-input-doors` title.

## Evidence

Jobs prove criteria by their tags (`--for A1`); a row cites only what proves its criterion. The
round's head for code is Detent:9567e955. Probes of changes 3, 2 and 1 on both compilers: history
of this file at Detent:6e2f64fa.

| Criterion | Evidence |
|---|---|
| A1 | 270101-183030-d041d9 (clang++) and 270101-183034-74ece1 (g++-16): args_probes 53 PASS, 0 FAIL each: control, two mains, main's sources (args.hh census.hh host.hh main.cc main.hh), the macro image captures no word, the probe image's census (21 lines, one record, 400 bytes) as linked, optimized, with dropped sections and stripped, main.o carries none, shapes 1-42 (42: `[ListedTable]`); suite 270101-183430-8799fc. Pending: main_includes_image 270101-195911-64e504 (fails-without; its first form 270101-183135-45cae8 gave no verdict on a third true FAIL line, below) |
| A2 | main_per_image 270101-183128-39c5f1: `MUTANT KILLED ... defines main by detent-agent:detent_cli/main.cc.o, not its owner`; suite 270101-183430-8799fc. Pending, each `--fails-without` by mutant.sh: imports_stdin 270101-183142-d93153, p3_proc_path_join 270101-183148-89aa61, p3_proc_root_join 270101-183154-f2d915, p6_exec_shell 270101-183159-10050f, p1b_constructor 270101-183203-cc9f6e, defines_exec 270101-183209-3313be, defines_testing_text 270101-183213-2b16b0, defines_main 270101-183218-90255e, reader_literal_after_identifier 270101-183223-49de1f, reader_offset_anchor 270101-183229-28574a, reader_nul_split 270101-183235-8ad154, reader_separator_collapse 270101-183242-b71e35, reader_mod_init_funcs 270101-183249-26e9c4, reader_shapes 270101-183255-307ddd, imports_x7_launch_shell 270101-183302-8457ea, imports_x8_config_from_env 270101-183308-6a2211, imports_x9_setlocale 270101-183314-63cd04, imports_x10_dependency_environ 270101-183319-513188, imports_getenv_outside_owner 270101-183324-0e6ae3, imports_proc_self_files 270101-183330-af382a, imports_proc_pid_environ 270101-183335-146b67, imports_proc_self_auxv 270101-183340-669fc0, imports_proc_unlisted 270101-183346-e009bf, imports_dev_fd 270101-183352-8ebada, imports_nsgetargv 270101-183357-372e30, logger_constructor 270101-183403-ced7be, p3a_proc_tail 270101-183408-ea320c, p3_proc_directory 270101-183413-cd2af7, p3_proc_append 270101-183418-6820f1, census_environment_object 270101-183424-2db055; suite 270101-183430-8799fc |
| A3 | suite 270101-183430-8799fc: 274 tests, 100% passed (test_local_trusted_paths skips); test_set 270101-183046-6ce139: passed. Fails-without, each `MUTANT KILLED` by test_release_config_effective's named line: logging_flag_added 270101-183051-246854 (`coverage: authority's flag --log-format has no row`), image_table_spy 270101-183055-670358 and image_only_entry 270101-183059-e6872f (`census: detent-relay has flag --spy; the dumper's relay table has not`), dumper_table_other 270101-183103-1a0d9a (`census: the dumper's relay table has env DETENT_AUTHORITY_PORT; detent-relay has not`), removed_entry 270101-183108-522e70 (`coverage: relay's removed-flag --old has no row`), record_dropped 270101-183112-f8cdff (`census: detent-authority (authority): no census section`), commands_added 270101-183117-44cb53 (`coverage: relay's command --review-secret has no row`), positional_added 270101-183122-fcf40e (`coverage: agent's positional EXTRA has no row`) |
| A5 | bindings 270101-183038-3f26b8: `PASS binding probes: 74 probes`; differential 270101-183043-177366 (`--ref BASE=/Users/kronuz/code/Kronuz/Detent@b3286931d9ee`): A 207 of 207 vectors identical, B 39 of 39 identical |
| A4 | CI on the pushed head: runs 53223879079 (CI) and 53223878674 (RPM) queued at Detent:c55532db; Docs and Unprefixed API passed there |
| probe | change 1's mutants at Detent:5fd428ad (read by the lead): 270101-174258-81994e: image_table_spy, image_only_entry and dumper_table_other each `MUTANT KILLED` by test_release_config_effective's census line; 270101-174302-cfbe82: removed_entry killed by coverage (`relay's removed-flag --old has no row`), record_dropped by `no census section` (so the ctest reads its seven images) |
| probe | rpm.yml run 53219422580 at Detent:6e2f64fa: success, both architectures, every install and package job; the record's first ELF and gcc-toolset-14 build. aarch64's log: `PASS config-effective: census: every input of each image's own table is named in inputs.txt: detent-authority 34, detent-relay 26, detent-agent 56, detent 36` (the packaged, stripped binaries) |

## Result

Round 5 (D281), three changes that end the classes of design r4 D23-D27 by construction, none by
a per-site patch and with no C7: (1) each image carries the census of the table `start` runs, in
its own section; test_release_config_effective holds every built image's record equal to the
dumper's `inputs ROLE` and reads coverage from it, and the RPM build checks the packaged binaries'
records against inputs.txt; (2) main is compiled once, an OBJECT library that calls the image's
`program(Argv)`, so no image's text or definition reaches it; (3) each token takes only its kind
and each list holds only its kinds, all through one enumeration, `detail::each`.
docs/mechanisms/operator-input-freeze.md states them (the doors table, "Args" items 1, 2, 5 and 6,
"The census an image carries", the fixes table) and the limits as they stand: C1 any detent_cli
template, C4 with the build's own flags and definitions, C6 the import list's `file` and `init`
rules only. tests/release/compat/README.md names `--image`, the census equality, `config_dump.py
census` and census_read.py. Evidence at the head is queued (State).

## Rulings I made

- Round 5: one enumeration, `detail::each<Table>` in args.hh, read by the tokens, the census and
  the lists' assertion; census.hh holds only the generator and the record's type.
- Round 5: `detent_cli_main` links nothing: main.cc needs main.hh's Argv and `program`'s
  declaration, which include only the standard library.
- Round 5: `commands` holds mode entries only, `positionals` positional entries only (every table
  today does), so each list maps to one census kind.
- Round 5: the lists' rule is also a concept, `ListedTable`, required by `start` (through
  ProgramTable), `testing::args` and `Args::as`: a table that breaks it is refused at the line that
  names it, which keeps each shape's first error in its block; Args' static_assert stays as the
  backstop. Shapes 31-40 must also name their rule in the log (a check added, none loosened).
- Round 5, change 2: the OBJECT library and the function share the name `detent_cli_main` (a target
  and a command are separate names in CMake), so the import list's key is the architect's,
  `detent_cli_main:detent_cli/main.cc.o`.
- Round 5, change 2: the import test lists src/'s executables from CMake's BUILDSYSTEM_TARGETS, not
  from DETENT_CLI_MAINS: an image that takes no detent_cli_main and defines its own main must still
  be read (mutant defines_main), and a test's twin, which reads its hooks by getenv, is no shipped
  image.
- Round 5, change 2: args_probes passes main's compile the three names round 4's main read
  (DETENT_IMAGE_SOURCE, DETENT_IMAGE, DETENT_IMAGE_TABLE). Nothing reads them at the head; with them
  a main that includes its image again builds in the probe and is caught by what it captures, as
  the architecture review's 3.3 asks, instead of by a compile error.
- Round 5, change 1: the dumper prints `census_lines<T>`, the generator `census<T>()` frames, not
  `census<T>()` itself: SetInputs is no ProgramTable (it has no kProgram), and the lines are the same.
- Round 5, change 1: an entry's name is one graphic ASCII word (`detail::word_name`, in the lists'
  rule), and so is kProgram: a name with a newline or a space would write a census line that is
  not its own. Every table's names hold it today.
- Round 5, change 1: a census that differs or is missing ends config_dump.py's coverage (its FAIL
  lines stand): coverage has no table to read that the image does not carry, and each mutant is
  killed by the one rule it names.
- Round 5, change 1: detent-reader's role in DETENT_CLI_MAINS is `get`, the dumper's name for its
  table; the twins are compared as images of their role, so an entry a twin's define adds is seen.
- Round 5, change 1: with images given, a role with none prints a NOTE (relay and authority are
  optional targets); the ctest passes every DETENT_CLI_MAINS entry.
- Round 5, change 1: the ELF probe is CI's (`--gc-sections` in args_probes.sh runs only where a job
  runs it on Linux; CI's evidence is test_release_config_effective and rpm.yml).
- Round 5, evidence: commands_value put a value entry in `commands`, which the lists' rule now
  refuses at compile time, so it could only give no verdict. Its compile refusal is args_probes
  shape 42 (A1) and the mutant is commands_added: a mode command no row names, killed by coverage.
- Round 5, evidence: tags by the test that kills: import-list mutants A2, mutants of
  test_release_config_effective (census, coverage) A3, main_includes_image (args_probes) A1.
- Round 5, evidence: main_per_image's patch is regenerated at the head (change 1 reworded its
  context); the mutation is the same line.
- Round 5, docs: freeze.md has one new section, "The census an image carries"; C6 joins the
  classes' list (it was only a row of the limits table).
- Round 5: the push waited for rpm.yml's run at Detent:6e2f64fa to end (a push cancels it), so the
  docs and evidence commits went up in one push.
- Rulings of rounds 1-4: operator-input-doors-history.md.
