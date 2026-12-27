# operator-input-doors review: design

Commit: f47f9d0b
Verdict: CHANGES
Date: 2026-12-26

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

A whole-mechanism re-review of the converge ruling's code: how operator input reaches detent,
detent-agent, detent-authority and detent-relay, and what stops every other route. The mechanisms are
the right ones (an opaque Args, a closed entry type, a default-deny import list with per-object
owners), and the rows that rest on them hold. The doors table is not complete, though. Six routes
compile, link and pass every check, and the table neither refuses nor names them (D5-D9, D11). One
class is still open in the build flavors (D10). D5-D10 carry the classes of round 1's D1-D4, so the
converge item opens again (review.md item 4). CI is also red at this head for three reasons this
branch introduced (D12). Each finding's Fix names the design that ends its class, not the instance.

Answers to the four questions:

1. The table is incomplete. These rows are missing:
   - main's and initializers' parameters (D5)
   - an entry from a table's member template (D6)
   - a hands_to that is not a `Tables<...>` (D7)
   - a program run through `detent_cli::exec` (D8)
   - a path at a literal's tail (D9)
   - another program's variable, and the logging group under any table (D11)

   A getenv in a dependency's constructor is refused per object (the x8 and x10 mutants). Inside an
   owner it is row 315's limit. The constructor's own (argc, argv, envp) are D5. A field under a
   build flag is D10.
2. These rows rest on a rule that does not hold by construction, so their tests prove instances:
   - 295 and 301: nothing checks main (D5)
   - 297: shape 13 covers run time, not a template parameter (D6)
   - 298: shape 12 does not constrain hands_to's type (D7)
   - 304: x7 and x9 cover `system` and `setlocale`, not a shell run through exec (D8)
   - 307: test_path_pattern asserts the tail miss (D9)

   Rows 302, 303, 305, 306, 308 and 309 hold by construction (default deny and per-object owners),
   and their mutants prove the mechanism.
3. The reasons are true and the line applies for rows 310, 311, 313 (syscall, asm), 315 (dlsym), 316
   and 317. The reasons are wider than true for rows 312 (getauxval), 313 (sysctlbyname), 314, 315 (a
   second use in an owner) and 318: see D9 and N2-N6.
4. Three hand lists must be edited and fail silently when forgotten (N8). An unclassified toolchain
   symbol fails loudly, which is the right cost, but CI's matrix is its only full run (D12a).

## Evidence I relied on

These jobs, all terminal at f47f9d0b and none rerun:

- The suite: 261226-210404-ebc2c1, 271/271.
- A1: 261226-210314-1b2a78 (clang++) and 261226-210317-10fe5a (g++-16).
- The A2 mutants, each killed: 1c5ffe, 6e710f, ced786, 9f5868, 105fdd, a1f994, cd356f, 6eef23,
  f29a4d, f3aebd and df4291.
- census_environment_object: 410696.
- A5: 78d82b and eb08ea.
- msg-1: 0d9c2c.

They prove the shapes and symbols they list. My questions were about the rows they do not cover.
CI: run 52048164329 at f47f9d0b completed as a failure (D12), and Docs run 52048163926 failed.

## What I checked myself

The scripts are under `.scratch/detent/review-operator-input-doors-design-r2/` in the home checkout.
To rerun one at a fix, use the same command.

1. `args_r2.sh` (args_r2.cc), job 261226-220540-6ff674 (exit 1). It compiles seven shapes against
   f47f9d0b's args.hh, builds and runs each with clang++, and runs g++-16 -fsyntax-only. The control
   parses its table and refuses `--bogus`. Shapes 1-6 compile on both compilers, and each run reads a
   word:
   - shapes 1-2, take_logging's map iterated, and indexed by a computed key (D11)
   - shapes 3-4, member-template entries (D6)
   - shape 5, hands_to `Everything` (D7)
   - shape 6, a listed table over another mode's words (N7)
2. `relay_probe.sh PATCH TEST [RUN]` runs each relay patch through the quest's mutant.sh, then runs
   the patched binary:
   - `p1b_main`, job 261226-222033-123377 (D5). Its first version, 261226-220540-335681, was killed
     only by the probe's own unclassified `strncmp`. The run read every route there too.
   - `p6_exec_shell`, job 261226-220541-a7a757 (D8)
   - `p3a_proc_tail`, job 261226-220542-7cd495 (D9)
   - `p3b_proc_joined`, job 261226-220543-42a644 (N2)
   - `p4_relay_agent_variable`, through test_release_config_effective and `dump_relay_runtime.sh`
     (job 261226-220544-e3fe6b), and through test_release_imports (job 261226-220545-a66567) (D11)
3. `flavor_bindings.py`, job 261226-220546-6b33b0 (exit 1), applies binding_probes.py's mechanism to
   the shipped flavors (D10). It first prints each shipped main.cc's compile flags from
   compile_commands.json.
4. I read CI's failed logs (`ci-*.log` in the same directory).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D5 | yes | defect | this branch | The outcome says "detent_cli owns the only `main`", but each program defines its own `int main(int argc, char** argv)` (relay main.cc:245, authority main.cc:588, agent main.cc:728), which calls the header template `detent_cli::main` (main.hh:18-28). Nothing checks that main is "that one line" (freeze.md:355). So argv's words, argv[0], a third `envp` parameter (and dyld's fourth, `apple`), and the argc, argv and envp that glibc and dyld pass to every initializer all reach code with no door symbol and no file. Rows 295, 301 and 302 claim this route is closed, and no row names it. | 261226-222033-123377: MUTANT SURVIVED. Relay main.cc took `--review-spy`'s word and shifted argv before the table, scanned envp, and an `__attribute__((constructor))` read both. The run printed `REVIEW main argv: from-argv; main envp: from-envp; initializer argv: from-argv; initializer envp: from-initializer`, and `--version` still answered. | The design that ends it: detent_cli's own object defines `main`, in an OBJECT library each image links, so a program's own `main` is a duplicate-symbol link error. That `main` calls the program's `configure`, `run` and `refuse` by fixed names. The alternative is that the import list fails an image whose `main` is defined outside detent_cli's object. Initializers' parameters get a row: a named limit (the loader passes them to every initializer), or a check that each init-array entry is a compiler-generated static initializer. Test: p1b's patch as a killed mutant. | a word leaves Args | "" |
| D6 | yes | defect | this branch | Readers take any `const E&` (args.hh:97-141) and never check it against the table's lists. A table's member template therefore makes entries that no list holds. `template <Literal L> static constexpr E named{L.view(), ...}`, read as `first(Templated::named<"--secret">)`, spells the word at the reader's call site: X4 at compile time. `template <char C>` entries over `make_integer_sequence<char, 127>` through `first_of` are X3's character matcher. Row 297 ("every entry is a constant of its table's text") holds only for entries the table spells. `inputs ROLE` prints `all` (config_dump.cc:602-606), so neither the census nor the golden sees these entries. A configure that reads before `check`, as it does for help and version, acts on the word. | 261226-220540-6ff674 shapes 3 and 4 compile on clang++ and g++-16: READ hidden, READ -q | The design that ends it: every reader checks that its entry is in the table's lists, as `Split::positional` already does (args.hh:240-243). The lists are `all`, `positionals`, and one list for the words configure reads before `check` (help, version, the `set` command). The check runs at compile time with the entry as a template argument (`first<&Inputs::config>()` with a `listed` constraint), or at run time by throwing `std::logic_error`. The lists then are the census. Test: shapes 3-4 in args_probe.cc. | a word leaves Args | "" |
| D7 | yes | defect | this branch | `as<Other>()` requires `Table::hands_to::template holds<Other>` (args.hh:150) of whatever type hands_to names. `struct Everything { template <class> static constexpr bool holds = true; }` hands the words to every table, and a Spy beside the program's table reads by index again (round 1's D1 shape). freeze.md:335-338 ("only the program's table and those it lists see its words") and row 298 hold only when hands_to is a `Tables<...>`. | 261226-220540-6ff674 shape 5 compiles on both compilers: READ app:k | The membership test becomes detent_cli's own, defined only for its template: a variable template `lists<L, O>` that is false by default, and a fold of `std::is_same_v` over the pack in its partial specialization for `Tables<T...>`. Then `as` requires `lists<typename Table::hands_to, Other>`. A program's specialization of `lists` falls under row 311's limit. Test: shape 5 in args_probe.cc. | a word leaves Args | fix round 2 (cfebf6fe) |
| D8 | yes | defect | this branch | `detent_cli::exec(program, Forwarded)` (args.hh:77-79, args.cc:7-11) is a public function of execv's one owner object, and `Forwarded` has a public constructor (args.hh:70). Any object can therefore run any program with any argv. `fork` (imports.txt:242), `pipe` (:320) and `dup2` (:206) are `c` lines, and `exec("/bin/sh", Forwarded({"-c", "printf %s \"$HOME\""}))` in a child returns the environment to the parent through the pipe. Row 304 says a shell is stopped because `system` is a door with no owner. But the owner rule holds which objects call `execv`, not which objects call `exec` or what it runs. `env`, or any binary that echoes its argv, would do the same. | 261226-220541-a7a757: MUTANT SURVIVED (test_release_imports passes). The run printed `REVIEW shell HOME=/review/home`. | The design that ends it: exec runs only a program that detent's own resolver names. `exec(const Sibling&, const Forwarded&)`, where `Sibling` has a private constructor whose one friend is the own-executable lookup (agent main.cc:546), so a path that a file spells does not compile. The alternative makes `detent_cli::exec` an import-list door, by its mangled name, whose owners are its two callers' objects (agent main.cc:285, :605). Test: p6's patch is a killed mutant, or does not compile. | a door read without a door symbol | "" |
| D9 | yes | defect | this branch | `path_pattern` (imports.py:229-235) matches `proc/` only at a string's start or after `/`. So a path at a literal's tail passes: `static const char kWords[] = "--proc/self/environ"`, then `openat(open("/"), kWords + 2)`. The object's bytes spell `proc/self/environ` contiguously, so row 314's reason ("no bytes of the object spell the path") does not cover it, and test_path_pattern.py:31 asserts the miss (`myproc/self`, not spelled). Round 1's leaf rule (`file /environ`, imports.txt:26 at d29c6948) matched this tail; the directory rule lost it. | 261226-220542-7cd495: MUTANT SURVIVED (test_release_imports passes) | The design that ends it at the byte level: a path is spelled wherever its bytes are contiguous. That means `proc/` followed by a /proc entry (`self`, `thread-self`, a digit, `%`) at any offset, `/proc` before a `/` or a NUL, and `dev/fd` likewise. The one named limit is then a path that no contiguous bytes spell (N2). Test: test_path_pattern cases `\0--proc/self/environ\0` and `\0myproc/self\0`, both spelled, and p3a's patch as a killed mutant. | a door read without a door symbol | fix round 2 (cfebf6fe) |
| D10 | yes | gap | this branch | Shipped detent-agent compiles main.cc with DETENT_WITH_MANAGED_AGENT=1 and DETENT_WITH_PRODUCER=1 (src/CMakeLists.txt:96, :105), and no shipped image defines DETENT_PROCESS_SETTINGS_ONLY. config_dump.cc:27 and reader_bindings.cc:6 define SETTINGS_ONLY before including main.cc, and both build without the other two (tests/CMakeLists.txt:114-137). A field under any of the three flags compiles in both bindings and reaches the shipped image's configure result unbound. That holds in Produce, SetSettings, Daemon, ManagedRun, the relay's Settings, the authority's Configured, Status and Get. freeze.md:372-375 covers only the DETENT_READER flavor. binding_probes.py's STRUCTS (:29) and READER_STRUCTS (:50) are hand lists. | 261226-220546-6b33b0: both controls compile, and all eight probes `FAIL ... compiles`. The shipped flags are printed from compile_commands.json. | The design that ends it: the binding compiles in every TU that compiles the struct. A header of non-template inline functions, one structured binding per struct, is included by each main.cc after its process region, and the dumper prints through it, so each shipped flavor checks its own arity. reader_bindings.cc and the flavor lists then go. The alternative is a source check that allows no preprocessor condition inside the process region. Test: flavor_bindings.py's eight probes do not compile. | a configure result's struct reaches the dumper whole | "" |
| D11 | yes | gap | this branch | The registry is built for flags only. The outcome and the contract name `environment(Entry)` and each program's entry enum, and the outcome says "the hand lists ... go". But `environment(Variable)` (environment.hh:12-23, config.cc:44-47) takes one global enum, so any program reads any program's variable. Each program's variables are hand lists that the dumper prints (`kVariables`, `kVariables<AgentInputs>`, `kProducerVariable` and get's lines, config_dump.cc:615-647), and coverage reads only those lists (config_dump.py:330). The logging group has the same shape: `take_logging()` (args.hh:158-182) exists on every Args with no hands_to, and it returns a public `std::map` (args.hh:60-64) that a reader iterates or indexes by a computed key, even under a table that names no logging. The journal's ruling put the map outside "a word leaves Args"; it is a site of this class instead. | The relay reads detent-agent's DETENT_RUNTIME_DIR as its own runtime directory. Job 261226-220544-e3fe6b: test_release_config_effective passes, and the dumper's relay role prints `process.runtime_dir=/review/agent-runtime`. Job 261226-220545-a66567: test_release_imports passes. Job 261226-220540-6ff674 shapes 1-2: READ `--color anything`, READ whatever. | rc5-operator-values D1's registry. Each program's table holds its variables as entries: its own, plus the shared groups through hands_to (ConfigInputs, the location variables, the logging words as a table). `environment()` takes an entry of the program's table. take_logging requires the logging table in hands_to and reads by entry. `inputs ROLE` prints the table's closure, and the hand lists go. Test: p4's patch and shapes 1-2 do not compile. | an input the program's table does not name | "" |
| D12 | yes | defect | this branch | CI is red at f47f9d0b, from three causes. (a) On macos-arm64, test_release_imports reports `unclassified bzero (_bzero)` in all five images, here and at 8378e7b5. imports.txt:92 classifies x86_64's `__bzero` but not arm64's `bzero`, and every local run is x86_64. (b) source-checks: the guard against the removed `--workers` matches authority main.cc:79, :86 and :191, while base refused it from detent_cli's table only (config.cc:247). (c) Docs: check_docs.py:129-131 reads the agent's keys from literal `{"key", {"--flag"` entries, which `flag(Inputs::x)` no longer spells (GAP generation_dir and managed_path, STALE publisher_user and reader_validation). Also, freeze.md:290 and :350 spell `g++`, which the permissions rule reads as `g+`. | CI run 52048164329: job 160932677918 (macos-arm64), job 160932603331 (source-checks). Docs run 52048163926. | (a) Add `c bzero`. (b) Take the refused word from detent_cli's removed-options table, or have the lead narrow the guard. (c) The docs check reads the keys from the table (the dumper's `inputs ROLE`), and the doc says "GCC 16". | CI green at the head (A4) | "" |
| N2 | no | nit | this branch | Two literals joined at run time (`"/pr"` + `"oc/self/environ"`) fall within row 314's reason (no contiguous bytes) but not its words ("one character at a time"). The row should say "built at run time or joined from parts (literals, `path("/") / "proc"`)". | 261226-220543-42a644: MUTANT SURVIVED | Reword row 314. | a door read without a door symbol | "" |
| N3 | no | gap | this branch | Row 312's reason for getauxval ("a door holds which objects call it, never which entry") is also true of getenv, which is a door with owners whose entry is an argument too (imports.txt:9). A door with owners taken from CI's Linux census would hold getauxval's and `__getauxval`'s callers just as soundly (imports.txt:111, :266). The true reason today is that no Linux census was taken. | imports.txt:9, :111, :266 | Make them doors with Linux owners, or state the true reason. This is the next round's required probe (Not run). | | "" |
| N4 | no | nit | this branch | Row 313: `sysctlbyname`'s name is a string literal (`kern.proc.args`), as checkable as a /proc path. Only `sysctl`'s MIB array is a number. FreeBSD runs no list, so this is moot today. | imports.txt:452 | Split the row. | | "" |
| N5 | no | nit | this branch | Row 318: `/dev/stdin` and `/dev/tty` literals name descriptor 0 and the terminal in an object's bytes, so they are checkable like `file /dev/fd`. The reason ("no symbol names descriptor 0") covers only `read(0, ...)`. | freeze.md:318 | Add `file /dev/stdin` and `file /dev/tty` lines, or narrow the reason. | | "" |
| N6 | no | nit | this branch | Row 315: "a second use inside an owner" is a choice of granularity, not a limit on soundness. With -ffunction-sections, each relocation names its function's section, so an owner could be a function. | freeze.md:315 | State it as the cost line. | | "" |
| N7 | no | nit | this branch | Shape 6: `Args<AgentInputs>{"--managed", "/srv/managed.json"}.as<SetInputs>().split()` reads --managed's value as set's NAME. hands_to bounds which tables see the words, not which words they read. The agent calls `as<SetInputs>()` only on `after(set)`'s words (agent main.cc:385), so this is not a door. | 261226-220540-6ff674 shape 6 | Row 298 could say "tables, not words". | | "" |
| N8 | no | nit | this branch | Q4: the doors add three hand lists that a change must edit, and none fails when forgotten: binding_probes.py's struct lists, `inputs ROLE`'s variables (freeze.md:390-391's stated miss), and check_docs' literal regex (D12c). The import list's per-owner and per-toolchain lines fail when forgotten, which is the right cost. | binding_probes.py:29, :50; config_dump.cc:615-647; check_docs.py:129-131 | The designs of D10 and D11 remove the first two. | | "" |

## Not run

- Linux. Every probe ran on this macOS x86_64 host. The byte rules and the owner rule are
  platform-neutral, but getauxval's and `__getauxval`'s callers on Linux (N3) are the next round's
  required census: one CI run with both as doors that have no owner, so the list names the objects.
- arm64 macOS. Only CI's job shows D12a. I did not look for other symbols that only arm64 emits.
- FreeBSD's `sysctl` and `sysctlbyname` (N4).
- D5, D8 and D9 on the authority's and agent's images. One image shows each rule, and the checks run
  per object.
- The 56 glue lines and the A5 differential's vectors. Those are A5's evidence, and I did not
  recheck them.
