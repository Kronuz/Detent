# operator-input-doors review: design

Commit: 8ecc3ced
Verdict: CHANGES
Date: 2026-12-27

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

A whole-mechanism re-review of round 3 (7ebeeadd and 67063e9f; the later commits are the journal),
held to section 2's rule from the architecture review (Detent:01591c31). The seven mechanisms are the
right ones, and most rows now hold by construction:

- On both compilers, the tokens refuse every unlisted, member-template and cross-list entry.
- `lists` admits only a member of a `Tables<...>`.
- Argv, Args, Split and Forwarded let no word out through their own interfaces.
- The getenv door has its owners.
- The golden and the A5 differential are unchanged.

Six routes still compile, link and pass every check, and none of them is C1-C5:

1. A program defines detent_cli's befriended functions itself (D13).
2. Two of the lists that tokens accept are missing from the census (D14).
3. The table the census prints is not the table the image starts (D15).
4. An image can link its own `main`, and two initializer spellings get past rule 4 (D16).
5. Eight literal spellings get past the file rule (D17).
6. The state census misses S's variable in three spellings, two of which its byte reading caught (D18).

D13-D18 carry the classes of round 2's D5-D11, so the converge item opens again (review.md item 4).
This is the third round on the same mechanism. Each Fix names the delivery point that ends its class:
the symbol definitions the linker reads and the preprocessed text the compiler reads, not another
pattern.

Answers to the five risks:

1. D5 (3.1). Every shipped image lists detent_cli_main's object (src/CMakeLists.txt:96, :120, :130,
   :144), and so does each twin under tests/. A second `main` beside it does not link on either
   compiler (args_probes 1e1167, e0206a). Nothing checks that an image lists that object, though: an image that drops it
   links its own `main`, and that `main` is Argv's friend (D16). Rule 4 reads sources, so it holds
   P2's three shapes by value on both compilers. It misses a `constructor` made by token pasting and
   Mach-O's `mod_init_funcs` section type. Both ran and read argv with clang++ and g++-16 (D16).
   `::main` is the only maker of the process's Argv. `testing::argv` makes a test's (main.hh:26-27),
   and a program that defines it gets back only words it chose itself.
2. D6, D7 (3.2). No entry outside the lists reaches a reader: member templates, an unlisted entry, a
   flag read as a positional and a variable read as a flag all fail at consteval on both compilers
   (args_probes). `as<Other>` accepts only a type in the `Tables<...>` pack (args.hh:51-54). The test
   is `is_same`, so a derived or wrapper type does not pass, and a hands_to that is no `Tables` is
   refused. I found no route other than a C1 specialization. Two things escape the census, though:
   the `commands` list, whose entries can be of any Kind (D14), and the table that `program()`
   starts (D15).
3. D11, row 310 (3.3). Every program reads the environment through `environment(Variable<Table>)`.
   getenv's owners are config.cc's object (Environment::read, plus the location functions, which are
   C5), the logger's two objects and the dumper (imports.txt:10). The location functions take no
   Args, though (D15's second site). A program that defines `testing::text` reads a refusal's text
   outside `start` (D13). The logging fields are named (`LoggingWords`, `fields()`, shapes 24-25).
   The exit statuses, the refusal texts and their order are unchanged. The golden passes in the suite
   (271/271). The A5 differential at 8ecc3ced against the branch's base 2e7ad344 is identical: 207
   of 207 vectors and 39 of 39 dumps (261227-011718-e33fbc). The round's own differential failed in
   setup (D20).
4. D9, A1 (3.5). P3's 14 spellings and `"--proc/self/environ" + 2` are spelled by value. Because the
   rule reads sources, that holds on any compiler. test_state_census reads literals through
   `imports.lex` (test_state_census.py:58), not bytes. The reader misses ten spellings, all made at
   compile time (D16, D17). The census misses S's variable read by index, through an entry named by
   `#x`, and in any source outside src/ (D18).
5. Limit rows. Each of the five rows in the limits table (freeze.md:336-342) cites one of C1-C5 with
   its reason. But the misses fit none of them. C2 covers a name made at run time, and every miss in
   D16-D18 is made at compile time, so those routes cite no class and are defects. Three door rows
   claim what the probes refute: 317 and 319 (D13), and 332 with :367-368 (D14, D15). Section 4's
   list is untouched. The round changes no pin, golden or vector. imports.txt's `c` lines change only
   by `c bzero` and getauxval's two lines becoming doors. inputs.txt gains only the four exclusions
   that `inputs ROLE` needs. The dumper's other roles change only their bindings (`fields()`,
   `testing::args`), and the differential's dumps are identical.

## Evidence I relied on

I accepted these jobs and reran none of them. d08cad78's code is 8ecc3ced's; the diff is the
journal.

- The suite: 261227-005333-5c183f, 271/271.
- args_probes: 261227-005216-1e1167 (clang++) and 261227-005220-e0206a (g++-16), 29 PASS each. They
  include every 3.2 shape, the X1-X4 escapes, Refused, Argv and the two-mains link check.
- The x7 mutant, 261227-005229-ebf57f: killed on `door system referenced by
  detent-relay:detent_relay/main.cc.o`, so a door with no owner holds.
- CI run 52071572914 at 8ecc3ced. Passed: source-checks, pin-check, bindings-ubuntu,
  linux-benchmarks, linux-tsan, linux-arm64-gcc, linux-x86_64-gcc and linux-x86_64-clang.
  linux-asan-ubsan failed on `test_authority_restart_wake` ("default round 1 published 122 ms of
  storage in its start for 0 ms of the owner's syncs"). That is the open flake in hunt.md:70 and
  :109. The test links only detent_authority_service (tests/detent_authority/CMakeLists.txt:47-48),
  and this branch's authority diff against 2e7ad344 is main.cc and the twin's CMake line, so the
  failure is not this branch's. macos-x86_64 was running, and macos-arm64 and bindings-macos-15 were
  queued.
- Docs 52071572678: success. RPM 52071572635: success. Bottles 52071572629: running.

Still queued, and the contributor's evidence: binding_probes (261227-005223-db0672), 20 mutants
(261227-005232 to 261227-005328) and test_set (261227-005330-fe6665).

## What I checked myself

The scripts are under `.scratch/detent/review-operator-input-doors-design-r3/` in the home checkout.
make_patches.py writes `patches/` from the head's relay main.cc (and m5's CMake line). To rerun one at
a fix, use the same command.

1. `reader_probe.sh` builds each shape in `shapes/` with clang++ and g++-16 at -O2, runs it, and
   reads its source through the checkout's imports.py (reader_probe.py). Jobs 261227-011555-6a8fd7
   (8 shapes, 3 controls) and 261227-013010-427717 (10 shapes, 4 controls). Every shape builds and
   runs on both compilers and is MISSED, and every control holds.
2. `relay_probe.sh PATCH TEST [RUN...]` runs a relay patch through the quest's mutant.sh, then runs
   the patched binary:
   - m1_friend_definitions, test_release_imports: 261227-011557-0388a7 (D13)
   - m2_commands_value, test_release_config_effective: 261227-011559-782a1c (D14)
   - m2b_program_table, test_release_config_effective: 261227-011600-50c795 (D15)
   - m4_reader_shapes, test_release_imports: 261227-011604-f2c4ea (D16, D17)
   - m5_own_main (no detent_cli_main object), test_release_imports: 261227-012538-d076c9 (D16)
3. `census_probe.sh PATCH [RUN...]` first runs `ninja -t cleandead`, then runs 2f367ba1's byte census
   over the head's build, then the patch through test_state_census, then 2f367ba1's census over the
   patched build:
   - m3_state_by_index: 261227-013117-a33598. Its first version, 261227-011602-193bad, got NO
     VERDICT on a dead object (D21).
   - m6_state_own_entry: 261227-013118-114538 (D18)
4. A5: `differential.sh` with `--ref BASE=<home>@2e7ad344` (the merge base), 261227-011718-e33fbc.
5. CI's linux-asan-ubsan log (`ci-asan-ubsan.log` in the same directory).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D13 | yes | defect | this branch | A program defines the functions that detent_cli's friend declarations name, and no check refuses it. Forwarded's one reader is `friend int exec(...)` (args.hh:175-188), and a refusal's text has `friend std::string testing::text(const Refused&)` (args.hh:142). Both are ordinary functions, declared in args.hh and defined in args.cc and testing.cc. The relay defines both itself. libdetent_cli.a supplies args.cc's object only for a call to exec, which the relay never makes, and testing.cc is in no image. So each image holds one definition: there is no ODR violation and no C1 specialization. The import list reads each object's references, and an object that defines the function it calls references nothing. So rows 317 ("read only by `exec`") and 319 ("printed only by `start`") do not hold, and neither does testing.hh:3-5 ("an image that calls one does not link"). `testing::argv` and `testing::words` have the same shape, but they make only words the program chose. | 261227-011557-0388a7: MUTANT SURVIVED (test_release_imports passes). The run printed `REVIEW forwarded words: --review-word secret-value --version` and `REVIEW refusal text: unknown relay option: --review-word`, and `--version` still answered. | The design that ends it: the import list holds which object defines a symbol, as it already holds which objects reference one. A `defines NAME OWNER...` line read from the relink's map: `detent_cli::exec` only by detent_cli's args.cc.o, and `detent_cli::testing::` by no shipped object. A qualified definition of a declared function has external linkage, so it always leaves a defined symbol, and an inline one in a single TU is an ODR violation (C1). The same kind of line closes D16's `main`. Test: m1's patch as a killed mutant whose FAIL line names the definition. | a word leaves Args | fix round 3 (7ebeeadd) for testing::text; exec's since 8f2fea7c |
| D14 | yes | defect | this branch | `Flag` accepts entries of `commands` beside `all` (args.hh:81-84), and `commands` takes entries of any Kind. `inputs ROLE` prints neither `commands` nor `positionals`: config_dump.cc:613-633 prints `all` and `variables` only. Yet freeze.md:367-368 says `inputs ROLE` "prints every entry a reader can take", and row 332 says coverage prints the closure. So a value entry added to the relay's `commands`, and read with `first()` before `check` as help and version are, compiles, acts on its word, and passes coverage and the golden. A positional added to SetInputs or GetInputs and read through `split()` does the same. Limiting `commands` to modes would not end it, since `first()` returns the word after any entry (args.hh:220-223). Round 2's D6 fix said "the lists then are the census". | 261227-011559-782a1c: MUTANT SURVIVED (test_release_config_effective passes). The run printed `REVIEW commands entry read: s3cret` and answered `--version`. | `inputs ROLE` prints every list a token accepts: `commands` and `positionals` as well as `all` and `variables`. inputs.txt then names each entry, and excludes by reason the answers (help, -h, version) and the command words, as it does the location variables. Test: m2's patch as a killed mutant of test_release_config_effective. | a word leaves Args | fix round 3 (7ebeeadd) |
| D15 | yes | defect | this branch | The table that `inputs ROLE` prints comes from a hand mapping (config_dump.cc:635-647), and nothing ties it to the table the image starts. Each program's `program()` (relay main.cc:264, authority :614, agent :788) can pass `start` any `configure`, and `start` deduces the table from it (main.hh:44-46). So a table of the program's own, handing to the named table, reads a word the census does not print. A second site: the location functions take no Args (config.hh:30 `user_config_dir()`, :33 `default_runtime_dir(host)`, :55 `locate_state_dir(host)`). A table that lists no ConfigInputs therefore reads XDG_CONFIG_HOME, HOME, XDG_STATE_HOME and XDG_RUNTIME_DIR through them, and no check refuses it. Today every table lists ConfigInputs. | 261227-011600-50c795: MUTANT SURVIVED (test_release_config_effective passes). The run printed `REVIEW spy table read: s3cret` and answered `--version`. config.hh:30, :33, :55. | One declaration of each image's table, which both the image and the census read, and `program()` goes. For example, CMake names each image's table once: the image's main object calls `start<TABLE>` with `configure`, `run` and `refuse` by fixed names, and the dumper reads the same list for its roles. The location functions take `const Args<ConfigInputs>&`, which only a table that lists ConfigInputs can make. Test: m2b's patch does not compile, or is a killed mutant. | an input the program's table does not name | fix round 3 (7ebeeadd) |
| D16 | yes | defect | this branch | main's and initializers' parameters still reach program code. (1) Nothing checks that an image's `main` is detent_cli's. The duplicate symbol of 3.1 item 2 exists only while the target lists `$<TARGET_OBJECTS:detent_cli_main>` (src/CMakeLists.txt:96, :120, :130, :144). A target that drops it links a main.cc that defines `main`, and that `main` is Argv's friend (main.hh:26), so it reads argv and still makes the Argv. C4 ("the entry point and link flags", outside the objects the build checks) does not cover this, because that `main` is in a checked object. (2) Rule 4 misses two initializers that take (argc, argv, envp). One is `__attribute__((CAT(constr, uctor)))`, which no line spells, so the architecture's claim that an attribute behind a macro is still spelled on the `#define` line does not hold for `##`. The other is Mach-O's section type, `section("__DATA,__any,mod_init_funcs")`, which makes a section of any name an initializer list. INIT_SECTION matches section names only (imports.py:357-359). | 261227-012538-d076c9: MUTANT SURVIVED (test_release_imports passes), and the run printed `REVIEW own main read: review-main-word`. Shapes s7 and s8 in 261227-011555-6a8fd7 and 261227-013010-427717: each builds with clang++ and g++-16 at -O2, its initializer prints argv's last word, and `initializers()` finds nothing. 261227-011604-f2c4ea: the relay with both initializers passes test_release_imports, and the run printed `REVIEW pasted constructor read: review-init-word` and `REVIEW section-type initializer read: review-init-word`. | (1) D13's `defines` line: in each shipped image, only detent_cli_main's main.cc.o defines `main`; the dumper keeps its own. (2) Rule 4 reads what the compiler reads (D17's preprocessed TU), and matches the `mod_init_funcs` section type as well as the names. Test: m5's patch killed by test_release_imports, and s7 and s8 as test_release_imports_names cases. | a word leaves Args | "" |
| D17 | yes | defect | this branch | The file rule's reader misses literals that the compiler reads. Each is made at compile time, so none is C2, which covers names made at run time. (1) A literal right after an identifier or number character, `return"/proc/self/environ"` or `EMPTY"/proc/self/cmdline"`, is dropped at imports.py:296. (2) A path after an identifier character at any offset, `"xproc/self/environ" + 1`, is missed by path_pattern's lookbehind (imports.py:339-343). Its docstring rules out `"myproc/self"`, which is round 2's D9 shape: that fix called `\0myproc/self\0` spelled, and the architecture says "at any offset". (3) A NUL: in `"/proc\0"` the C string ends at `/proc`. (4) Separators inside a path: `"/dev/./fd/0"` and `"/dev//stdin"` each opened the process's stdin on both compilers. (5) What the preprocessor makes: `#x` (`STR(/proc/self/auxv)`), and a macro's literal joined with the literal after it (`ROOT "oc/self/stat"`). The architecture's "adjacent literals joined as the compiler joins them" covers the second. | 261227-011555-6a8fd7 and 261227-013010-427717: each of s1-s6, s9 and s10 builds with clang++ and g++-16 at -O2, and its run prints the path the call receives. `spells()` finds none of them, and the four controls hold. 261227-011604-f2c4ea: the relay with s1-s6 passes test_release_imports. | The design that ends it: the rules read each TU as the compiler does, through its preprocessed output (`-E` with the compile command from compile_commands.json). Line markers keep each token's source file for owners and for C4, and macros, `#`, `##` and joined literals come out as the compiler sees them. Then the reader takes a literal after any token. It matches a path at any offset when the next component is a /proc entry (`self`, `thread-self`, a pid, `%`) or `fd`, `stdin` or `tty`; that is round 2's D9 anchor, and `myproc/selfie` stays unspelled. A NUL ends the string, and `//` and `/./` collapse. Test: the reader probe's shapes as test_release_imports_names cases, each spelled, and m4's patch as a killed mutant. | a door read without a door symbol | fix round 3 (7ebeeadd); site 2 fix round 2 (cfebf6fe) |
| D18 | yes | defect | this branch | test_state_census, A1's second site, misses three reads of S's variable outside config.cc, and 2f367ba1's byte census caught the first two. (1) By index, `args.as<ConfigInputs>().environment(*ConfigInputs::variables[2])`, with no `xdg_state_home` token and no literal. The ENTRY rule (test_state_census.py:32) matches one spelling of the entry, and the index is another. (2) Through the program's own entry named by `#x`: D17's site 5, through the same `lex`. (3) In any source outside src/: line 105 skips include/ and pinned headers, which the byte census read through the object. | 261227-013117-a33598 (m3) and 261227-013118-114538 (m6): MUTANT SURVIVED (test_state_census passes), and each run printed `REVIEW ... read: /review/state`. Over the same build, 2f367ba1's census passes unpatched and fails each patch with `FAIL src/detent_relay/main.cc ... locates S outside the door: XDG_STATE_HOME`. test_state_census.py:105. | The type holds S's variable, whatever its spelling. ConfigInputs lists the location variables in a list that the closure prints and no token accepts, since only config.cc's location functions read them (C5). `Variable`'s consteval constructor refuses any table's entry whose name is a location variable, which the compiler checks after `#` and concatenation. The census keeps its symbol and store-path halves and reads every own and pinned source of the object, as the import list does, through D17's reader. Test: m3's and m6's patches do not compile. | a door read without a door symbol | fix round 3 (67063e9f) |
| D19 | no | gap | this branch | Five of the round's mutants are killed whatever the rule under test does. imports_stdin (patch :8, `std::getenv(...) ? std::fgetc(stdin)`), p3_proc_path_join (:23), p3_proc_root_join (:23) and p6_exec_shell (:39) reference getenv from the relay's object, which imports.txt:10 refuses. p1b_constructor (:22) calls the unclassified `std::strncmp`. mutant.sh scores a kill on the first FAIL line of any kind, so these verdicts do not show their rows' rules. Other evidence holds each row: x7's `door system referenced by ...` (261227-005229-ebf57f) for a door with no owner, p3a, p3_proc_directory and p3_proc_append for the file rule, and logger_constructor and the by-value cases for rule 4. The five jobs are queued, and their logs will show whether the intended FAIL line is also there. | the patch lines above; imports.txt:10 | Make each patch trigger without a door (a static flag, or the probe word read through the table), and give mutant.sh the expected FAIL pattern, so that a kill by any other line is no verdict. | a fails-without test killed by its own rule | "" |
| D20 | no | gap | this branch | The round's A5 differential, 261227-005226-403275, failed in setup (`JOB_REF_BASE: SETUP: no --ref BASE`), and it exited 1 rather than 125 (differential.sh:16's `${...:?}`). So the round's own evidence did not show A5. My run at 8ecc3ced against the branch's base 2e7ad344 is identical (261227-011718-e33fbc), which settles A5 for this code. | 261227-005226-403275; 261227-011718-e33fbc | Submit with `--ref BASE=PATH@MERGE_BASE` (the branch's merge base with main), and have differential.sh exit 125 when the ref is missing. | the evidence at the head | "" |
| D21 | no | nit | this branch | test_state_census reads every `*.o` under the build (test_state_census.py:85), so a dead object fails its setup. My first m3 run got NO VERDICT on the environment.cc.o that census_environment_object left in the shared mutant build. | 261227-011602-193bad | Take the objects from Ninja's deps log, or run `ninja -t cleandead` in mutant.sh. | | "" |
| D22 | no | nit | this branch | Stale text. freeze.md's "Door census at the head" (:247-284) says it was rerun at the round's head, but several rows are round 2's: :256 (`reject_removed_options`'s getenv), :257-258 (getenv in the authority's and the agent's main.cc; their variables now go through `environment()` to config.cc, imports.txt:10, and only the authority twin's hooks still call getenv, authority main.cc:302-315) and :280 (argv read by each `main()`). freeze.md:310 cites a mutant `p1b_main_duplicate` that does not exist; the test is args_probes.sh's link check (journal :113-114). main.hh:12 calls `::main` "Argv's one maker", and main.hh:27 names a second maker. | freeze.md:247-284, :310; main.hh:12, :27 | Regenerate the census rows, name args_probes.sh's check, and say "the process's Argv". | | "" |

## Not run

- Linux. Every probe ran on this macOS x86_64 host: the relay mutants with clang++, the reader shapes
  with clang++ and g++-16. The rules read sources, so they are platform-neutral, except rule 4's
  section names. ELF's `.init_array` names are matched, and ELF sets a section type only in
  assembly (C2). CI's Linux GCC and Clang jobs passed the suite.
- arm64 macOS. CI's macos-arm64 was queued, and D12a's `c bzero` is shown there only.
- m1-m6 on the authority's and the agent's images. The rules run per object, and one image shows
  each.
- 3.6 (`fields()` in every flavor). binding_probes (261227-005223-db0672) is queued, and I did not
  probe it.
- The census's symbol half. `locate_state_dir` is not in SYMBOLS. The authority (founding.cc:349)
  and the agent (main.cc:209, producer.cc:498) call it, and I took it to be the door's own API, not
  a miss.
- FreeBSD, and the RPM's statically linked OpenSSL (the architecture's section 4 split).
