# operator-input-doors: journal

State: waiting on jobs 270102-045014-ded47a 270102-045059-ad32ff 270102-045100-e1f83c 270102-045100-bd3a48 270102-045104-7cb419 and CI run 53286943897
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 5's sites, table first (D281: classes D14, D15, D16, D18, each site and what closes it):
operator-input-doors-history.md, "Round 5: sites, table first".

## Next

A4's cause, proven (Compiler Explorer; source in the home's .scratch/detent/operator-input-doors/gcc13/,
repro.cc, late.cc, shape.cc, run by gb.py): GCC before 14 sets a section only on the declaration it
parses, never on what a template instantiates from it (GCC PR 70435, PR 88061; fixed in 14). So no
form of a template-made record keeps a literal section there:

| Form, `[[gnu::section]]` with | GCC 13.2, 13.3 (x86_64), 13.3 (arm64) | GCC 14.1, 15.1, 16.1 | Clang 15, 18.1 |
|---|---|---|---|
| a literal, on a class template's member, a variable template, a function template's local static, a function template | `.rodata._Z...` (dropped) | kept | kept |
| a literal, on an explicit specialization or a plain inline variable or function's static | kept | kept | kept |
| an argument that depends on the template's parameter (five spellings; a `const char*` cast is refused) | kept | kept | error: expected string literal |

The fix (Detent:b514960a): GCC reads the name from `detail::census_section<Table>`, a constant that
depends on Table, so the attribute is applied at instantiation; Clang keeps the literal. shape.cc,
the record's exact shape under `-Wall -Wextra -Wpedantic -Werror`: `.rec` kept on GCC 11.4, 12.2,
13.2, 13.3 (both architectures), 14.1, 15.1, 16.1 and Clang 15, 18.1.
The experiment is reverted (Detent:4d82fe83); record_dropped.patch follows the record's line.

Probes at Detent:b514960a, args_probes, each 53 PASS, 0 FAIL, the probe image's census `21 lines;
__TEXT,__detent_census: 400 bytes, 1 records` as linked, optimized, dropped and stripped:
270102-044637-9baea9 (clang++, the literal) and 270102-044640-a0015b (g++-16, the dependent name).
Main merged at Detent:3fcbb7df (tests and docs of other quests; no file of this set).

1. Pushed at Detent:3fcbb7df: watch CI (`GH_TOKEN=$(gh auth token --user Kronuz) gh run watch ID
   -i 120`); the linux gcc legs must pass test_release_config_effective. `campaign verify
   operator-input-doors --for A1,A2,A3` runs beside it.
2. CI green and the jobs read whole: paste brief's Evidence table, write Result, State "ready for
   review", push. CI history before this round: the journal at Detent:c9c597d5.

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
| A1 | 270101-183030-d041d9 (clang++) and 270101-183034-74ece1 (g++-16): args_probes 53 PASS, 0 FAIL each: control, two mains, main's sources (args.hh census.hh host.hh main.cc main.hh), the macro image captures no word, the probe image's census (21 lines, one record, 400 bytes) as linked, optimized, with dropped sections and stripped, main.o carries none, shapes 1-42 (42: `[ListedTable]`); suite 270101-183430-8799fc. fails-without main_includes_image 270101-195911-64e504: `MUTANT KILLED ... by the text, by the run and by the census main.s object then carries; no other FAIL line`. It supersedes 270101-183135-45cae8 (exit 126, NO VERDICT: the mutant leaves three true FAIL lines, the first form required two); the lead waives 45cae8 at landing |
| A2 | main_per_image 270101-183128-39c5f1: `MUTANT KILLED ... defines main by detent-agent:detent_cli/main.cc.o, not its owner`; suite 270101-183430-8799fc. Fails-without, each `MUTANT KILLED` by the test and FAIL line mutant.sh names (read whole, all 30 done): imports_stdin 270101-183142-d93153, p3_proc_path_join 270101-183148-89aa61, p3_proc_root_join 270101-183154-f2d915, p6_exec_shell 270101-183159-10050f, p1b_constructor 270101-183203-cc9f6e, defines_exec 270101-183209-3313be, defines_testing_text 270101-183213-2b16b0, defines_main 270101-183218-90255e, reader_literal_after_identifier 270101-183223-49de1f, reader_offset_anchor 270101-183229-28574a, reader_nul_split 270101-183235-8ad154, reader_separator_collapse 270101-183242-b71e35, reader_mod_init_funcs 270101-183249-26e9c4, reader_shapes 270101-183255-307ddd, imports_x7_launch_shell 270101-183302-8457ea, imports_x8_config_from_env 270101-183308-6a2211, imports_x9_setlocale 270101-183314-63cd04, imports_x10_dependency_environ 270101-183319-513188, imports_getenv_outside_owner 270101-183324-0e6ae3, imports_proc_self_files 270101-183330-af382a, imports_proc_pid_environ 270101-183335-146b67, imports_proc_self_auxv 270101-183340-669fc0, imports_proc_unlisted 270101-183346-e009bf, imports_dev_fd 270101-183352-8ebada, imports_nsgetargv 270101-183357-372e30, logger_constructor 270101-183403-ced7be, p3a_proc_tail 270101-183408-ea320c, p3_proc_directory 270101-183413-cd2af7, p3_proc_append 270101-183418-6820f1, census_environment_object 270101-183424-2db055; suite 270101-183430-8799fc |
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
