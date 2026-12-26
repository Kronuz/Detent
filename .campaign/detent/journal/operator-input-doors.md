# operator-input-doors: journal

State: working (round 1: the import list, test-only, the quest's "may land early" increment)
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

## Next

1. Write imports.txt from the census (macOS); ctest test_release_imports in tests/CMakeLists.txt
   (Ninja, no sanitizer); mutants X7-X10 and a getenv outside its owners (dep patch for X10 via
   mutant.sh under `_deps/`); push for Linux's census, fold its lines.
2. Round 2 once the lead extends the file set (msg-1573): first port correctness r3's
   differential.sh and vectors.txt (home .scratch/detent/review-rc5-operator-values-correctness-r3/)
   into tests/release/compat as A5's differential, run at the base as its control. Then Args:
   today's grammars differ by program and their error order is behavior (vectors auth-help-late,
   auth-positional), so Args keeps each idiom, by entry: `present(e)` (has_flag, `--system` for
   locations), `first(e)`/`last(e)` (arg_value; authority/relay `values[arg]=`), `count(e)` (-v),
   a logging group matched before the program's group over the words it leaves, per-entry value
   rule (refuse `-` or `--`), the program's unknown-word message, `refusal()` raised where today's
   loop throws, `forward(except...)` opaque for get's launch, positionals for get/set. Readers take
   the program's enum; detent_cli's main builds Args; environment(Entry) is the one getenv.
3. Round 3: A5 run(configure(host, args)) and the whole-struct dump.

## Blocked on

The lead extended the file set on msg-1573 (Detent:6b221364): src/CMakeLists.txt,
reader_capacity.cc/.hh, tests/detent_agent/CMakeLists.txt, test_logging.cc,
test_reader_capacity.cc, test_set*, test_agent_default_source*. Still out:
tests/detent_authority/CMakeLists.txt (the stop-hooked twin links the authority's main), which
the lead adds when canonical-digest-removal lands; round 2's authority step waits on it, the rest
does not.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

Pending probes (not evidence): 261226-085238-89ce4b, the macOS import census from an empty list
(~/.scratch/detent/operator-input-doors/census.sh); 261226-085224-65981b, the differential's
control (tests/release/compat/differential.sh, BASE=main, no code change: must be identical).
Cancelled by head moves: 261226-084307-eaf114, 261226-085200-449594 (the same census).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
