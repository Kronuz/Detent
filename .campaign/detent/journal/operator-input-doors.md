# operator-input-doors: journal

State: ready for review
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

Nothing open: A1-A5 have evidence at the head (Evidence). The final push's CI run is A4's at the
pushed head; if a leg fails there, read whether main's merge (Detent:eb73fb9d, other quests' code)
or this quest's files cause it before any fix. CI history before this round: the journal at
Detent:c9c597d5.

## Blocked on

Nothing.

- For the lead, an option and no block: the record could be found by its frame (`DETENT-CENSUS 1` to
  `end`) in the image's loaded sections instead of by a section's name. It needs no attribute, so one
  spelling serves every compiler, and no compiler can drop it unseen again. It departs from change
  1's design (the architecture review's 3.2), so it is not built: census_read.py would scan the ELF
  sections with SHF_ALLOC and the Mach-O sections outside `__DWARF` (a debug copy must not count),
  `no census section` becomes `no census record`, and args_probes, record_dropped, freeze.md and
  the compat README follow. Recommendation: keep the section as built unless the design review
  objects to the two spellings.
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

Jobs prove criteria by their tags; the table is brief's at Detent:474967af, with what each run showed.
The code's head is Detent:b514960a (main merged twice since, no file of this set). Round 5's first
table, with each mutant's FAIL line: the journal at Detent:c9c597d5.

| Criterion | Evidence |
|---|---|
| A1 | 270102-044637-9baea9 (clang++) and 270102-044640-a0015b (g++-16): args_probes 53 PASS, 0 FAIL each, the probe image's census `21 lines; __TEXT,__detent_census: 400 bytes, 1 records` as linked, optimized, dropped and stripped; suite 270102-045014-ded47a: 274 tests, 100% passed (test_local_trusted_paths skips); fails without: 270101-195911-64e504 |
| A2 | 270102-045014-ded47a; fails without: 270101-183128-39c5f1, 270101-183142-d93153, 270101-183148-89aa61, 270101-183154-f2d915, 270101-183159-10050f, 270101-183203-cc9f6e, 270101-183209-3313be, 270101-183213-2b16b0, 270101-183218-90255e, 270101-183223-49de1f, 270101-183229-28574a, 270101-183235-8ad154, 270101-183242-b71e35, 270101-183249-26e9c4, 270101-183255-307ddd, 270101-183302-8457ea, 270101-183308-6a2211, 270101-183314-63cd04, 270101-183319-513188, 270101-183324-0e6ae3, 270101-183330-af382a, 270101-183335-146b67, 270101-183340-669fc0, 270101-183346-e009bf, 270101-183352-8ebada, 270101-183357-372e30, 270101-183403-ced7be, 270101-183408-ea320c, 270101-183413-cd2af7, 270101-183418-6820f1, 270101-183424-2db055 |
| A3 | 270102-045014-ded47a, 270102-045100-bd3a48 (test_set passed); fails without: 270101-183051-246854, 270101-183055-670358, 270101-183059-e6872f, 270101-183103-1a0d9a, 270101-183108-522e70, 270101-183117-44cb53, 270101-183122-fcf40e, 270102-045104-7cb419 (record_dropped at the record's new line: `MUTANT KILLED ... census: detent-authority (authority): no census section`, all seven images) |
| A5 | 270102-045100-e1f83c (differential: A 207 of 207 vectors identical, B 39 of 39), 270102-045059-ad32ff (`PASS binding probes: 74 probes`) |
| A4 | CI green at Detent:9002c0a2, run 53286943897, every leg: linux-x86_64-gcc and linux-arm64-gcc (GNU 13.3.0) pass test_release_config_effective, `100% tests passed, 0 tests failed out of 274` each; Docs 53286943594 and Unprefixed API 53286943644 passed. It failed there at Detent:78d6df33 (run 53276397993) and Detent:1c7610f3 (run 53282531960): the fix's fails-without. The pushed head adds main's merge and this journal: its run is brief's A4 |
| probe | Compiler Explorer, the forms by compiler (Next's table): .scratch/detent/operator-input-doors/gcc13/ in the home |
| probe | rpm.yml run 53219422580 at Detent:6e2f64fa: success, both architectures (gcc-toolset-14); not rerun at this head, whose change GCC 14.1 honors by both spellings |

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
census` and census_read.py.

A4: CI's GCC 13.3 legs read no census section because GCC before 14 drops the section of any
object a template makes (PR 70435, PR 88061). The record's attribute now takes the section's name
as a constant that depends on Table on GCC, applied at instantiation, and as the literal on Clang
(src/detent_cli/census.hh; freeze.md, "The census an image carries", item 2). CI is green on every
leg at Detent:9002c0a2.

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
- Round 5, A4: the section's name has two spellings by compiler family and no version test. The
  numbers (Next's table) leave no single one: Clang takes only a literal and GCC before 14 honors
  only a dependent argument on an object a template makes. The one form every compiler honors with
  a literal is an object no template makes, an explicit specialization per table, which each
  program's text would have to write: change 1 has `start` make the record so that no program
  text does (D15, D26; C1).
- Round 5, A4: the reproduction ran on Compiler Explorer under generic names, not in a CI step: it
  has CI's GCC 13.3 on both architectures, answers in seconds and takes no runner.
- Round 5, A4: main merged before the push, so one CI run covers the final code; A5's two jobs and
  test_set rerun with A1-A3's because brief listed them as run on other code.
- Rulings of rounds 1-4: operator-input-doors-history.md.
