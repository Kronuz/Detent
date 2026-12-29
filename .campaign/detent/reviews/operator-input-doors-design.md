# operator-input-doors review: design

Commit: d0d845b5
Verdict: CHANGES
Date: 2026-12-29

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 4 (D272), a whole-mechanism re-review at d0d845b5. The head 4d64e445 and the evidence commit
5d0f6985 hold the same src/, tests/ and docs/ (`git diff --stat` is empty). Each blocking row below
is a site of a class an earlier round on this lens had (D14, D15, D16, D18), so the open converge
item takes them; none is a new class, and none is covered by C1-C6 as freeze.md words them. D272
allows no fifth round, so the lead takes D25-D27's options to the owner.

The five risks, answered:

1. **Class closure.** D13 is closed: each friend detent_cli names (main.hh:26-27, args.hh:152,
   :192, testing.hh:20-21) has a `defines` line (imports.txt:28-30), DEFINES cases and a mutant,
   and the other friends are classes or templates (C1). D20 is closed: differential.sh exits 125 on
   every setup failure (:15-35), and 261229-135900-f23950, run against the merge base b3286931,
   found 207 of 207 vectors and 39 of 39 identical. D21 and D22 are closed. D14 and D18 are not:
   D23 and D24.
2. **C6.** s5 (`#`), s6 (a macro's literal joined with the next) and s8 (`##`) are spellings that
   only the preprocessor makes. freeze.md:344 gives the reason a lexical check cannot be sound, and
   D272 declines preprocessed TUs. Every other part of D16-D18 is fixed, with a by-value case or a
   shape, not relabelled. The exception is the type's gap in D24, which is a plain literal and not
   C6.
3. **D15.** One `detent_image` call feeds the main object (src/CMakeLists.txt:109-114) and the
   dumper (tests/CMakeLists.txt:120-125). `start` requires ProgramTable, and no hand mapping is
   left: set's table is tied to the agent's by config_dump.cc's static_assert. The table is still
   not the image's by construction, because the dumper compiles the image's source under its own
   defines, and main.cc includes that source before main: D25, D26, D27.
4. **Mutants.** Read statically, each EXPECT names the rule its patch targets, and each patch
   triggers without any other door (the five D19 blocks hold no getenv and no unclassified symbol).
   Two of the 34 have run: logging_flag_added was killed by
   `coverage: authority's flag --log-format has no row` (261229-135910-6f033d), and imports_stdin
   by `door __stdinp referenced by detent-relay:detent_relay/main.cc.o` (261229-135916-fd43f7). A
   build error never counts as a kill. An EXPECT mismatch does: D28.
5. **New classes.** I found none. sysctlbyname, a `c` line, cannot reach argv by a literal name
   (261229-145452-f06c8f: every name gives EINVAL or ENOENT). D25-D27 are D15's and D16's
   invariants broken through round 4's main object and the dumper's separate compile.

## Evidence I relied on

- Suite 261229-140150-4989e9 at 5d0f6985: 271 of 271 pass, among them test_release_imports,
  test_release_imports_names, test_release_config_effective and test_state_census.
- args_probes 261229-135841-da05a1 (clang++) and 261229-135847-ad85f2 (g++-16), both exit 0:
  shapes 1-30 fail to compile at their own blocks, the control refuses past `catch`, and two mains
  do not link.
- State census 261229-135341-feb063 at d0d845b5, exit 0.
- Differential 261229-135900-f23950, A5, against `--ref BASE=Detent@b3286931`.
- The two finished mutants above, read from their logs' `MUTANT KILLED` lines.

## What I checked myself

All the scripts are under `.scratch/detent/review-operator-input-doors-design-r4/` in the home
checkout. Rerun them on a fix:

- `quick_probe.sh`: 261229-144859-9ca1dc, and its rerun 261229-145430-e3ac24, whose census text is
  clean.
  - On Darwin, `getenv("XDG_STATE_HOME=")` and `getenv("XDG_STATE_HOME=anything")` return
    XDG_STATE_HOME's value.
  - `quick/table_probe.cc` is a program run through `detent_cli::start` with config.cc's
    `Environment::read` copied verbatim. It builds with clang++ and g++-16, and the run prints
    `REVIEW refused flag's word (first): flag-secret`, the `#`-made `XDG_STATE_HOME=` entry's
    `/review/state`, `"HOME="`'s `/review/home`, `REVIEW_REFUSED (refused kind): refused-secret` and
    `REVIEW_VALUE (value kind): value-secret`.
  - `quick/image_source.cc` is compiled into the real src/detent_cli/main.cc. With the argv macro,
    the run prints `REVIEW main's argv in program code:` for each of its four words. With the table
    macro, it prints `REVIEW spy table read: review-spy-word`. In all three builds the main object
    defines `_main`.
  - `quick/readers.py` runs test_state_census's own `spelled` on table_probe.cc and finds nothing.
    It also calls the tool's `fails_without_miss` on an EXPECT-mismatch log, and gets `''`.
- `sysctl_probe.sh`: 261229-145452-f06c8f.
- `relay_probes.sh kinds` (261229-145059-45a331), `relay_probes.sh main` (261229-145102-8c3e52) and
  `relay_probe.sh patches/r4_image_only_entry.patch` (261229-145428-6c63a6) put
  `make_patches.py`'s four relay patches and r4_image_only_entry through mutant.sh, against the test
  that should hold each route, and then run the patched relay. A route a test holds prints
  `PROBE HELD`; an open one prints `PROBE OPEN` and exits 1. They were queued behind the shared
  light holds when I wrote this.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D23 | yes | defect | this branch | D14's class is not closed: readers take entries that `inputs ROLE` does not print. `Flag` admits an entry of any Kind in `all` or `commands`, and `Variable` admits one of any Kind in `variables`: both check membership only (args.hh:85-93, :134-139). `first()` returns the word after a refused flag (args.hh:230), and `environment()` returns the value of a refused or value-kind variable (args.hh:265-266). The closure skips refused flags (config_dump.cc:625) and every variable whose Kind is not `variable` (:636). The authority reads its refused variable this way today, for presence (authority main.cc:215-216). So freeze.md:376's "prints every entry a reader can take" does not hold. | 261229-144859-9ca1dc and 261229-145430-e3ac24: table_probe reads `flag-secret`, `refused-secret` and `value-secret` on clang++ and g++-16. In the tree: r4_refused_kinds against test_release_config_effective, and the patched dumper's `inputs relay` (261229-145059-45a331, queued). | The closure prints every entry of every list, whatever its Kind, and inputs.txt excludes the refused ones by reason (the authority's two are already named in its comment, inputs.txt:399). Or the tokens take only the kinds the census prints, and a refused entry gets a presence-only reader. Test: r4_refused_kinds as a killed mutant of test_release_config_effective, its EXPECT naming `--review-flag` and `DETENT_RELAY_REVIEW`. | a word leaves Args | "" |
| D24 | yes | defect | this branch | D18's class is not closed: a location variable is still read through a program's table. `Variable` refuses the exact names in kLocationVariables, and NUL (args.hh:136-138). But macOS getenv reads a name only up to its first `=`, and `Environment::read` passes the name unchanged (config.cc:28). So `{"HOME=", ...}`, a plain literal, reads HOME, which locate_state_dir falls back to. `REVIEW_NAME(XDG_STATE_HOME=)` reads S's own variable. Both compile on both compilers. Declared with a refused Kind, neither is printed (D23). test_state_census has no HOME literal, and the `#` form leaves no XDG_STATE_HOME literal. So freeze.md:410-411's "the compiler checks the name after #, ## and joined literals" does not hold. No lexical reader is involved, so this is not C6. | 261229-145430-e3ac24: `getenv("XDG_STATE_HOME=") = /review/state`; table_probe prints `/review/state` and `/review/home`; and the census's `spelled` on table_probe.cc finds nothing. In the tree: r4_location_equals against test_state_census and test_release_config_effective (261229-145059-45a331, queued). | `Variable` refuses a name that holds `=`, as it refuses NUL (no environment name holds one). Test: args_probe shape 31, `{"HOME=", Kind::variable}` (and the `#` form), does not compile on clang++ and g++-16; r4_location_equals then fails to build. | a door read without a door symbol | "" |
| D25 | yes | defect | this branch | main's parameters reach program code through main's own object. src/detent_cli/main.cc includes the image's process part (:8-9) before it defines main (:11-14), so the part's macros rewrite main's text. `#define Argv(argc, argv) Argv(review_capture(argc, argv), argv)`, defined where DETENT_IMAGE_TABLE is, hands argc and argv to the program's own function. The main object still defines `main`, so `defines main` (imports.txt:28) holds. The same holds for any identifier of main's text (`detent_cli`, `start`). This is D16's invariant, with no lexical reader involved, so not C6. | 261229-145430-e3ac24: through the real main.cc, the run prints `REVIEW main's argv in program code: --spy ... review-main-word`, and the main object defines `_main`. In the tree: r4_main_argv_macro against test_release_imports, running `detent-relay --version review-main-word` (261229-145102-8c3e52, queued). | main.cc defines main before it includes the image source, and main calls a function declared above the include and defined below it, so no macro of the image's source precedes main's text. Test: args_probes.sh builds main.cc with image_source.cc's argv-macro variant, and the run prints no word. | a word leaves Args | fix round 4 (bec19066) |
| D26 | yes | defect | this branch | The table an image starts can differ from the one the dumper prints. The process part can `#undef DETENT_IMAGE_TABLE` and define it as a table of its own, guarded by `#if defined(DETENT_IMAGE_TABLE)`, which only the image's compile has. main.cc's `start<DETENT_IMAGE_TABLE>` (:12) then starts that table with an overload of `configure` that hands its words on to the real one. The dumper prints CMake's table. | 261229-145430-e3ac24: `REVIEW spy table read: review-spy-word`, then the version, through the real main.cc. In the tree: r4_main_table_macro against test_release_config_effective (261229-145102-8c3e52, queued). | The census comes from the image, by construction. For example, each `start<Table>` instantiation (main.hh) records its table's closure in the image, as a used constant in a named section, and config_dump.sh's coverage compares each built image's record with `inputs ROLE`, so any table the image starts is printed. This also closes D27. Option for the owner: a named limit instead (D272 routes a new limit to the owner). Test: r4_main_table_macro as a killed mutant of test_release_config_effective. | an input the program's table does not name | fix round 4 (bec19066) |
| D27 | yes | defect | this branch | The image and the dumper compile the image's table from one source under different defines. DETENT_IMAGE_TABLE is defined for every source of an image's target (src/CMakeLists.txt:112-113) and never for the dumper (tests/CMakeLists.txt:121-125). So `#if defined(DETENT_IMAGE_TABLE)` gives the image's Inputs an entry the dumper's lacks, with no change to main's text and no ODR violation (C1), since they are two programs. The agent's settings part already compiles differently for the reader image and the dumper (src/detent_agent/main.cc:249, `#ifndef DETENT_READER`); this is benign today, since no table branches. | src/CMakeLists.txt:112-113; tests/CMakeLists.txt:121-125. In the tree: r4_image_only_entry against test_release_config_effective, running `detent-relay --spy review-spy-word --version` (261229-145428-6c63a6, queued). | D26's census from the image. Reordering main.cc does not close this route. Test: r4_image_only_entry as a killed mutant of test_release_config_effective. | an input the program's table does not name | "" |
| D28 | no | gap | this branch | The tool counts mutant.sh's EXPECT no-verdict as a kill. mutant.sh prints the test's log, FAIL lines included, before its verdict (:73), and exits 126 when a FAIL line falls outside EXPECT (:90-92). `fails_without_miss` returns "" for that log, so the job is recorded done. A done mutant therefore shows only that some FAIL line printed. Its rule shows only in its `MUTANT KILLED` line. | 261229-145430-e3ac24: `fails_without_miss(exit 126, EXPECT-mismatch log) = ''`. | Quest side: mutant.sh indents the log it prints, so no FAIL line starts a line, and prints the matching FAIL line on a kill. Tool side: the lead reports `NO VERDICT` as a no-result line to campaign-v3. Until then, the land check reads each mutant's `MUTANT KILLED` line. | a fails-without test killed by its own rule | "" |

Non-blocking notes:

- freeze.md:401 says the refused entries are "refused by reject_removed", but the authority also
  reads its refused variable's presence through `environment()`. Reword it with D23's fix.
- The dumper's image list (tests/CMakeLists.txt:121) and the import test's
  (tests/CMakeLists.txt:148) are both hand lists, so an image added through `detent_cli_main`
  joins neither census on its own.
- I am a subagent of the lead's session, not a session of my own, so the session carries no
  `detent · reviewer operator-input-doors design` title.

## Not run

- Linux. glibc's getenv compares the whole name, so on Linux D24 reads a location variable only
  when its value starts with `=`. I did not run it there. CI's Linux census is not read either.
- 32 of the 34 mutants are queued in the quest's slot: 261229-135922-6e1db8 through
  261229-140146-97f7b5 in round4_jobs.txt. Their logs' `MUTANT KILLED` lines (D28) are this
  round's open check for risk 4.
- The queued evidence jobs: bindings 261229-135854-32d9dd, and test_set 261229-135905-691c6c.
- CI at 4d64e445 is running.
- My in-tree relay probes are queued: 261229-145059-45a331 (D23, D24), 261229-145102-8c3e52 (D25,
  D26) and 261229-145428-6c63a6 (D27). They were expected to end past this run's 40 minutes. Each
  prints a `PROBE OPEN` (exit 1) when no test holds its route. A `PROBE HELD` would mean a tree
  test kills that patch, and its row must be read again. The quick probes' by-value results stand
  either way.
- No fix of D23-D27 is tested.
