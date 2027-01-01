# operator-input-doors: Operator input closed by the compiler and the linker: opaque Args, one environment door, an import list per image

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status operator-input-doors`.

## Outcome

A reader of operator input outside a program's table does not compile or does not link. detent_cli owns the only `main` and hands each program an opaque `Args` built from its table; `Args` refuses any word the table lacks and its readers take an entry of the program's enum. `getenv` is reachable only through detent_cli's one environment object, whose one function takes an entry. Each shipped image and the dumper have an import list: every undefined symbol is classified, an unclassified one fails, and a door's symbol is referenced only by its one owner object; pinned dependencies' objects are listed at their pin. The registry (rc5-operator-values design D1, D2, D8) is built for the compiler, and the hand lists and reporting seam go (architecture review section 3, `.campaign/detent/reviews/rc5-operator-values-architecture.md` at Detent:de35bb27). No user-visible behavior changes.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The X1-X4 reader shapes (a compared word, an index, a character matcher, a computed name) and an entry made beside the table fail to compile on clang and g++, and the control parses its table and refuses an unknown word: a job compiling each probe, tagged `--for A1`.
- A2 The import list fails on an unclassified symbol and on a door symbol referenced outside its owner object, for each of X7-X10 (system/popen, config_from_env, setlocale, a dependency's environ) and a getenv outside the environment object: one `--fails-without` job per shape.
- A3 The dumped table of every program equals rc5-operator-values' frozen golden at the landed code (no behavior change), and the suite passes: the suite check plus the release golden job.
- A5 (D244) Each of detent-agent, detent-authority and detent-relay is `run(configure(host, args))`: `configure` is the only function that receives `Args`, its result is the only thing `run` receives, and the dumper prints that result whole through a structured binding per struct, so a field without its dump line fails to compile; the 56 glue lines of the census (architecture r2 section 4, Detent:68de23ef) read fields and nothing else, and a differential shows each program answers rc5-operator-values' vectors as before the move: a compile probe per shape plus the differential job, tagged `--for A5`.
- A4 [ci] CI is green at the landed commit on every platform, the import list run on each.

## Contracts

Provides detent:operator-inputs: the `Args` type, each program's entry enum, `environment(Entry)` and the import list format and its check. Consumes rc5-operator-values' frozen golden and door census.

## Decisions

Lead (D242): not in the Release milestone; quickstart-zero-config's implementation quests do not wait for it, and each reruns the door census and diffs it against the last instead. It lands before any release after v1.0.0. If the owner rules Q1 (platform library variables) inside D236, it becomes a before-tag item. Rejected by measurement (architecture review section 3): poisoning getenv, deprecation marks with -Werror, and --wrap.

Lead, 2026-12-26 (converge): ruling: The design stands and its three review classes are closed by mechanism, not instances: (F1) no word or argv[0] leaves Args: split() exists only for tables with positionals, each read through its table entry, Forwarded has no ==, Host::executable is gone, and args_probe.cc holds every escape shape as must-not-compile on clang++ and g++-16; (F2) operator input reaches an image only through its import list: imports.py refuses /proc cmdline, environ and auxv literals in the image's own and pinned objects, and run-time-built names, getauxval, syscall and toolchain objects are named limits in operator-input-freeze.md; (F3) every struct the dumper prints is bound whole and binding_probes.py proves all 18. Remaining work is evidence at Detent:d29c6948 (17 jobs queued) and CI; no further fix rounds unless a job fails.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-26 (re-plan after three review rounds: correctness F1-F3, design D1-D4, whole-mechanism D5-D12): my converge ruling was wrong; the doors closed instances, not classes. The threat model is now stated: the doors stop every ordinary read of operator input in shipped code and every dependency's read, refused at compile or link time or by the import list and census; deliberate circumvention written in this tree (a table's member template spelling a word through an entry, D6; exec of a shell that reads the environment for the caller, D8; casts and specializations, D2) is a named limit owned by code review, stated in the doors table. Inside that model the outcome stands as written, so round 3 closes D5 (detent_cli owns the only main: no program defines main, and argv/envp reach no initializer), D7 (hands_to accepts only tables), D9 (the /proc leaf rule again), D10 (bindings checked in every build flavor), D11 (environment() takes the program's own enum), and D12 (CI green). An architect review (reviews/operator-input-doors-architecture.md) checks this model and the door list before the code; the owner may overrule the threat model.

Lead, 2026-12-26 (architecture review, reviews/operator-input-doors-architecture.md at Detent:01591c31): adopted. The threat model is ruled by route, not intent: a line that takes operator input where it is delivered (a parameter the runtime passes, a value a detent_cli or platform interface returns, a literal as written, any reader, entry, table or hands_to the types admit) is a defect; a named limit cites one of C1 (access the language cannot refuse), C2 (a name made at run time), C3 (a second process or a channel the code wired), C4 (code outside the checked objects), C5 (reads inside a door's owner object). Under it D6 and row 310 (a refusal's text) are defects and D8 stays a limit (C3). Round 3 is review sections 3.1-3.7 in its section 4 order, one increment at one head, CI green, touching nothing in its "must not touch" list. The owner may overrule D6's or row 310's classification.

The import list and its check with an allowlist equal to today's imports (a test-only increment), before the Args refactor.

Lead, 2026-12-26 (converge): ruling: Architecture review reviews/operator-input-doors-architecture.md (Detent:01591c31): rule by delivery route, not intent. A read where operator input is delivered is a defect; a named limit cites C1-C5. Round 3 moves each check to its delivery point: 3.1 detent_cli owns the only main (move-only Argv, init rule 4 on sources); 3.2 consteval Flag/Positional/Variable<Table> tokens and lists<hands_to,Other> over Tables; 3.3 Args<Table>::environment(Variable<Table>), LoggingInputs with named fields, private-text Refused printed by start; 3.4 exec door line, getauxval and stdin doors; 3.5 the file rule reads source string literals, not object bytes (A1); 3.6 fields() beside each struct in every flavor; 3.7 CI fixes. Closes D5, D6, D7, D9, D10, D11, D12, row 310, A1; D8 stays a C3 limit.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2027-01-01 (converge): ruling: D281: one holistic round on the architect's design (reviews/operator-input-doors-architecture.md): the census from the built image's record of start<Table>'s closure, compared with inputs ROLE; main compiled once as an OBJECT library calling program(Argv); each token takes only its kind (Flag refuses refused entries, Variable only POSIX-named variable entries, Removed answers only given). Ends D14, D15, D16 and D18's classes (D23-D27) by construction; no C7.; the count resets after a design-lens APPROVE reviewed after it.

## Tasks

None planned; one contributor.

Owner, 2026-12-29 (D272): option A. A sixth named limit, C6: a spelling crafted to defeat the lexical source reader (a literal or name split, joined or placed so the reader's lexer does not see what the compiler reads). Round 3 review D16-D18 rows cite C6 where their route is such a spelling; any part of them that is an ordinary read is a defect and is fixed. One bounded round fixes D13 (a program defining a friend detent_cli names), D14 (`Flag` over `commands`; `inputs ROLE` prints every table), D15 (the printed table is the table the image starts, not a hand mapping) and D20 (A5's differential with its `--ref BASE`, exiting 125 on setup), each class swept with a value-checking test per site; D19's five always-killed mutants are made to depend on their rule. Then a whole-mechanism re-review at max (V5) and landing. No further round: a new class goes to the owner.
