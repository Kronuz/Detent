# operator-input-doors review: design

Commit: d29c6948d438
Verdict: CHANGES
Date: 2026-12-26

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The question (the lead's converge ruling of 2026-12-26): does the design at d29c6948 end each of the
correctness review's classes F1-F3, or close instances of them? Answer: it closes instances. Each
class has one cheapest new instance that the fix does not name and that compiles, links or passes
today (D1, D3, D4), and each fix's doc states the guarantee wider than the mechanism holds (D2, D3,
D4). The mechanisms are the right shape; each needs one narrower claim or one more constraint, below.

## Evidence I relied on

- The queued round at d29c6948 (suite 261226-200617-8829ce, A1 6574ac and 17b81f, the A2 mutants, A5
  7f07e2 and 29dd4d): not rerun. They prove the listed shapes; my question is what they do not list.
- The correctness review (Detent:e7826b56) for F1-F3's statements, and its args_escape.cc shapes 4-5,
  which compiled there and which the journal's rulings put outside the class.

## What I checked myself

Scripts under `.scratch/detent/review-operator-input-doors-design/` (home checkout); rerun each at a
fix with the same command.

1. F1, `args_class.sh` (args_class.cc): five readers against d29c6948's args.hh, clang++ built and
   run, g++-16 -fsyntax-only. Job 261226-202405-83f244 (exit 1): all five compile on both compilers
   and each run reads a word: a second table's positional through `as<Spy>()` (READ file.json), a
   second table's entry spelled at run time (`std::string("--con") + "fig"`, READ file.json), a
   refusal's text from `unknown_command` with no entry at all (READ --config), an explicit
   specialization `Args<Friend>` reading `Forwarded::words_` as its friend (READ the whole argv),
   and `reinterpret_cast<const std::vector<std::string>&>(args)[1]` (READ file.json).
2. F2, `imports_proc_unlisted.patch` through the quest's mutant.sh and test_release_imports: relay
   main.cc reads the environment as `openat(open("/proc/self"), "environ")` and argv's and the
   environment's addresses from `/proc/self/stat` (fields 48-51), every call a `c` line. Job
   261226-202406-966c69: MUTANT SURVIVED, test_release_imports Passed with the four binaries rebuilt.
3. F3, `f3_bindings.py` (binding_probes.py's mechanism): a field more in the loaders' structs the
   dumper prints field by field (ServiceOptions, NodeOptions, relay HostOptions, ManagedOptions, the
   producer's Credential), and a field under `#ifdef DETENT_READER` in `Settings<Table>` and `Get`.
   Job 261226-202407-812edd (exit 1): the control compiles, and all seven probes compile (`FAIL ...:
   compiles`).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | yes | defect | this branch | Any class is a table, so a reader outside the program's table compiles by construction. `Entry`'s constructor is `friend Table` (args.hh:44) for whatever class names itself Table, and `Args::as<Other>()` (args.hh:140) hands the words to any Other. A table written beside the program's (one entry, a `positionals` list, or an entry spelled at run time) reads by index or by computed name: X2 and X4 come back through a second door. Access holds the public surface of `Args<RealTable>` (no range, no word, no index), but not the set of tables. So "only the table makes entries" (args.hh:4-5, operator-input-freeze.md:290-292) is true of every table and therefore proves nothing about the program's table. args_probe.cc's shape 5 makes its stray entry inside main, and that is the one spelling access refuses. | 261226-202405-83f244 shapes 1-2: compile on clang++ and g++-16, READ file.json | Close the set of tables that see a program's words: `as<Other>()` requires Other to be among a list the source table declares (e.g. `using hands_to = detent_cli::Tables<ConfigInputs, SetInputs>`, a `requires` on `as`). A Spy then has no words, and the program's table, which `inputs ROLE` prints, names every table that reads them. Test: an args_probe shape `args.as<Spy>()` to a table Probe does not name, refused on both compilers (it compiles at d29c6948). | a word leaves Args | |
| D2 | yes | gap | this branch | The doc's "no word, index or iterator leaves it" (args.hh:3-4, freeze.md:289-290) and the ruling's "args_probe.cc holds every escape shape" claim more than types and access hold. Three routes compile and read words, and neither the check nor the doc names them. (a) A refusal's text: `unknown_command` (args.hh:135-137) throws the first word with no entry at all, and `check`'s and `check_positionals`' refusals carry the word. The journal rules this outside the class ("a refusal is the program's answer"), but the doc does not say so. (b) An explicit specialization `template <> class Args<Friend>` is one of Forwarded's `template <class> friend class Args` (args.hh:64) and reads `words_`, the shape 10 that F1 removed, back through access. (c) `reinterpret_cast` of Args to its one member. These are the language's limits, not a design defect, but the line between "refused" and "named" must be in the doc. | 261226-202405-83f244 shapes 3-5: compile on both, READ `--config`, the whole argv, file.json | Name them in freeze.md's Args item 1 as limits, the way the import list names dlsym: a refusal's text names the word it refuses; an explicit specialization of a detent_cli template and a cast of the object's bytes are outside what access can refuse. Optionally close (b) by making Forwarded's friend the one function `forward` calls, not every specialization of Args. No test for the doc text; for (b) closed, an args_probe shape. | a word leaves Args | |
| D3 | yes | gap | this branch | The file check refuses three byte strings, not the class "argv and the environment read as files". imports.py matches `/cmdline\0`, `/environ\0`, `/auxv\0` (imports.txt:25-27, freeze.md:358-362), and its stated misses (freeze.md:390-394) name only names built "characters one at a time". Two literal, compile-time spellings pass and are neither checked nor named. (a) `openat(open("/proc/self"), "environ")`: a plain literal, nothing built at run time, no `/environ`. A reader cannot tell from the doc's "a file name whose end is built at run time (… no literal `/environ`)" which side it falls on. (b) `/proc/self/stat` fields 48-51 (arg_start..env_end) locate argv and the environment in the process's own memory; `/proc/self/mem` and `/proc/self/maps` do the same. Every call is a `c` line. `__getauxval` (imports.txt:111, `c`) is the stated `getauxval` miss under its glibc name, and the doc does not name it. The ruling's "operator input reaches an image only through its import list" does not hold for files. | 261226-202406-966c69: MUTANT SURVIVED, test_release_imports Passed | Either check the directory, not the leaf: `file /proc` with its one owner (detent-reader's main.cc, `/proc/self/exe`), a prefix match without the NUL, so any `/proc` literal outside its owner fails (openat's "/proc/self", "/proc/self/stat", "/proc/%d/environ" all hold it); this patch is the fails-without mutant. Or state the check as what it is (three leaf names, NUL-terminated) and name relative names under an opened /proc directory, /proc/self/{stat,mem,maps}, and `__getauxval` as misses. Recommendation: the `/proc` prefix. It ends the class except for names built one character at a time, which stays the one stated miss. | a door read without a door symbol | |
| D4 | yes | gap | this branch | F3's class is "a printed struct reaches the dumper whole". Two kinds of struct it prints fall outside the bindings, and a field more compiles in each. (a) The loaders' results are printed field by field with no binding: ServiceOptions, NodeOptions, relay HostOptions, ManagedOptions and the producer's Credential (config_dump.cc:240-320 and the other put_* functions). Yet freeze.md:241-243 says A5's compile check covers "configure's result and every loader struct at once", and the ruling says "every struct the dumper prints is bound whole". (b) The flavor: the dumper includes agent main.cc without DETENT_READER (config_dump.cc:27-28), while the shipped `detent` compiles it with DETENT_READER=1 (src/CMakeLists.txt:125). `Settings<Table>` already differs between the two (main.cc:56-58, `logging`). A field under `#ifdef DETENT_READER` in `Settings` or `Get` reaches the shipped detent's configure result and no binding, so the dumper's get role binds a struct detent does not build. | 261226-202407-812edd: all seven `FAIL … compiles` | (a) Either bind each loader struct (with `[[maybe_unused]]` names for the census's columns 1, 2 and 4) and add them to binding_probes.py, or narrow freeze.md:241-243 and the ruling to configure's result and its inner structs, with the loader structs held by the census table and the golden. Recommendation: narrow, since A5's own text is configure's result. (b) Compile the dumper's get bindings against the DETENT_READER flavor too (a second dumper TU, or a `static_assert` on `sizeof`/member count in a TU built with DETENT_READER), or forbid DETENT_READER inside the configure structs and name it in the doc. Test: this probe's two READER_ONLY rows fail to compile. | a configure result's struct reaches the dumper whole | |
| N1 | no | nit | this branch | `Split::positional` throws `std::logic_error` at run time for a flag entry (args.hh:230). Kind is constexpr, so a type per kind (or a `positional_entry` subtype) would make that a compile error, in keeping with "does not compile". | args.hh:226-234 | Optional. | | |

## Not run

- Linux: every probe ran on this host. D3's openat and /proc/self/stat bytes are platform-neutral in
  the check, but GNU ld's map is CI's.
- `sysctlbyname` (imports.txt:452, a `c` line): whether a name-only OID reaches a process's argv on
  FreeBSD (`kern.proc.args`) is not run; FreeBSD runs no import list today.
- No probe of the authority's or agent's images for D3: one image shows the check's byte rule.
