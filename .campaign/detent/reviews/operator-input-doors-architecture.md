# operator-input-doors review: architecture

Commit: d0d845b5 (Detent, round 4's head; the branch head Detent:4d64e445 and the slot build's
Detent:5d0f6985 have the same src, tests and docs)
Verdict: One bounded round, for the owner to allow, that ends the three classes by construction
rather than by more tests:
(1) take the census from the built image, where `start<Table>` leaves its table's whole closure as a
record in a section of the binary, and the test compares that record with `inputs ROLE`; (2) revert
bec19066's include and CMake mapping to a main compiled once, as an OBJECT library, that calls the
image's `program(Argv)`; (3) make each token take only its kind: `Flag` refuses refused entries,
`Variable` takes only variable entries with POSIX names, and a `Removed` token answers only `given`.
No C7: each of D23-D27 has a sound check.
Date: 2026-12-29

## What this review read

- The quest file's Decisions: D242, the 2026-12-26 rulings, and D272 ("a new class goes to the
  owner"). D23-D27 are not new classes: each is a new site of a class an earlier round had.
- The design rounds at 8ecc3ced (D13-D22) and d0d845b5 (D23-D28), and the architecture review at
  2f367ba1.
- The journal, and the freeze page's doors and limits (:285-:346).
- The code: args.hh, main.hh, main.cc, config.cc:27-41, src/CMakeLists.txt:80-180,
  tests/CMakeLists.txt:110-160, config_dump.cc:18-34 and :600-664, config_dump.py, inputs.txt and
  imports.txt.
- The build: packaging/rpm/build.sh, and .github/workflows rpm.yml and ci.yml.

Every `file:line` is the branch's at d0d845b5. The probes are in
`.scratch/detent/architect-operator-input-doors-r5/` of the home checkout, each a job at Detent:4d64e445.

- P1 `record_probe.sh`, job 261229-194736-a13104: exit 0, 108 PASS, 0 FAIL.
  - It models the record. `record/census.hh` is the generator and `start`. `record/image.cc` holds a
    table, D26's spy table, D27's image-only entry and two forged records. `record/main.cc` is the
    program-free main, `record/main_r4.cc` is round 4's shape, and `record/census_read.py` is the
    reader. Against a dumper built without the image's defines, P1 compares the record in the
    linked image, in the image linked with -dead_strip, and in both stripped.
  - Toolchains: Mach-O with Apple clang++ 17 and g++-16 at -O2 and -O3; ELF x86_64 and aarch64 with
    Homebrew clang 23 and ld.lld 23, with and without --gc-sections.
  - Its first run, 261229-192648-25d593, failed on two probe bugs, both root-caused.
    1. -ffreestanding mangles `main` (`_Z4mainiPPc`). So `ld.lld -e main` had no root, and
       --gc-sections dropped all of .text.
    2. g++ refuses a forged non-COMDAT object in the record's section: "section type conflict".

    The rerun takes the entry from main's object and checks that it survives. It also adds a forge
    with the record's own linkage, an inline variable.
- P2 `types_probe.sh`, job 261229-195934-1d4490: exit 0, 88 PASS, 0 FAIL.
  - `types/apply.py` applies 3.4's rules to a copy of the tree: eight exact edits.
  - `types/shapes.cc` holds a control and ten shapes.
  - `types/syntax.py` compiles each of the 66 objects of the slot's build that include args.hh with
    -fsyntax-only (clang++) against the edited copy.

The questions: Q1 (the census from the image) is 3.2 and 3.5, Q2 (main's TU) is 3.3, Q3 (D23 and
D24 by type) is 3.4, Q4 (the limits) is 3.6, and Q5 (the size) is section 4.

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| correctness at e7826b56 | 0 | 0 | 2 (F1, F2) | 1 (F3) | 0 |
| design r1 at d29c6948 | 1 (D3) | 3 (D1, D2, D4) | 0 | 0 | 0 |
| design r2 at f47f9d0b | 2 (D7, D9) | 4 (D5, D6, D8, D10) | 2 (D11, D12) | 0 | 0 |
| architecture at 2f367ba1 | 1 (A1) | 0 | 0 | 0 | 0 |
| design r3 at 8ecc3ced | 5 (D13, D14, D15, D17, D18) | 1 (D16) | 0 | 0 | 0 |
| design r4 at d0d845b5 | 2 (D25, D26: bec19066, D15's fix) | 3 (D23, D24, D27) | 0 | 0 | 0 |

Since round 3, every blocking row belongs to one of three classes:
- "A word leaves Args": D13, D14, D16, D23 and D25.
- "A door read without a door symbol": D17, D18 and D24.
- "An input the program's table does not name": D15, D26 and D27.

Seven of those eleven came from the previous round's own fix. Both of round 4's came from one commit,
bec19066, which tied the image to the dumper by a textual include and a CMake name.

## 2. The invariant the current shape cannot hold

The census the test reads must be the set of entries the shipped image's readers can take.

Three shapes break it, and each fix moved the break to the next channel:

1. **The census comes from a second compile.** release_config_dump compiles each image's process part
   again (config_dump.cc:27-30), under defines the image's compile lacks. But the image decides what
   it starts in its own compile.
   - Round 3 tied the two compiles through `program()`, which could start another table (D15).
   - Round 4 tied them through CMake's `detent_image` and an include of the process part into main's
     TU (src/CMakeLists.txt:88-114, main.cc:8-14). That tie opens three channels. The part's macros
     rewrite main (D25), the part redefines the table's name (D26), and a define that only the
     image's compile has selects an entry (D27).
   - DETENT_READER is a second define of that kind: detent-reader has it (src/CMakeLists.txt:160),
     the dumper never sets it, and the agent's process part already varies by it
     (src/detent_agent/main.cc:249-252).

   No tie between two compiles is sound, because each tie is a name the program can redefine.
2. **One set has two enumerations.** The census walks the lists through a Kind filter
   (config_dump.cc:625, :636), while the tokens accept any Kind in their list (args.hh:102-104,
   :134-139). That is D23.
3. **A name rule is a blacklist.** `Variable` refuses the exact location names and NUL
   (args.hh:136-138), but getenv matches a name only up to its first `=`. That is D24.

## 3. The design that ends it

### 3.1 Deletion first

Revert bec19066's mechanism:
- `detent_image()` and `detent_cli_main()` (src/CMakeLists.txt:88-114), with the
  DETENT_IMAGE_SOURCE, DETENT_IMAGE and DETENT_IMAGE_TABLE defines.
- main.cc's include of the process part (:8-9).
- The dumper's DETENT_TABLE_* loop (tests/CMakeLists.txt:121-125).

Also delete the dumper's own enumeration, `closure<Table>` (config_dump.cc:605-644).

This costs no behavior. The check these held, that the dumper prints the table the image starts,
becomes 3.2's.

### 3.2 The census from the built image (D15, D26, D27)

No existing mechanism reads what the binary starts, so this one is new.

- **The generator.** `src/detent_cli/census.hh` defines `census<Table>()`, consteval, which writes the
  table's closure over `hands_to`. That is every entry of every list, by kind and unfiltered: `flag`,
  `removed-flag`, `command`, `positional`, `env` and `removed-env`. The locations print as `env`, and
  the logging spellings print as take_logging matches them (today's closure rule, moved). The record
  is framed by `DETENT-CENSUS 1` and `table PROGRAM` at the start and `end` at the end.
- **The record.** `start<Table>` holds
  `static constexpr auto record [[gnu::used, gnu::section(S)]] = census<Table>();` and the code
  reference `asm volatile("" : : "r"(record.bytes));`. S is `__TEXT,__detent_census` on Mach-O and
  `.detent_census` on ELF. The record therefore comes from the image's own compile: it names
  whatever table the image's start instantiates, under whatever defines.
- **The dumper.** `inputs ROLE` writes `census<T>()` for the role's table, which the dumper names
  directly (detent::relay::process::Inputs and the rest). One generator serves the image and the
  dumper.
- **The reader.** `tests/release/compat/census_read.py` uses the standard library only, so it runs
  on Python 3.11, the RPM container's. It reads Mach-O 64 sections (thin and fat, each slice
  separately) and ELF 64 sections. A section may hold only records and NUL padding, and each record
  must parse whole. The image's census is the union of its records. No section, no record, or a
  malformed record is a FAIL. The reader needs no otool or readelf, so the same test runs on macOS
  and Linux.
- **The test.** test_release_config_effective takes `--image ROLE=$<TARGET_FILE:...>` for each image
  the build makes: relay, authority, agent, and get for `detent`. It compares each image's record
  with `DUMPER inputs ROLE` as sets. A mismatch fails with a line like `census: detent-relay has
  flag --spy; the dumper's relay table has not`. Coverage against inputs.txt then runs on the
  records.

Measured in P1. Each Mach-O cell covers clang++ and g++-16 at -O2 and -O3, each linked plain, with
-dead_strip and stripped. Each ELF cell covers x86_64 and aarch64 with ld.lld, with and without
--gc-sections.

| Variant | Mach-O | ELF |
|---|---|---|
| control | EQUAL 9 lines | EQUAL 9 lines |
| D27: an entry under a define only the image's compile has | DIFFER +flag --image-only | DIFFER +flag --image-only |
| D26 and D15: a spy table started instead (also in round 4's shape) | DIFFER +flag --spy | DIFFER +flag --spy |
| a forged record beside the spy | DIFFER +flag --spy +flag --version (g++ refuses the non-COMDAT forge; the inline one builds) | DIFFER +flag --spy +flag --version; --gc-sections drops the unreferenced forge |
| no code reference (`used` only) | EQUAL under -dead_strip | NO SECTION under --gc-sections |
| `used, retain`, no code reference | not run | EQUAL under --gc-sections |
| the record outside its section | NO SECTION | not run |
| -g | one copy of the record, in the section | not run |

A forge can only add lines. A link that drops the record leaves no record, which FAILs and never
passes.

Fails-without tests:
- image_table_spy (D15), r4_main_table_macro (D26) and r4_image_only_entry (D27), each rebased onto
  this shape and killed by `census: ... has ...`.
- record_dropped (the section attribute removed), killed by `no census record`.

### 3.3 main in a TU no image code reaches (D25)

This is the round-3 architecture's shape (2f367ba1, 3.1), which bec19066 replaced:

```cmake
add_library(detent_cli_main OBJECT detent_cli/main.cc)
target_link_libraries(detent_cli_main PRIVATE detent_cli)
target_link_libraries(detent-relay PRIVATE detent_cli_main)  # every image and twin
```

```cpp
#include "main.hh"
int main(int argc, char** argv) { return detent_cli::program(detent_cli::Argv(argc, argv)); }
```

- **program.** main.hh declares `int program(Argv)`. Each image defines it in its own main.cc,
  outside the settings part: `return detent_cli::start<Inputs>(std::move(argv), configure, run,
  refuse);`. The agent's version starts GetInputs under DETENT_READER and AgentInputs otherwise.
- **Why no macro reaches main.** main.cc is a single compile shared by every image. An OBJECT library
  takes none of its consumers' PRIVATE properties, so no image's macro or define reaches main's text.
- **Why program sees no word.** Argv stays opaque and move-only, and `program` is not its friend, so
  `program` can only hand Argv on to start.
- **The defines line.** imports.txt's `defines main detent_cli_main:detent_cli/main.cc.o
  release_config_dump:...` names that one object for every image. This is D16's rule, written for
  this shape. A program's own `main` is a duplicate symbol.
- **Measured in P1.** With both compilers at -O2 and -O3, the argv macro beside the program-free main
  captures no word. In round 4's shape, the same macro captures both words.
- **Fails-without tests.** args_probes' D25 check builds the program-free main.cc beside an image TU
  that holds r4_main_argv_macro's macro, and requires that no word is captured. With main.cc's
  include restored (round 4's shape), the same check captures both words and fails. defines_main
  stays.

The tie that D15 asked of `program()` is now 3.2's record.

### 3.4 Each token takes only its kind (D23, D24)

- `Flag` refuses a `Kind::refused` entry.
- `Variable` takes only a `Kind::variable` entry with a POSIX name, `[A-Za-z_][A-Za-z0-9_]*`, which
  holds no `=` and no NUL. It still refuses the location names.
- A new `Removed<Table>`, consteval from a refused entry of any list, is read only by
  `bool given(Removed<Table>)`.
- `Args<Table>` asserts that `variables` holds only variable and refused entries with POSIX names.
- Two call sites change:
  - The authority's becomes `reject_removed(kRemovedWorkers, args.given(Inputs::workers),
    args.given(Inputs::workers_variable))` (main.cc:215-216).
  - The agent's `first_words` takes value entries by `if constexpr` (main.cc:88-98).
- The census prints refused entries as `removed-flag` and `removed-env`. inputs.txt excludes those 11
  by reason: the authority's 2 and get's 9.
- getenv on both libcs matches a name without `=` or NUL whole. So the exact location names are the
  only spellings that read a location, and `Variable` refuses them.
- Measured in P2:
  - On today's tree, eight of the shapes compile: the word after a refused flag, a refused
    variable's value, a value entry among the variables, `"HOME="`, a `#`-made
    `"XDG_STATE_HOME="`, a name with a dot, a name with a digit first, and `"HOME="` in a table but
    never read. Only an exact location name is refused today.
  - On the edited tree, with clang++ and g++-16, the control runs through `detent_cli::start` and
    reads as written, and all ten shapes fail to compile. Each error names its rule: "a refused
    entry", "holds variable and refused" (Args' assertion on the names) or "an entry that is not
    refused" (`given` of a live entry).
  - All 66 objects that include args.hh compile against the edited tree: every image's main.cc, the
    dumper, the twins and the tests. So no table today breaks the rules, and the two changed call
    sites build.
- Fails-without tests:
  - args_probe shapes 31-40 (P2's ten) on clang++ and g++-16.
  - r4_refused_kinds and r4_location_equals no longer build, and their EXPECT is the rule's text.
  - removed_entry, a refused entry added to the relay's table, is killed by coverage
    (`removed-flag --x has no row`). Today's filtered census lets it pass.

### 3.5 The shipped build (the census part of hunt row 126)

With the record, the shipped binary's census can be read without the dumper:
- **The check.** After `cpack` (build.sh:102), build.sh extracts the RPM's payload and runs
  `config_dump.py census --image ROLE=PATH... inputs.txt`, which checks each record's coverage
  against inputs.txt. python3.11 is already in the container (:36).
- **The GCC evidence.** rpm.yml runs on quest/** pushes that touch packaging/rpm/** or
  src/CMakeLists.txt (:25-36), and this round touches both. Its push therefore runs the check with
  gcc-toolset-14 on both architectures: the GCC-on-ELF cell that P1 cannot run on this host.
- **What stays in hunt row 126.** imports.py in the RPM stays there, since it must classify
  OpenSSL's static objects.

### 3.6 The limits after this (Q4)

| Limit | After |
|---|---|
| C1 | Stays, with wider wording: "any detent_cli template" rather than "a befriended detent_cli template". An explicit specialization of `census` for the program's table writes the same false record into the image and the dumper. A specialization of `start` alone is caught: its record differs from the dumper's, or it has none. |
| C2, C3, C5 | Unchanged. |
| C4 | Unchanged. The record adds a link-flag dependency, and it fails safe: a link that drops the section leaves no record, which FAILs. |
| C6 | Narrows to the import list's `file` and `init` rules. main's route is the build's shape (3.3), names are a type rule (3.4), and the table is the binary's (3.2). None of them reads a spelling. |
| C7 | None. Each of D23-D27 has a sound check: D23 and D24 by type, D25 by one compile and the `defines` line, D26 and D27 by the shipped binary's record. |

One boundary is not a finding. `configure` can still behave differently in the image's compile and
the dumper's, under `#ifndef DETENT_PROCESS_SETTINGS_ONLY`. Both compiles read only table entries, so
this is a question of the dump's fidelity, not an input route. A5's differential, which runs both
binaries on the same vectors, and the golden hold it.

## 4. What lands now and what splits

**Now:** one bounded round at d0d845b5's code that carries 3.1 to 3.5, plus the freeze page's rows
and limits. Counted from today's files and P1's and P2's models, it is about 21 files and roughly
+500/−150 lines, half of them tests:
- src: census.hh (new, ~90), main.hh (+8), main.cc (−8), args.hh (+45), CMakeLists.txt (−30), and
  the three images' main.cc (+5 each).
- tests: census_read.py (new, ~160), config_dump.cc (−45), config_dump.py (+40), config_dump.sh
  (+8), tests/CMakeLists.txt and the two twins' CMakeLists (±15), inputs.txt (+11), imports.txt
  (1), args_probe.cc (+70) and args_probes.sh (+20).
- packaging/rpm/build.sh (+10) and operator-input-freeze.md (±50).

One round can carry it:
- Each piece already has its fails-without test, either a round-4 mutant to rebase or a P1 or P2
  shape.
- The only cell not measured here is GCC on ELF.
- The round's first push is the record check, and its review waits for CI (Linux GCC 13,
  ci.yml:20) and the RPM workflow to pass.

**Splits:**
- Hunt row 126: imports.py in the RPM.
- D28: the tool counts a mutant's EXPECT no-verdict as a kill. The lead takes it to campaign-v3.

**If the owner allows no round,** D23-D27 stay open defects, not limits, and go to hunt rows. Landing
d0d845b5 then ships D25 and D26, which bec19066 introduced. Reverting bec19066 alone closes D25 and
D26 but reopens D15. It also leaves D23, D24 and D27 open (D27 through DETENT_READER and the
settings guard).

## 5. Process causes

| Cause | Change that stops it |
|---|---|
| A reviewer's fix line became a class's design without a check. D15's "CMake names each image's table once" added a second tie between two compiles (bec19066), and D25 and D26 broke it. | A converge fix states the invariant it holds and every channel into it, or it goes to the architect. A reviewer's fix line is a hint, not a design. |
| One set had two enumerations: the census's Kind filter and the tokens' membership. | One enumeration in detent_cli, used by the tokens, the record and the dumper. |
| A name rule was a blacklist, for a reader that matches by prefix. | A rule on a name is a whitelist of the reader's grammar. |
| GCC on ELF runs only in CI: Linux GCC 13, and gcc-toolset-14 in the RPM. | The round's first push is the record check, and the review waits for CI and the RPM workflow. |
| D28: a mutant's EXPECT no-verdict counts as a kill. | campaign-v3 (lead). |

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| A2 | yes | defect | this branch | D15, D26 and D27 have one cause: the census comes from a second compile, tied to the image by names. DETENT_READER, a second define that only the image's compile has, is a further site of D27. | P1 261229-194736-a13104 (D26 and D27 DIFFER in the record on every toolchain and link); config_dump.cc:27-30; src/CMakeLists.txt:88-114, :160; src/detent_agent/main.cc:249-252 | 3.1, 3.2 | an input the program's table does not name | fix round 3 (7ebeeadd) for D15; fix round 4 (bec19066) for D26; "" for D27 |
| A3 | yes | defect | this branch | D25: main's TU compiles the image's process part, so the part's macros rewrite main. | P1 (the D25 rows); main.cc:8-14 | 3.3 | a word leaves Args | fix round 4 (bec19066) |
| A4 | yes | defect | this branch | D23: one set has two enumerations, the census's Kind filter and the tokens' membership. | config_dump.cc:625, :636; args.hh:102-104, :134-139; P2 261229-195934-1d4490 (the three D23 shapes compile today and are refused by the edited tree on both compilers) | 3.4 and the unfiltered census of 3.2 | a word leaves Args | "" |
| A5 | yes | defect | this branch | D24: the name rule is a blacklist, while getenv matches by prefix up to `=`. | args.hh:136-138; config.cc:28; P2 261229-195934-1d4490 (the D24 and name shapes compile today and are refused by the edited tree on both compilers) | 3.4's name rule | a door read without a door symbol | "" |
| A6 | no | gap | this branch | GCC on ELF is not measured. This host has no ELF GCC. | P1's toolchains | 3.5; the record check is the round's first CI and RPM run | the evidence at the head | "" |
| A7 | no | nit | this branch | Under ELF --gc-sections, `used` alone drops the record. | P1's NO_ANCHOR rows | Keep the code reference (or add `retain`), and say so in census.hh. | the record survives the link | "" |
| A8 | no | nit | this branch | The dumper's `env PATH` line is not a table entry, so record == `inputs ROLE` would fail for get. | config_dump.cc:660 | config_dump.py adds it after the equality check, as the exec door's line. | coverage | "" |
| A9 | no | nit | this branch | C1's wording covers befriended templates only, so it misses a specialization of `census`. | operator-input-freeze.md:295-297, :339 | 3.6 | the named limits | "" |

## Not run

- **GCC on ELF.** CI's Linux GCC 13 and the RPM's gcc-toolset-14 on x86_64 and aarch64: this host has
  no ELF GCC. P1's ELF cells are clang 23 with ld.lld, and GNU ld is not run. The round's first CI and
  RPM runs are the required probe.
- **The record in the real tree.** P1 models the generator and `start` with the real shapes: lists,
  hands_to, locations and a refused kind. It does not model the logging spellings, the agent's two
  tables, or SetInputs through hands_to.
- **g++ over the tree.** P2's 66-object check ran with clang++ only, the build's compiler; g++-16
  compiled the shapes and the control.
- **A fat image.** The reader handles one, but no fat image was built.
- **The RPM container.** Neither rpm2cpio's payload nor brp-strip's effect on the record was run.

## Notes

- This architect is a subagent of the lead's session, not a session of its own, so it carries no
  `detent · reviewer operator-input-doors architecture` title.
- 261229-194736-a13104 supersedes P1's first job, 261229-192648-25d593, for the two probe bugs above.
- 261229-195934-1d4490 supersedes the cancelled 261229-192650-d5c309. It runs the same script with a
  15-minute window, which the queue starts sooner.
