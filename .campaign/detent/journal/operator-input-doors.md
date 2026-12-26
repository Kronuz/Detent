# operator-input-doors: journal

State: waiting on jobs 261226-102352-a17dfd 261226-102355-035b2c 261226-102358-a6f871 261226-102400-1da972 261226-102403-be029b 261226-102405-4994cc 261226-102407-c65b6e
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1, the import list (A2's linker half): tests/release/imports/imports.py relinks each image
  (`ninja -t commands TARGET`, last line) into the build's imports/ with a linker map (ld64
  `-map`, GNU ld/lld `-Map`), names each object in it (`TARGET:OBJECT`, `LIB:MEMBER`, a pinned
  dependency's as `DEP@PIN12/LIB:MEMBER`, `toolchain:` outside the build), and checks the image's
  `nm -u` (ELF `-D`) against tests/release/imports/imports.txt: `c NAME`, `c++ NAME` (demangled,
  inline namespaces, ABI tags, templates, parameters and return type stripped; constructors keep
  parameters), `door NAME OWNER...`. Probe 261226-084307-eaf114 (unversioned, census.sh in the
  worktree's .scratch) harvests macOS's list from an empty one.
- The census (261226-085942-ceec0f) named `std::exception_ptr::operator=` as `const`: imports.py's
  operator pattern took `=(...` as the name. Fixed (OPERATOR: symbolic operators, new/delete,
  conversions), census rerun locally on the job's build (~/.scratch/detent/operator-input-doors/
  census2): 355 C, 194 C++ symbols, 52 doors (write_list.py beside it); `check` passes on all five
  images at Detent:13b94079 (185/461/550/494/367 undefined, 51/108/63/81/55 objects).
- The control 261226-085224-65981b: auth-none's one mismatch was not a race: the vector starts the
  authority's service, a host process (cliproxyapi) holds 127.0.0.1:8317 here, so both sides end at
  bind, printing a fresh authority id and timestamps. differential.sh now holds 8317 itself for
  section A and normalizes the id and timestamps (auth-none.m/.h of that job compare identical
  under the new sed). Merged main (canonical-digest-removal: removals only in src).

## Next

1. Round 1's evidence at Detent:64f2f889 (pushed, CI running): read each job whole when it ends;
   the control rerun 261226-102407-c65b6e must show A 207 of 207 identical. For CI's Linux and
   macOS-LLVM census: fold their FAIL `unclassified` lines (and any door owner FAIL) into
   imports.txt until CI is green; for libstdc++ the filesystem doors' spellings are listed already.
2. Round 2 (file set now complete, tests/detent_authority/CMakeLists.txt included): the plan below,
   once round 1's evidence and CI are in and the control comes out identical.

Round 2's plan: first run differential.sh at the base as its control (261226-085224-65981b).
Today's grammars differ by program and their error order is behavior (vectors auth-help-late,
auth-positional), so Args keeps each idiom, by entry: `present(e)` (has_flag, `--system` for
locations), `first(e)`/`last(e)` (arg_value; authority/relay `values[arg]=`), `count(e)` (-v), a
logging group matched before the program's group over the words it leaves, a per-entry value
rule (refuse `-` or `--`), the program's unknown-word message, `refusal()` raised where today's
loop throws, `forward(except...)` opaque for get's launch, positionals for get/set. Readers take
the program's enum; detent_cli's main builds Args. The environment door: one closed enum
`detent_cli::Variable` in detent_cli and `environment(Variable)` in environment.cc (unset and
empty both nullopt, as every caller reads today); reader_capacity's ten computed names become
entries. Round 3: A5 run(configure(host, args)), the whole-struct dump, differential.sh as A5's job.

## Blocked on

Nothing. msg-1573 (file set extension): answered by using it; tests/detent_authority/CMakeLists.txt
is in the set since canonical-digest-removal landed.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

Probes examined (not evidence): 261226-085942-ceec0f, the macOS census (passed; its names had
the operator= bug, rerun locally); 261226-085224-65981b, the control (failed: auth-none, see
Doing). Cancelled: 261226-084307-eaf114, 261226-085200-449594 (head moves), 261226-085238-89ce4b
(ran an imports.py without --image).

| Criterion | Evidence |
|---|---|
| A1 | round 2 |
| A2 | at Detent:64f2f889, pending: suite 261226-102352-a17dfd; fails-without 261226-102355-035b2c (X7 imports_x7_launch_shell), 261226-102358-a6f871 (X8 imports_x8_config_from_env), 261226-102400-1da972 (X9 imports_x9_setlocale), 261226-102403-be029b (X10 imports_x10_dependency_environ), 261226-102405-4994cc (imports_getenv_outside_owner) |
| A3 | round 2 |
| A5 | round 3; control probe 261226-102407-c65b6e (BASE=main, not evidence) |
| A4 | CI at Detent:64f2f889 (pushed) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Shared libraries the linker map lists (macOS: libssl, libcrypto, liblz4, libzstd dylibs) are no
  objects of the image: their getenv is the platform's (Q1), and listing them would tie owners to
  the host's OpenSSL build. The doc's stated misses already said so; imports.py now does it.
- Doors: the review's families plus owner-less entries for what no object may use (environ,
  setenv/putenv/unsetenv, _NSGetArgv, exec* but execv, system, getpw* but getpwnam_r, setlocale,
  a named std::locale, localtime/tzset, gethostbyname, getcwd, realpath). popen stays unlisted
  (the doc's X7 row). Host reads (sysconf, getrlimit, getpid, fork, sysctlbyname) are `c`.
- geteuid is a door with its 17 owners today: it names the runtime directory and the publisher.
