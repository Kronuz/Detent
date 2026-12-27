# operator-input-doors review: architecture

Commit: Detent:2f367ba1 (quest branch head; its code is Detent:f47f9d0b's, the commits after it are
journal only)
Verdict: Rule the threat model by route, not intent: a read at the point where the input is delivered
is a defect, and only five routes (C1-C5, section 2) are named limits. Under that rule D6 and row 310
(refusal text) are defects and D8 stays a limit. Round 3 then closes D5, D6, D7, D9, D10, D11, D12, row
310 and A1 with one mechanism each, at each delivery point, and touches nothing else.
Date: 2026-12-26

Read whole: the quest file and its three Decisions; correctness F1-F3 (Detent:e7826b56); design
D1-D4 (Detent:a0ad1176) and D5-D12 (Detent:722374d3); the journal at 2f367ba1; the doors table,
census and import list items of docs/mechanisms/operator-input-freeze.md (:247-:420); args.hh,
main.hh, environment.hh, args.cc, imports.py (:200-:320), imports.txt (:1-:40), and the call
sites cited below. Every `file:line` is the branch's at 2f367ba1. The probes are under
`.scratch/detent/operator-input-doors-architecture/` in the home checkout. Each one is a job at
2f367ba1:

- P1 `doors_model.sh`: a self-contained model of the round-3 mechanisms. Its control is built and
  run, and each of 10 shapes must not compile. It runs on clang++ and g++-16 with -std=c++20, as the
  project builds. Job 261226-224209-de4af7 (exit 0).
- P2 `init_probe.sh`: two mains linked together. Also an object's init entries, read as the linker
  sees them: Mach-O with both compilers, and ELF x86_64 and aarch64 from clang's cross targets.
  Job 261226-224221-202861.
- P3 `paths_probe.sh`: 14 ordinary spellings of a /proc path (and `XDG_STATE_HOME`), compiled at
  -O3, CMake's Release flags (CMakeLists.txt:14-15); -O2, which some CI jobs use, was not run. Each object is scanned with the branch's `path_pattern` and with D9's
  candidate byte rule. Job 261226-224212-be4bc3.

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| correctness at e7826b56 | 0 | 0 | 2 (F1, F2) | 1 (F3) | 0 |
| design r1 at d29c6948 (after the converge ruling) | 1 (D3: the leaf rule F2's fix chose) | 3 (D1, D2, D4) | 0 | 0 | 0 |
| design r2 at f47f9d0b | 2 (D7 from D1's `holds`, D9 from D3's directory rule) | 4 (D5, D6, D8, D10) | 2 (D11, D12) | 0 | 0 |
| this review at 2f367ba1 | 1 (A1: the object-byte reading F2's fix chose and D3 and D9 kept) | 0 | 0 | 0 | 0 |

Every row is one of three classes: "a word leaves Args" (F1, D1, D2, D5, D6, D7), "a door read
without a door symbol" (F2, D3, D8, D9, A1), and "a configure result reaches the dumper whole" (F3,
D4, D10). D11 is the outcome's environment registry, which was never built. D12 is CI.

## 2. The invariant the current shape cannot hold

Invariant: every route by which operator input reaches program code passes one check that the
toolchain runs at the point where the input is delivered.

The shape checks escapes, not delivery points, so each fix moves the break:

- argv is delivered to `main` and to every initializer, but each program defines its own `main`
  (relay main.cc:245, authority main.cc:588, agent main.cc:728). The program holds argv before
  `detent_cli::main` (main.hh:18-28) builds Args. No test covers it, because args_probe tests
  Args' surface, not who holds argv (D5).
- Readers take any `const E&` (args.hh:97-141). D1's fix made Entry `consteval` and `friend Table`
  (args.hh:50-51), which answers "who may make an entry". The invariant needs "which entries may
  reach a reader". A member template, or a plain `static constexpr E hidden{...}` left out of `all`,
  is a table's own constant, and `first`, `present` and `first_of` read it (D6).
- `as<Other>()` asks the table's own type whether it lists Other (args.hh:150). D1's fix moved the
  decision into code the program writes (D7).
- The file rule reads object bytes (imports.py:229-238, 278-313). The F2, D3 and D9 fixes each
  tuned the byte pattern. P3 shows that GCC at -O3 writes ordinary literals into instruction
  immediates, so no byte pattern holds (A1, below).
- Bindings compile in the dumper's flavor of agent main.cc. D4's fix added a second flavor by hand
  (reader_bindings.cc), and D10 is the third flavor.
- `environment(Variable)` takes one global enum (environment.hh:12-23). It is reachable from any
  object that links config.cc, and nothing names which table owns a variable (D11).

### The threat model as a rule

The lead's model ("ordinary read" against "deliberate circumvention written in this tree") is the
right split. A reviewer cannot apply it to a line as written, though, because intent is not in the
line. Restated as a rule about the route:

A line that obtains operator input outside its program's table is a defect when it takes the
input directly from where the input is delivered. That covers:

- a parameter the runtime passes (`main`'s, an initializer's)
- a value a detent_cli or platform interface returns (an Args reader, a refusal's text,
  `take_logging`'s result, `getenv`, `environ`, `getauxval`, a stream `popen` returns)
- a file whose name a string literal spells as written
- any reader, entry, table or `hands_to` that detent_cli's types admit

The compiler, the linker or the import list can each refuse these routes soundly, so a miss is a
defect whatever the author meant.

A route is a named limit only when the input reaches the line through one of these:

- C1, access the language cannot refuse: an explicit specialization of a befriended detent_cli
  template for the program's own type (`Args<T>`, `start`, the entry tokens), a cast or `memcpy` of
  an object's representation, an ODR violation.
- C2, a name made at run time: characters or numbers assembled into a name, fragments joined at run
  time, `dlsym`, `syscall` and inline assembly, a sysctl MIB, `read(0, ...)`.
- C3, a second process or a channel the code wired: running a program and reading its output,
  status or files, or reading back the program's own output.
- C4, code or configuration outside the checked objects: toolchain objects (crt, the compiler
  runtime), the platform's shared libraries (Q1), the image's entry point and link flags.
- C5, inside an owner: a door's owner object reads more than its row names. The list's unit is
  the object (N6).

A limit's row cites one of C1-C5 and says why no check of that route can be sound. A row that cites
none is a defect. C1-C5 are "deliberate circumvention" made checkable. The lead's examples fall
on both sides: D2's casts and specializations are C1 and D8 is C3. D6 is a defect, because its class
includes the plain unlisted entry, which is the most ordinary line a contributor can write: a new
`static constexpr E` that someone forgets to add to `all` and reads before `check`.

### Each finding against the rule

| Finding | Side | Why |
|---|---|---|
| F1 (Split's vector, Forwarded's `==`, Host::executable) | defect | an Args result returned words; closed in round 2 (shapes 7-11) and kept closed below |
| F2, D3, D9 (/proc literals) | defect | a literal names the file; the byte reading is replaced (A1) |
| A1 (new: GCC's immediates) | defect | P3: ordinary spellings leave no contiguous bytes (section 3.5) |
| F3, D4b, D10 (bindings by flavor) | defect | a proof gap of A5's compile check; one mechanism (3.6) |
| D4a (loader structs) | ruling stands | not a read; the census table and the golden hold them (freeze.md:243-245) |
| D1 (any class is a table) | defect | closed in round 2 by `hands_to`, completed by D7's fix |
| D2a, row 310 (a refusal's text) | defect | `catch (const std::exception& e)` then `e.what()` is one direct step. Row 310's reason ("an exception's text is a string by the language's contract") is false: the text need not be in `what()` (3.3) |
| D2b (a specialization) | limit, C1 | row 311's reason should say access, not ODR: a specialization for the program's own type is legal and is a friend of whatever befriends the template |
| D2c (a cast or `memcpy`) | limit, C1 | representation access |
| r1 N1 (`positional` throws at run time) | closed by D6's fix | a positional token is checked at compile time |
| D5 (main's and initializers' parameters) | defect | the parameters are the delivery point (3.1) |
| D6 (an entry outside the table's lists) | defect | the reader takes the entry directly (3.2) |
| D7 (a `hands_to` that is no `Tables`) | defect | detent_cli's check delegates to program code (3.2) |
| D8 (exec of a shell) | limit, C3 | the shell reads, and the parent reads a pipe it wired; bounded by one door line (3.4) |
| D11 (another program's variable; the logging map) | defect | `environment(Variable::runtime_dir)` in the relay is a direct read (3.3) |
| D12 (CI red) | defect | A4 |
| r2 N2 (literals joined at run time) | limit, C2 | adjacent literal tokens are joined by the compiler and caught (3.5); `"/pr" + std::string("oc")` is C2 |
| r2 N3 (`getauxval`) | defect | `getauxval(AT_EXECFN)` is direct, the same class as argv[0]; a door with Linux owners (3.4) |
| r2 N4 (`sysctlbyname`) | out of scope | FreeBSD runs no list; `sysctl`'s MIB is C2 |
| r2 N5 (`/dev/stdin`, `/dev/tty`) | defect, nit-sized | literal paths and the `stdin` symbols are direct; `read(0, ...)` is C2 (3.4) |
| r2 N6 (a second use inside an owner) | limit, C5 | the cost line, stated as such |
| r2 N7 (a listed table's grammar over another mode's words) | no route | tables bound which tables see the words, not which words; row 298's wording |
| r2 N8 (hand lists) | goes with 3.3 and 3.6 | check_docs with D12c |
| correctness N1 (location variables not in `inputs`) | closed by 3.3 | ConfigInputs lists them |
| correctness N5 (argc 0) | closed by 3.1 | Argv builds the words |

## 3. The design that ends it

Nothing is deleted or reverted. Round 2's mechanisms hold the routes they own: Args' opaque words,
`consteval` entries, `Forwarded`'s one friend, the import list's default deny and per-object owners.
Each item below moves one check to its delivery point. All of them share one token, `Argv` (3.1),
which the environment door (3.3) also needs.

### 3.1 D5: detent_cli owns the only main, and no initializer takes parameters

1. Add `detent_cli/main.cc`, an OBJECT library that each image links (`$<TARGET_OBJECTS:...>`, so
   it is linked whole, never pulled from an archive). It defines
   `int main(int argc, char** argv) { return detent_cli::program(detent_cli::Argv(argc, argv)); }`.
   `Argv` is move-only. Its constructor is private, with `friend int ::main(int, char**)` as its one
   maker, and it holds the words after argv[0]; argc 0 gives none (correctness N5). Its one reader
   is `detent_cli::start`, a function template that deduces the table from `configure`'s parameter
   (`Configuration (*)(const Host&, Args<Table>)`), builds `Host::live()` and the Args, and runs
   `run(configure(host, args))`.
2. Each program's main.cc replaces `main` with
   `int detent_cli::program(detent_cli::Argv argv) { return detent_cli::start(std::move(argv), configure, run, refuse); }`.
   A program's own `main` is then a duplicate symbol at link time. P2 shows this for clang++ and
   g++-16 on ld64 (`duplicate symbol '_main'`); GNU ld's "multiple definition of `main'" is CI's.
   The `envp` parameter and dyld's `apple` reach no program code. The dumper keeps its own `main` and does
   not link the object.
3. Initializers: the import list gains rule 4, `init`, which reads the same source literals and
   tokens as 3.5. No own or pinned source may spell either of these, except an `init PATTERN
   OWNER` line's owner:
   - a constructor attribute: `constructor` inside `__attribute__((...))`, or `[[gnu::constructor]]`
   - an init section name in a literal: `.init_array`, `.ctors`, `.preinit_array`, `.init`,
     `__mod_init_func`

   A C++ dynamic initializer takes no parameters. glibc and dyld still pass argc, argv and envp in
   registers, but no C++ inside it can read them without assembly (C2). An attribute hidden behind
   a macro is still spelled on the `#define` line, so the scan sees it.

   Why the sources, not the objects' init entries: P2 shows that an entry identifies its
   initializer only on some compilers.

   ```text
   Mach-O clang++, init_spy.cc's four entries:
     __GLOBAL__sub_I_init_spy.cc     the C++ dynamic initializer
     __ZL10spy_staticiPPcS0_         __attribute__((constructor)) spy_static(int, char**, char**)
     __Z10spy_externiPPcS0_          constructor(200) spy_extern(int, char**, char**)
     __ZL10spy_placediPPcS0_         a pointer placed in __mod_init_func by hand
   ELF (clang, x86_64 and aarch64): .text+0x30, .text+0x0 and .text.startup+0x0 in .init_array
     (spy_placed, spy_static, _GLOBAL__sub_I_init_spy.cc by the symbol table),
     _Z10spy_externiPPcS0_ in .init_array.200
   Mach-O g++-16, the same source: two entries
     __sub_I_65535_0                 GCC's one function for the dynamic initializer and both
                                     constructors (spy_static, spy_extern)
     __ZL10spy_placediPPcS0_         the hand-placed pointer
   ```

   With GCC, a constructor that takes (argc, argv, envp) hides inside the aggregate an entry names,
   so a rule on entries would hold on clang and miss on GCC, as A1's byte rule does. GCC on ELF
   was not run here. The source rule is independent of the compiler.

   Tests:
   - p1b's patch split in two mutants. Its `main` half fails the build on the duplicate symbol
     (the log names `main`). Its constructor half is killed by test_release_imports on rule 4 (the
     log names the relay's main.cc and the attribute).
   - A third mutant puts the same constructor in the pinned logger's logger.cc. It is killed per
     file at the pin.
   - test_release_imports_names gains by-value cases: the attribute spelled plainly, behind a macro,
     and as `[[gnu::constructor]]`, each refused. A `constructor` in a comment or an identifier is
     not refused.

   First step: `imports.py census` prints every spelling at the head. None is expected (not run).
   Any it finds gets an `init` line with its owner and its row.

### 3.2 D6 and D7: a reader takes only a listed entry of its own table, and only Tables lists tables

1. D6: readers take `Flag<Table>`, `Positional<Table>` or `Variable<Table>` in place of `const E&`.
   Each is a class whose constructor from `const Entry<Table>&` is `consteval`. It throws in the
   constant evaluation unless the entry's address is in `Table::all`, `Table::positionals` or
   `Table::variables`, so an unlisted entry, a member-template entry or a flag read as a positional
   does not compile. Call sites do not change: `args.first(Inputs::port)` converts implicitly. The
   tokens copy at run time, so `first_of` returns one and `check`'s visit passes one. The entries
   configure reads before `check` (help, version, the `set` command) are in `all` already; they
   need no third list. `inputs ROLE` then prints every entry a reader can take. P1 shapes 1-3 (an
   entry in no list, a member-template character matcher, a flag as a positional) do not compile
   on clang++ or g++-16. Each fails with "call to consteval function ... is not a constant
   expression", and the control runs.
2. D7: `template <class List, class Other> inline constexpr bool lists = false;` and its partial
   specialization for `Tables<Listed...>` as a fold of `std::is_same_v`. Then `as` requires
   `lists<typename Table::hands_to, Other>`, and `Tables::holds` goes. A program's specialization
   of `lists` is C1. P1 shape 6 (round 2's `Everything` predicate) does not compile on either
   ("no matching member function for call to 'as'").

Tests: shapes 3-5 of args_r2.cc join args_probe.cc as must-not-compile cases on both compilers,
with an unlisted plain entry and a flag passed as a positional.

### 3.3 D11 and row 310: the environment and refusals go through the program's Args

1. The environment door takes an entry of the program's table, read through the program's Args.
   - `Args<Table>::environment(Variable<Table>)` returns the value. The one reader is
     `detent_cli::Environment::read`, a private static defined in config.cc (getenv's one owner),
     whose friend is `template <class> class Args` (a specialization is C1).
   - The public `environment(Variable)` and `enum class Variable` (environment.hh) go.
   - Each table lists its `variables`. They are entries of `Kind::variable`, the flag being the
     name: the authority's three, detent-agent's and get's (agent main.cc:44-48 and
     `AgentInputs::reader`'s), set's DETENT_PRODUCER_CONFIG (main.cc:129), and the authority's
     removed DETENT_AUTHORITY_WORKERS as `Kind::refused`.
   - ConfigInputs lists the location variables (XDG_CONFIG_HOME, HOME, XDG_STATE_HOME,
     XDG_RUNTIME_DIR). config.cc's location functions read them through a file-static reader in
     the same object.
   - The relay reaching DETENT_RUNTIME_DIR is `Variable<Agent>` against `Args<Inputs>` and does
     not compile (P1 shape 4). A Spy table with its own HOME entry has no Args, because Args'
     constructors are private (friends `start`, `as`, `after`, `split`). Tests make one from an
     `Argv` that only the test library `detent_cli_testing` constructs: the function is non-inline,
     so a shipped image that calls it does not link (P1 shapes 5, 7 and 10).
2. `run` receives values, not the door. configure stores each variable's raw value in its result:
   - agent `setting()` (main.cc:72-77) reads the snapshot
   - the authority's `merged` (main.cc:146-148) reads `request.variables`
   - parsing and refusals stay where they are, so their order is release 1's

   The snapshot equals a later read: setenv, putenv, unsetenv and clearenv are doors with no owner
   (imports.txt:14-17), so the environment does not change within the process.
3. The logging group is a table, `LoggingInputs`. `take_logging` requires it in `hands_to`, and
   returns named fields (`log_level`, `verbosity`, `color` as optionals, and `verbose`) instead of
   the public `std::map` (args.hh:60-64), so no key is computed. args_r2 shapes 1-2 do not compile.
4. Row 310: Args' refusals (`check`, `check_positionals`, `unknown_command`; args.hh:142-144,
   188-202, 250-253) throw `detent_cli::Refused`. It derives from no `std::exception`, and its text
   is private. `start` prints it as `<program>: <text>` and returns the table's usage status (relay
   and authority EX_USAGE, the agent's programs 1; relay main.cc:236-243, authority
   main.cc:581-586, agent main.cc:723-726), so the texts, their order and the exit statuses are
   release 1's. `catch (const std::exception&)` no longer sees the word, and reading `text_` does
   not compile (P1 shape 8, and the control shows the refusal printed by `start` past a
   `catch (const std::exception&)`).
5. `inputs ROLE` prints the closure of the program's table: `all`, `positionals` and `variables`
   over `hands_to`. config_dump.py's coverage reads it. The hand lists go: `kVariables`,
   `kVariables<AgentInputs>`, `kProducerVariable`, get's lines, `list_logging`
   (config_dump.cc:602-648). check_docs reads the same closure (D12c).

Tests: p4's patch does not compile. args_r2 shapes 1-2 and P1 shapes 4, 5, 7, 8 and 10 join
args_probe.cc. census_environment_object stays. The golden and the A5 differential are unchanged.

### 3.4 D8, N3 and N5: running a program, getauxval, stdin

1. D8 is C3. Row 304 narrows: `system` and `popen` are refused because each is a one-call read,
   and a program the code runs is C3. One line bounds who may run a program at all:
   `door detent_cli::exec detent-reader:detent_agent/main.cc.o`. Its two callers are main.cc:285
   and :605, the only objects that reference it. p6's patch becomes a killed mutant, on the owner
   rule, in the relay's object. `exec(Program, ...)`, with the sibling lookup moved into detent_cli,
   would close it by type; that is a larger change than this limit needs.
2. N3: `door getauxval` and `door __getauxval` (imports.txt:111, :266 go from `c` to doors), with
   the owners that CI's Linux census names (the CPU-feature probes). An owner's own use is C5.
3. N5: `door stdin`, `door __stdinp` and `door std::cin` with no owner, and `file /dev/stdin` and
   `file /dev/tty`. `read(0, ...)` is C2. If the lead rules stdin outside operator input, row 318
   says that instead; either way the row must not claim "no symbol names descriptor 0".

### 3.5 D9 and A1: the file rule reads the source's literals, not the object's bytes

A1 (new, blocking, a defect of round 2's mechanism). P3 compiles 14 ordinary spellings at -O3. With
g++-16, three that the doors table counts as refused leave no contiguous `/proc` in the object, and
the branch's rule misses them:

- `char directory[] = "/proc"` then `openat(..., "self/environ")` (case 5)
- `std::ifstream(std::filesystem::path("/proc") / "self" / "environ")` (case 6)
- `std::string path = "/proc"; path += "/self/environ"` (case 13)

GCC writes short literals into 8-byte `movabs` immediates. Cases 2, 3, 4 and 9 match only because
`/proc/se` happened to fall within one 8-byte chunk. Clang kept every literal contiguous. Cases 8
(`path("/") / "proc"`) and 11 (`"--proc/self/environ" + 2`) are missed on both compilers.
g++-16 also misses case 12, characters one at a time, which is C2. CI's Linux matrix builds
with GCC 13, and the shipped RPM builds with gcc-toolset-14 (packaging/rpm/build.sh:27, :44). No byte pattern can hold this, since the bytes do
not exist.

The design that ends it: the `file` rule reads string literals as written.

- For each object of an image, read the files it compiles: its translation unit from
  compile_commands.json and its project and pinned headers from the compiler's depfile.
- Tokenize the string literals (prefixes, raw strings, escapes, and adjacent literals joined as
  the compiler joins them), skipping comments.
- Match `proc` before a `/` or the literal's end, at any offset, and `dev/fd` likewise. That
  catches case 8's bare `"proc"`, case 11's tail, `"/pr" "oc"` and every case above.
- Owners are the source files that spell the path (one place, not every object that includes a
  header).
- Debug information and symbol names are no longer read, so the "bare `proc` is an identifier"
  reason of row 314 goes. What remains is C2: names built from characters, numbers or fragments at
  run time.

test_state_census's LITERALS (`XDG_STATE_HOME` and the store paths, test_state_census.py:20, :60)
is the same reading of object bytes, a second site of A1's class. It moves to the same literal
reader. P3 case 14: with g++-16, `std::string variable = "XDG_STATE_HOME"` leaves the name
non-contiguous, so test_state_census misses it; clang keeps it contiguous.

Tests:
- test_release_imports_names by value: P3's 14 spellings and `"--proc/self/environ"` as literal
  text, each spelled, and `myproc/selfie` and a comment not spelled.
- p3a's patch and P3 cases 5, 6, 8 and 13 as relay mutants, each killed. Their kill on GCC is CI's
  Linux job.
- The existing proc and dev_fd mutants stay.

### 3.6 D10 (and F3, D4b): each struct's binding beside the struct, compiled in every flavor

Next to each configure-result struct, the header that defines it holds one inline function that
binds the struct whole:

```cpp
template <class Visit> void fields(const Produce& p, Visit&& visit) {
	const auto& [host, name, definition, settings] = p;
	...
}
```

Every TU that defines the struct compiles the binding, so every shipped flavor checks its own
arity, and the dumper prints through the same function. The one flavor difference in a result
struct goes: `Settings<Table>::logging` under `#ifndef DETENT_READER` (agent main.cc:56-58) becomes
unconditional, since detent never reads it. A binding then cannot take an `#if`: the flavor without
the field would not compile. reader_bindings.cc and binding_probes.py's STRUCTS and READER_STRUCTS
lists (:29, :50) go.

Test: flavor_bindings.py's eight probes (job 261226-220546-6b33b0 compiled all eight) do not
compile, and binding_probes.py's 18 still do not.

### 3.7 D12: CI green

The reviewer's fixes stand:

1. Add `c bzero`.
2. The `--workers` guard reads the removed-options table.
3. check_docs reads the keys from `inputs ROLE`'s closure.
4. "GCC 16" replaces `g++` in freeze.md:290 and :350.

Push the round's first commit early: arm64 macOS and Linux GCC are CI-only, and A1's kills on GCC
need it.

### 3.8 The door list after round 3

| Route | Door and owner | Check | Test |
|---|---|---|---|
| argv to `main` | detent_cli's main object, its one maker of `Argv` | link: a second `main` is a duplicate symbol | p1b main-half mutant (3.1) |
| argv and envp to initializers | none; `init` lines for any listed exception | import list rule 4 (constructor attributes and init sections in sources) | p1b constructor half, the logger mutant, names by value |
| the words after argv[0] | `Args<Table>`, made only by `start` from `Argv` (tests: detent_cli_testing) | access; the test maker does not link into an image | shapes 1-11, P1 7 and 10 |
| an entry outside the table's lists | `Flag`, `Positional`, `Variable` tokens | `consteval` membership | P1 1-3, args_r2 3-4 |
| a table the program does not name | `lists<hands_to, Other>` | compile | shape 12, P1 5-6 |
| a forwarded argv | `Forwarded`, read only by `exec` | access | shapes 10, 14 |
| argv[0] | nothing: Argv drops it, and the sibling is found from the platform's record | access | shape 11 |
| a refusal's text | `Refused`, printed only by `start` | access | P1 8 |
| the environment | `Args<Table>::environment(Variable<Table>)`; `getenv` owned by config.cc, the pinned logger's two objects, the dumper | compile, and the import list's owner rule | P1 4, p4, census_environment_object, imports_getenv_outside_owner |
| the logging words | `LoggingInputs` in `hands_to`, named fields | compile | args_r2 1-2 |
| the C runtime's argv and environment symbols (`_NSGetArgv`, `environ`, `setenv`, ...) | doors with no owner; `program_invocation_name`, `__progname` and `__libc_stack_end` fail as unclassified | import list | existing mutants |
| `getauxval`, `__getauxval` | doors, owners from CI's Linux census | import list | a mutant calling it from the relay |
| a library call that reads the environment (`system`, `popen`, `setlocale`, `localtime`...) | doors with no owner | import list | x7, x9 |
| running a program | `execv` (args.cc), `detent_cli::exec` (detent's main.cc), the other `exec*` and `posix_spawn*` with no owner | import list | p6 mutant |
| host state (uid, user database, cwd, temporary directory, terminal, resolver, TLS paths, code by name) | doors with owners, each owner a census row | import list | imports_getenv_outside_owner (the owner rule) |
| /proc, /dev/fd, /dev/stdin, /dev/tty as files | `file` lines; owners are source files (/proc: the own-executable lookup) | literals as written (3.5) | proc mutants, p3a, P3 cases |
| stdin | `stdin`, `__stdinp`, `std::cin` doors with no owner | import list | a mutant |
| configuration files | `Location` through ConfigInputs; strict loaders | the golden, the census of fields | test_release_config_effective |
| a dependency's own reads | the same rules over its objects and sources, at its pin | import list | x10, the logger constructor mutant |
| a configure result's fields | `fields()` beside each struct | compile in every flavor | flavor_bindings.py, binding_probes.py |
| coverage | `inputs ROLE` prints the table's closure | the golden, config_dump.py | test_release_config_effective |

Named limits, each with why no check of the route can be sound:

| Limit | Class | Why no check is sound |
|---|---|---|
| a specialization of a befriended detent_cli template for the program's own type; an object's bytes by cast or `memcpy` | C1 | the language admits a specialization for a new type as a friend of whatever befriends the template, and access control does not cover representation |
| a name built from characters, numbers or fragments at run time; `dlsym`; `syscall` and assembly; a sysctl MIB; `read(0, ...)` | C2 | the name exists only in run-time values: no symbol, literal or type carries it |
| another program run to read for the caller; the program's own output read back | C3 | the reading line reads a pipe or a file like any other data; telling them apart needs flow analysis across processes |
| toolchain objects, the platform's shared libraries (Q1), the entry point and link flags | C4 | outside the objects and sources the build checks; their symbols are still classified |
| a door's owner object reading more than its row | C5 | the list's unit is the object; a function-level unit (-ffunction-sections) is a cost choice, not soundness |

Out of scope, not limits: FreeBSD, which runs no list.

## 4. What lands now and what splits

Round 3 is one increment: 3.1 to 3.7, each with its test, at one head, CI green. Its order:

1. 3.7 (CI).
2. 3.1 (Argv, which 3.3 needs).
3. 3.2.
4. 3.3.
5. 3.5.
6. 3.6.
7. 3.4's list lines.

The doors table, the Args and Import list items of freeze.md, and the limit rows rewritten to cite
C1-C5 are in the same increment.

What round 3 must not touch (the diff stays at the doors):

- The frozen golden, the A5 differential and its vectors. Refusal texts, their order and exit
  statuses stay as they are (A3).
- Configure's grammar and readers' semantics (first word wins in detent-agent and get, last in the
  authority and relay), and the loaders and their structs (D4a's ruling).
- imports.txt's `c` and `c++` lines, except `c bzero` and those 3.4 turns into doors.
- The pins in cmake/dependencies.json.
- The config_dump roles other than `inputs ROLE`.
- The 45 stale mutants of landed quests (journal Next 2, the lead's).
- `exec(Program, ...)`, function-level owners (N6), FreeBSD (N4), and OpenSSL's variables (Q1,
  D236).
- No mechanism beyond these seven items, and no new test beyond each fix's test.

What splits:

- **The shipped Linux image is not the image the list checks.** The RPM builds with
  gcc-toolset-14 and links OpenSSL statically (packaging/rpm/build.sh:27, :93), so OpenSSL's own
  objects, and its reads of the environment, are inside the shipped image. Neither rpm.yml nor
  build.sh runs imports.py. For the lead: a before-tag item beside Q1 (run test_release_imports in
  the RPM build, with OpenSSL's objects as toolchain objects whose symbols are classified), or
  state that A4 covers CI's builds only.
- **Owner review of the threat model.** C1-C5 is the lead's model made checkable. Two
  classifications differ from the re-plan: D6 is a defect, and row 310 is a defect. The owner may
  overrule either.

## 5. Process causes

| Cause | Change that stops it |
|---|---|
| Three rounds ran with no rule for a defect against a limit, so each reviewer argued instances and each ruling closed the instances named | the doors table's limit rows cite C1-C5 and a reviewer applies section 2's rule; a row that cites none is a defect |
| Tests enumerated escape shapes (args_probe's 14) instead of the delivery point, so each new shape passed: the converge ruling's "args_probe.cc holds every escape shape" rested on its own list | each door's test is a mutant at its delivery point plus a by-value test of the check itself (imports names, the source reader's literals and attributes) |
| A mechanism's soundness was argued, not measured, against the compilers that ship: the byte rule was never run on GCC objects at -O3, and arm64 only in CI (D12a, A1) | a check that reads build products has a by-value probe on each shipping compiler (P3's cases on GCC in CI's Linux job) before its review |
| Reviews ran at a head whose CI was red for this branch's causes (D12) | no review lens at a head with a red CI of the branch's own; the contributor pushes the round's first commit |
| Fixes added mechanism per instance (reader_bindings.cc for one flavor, the leaf then the directory pattern) instead of moving the check to where the class is decided | a fix round that adds a list, a flavor file or a pattern names the delivery point it checks, or it is a design question first |
