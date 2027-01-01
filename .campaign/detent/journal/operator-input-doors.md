# operator-input-doors: journal

State: working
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
| The test's image list and the import test's (two hand lists, tests/CMakeLists.txt:121, :148) | 2: `detent_cli_main(TARGET ROLE)` is the one place a target gets main; it records target and role, and both tests read that list |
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

1. Change 3 in args.hh (`detail::each`, the lists' kinds, `Removed`, `given`), the authority's and the
   agent's call sites; shapes 31-40 (P2's ten, .scratch/detent/architect-operator-input-doors-r5/types/shapes.cc).
2. Change 2: main.cc, main.hh's `program`, each image's `program`, src/CMakeLists.txt and the twins.
3. Change 1: census.hh, the record in `start`, the dumper's `inputs`, census_read.py, config_dump.py's
   `--image` comparison, inputs.txt's 11 exclusions, imports.txt's `defines main`.
4. Mutants, one per class, killed by its own rule: r4_refused_kinds and r4_location_equals (no
   build: D14, D18), r4_main_argv_macro (args_probes' D25 check), image_table_spy,
   r4_main_table_macro, r4_image_only_entry, record_dropped, removed_entry
   (test_release_config_effective). Patches: home .scratch/detent/review-operator-input-doors-design-r4/.
5. freeze.md's rows and limits; then State "ready for review", the round's jobs (A1-A5), push.

## Blocked on

Nothing stops the round. For the lead, with recommendations:

- packaging/rpm/build.sh (architecture 3.5, outside the file set): the shipped RPM's census check,
  one line after cpack (`config_dump.py census --image ROLE=PATH... inputs.txt`). Recommendation:
  widen the set by that file or a follow-up quest; this round provides the `census` command. Until
  then GCC on ELF is CI's Linux jobs (A4), not the RPM's gcc-toolset-14.
- D16's last row: a definition the whole build sets reaches main's compile as it reaches every
  TU. Recommendation: rule it C4 (the build's flags, beside "the entry point and link flags"); it is
  no program's text and no change of the three closes it.
- The assignment's line 9 says the quest's own paths are another's ("never touch them"); I follow
  `campaign brief`'s file set, as line 8 says.
- I run as a subagent of the lead's session, so the session carries no
  `detent · contributor operator-input-doors` title.
- The five failed jobs `campaign brief` lists (261229-145059-45a331, 261229-145102-8c3e52,
  261229-145428-6c63a6, 261229-153922-9a819c, 261229-192648-25d593) are the design reviewer's
  PROBE OPEN probes of D23-D27 and the architect's first P1 run: review inputs, no evidence of mine.

## Evidence

Jobs prove criteria by their tags (`--for A1`); a row cites only what proves its criterion.

| Criterion | Evidence |
|---|---|
| A1 | none at this head yet (round 4's: history) |
| A2 | none at this head yet |
| A3 | none at this head yet |
| A5 | none at this head yet |
| A4 | CI on the push of the branch head |

## Result

Round 5 in progress.

## Rulings I made

- Round 5: one enumeration, `detail::each<Table>` in args.hh, read by the tokens, the census and
  the lists' assertion; census.hh holds only the generator and the record's type.
- Round 5: `detent_cli_main` links nothing: main.cc needs main.hh's Argv and `program`'s
  declaration, which include only the standard library.
- Round 5: `commands` holds mode entries only, `positionals` positional entries only (every table
  today does), so each list maps to one census kind.
- Rulings of rounds 1-4: operator-input-doors-history.md.
