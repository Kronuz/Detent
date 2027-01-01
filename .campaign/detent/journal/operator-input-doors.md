# operator-input-doors: journal

State: working: change 2 is committed and probed on both compilers (Detent:14dbc884); its full build and import mutants are queued (270101-162419-d038e4, 270101-162424-898dda); change 1 has census.hh only (Detent:a4bdccdf, probes 270101-164751-e86291, 270101-164756-600a57 queued)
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
| The shipped RPM's binaries (gcc-toolset-14, its own flags) | 1's reader, run by packaging/rpm/build.sh: outside the file set, see Blocked on |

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

Done and committed: the sites table; change 3 (Detent:df7b4069); the lists' rule as a concept and
shapes 31-40 (Detent:7134b649); change 2 (Detent:26a076a3) and its mutants (Detent:14dbc884).
Contributors take no holds: every compile is a job, so write a step whole, then probe it.

1. Changes 3 and 2 as built. Change 3's probes: Evidence. Change 2: `add_library(detent_cli_main
   OBJECT detent_cli/main.cc)` and `detent_cli_main(TARGET ROLE)`, which adds
   `$<TARGET_OBJECTS:detent_cli_main>` to TARGET and appends TARGET=ROLE to the global property
   DETENT_CLI_MAINS (written, not read yet: change 1's census test reads it). main.cc is main.hh's
   include and `return detent_cli::program(detent_cli::Argv(argc, argv));`; main.hh declares
   `int program(Argv argv);`; each image's main.cc defines it last in its
   `#ifndef DETENT_PROCESS_SETTINGS_ONLY` part as `start<Table>(std::move(argv), configure, run,
   refuse)` (agent: `::Inputs`). `detent_image`, DETENT_IMAGE* and DETENT_TABLE_* are gone;
   config_dump.cc names the four tables. imports.txt: `defines main
   detent_cli_main:detent_cli/main.cc.o release_config_dump:...`. args_probes.sh builds main.o once
   (with ARGS_PROBE_ARGV_MACRO and round 4's three names defined, all unread at the head) and adds
   two D25 checks: main's `-MM` sources are src/detent_cli's alone, and the probe image with the
   Argv macro, run with `secret-1 secret-2`, prints nothing on stdout and is refused by its table
   (exit 9). Shape 41: `program` reading `argv.words_`.
2. Read the four pending probes whole first (`campaign job show ID`, then its log); a fix before
   anything else if one failed. d038e4 builds the tree at Detent:14dbc884 (the first build of
   args.hh at Detent:7134b649 too) and runs 13 tests, the three twins' among them; 898dda exits 0
   when mutant.sh kills main_per_image and defines_main by `defines main by` (not yet seen:
   imports.py's key for the OBJECT library's object; if its FAIL line names another key than
   `detent_cli_main:detent_cli/main.cc.o`, imports.txt's `defines main` takes that key). e86291
   (clang++) and 600a57 (g++-16) compile census.hh and print `census<Probe>()` for the args probe's
   table: check every line against args_probe.cc's Probe, Command, ConfigInputs and LoggingInputs
   (their first submissions, 38fce0 and aeb195, failed on the probe's own `int main()`, not on
   census.hh). Already read: 952a5e and 296924 (46 PASS each), 490051 (Evidence).
3. image_table_spy.patch is rewritten for `program` (the relay's program starts SpyInputs) and
   applies; its killer is change 1's census equality (Next 5).
4. Change 1. Written, included by nothing, compiled only by probes e86291 and 600a57:
   src/detent_cli/census.hh (Detent:a4bdccdf): `CensusOut` (counts or writes), `census_lines<Table>(
   CensusOut&)` over `detail::each` and `hands_to` (ListedTable each; kinds flag, removed-flag,
   command, positional, env, removed-env; LoggingInputs as `-v`, `-vv`, `-vvv` and each value flag as
   `FLAG=` and `FLAG`), `census_record`, `census_size`, `CensusRecord<Size>`, consteval
   `census<Table>()` (ProgramTable; framed `DETENT-CENSUS 1`, `table kProgram`, `end`) and the
   macro DETENT_CENSUS_SECTION. A table handed to twice gives its lines twice: readers take the set.
   Everything below is unwritten. main.hh includes census.hh and its `start` holds `static constexpr auto record [[gnu::used,
   gnu::section(...)]] = census<Table>();` and `asm volatile("" : : "r"(record.bytes));`.
   config_dump.cc: `closure` goes, `inputs ROLE` prints the sorted unique lines of `census<T>()`
   (set: SetInputs; `env PATH` leaves the dumper). tests/release/compat/census_read.py from the
   architect's record/census_read.py (stdlib only, Python 3.11). config_dump.py: `--image ROLE=PATH`
   equality per image (`census: detent-relay has flag --spy; the dumper's relay table has not`),
   coverage on the records, `env PATH` added for get after the equality, kinds removed-flag and
   removed-env in read_table's pattern, and a `census` command. packaging/rpm/build.sh (now in the
   file set, lead ruling 1): after cpack (:102) extract the RPM's payload and run
   `config_dump.py census --image ROLE=PATH... inputs.txt` with the container's python3.11.
   inputs.txt: 11 exclusions (authority `removed-flag --workers`, `removed-env
   DETENT_AUTHORITY_WORKERS`; get's nine `removed-flag --reader-*`), its comment at :399 reworded.
5. Mutants, each killed by its own rule (patches to rebase: tests/release/compat/mutants/ and home
   .scratch/detent/review-operator-input-doors-design-r4/patches/; generator home
   .scratch/detent/operator-input-doors/make_mutants.py): r4_refused_kinds, r4_location_equals (no
   build; EXPECT the rule's text), image_table_spy, r4_main_table_macro (now the spy table started
   by `program`: the same kill as image_table_spy), r4_image_only_entry (`census: .* has flag`),
   record_dropped (`no census record`), removed_entry (`removed-flag --x has no row`); round 4's
   others rerun. Written for change 2: main_includes_image (r4_main_argv_macro's successor: the
   macro is the probe's, the mutant is main.cc's include; args_probes after `git apply`, as 490051's
   command), main_per_image and defines_main (mutant.sh, test_release_imports, `defines main by`).
6. freeze.md: the doors table's rows (main, the table an image starts, tokens, coverage), Args
   items 1-6, C1's wording (any detent_cli template), C6 narrowed to the `file` and `init` rules,
   and in C4's row "the build's own flags and definitions" (lead ruling 2: CMakeLists.txt:25, :58,
   CMAKE_CXX_FLAGS are build configuration; D16's last site cites C4, no new limit).
7. State "ready for review", then the jobs: args_probes clang++ and g++-16 (A1), binding probes and
   differential `--ref BASE=/Users/kronuz/code/Kronuz/Detent@b3286931d9ee` (A5), `campaign verify`
   suite (A1-A3), test_set (A3), every A2 mutant with EXPECT, a P1/P2-style probe of the record on
   Mach-O (clang++ and g++-16, plain, -dead_strip, stripped); push for CI (A4, ELF, and rpm.yml's
   census check). The correctness review's F1-F3 were fixed in rounds 2-3: the jobs that confirm
   them at the new head are args_probes (F1), mutant imports_proc_self_files (F2) and
   binding_probes (F3).

## Blocked on

Nothing. The lead's rulings on the previous list (assignment p-doors-r5b): (1) packaging/rpm/build.sh
is in the file set, Next 4 adds its census check; (2) a definition the whole build sets is build
configuration, stated in C4's row (Next 6); (3) the journal may pass 150 lines for the sites table.

- msg-1: fixed at Detent:57ac9fc5 (test_set.py's `message()` reads each message with the run's own
  paths named; its mutants were killed in round 2, history). A3's test_set job reruns it at the
  round's head (Next 7).
- `campaign brief` lists tests/detent_cli/test_state_door.cc as outside the file set: an earlier
  round's change, the lead's to widen or rule.
- I run as a subagent of the lead's session, so the session carries no
  `detent · contributor operator-input-doors` title.

## Evidence

Jobs prove criteria by their tags (`--for A1`); a row cites only what proves its criterion.

| Criterion | Evidence |
|---|---|
| A1 | none at this head yet (round 4's: history) |
| probe | 270101-155049-9816e8 at Detent:df7b4069: 291/291 built, 9/9 targeted tests pass, shapes 1-27 and 30 PASS, 28 and 29 FAIL (first error in args.hh) |
| probe | 270101-160348-c29db0 (clang++), 270101-160353-abc0ab (g++-16) at Detent:7134b649: control, two-mains and shapes 1-40 PASS; untagged, A1's jobs run at the round's head |
| probe | change 2 at Detent:14dbc884: 270101-162357-952a5e (clang++) and 270101-162402-296924 (g++-16) pass control, two-mains, both D25 checks (main's sources are args.hh host.hh main.cc main.hh; the macro image captures no word, exit 9) and shapes 1-41: 46 PASS each |
| probe | 270101-162408-490051 at Detent:14dbc884: mutant main_includes_image leaves exactly two FAIL lines, `main holds its image's text: .../args_probe.cc` and `main's words reached the image's text: CAPTURED secret-1 CAPTURED secret-2`; every other line passes |
| probe | pending at Detent:14dbc884: 270101-162419-d038e4 (full build, 13 tests), 270101-162424-898dda (mutants main_per_image, defines_main by test_release_imports); at Detent:a4bdccdf: 270101-164751-e86291, 270101-164756-600a57 (census.hh, the probe table's record) |
| A2 | none at this head yet |
| A3 | none at this head yet |
| A5 | none at this head yet |
| A4 | CI on the push of the branch head |

## Result

Round 5 in progress: the sites table, change 3 (token kinds, one enumeration), the lists' rule on every maker of an Args, shapes 31-41 and change 2 (main compiled once as an OBJECT library that calls the image's `program(Argv)`) are committed; change 1, its mutants, the docs and all evidence are open.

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
- Rulings of rounds 1-4: operator-input-doors-history.md.
