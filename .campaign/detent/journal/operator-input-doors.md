# operator-input-doors: journal

State: working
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
- Round 1's jobs at Detent:64f2f889 ended: suite a17dfd passed; the five mutants 035b2c, a6f871,
  1da972, be029b, 4994cc each failed as they should (exit 1); the control c65b6e passed (section A
  identical). CI at Detent:64f2f889 (run 51974915713) failed only test_release_imports, the
  branch's own: Linux gcc/clang/arm64 and macOS x86_64 named 171 symbols the arm64 census lacked,
  and gcc's builds reference geteuid from five more objects. Folded in (Detent:7773ae1c); macOS
  arm64 was cancelled with 0 steps (runner starvation).
- msg-1 (Detent:57ac9fc5): test_set.py's checks read the case root's path. Class: a check reads only
  the words the program wrote, never a path the run chose. Sites: Case.run and sibling's three
  bare runs (now run()), planted_state's held Popen (now finish()), the four expectations naming a
  path (:202 set_then_get, :299 no_credential, :337 planted_state, :1154 sibling, now message()).
  message() replaces the scratch root with SCRATCH and the programs' directories with BIN; the
  root is named `set.refused.applied.*`, so any check that still reads a path fails on every run.
  Per-site value tests: the exact checks at :299 (run), :337 (finish), :1154 (sibling's run) fail
  unless their site normalizes, the expectation being message()'s; :594/:759/:794 and the
  "applied" negatives fail unless run() does. Checked, outside the class: test_set_container.sh
  (fixed container paths), test_agent_default_source.sh (anchored or whole-phrase matches).
- Round 1's increment jobs ended: suite 209d68 passed (270/270), test_set at the head in the slot
  named "refused" b4f778 passed. The base fails-without 6e6617 was cancelled by the tool: "the
  code its mutation reverts, or its test, changed by 75ab0175" (the fix is in the test itself, so
  a revert-the-fix run cannot hold). In its place, one mutant per site, run `--fails-without` at
  the head (Detent:cbc4ada5): message_identity (every path reaches the checks: the scratch root's
  "refused"/"applied" fail them), run_raw (run() unnormalized: no_credential, sibling,
  set_then_get), finish_raw (the held Popen unnormalized: planted_state); and probe 44700d, the
  base itself in the refused slot (must fail, as relay's 261226-093333-d807cf and
  261226-121004-56e9ec did).
- Round 2 stage A (Detent:7d881bdc): the environment door. detent_cli::Variable (22 values),
  environment(Variable) (unset and empty both nullopt), name(Variable), in environment.cc; every
  shipped read but the pinned logger's goes through it; imports.txt names environment.cc as
  getenv's owner. Probe 261226-152028-aac8b3 (build, the release tests, capacity, set,
  state_door, default_source): 21/21 passed. Stage B (Args per program) is staged in the
  worktree's .scratch/next and src/detent_cli/args.{hh,cc}, main.hh (uncommitted).

## Next

1. Round 1 increment for `land --upto`: Detent:75ab0175 (the import list, its check, the mutants,
   the control, test_set's msg-1 fix, the journal). Jobs: see Evidence; CI pushed.
2. Round 2 (A1, A3): the plan below, then the suite and the golden at its head.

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

Nothing. msg-1 (lead, test_set.py reads the case root's path): fixed as the class, Detent:57ac9fc5
(Doing, msg-1 entry); its fails-without from a checkout named "refused" at the base and the run
at the head in the same slot are in Evidence. msg-1573 (file set extension): answered by using it; tests/detent_authority/CMakeLists.txt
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
| A2 | at Detent:75ab0175: suite 261226-151432-209d68 (passed); fails without (hold until imports.py changes): 261226-102355-035b2c (X7), 261226-102358-a6f871 (X8), 261226-102400-1da972 (X9), 261226-102403-be029b (X10), 261226-102405-4994cc (getenv outside its owner) |
| A3 | round 2; msg-1 at Detent:75ab0175: suite 261226-151432-209d68 (passed), test_set in slot detent-operator-input-doors-refused 261226-151420-b4f778 (passed); fails without at Detent:90f1fe5c: 261226-153618-a8551d (message_identity, 16 checks fail), 261226-153625-b951e8 (run_raw: 3, set_then_get, no_credential, sibling), 261226-153632-c4f7b1 (finish_raw: planted_state); probe 261226-153520-44700d (the base in the refused slot: 8 checks fail, as relay's suites did) |
| A5 | round 3; control probe 261226-102407-c65b6e (BASE=main, not evidence, passed) |
| A4 | CI at the round 1 increment (pushed) |

Cancelled by the tool: 261226-151415-6e6617 (base fails-without; its test is the fix, see Doing).
Examined: 261226-102352-a17dfd (suite at Detent:64f2f889, passed; superseded by the list's change),
CI run 51974915713 (failed: test_release_imports only, folded in).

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
