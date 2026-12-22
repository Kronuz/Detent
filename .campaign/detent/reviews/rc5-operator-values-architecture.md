# rc5-operator-values review: architecture

Commit: Detent:f5285d1e (the code is Detent:325e842e's; the six commits after it change only the journal and four lines of the mechanism doc)
Verdict: Revert the dump half of round 2's D5 (the dumper's launch) and rule the boundary that replaces "every derived value is dumped": the dump holds what a call `main` also makes returns, with no argument of the dumper's own, and the shipped `detent` holds the launch, recorded whole by operator.sh. One bounded round lands that before the tag; `main`'s use of the parsed values (56 lines of glue in three files) splits to operator-input-doors.
Date: 2026-12-22

This is the second architecture review. The first (Detent:de35bb27, ruled as D242) deleted the
lint and kept "D5, the launch as a value" among what lands (its section 4). This one reverses that
row.

The lead's question, answered:

1. **The invariant** is one derivation: a line of the freeze is what the shipped program's own call
   yields, named as that call names it. The dumper is a second program. It holds the invariant for a
   value only where it repeats `main`'s call with `main`'s arguments, and it cannot hold it for an
   act, because the launch is `main`'s glue, which the dumper does not compile. Both kinds of open
   finding are a second derivation: the dumper's call beside `main`'s, and the shell's `$PWD` beside
   the kernel's path.
2. **The design** deletes the second derivation. The launch leaves the dumper and is recorded whole
   (started or not, argv, the whole environment) from the shipped binary, by the script D9 already
   runs from PREV. The dumper passes no argument of its own. The root is the kernel's own name for
   the directory.
3. **The split**: release 1 needs the parse held through `main`'s calls and the acts A4 names held
   by the shipped binary. That `main` acts on nothing else is each tree's structure, the output side
   of the opaque `Args`, and goes to operator-input-doors.

Read: the quest file and its two converge rulings, PLAN D43, D152, D210, D235-D243, the journal and
the mechanism doc at Detent:f5285d1e, every round of both reviews (design Detent:de913043,
Detent:3c46eabc, Detent:ae05750c, Detent:3cdaa36d; correctness Detent:fe63148d, Detent:54c74f3e,
Detent:2fd3b723), the first architecture review, the branch's `tests/release/compat` (config_dump.cc
whole) and the three `main.cc`, and the probes of design r4 and correctness r3. My probes, at
Detent:f5285d1e on macOS x86_64: 261222-011850-87b77f (the launch record: every mutant changes it)
and 261222-010956-e39a3a (`main`'s own lines: five of six verdicts are survivals). A third,
261222-011852-853c35 (the managed loader through `main`'s call), was still queued behind another
campaign's measurement holds when this was written; 3.2 says what its log must show.

## 1. The blocking rows

Rounds 1 to 3 are counted as the first review counted them.

| Round (head) | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| 1 (Detent:b45ee559): correctness F1-F2, design F1-F3 | 0 | 0 | 3 | 2 | 0 |
| 2 (Detent:3dec6c78): correctness F1-F5, design F3 | 2 | 4 | 0 | 0 | 0 |
| 3 (Detent:f487a5e3, the first converge design): design F1-F3 | 0 | 3 | 0 | 0 | 0 |
| 4 (Detent:f5285d1e): design F1-F3, correctness F1 | 1: C-F1 (the relative argv[0] row D5 added prints a path the kernel resolved, and ROOT is the shell's `$PWD`) | 3: D-F1 (the launch's arguments and environment outside four rows and a two-name filter); D-F2 (the launch's condition); D-F3 (`--system` on the managed loader, r3 N11) | 0 | 0 | 0 |

Eighteen rows: 3 introduced, 10 the same class at a new site, 3 new, 2 proof gaps, none on main.

- **D242 ended one kind.** The four rows that said "a reader could be added without a row" (design
  F3 in rounds 1 and 2, F1 and F2 in round 3) have no successor in round 4. Deleting the lint
  worked.
- **The other kind kept its rate, on two sites.** An input honored today that the freeze does not
  hold: the launch (correctness r2 F4, design r3 F3, and round 4's D-F1, D-F2 and C-F1: five rows)
  and system mode (correctness r1 F2, r2 F3, round 4's D-F3: three rows).
- **The launch entered the dump by a ruling.** Correctness r2 F4 asked for an operator.sh case on
  the shipped binary, or the owner's ruling. The first converge ruling answered "the get agent
  launch ... is an effective value in the dump" (clause 3), and D242 kept it.

## 2. The invariant the current shape cannot hold

**One derivation: every line of the freeze is what the shipped program's own call yields, named as
that call names it.**

The freeze has two witnesses (cross_version.sh):

- PREV's scripts on HEAD's shipped binaries (cli_flags.sh and operator.sh, :229-231). `main` runs,
  and nothing of the witness is HEAD's: "PREV's fixtures, transcript, scripts, volatile-field list
  and comparator come from PREV's checkout only" (:4-5).
- PREV's harness on HEAD's `release_config_dump` against PREV's (:219-223). The dumper is the one
  piece of a witness that HEAD builds from its own test source. It compiles each `main.cc` only as
  far as its `process` namespace (`DETENT_PROCESS_SETTINGS_ONLY`, agent main.cc:230) and then makes
  calls of its own.

A dump line holds the invariant when the dumper's call is `main`'s: the same function with the same
arguments. The launch is where it is furthest from that:

```cpp
// main (agent main.cc:378-380, condensed), outside the namespace the dumper compiles
if (found.status == DETENT_UNAVAILABLE && !g_settings.system && g_settings.managed)
	process::start(process::launch_plan(g_host, args));  // execvp passes the whole environment (:216)

// the dumper (config_dump.cc:462-474, condensed)
const auto plan = process::launch_plan(host, args);      // every get dump, no condition
if (started) process::start(plan);                       // four rows
... line.starts_with("env.DETENT_") || line.starts_with("env.PATH=")  // all it keeps of the child's
```

The open findings are the four places where the dumper's call is not `main`'s:

| The dumper | `main` | The second derivation | Finding |
|---|---|---|---|
| Runs `launch_plan` for every get dump and `start` in four rows (config_dump.cc:462-468) | Runs them when the read is unavailable, the mode is not `--system` and a managed source is set (main.cc:378-380) | The condition and the rows. The golden holds plans `main` never runs: none:get with `process.managed=none` (config-effective.txt:615, :619-620) and get/--system (:1043) | D-F2, D-F1 |
| Keeps `env.DETENT_*` and `env.PATH=` of what the stand-in printed (config_dump.cc:474) | `execvp` passes the whole environment (main.cc:216) | A list of names. It is there because the stand-in is a shell, and a shell adds variables of its own | D-F1 |
| `load_managed_options(file, ROOT/agent-state, ExistingManaged, false)` (config_dump.cc:354-356; the directory is config_dump.py:158's) | Passes its settings' file, directory, open mode and `--system` (main.cc:313-317) | Three of four arguments | D-F3 |
| Names its root `$PWD/.scratch/...` (config_dump.sh:32) | Asks the kernel: `absolute()` at main.cc:193, and config.cc:202, :207, relay configuration.cc:165, generation_file_access.hh:103 | The shell's logical path beside the kernel's physical one | C-F1 |

Why each fix moved the break:

1. **Round 2's ruling** put an act in the witness that cannot run it. The fix moved `launch_agent`
   into the namespace as `launch_plan` and `start`, and the dumper called them itself. The dumper
   became a second caller.
2. **Round 3** found the environment the act inherits. The fix had the stand-in print it and the
   dumper filter it.
3. **Round 4** found what a second caller leaves out: the condition, which is in `main`; the names
   outside the filter; the flags outside four rows; and that the relative row's path is the
   kernel's.
4. **A fix in the same shape gives round 5 its rows.** A `starts_agent(settings)` value moves two of
   the condition's three terms into the namespace, and the mutant moves to its call site:
   get_never_starts edits `cmd_get` (main.cc:378), inside the block the dumper excludes. A
   `--system` argument on the managed role leaves the mapping from settings to the loader's
   arguments in `run_agent`. 261222-010956-e39a3a shows it at three of `run_agent`'s own lines:
   mutants that hand `run_managed` `false` for `--system` (main.cc:317), ignore
   `--initialize-managed` (:315) and drop the parsed shutdown timeout (:305) all pass
   test_release_config_effective. The first and the third also pass test_release_operator. The
   second dies there, on the shipped binary (`FAIL operator: agent: start: detent: open journal
   directory`).

The first review named the input side: "a report is a list beside its reader". This is the output
side: a dump line is a call beside `main`'s.

## 3. The design that ends it

The three questions of a converge decision:

1. **Is the class this quest's?** Yes for the parse, and for the acts A4 and the rulings name:
   locations and precedence, `detent get`'s output and exit codes, `--status`, the launch. No for
   the rest of `main`'s glue (section 4).
2. **Does an existing mechanism hold the invariant?** Yes, four. operator.sh runs the shipped
   binaries from PREV's checkout against a golden (cross_version.sh:231). The table already sends an
   input that is not a setting to that golden: "exclude get flag --hash: a lookup, not a setting:
   operator.sh's detent-get golden reads one knob with and without it" (inputs.txt:391). The
   compiler holds "the same function". The kernel names the root (`pwd -P`).
3. **What does reverting the introducing fix cost?** D5 has two halves. The production half
   (`launch_plan`, `start`, `Host::executable`) changes no behavior (261222-000253-b4bb47: 207 of
   207 vectors equal main's) and stays. The dump half goes: config_dump.cc:460-478 and
   `RELEASE_DUMP_ARGV0` (:126), the shell stand-in and the `exec:` and `argv0:` tokens
   (config_dump.py:214-235, :255-258), the four rows and their comment (inputs.txt:374-380), and 36
   of the golden's 1110 lines (35 `process.launch.*` and the launch-env row's copy of :1062). The
   facts those lines hold move to the record below and no check is loosened (D152): each of the five
   committed launch mutants changes the record (261222-011850-87b77f, part C).

### 3.1 The launch is recorded from the shipped binary, whole

operator.sh gains launch cases: the shipped `detent get` under a closed environment (`env -i`, a
PATH that names only a directory under the root), beside a stand-in `detent-agent` that writes its
argv and its environment as exec passed them and exits nonzero, so get does not wait. Each case
records get's exit, stdout and stderr, whether the stand-in ran, its argv and its whole
environment. No filter, no list of names.

The stand-in is compiled C (`recorder.c` in the probe directory, 20 lines), built by the script the
way the cross-version job builds PREV's `consumer.c` (cross_version.sh:146-149). So in D9 the
script, the stand-in and the golden are PREV's and only `detent` is HEAD's. Compiled, it adds
nothing: it received exactly the 13 variables its case passed, where a `/bin/sh` stand-in, the
dumper's shape, printed 16 (`PWD`, `SHLVL` and `_` are the shell's). That difference is why the dump
needed a filter (261222-011850-87b77f, part B). Both reviewers already measure the launch this way:
correctness r2's behavior.sh part E, and design r4 F2's fix asks for "a sibling stand-in's record"
in operator.sh beside the dump. Here it is the only holder.

| Case | Holds |
|---|---|
| sibling-every-flag | argv[0] with a directory starts its sibling by absolute path; every flag get takes but `--hash`, `--switch`, `--default` reaches the agent, in order |
| sibling-relative-default | a relative argv[0] resolves from the cwd; `--default` is not forwarded and prints when the start fails |
| path-bare | a bare argv[0] starts `detent-agent` by `execvp`'s PATH lookup |
| environment | the managed source and directories from `DETENT_*`, the file from `XDG_CONFIG_HOME`, and a variable no list names (`CANARY`) all reach the agent |
| file-under-home | `managed_path` in the user file `HOME` locates starts the agent |
| no-start-system | a system read starts nothing |
| no-start-no-managed | a read with no managed source starts nothing |
| store: value, missing knob, other namespace | beside the store operator.sh publishes to, with a managed source set: a read that finds its value starts nothing, one that finds the store without the knob starts nothing, and one for a namespace with no generation starts |

The first seven start no daemon and ran as `launch_cases.sh`. The three store cases are not
prototyped. 261222-011850-87b77f, at this head:

1. **Part A.** Seven cases: five start the stand-in, two do not. A second run records the same
   lines.
2. **Part C.** 13 of 13 launch mutants change the record: the four that survive today
   (get_never_starts, start_unsets_locations, start_unsets_managed_config,
   start_drops_generation_dir), the reviewers' two controls (start_unsets_detent,
   launch_drops_detent_env), two written for the condition's other terms
   (get_starts_under_system, get_starts_without_managed) and the five committed ones.
   start_unsets_managed_config changes one line, `env DETENT_MANAGED_CONFIG`: the whole
   environment is the check.

What the open findings become: D-F1 has no filter and no row set to be outside of. D-F2 is each
case's `started` line. C-F1's site is gone from the dumper, and its class is 3.3.

The record holds what crosses exec and get's answer when the start fails. It does not hold the read
after a start that succeeds (main.cc:381-384): the stand-in fails on purpose. That path needs an
agent that publishes, and today a store initialized beforehand, because get forwards no
`--initialize-managed` (main.cc:48-49, :315). Section 4 names its owner.

### 3.2 The dumper passes no argument of its own

One function in the agent's `process` namespace returns what `run_agent` hands `run_managed`: the
file, the directory, the open mode, `--system` and the `ManagedSettings`. `run_agent` calls it, a
move of main.cc:297-317's derivations with no behavior change. The managed role then takes the
agent's own arguments (`managed - --managed FILE [ARGS...]`, as an operator names the file), parses
them with `process::load`, and passes the function's result to the loader. It prints two fields of
the loader's result that it does not print today, the directory (delivery configuration.cc:91) and
the open mode (:195). The 34 rows and their lines stay; `--system` and `--initialize-managed`
become rows of the role.

What is measured for it and what is not:

- **The gap is measured.** Design r4's managed_system_default survives the dump
  (261221-235742-082701), and so do my mutants of main.cc:317 and :305 (261222-010956-e39a3a).
- **The remedy is read, not yet run.** The loader stores the directory and the open mode and reads
  `system` once, for artifact_mode's default (delivery configuration.cc:91, :195, :196). So a
  `--system` row through the function prints 420, where the golden today holds only 384 and 416
  (config-effective.txt:260, :294, :530, :892); neither fixture sets the key. The prototype
  (`managed_prototype.py`: the function for the loader's four arguments, `run_agent` on it, the
  dumper printing through it from the agent role) applies to the head's two files, as do its two
  mutants and design r4's patch (a dry run on copies and `git apply --check`; nothing compiled).
  Its build and three mutants are job 261222-011852-853c35. `campaign job log
  261222-011852-853c35` must show `row/agent/--system: managed.artifact_mode=420` and `3 of 3
  mutants change the managed.* lines`. If it exits nonzero, its first `FAIL`, `SURVIVED` or `SETUP`
  line says whether the design or the script is at fault, and R4 is unproven until that is known.

After R2 and R4 the dumper's own derivations are these, by a read of all 552 lines:

| Site (config_dump.cc) | The dumper's own | After the round |
|---|---|---|
| :460-478 | the launch | deleted (R2) |
| :354-356, config_dump.py:158 | the managed loader's directory, open mode and `--system` | `main`'s, through the function (R4) |
| :423-424 | the agent's default shutdown timeout, `value_or(ManagedSettings{}.shutdown_timeout)` | the function's `ManagedSettings` (R4) |
| :94-104, :112 | the pinned logger's mapping of color mode and depth, restated from logger.cc:441-461, and `true` for a terminal | stays, by name: `term_color::resolve` and the timestamp are the library's own calls; the two enum mappings are a copy. Ending it needs the logger to export them |
| :125-136 | the host | stays: D4's seam |
| :500, :503, :507-513 | `--system` and `PATH` as literals, the `reader_*` names built from `reader_fields` | stays: D242 moved the registry out. `PATH` becomes an exclusion that names the record |
| :450 | the knob name get's arguments start with | stays: a fixed row input |

Every other product call takes the host, the row's arguments or a field of the parse result:
`parse` or `load`, `runtime_dir`, `publisher`, `mapping_bytes`, `prepared_reader`, `setting`,
`load_service_options(p.configuration)` (authority main.cc:347) and
`load_host_options(p.host.configuration)` (relay host.cc:140).

### 3.3 The root is the kernel's name

One function in `tests/release/services/lib.sh` makes a scratch root and returns its physical path
(`cd` and `pwd -P`), and the twelve `mktemp -d "$PWD/.scratch/..."` in `tests/release` use it.
config_dump.sh:32 and corpus_env.sh:18 are the two whose output meets a golden. A physical path is
the fixed point of every resolution the programs do, so no derivation can disagree with it.

Two measurements bound the class:

- **The dump.** Correctness r3's H2 fails on three lines, all of the row get/launch-sibling-relative
  (261222-000251-e91a3a). R2 deletes that row, so after it the dump's golden holds from a symlinked
  start directory with or without this change.
- **The record.** Started from a symlinked directory, the launch cases record the same lines when
  the root is physical. With the shell's `$PWD` as the root all seven change: the shipped `detent`
  refuses a generation directory named through the link (`detent_open: untrusted`)
  (261222-011850-87b77f, part A). So the class is every harness that hands a logical root to a
  shipped binary, which is why the helper is lib.sh's and not config_dump.sh's.

### 3.4 The boundary, written once

The first ruling's clause "every derived value is dumped" has no end: `main` derives values down to
the system call. Design r1 N2 named the end ("the freeze stops at the parsed settings") as a note,
and nothing ruled on it. The rule that replaces the clause:

- **The dump holds the parse**: what `process::load` or `parse` and the loaders return, each
  through a call `main` also makes, with no argument of the dumper's own beyond the four 3.2 names.
- **The shipped binary's record holds an act**: a launch, a refusal, a location that is found, a
  line printed. Release 1 freezes the acts A4 and the rulings name. For the launch that is whether
  get starts the agent, the program, the arguments, the environment, and get's answer when the
  start fails.
- **Neither holds** host capacity, runtime state, or what `main` and the libraries do with a parsed
  value beyond those acts. That is the census in section 4 and its split.

A reviewer's mutant is in the freeze when it changes what a `process` function or a loader returns
for an input PREV could give, or an act the record names. A mutant of a line that only uses such a
value is a row of operator-input-doors' census, noted and not blocking.

**The rule reads D236**, so it needs its own PLAN decision. D236 freezes the inputs "by effective
value", with "never removes" read as "never stops honoring". The quest's Outcome says "the same
parsed configuration". Design r1 N2 saw the two readings in round 1 ("a daemon that stops passing a
parsed field on, is invisible") and asked for the edge to be stated. The rule takes the Outcome's
reading and A4's list of acts. Section 4 gives the wider reading as the owner's option.

The lead's candidates, judged:

| Candidate | Verdict | Why |
|---|---|---|
| The launch whole, from the dumper | No | With a compiled stand-in it closes D-F1 for the rows that run it. D-F2 stays: the dumper starts unconditionally |
| The decision as a value from `main`'s code path | No | The value is the namespace's; the mutant moves to the caller, and the third term is runtime state |
| The launch whole, from the shipped `detent` | Yes | 3.1 |
| An allowlist of environment names (design r4's fix) | No | A list beside its reader again; `CANARY` is the case it cannot hold |
| The end-to-end case of correctness r2 F4 (the real agent starts and get prints the value) | Not in this round | It holds the outcome, not what crosses exec, and a killed mutant waits out get's startup timeout. It is the read after a successful start (3.1), and goes with D239's quests |
| ROOT from the code's resolution | Yes | 3.3 |
| Run the dump only from a canonical directory | No | It narrows where the test runs; the helper is one function and works everywhere |
| Split what cannot close to operator-input-doors | Yes, for `main`'s glue only | Section 4. R2 and R4 cannot split past the tag |

## 4. What lands now and what splits

**At the current code, unchanged by the round**: every production line but R4's move; 345 of the
table's 350 rows with their KEYS (nine of them lose one `process.launch.argv` line among the lines
they change, and get/--reader-validation stays as a `-` row); 1074 of the golden's 1110 lines; D4
(the host seam), D6, D7, the carry and the door census; every committed mutant, the five launch
mutants re-pointed to test_release_operator. Rounds 1 to 3's findings stay closed. A4 and A8 have
their evidence at this code (261221-230654-425b34); the round reruns the suite at its head.

**Why the round is before the tag.** The golden only grows after it ("a later release may add keys,
never change or drop one", config_dump.sh:8-9), and the dumper's command line is frozen with it ("a
later release's dumper runs under PREV's config_dump.py", config_dump.cc:8-10). After the tag every
later release's dumper must run `start`, read the stand-in's file and filter it, and take
`managed FILE GENERATION_DIR`. R2 and R4 are free now and never again.

**One bounded round, table first, then land**:

| Row | Change | Test | Mutants it must kill |
|---|---|---|---|
| R1 | 3.3: one root helper, twelve sites | test_release_config_selftest runs the golden check and the launch cases from a symlinked start directory | the helper returning the logical path (the record's control run shows the failure) |
| R2 | The dump half of D5 deleted (section 3, question 3). get/--reader-validation, whose only key was the plan's argv, becomes a `-` row (accepted, changes nothing of get's own), and get's `PATH` an exclusion that names the record, as `--hash`'s names operator.sh's golden | test_release_config_effective with those 36 lines gone. Suggested: test_release_dumper_hermetic's import check (config_selftest.sh:17-20) gains `fork` and `execv`; the dumper imported neither before D5 (261221-201455-744e23's image) | get_validation_refused still dies by its row, by reading: get then refuses the row's flag. launch_reader_validation_dropped dies by the record's first case (measured, R3) |
| R3 | 3.1: the launch cases, the stand-in, their golden under `fixtures/release-1/operator/` | test_release_operator; D9 by cross_version.sh:231 | the five committed launch mutants; get_never_starts, start_unsets_locations, start_unsets_managed_config, start_drops_generation_dir; get_starts_under_system, get_starts_without_managed; one that starts when a value is present and one that starts on a missing knob |
| R4 | 3.2: `run_managed`'s arguments through one function `run_agent` and the dumper call; the managed role on the agent's arguments | test_release_config_effective: the role's `--system` row prints `artifact_mode=420`, its `--initialize-managed` row the open mode. Correctness r3's differential rerun: the head's binaries answer its 207 vectors as main's do | managed_system_default; the function ignoring `--system`, ignoring `--initialize-managed`, passing another directory, dropping the shutdown timeout |
| R5 | 3.4: the mechanism doc's Boundary (:11-20) rewritten, 3.2's table and the census of `main`'s consumers added | the docs check | none |

R1's and R3's prototypes ran at this head: the seven cases, the symlinked start and 13 mutants. R4's
is queued (3.2). R2 is a deletion. About two dozen files change, twelve of them by R1's one line,
and one production function moves (R4).

**The census of consumers** (`consumers.sh`: 27 lines in the agent's `main.cc`, 17 in the
authority's, 12 in the relay's, each naming a parsed setting or a `process` call outside the
namespace). R5 fills the last column for every line. What I found, by three mutants and by reading
the scripts:

| Consumer | What it does with the parsed value | Held by |
|---|---|---|
| agent main.cc:378-380 | the launch and its condition | a projection today; the record after R3 |
| agent main.cc:381-384 | the read after a start that succeeds | nothing; not this round's (below) |
| agent main.cc:313-317, managed_host.cc:210 | `run_managed`'s file, directory, open mode, `--system` | `--system` by nothing (e39a3a: survives both tests); the open mode by operator.sh:93; the dump after R4 |
| agent main.cc:302-305 | the shutdown timeout into `ManagedSettings` | nothing (e39a3a: survives both tests); the dump after R4 |
| managed_host.cc:237 | the store directory's mode under `--system` | nothing found |
| agent main.cc:357-367 | get's reader: directory, publisher, mapped bytes | the directory and the bytes by operator.sh:106-112 and detent-get.txt; the publisher not checked here |
| agent main.cc:330-337 | `--status`: the reader's capacity and publisher | operator.sh:114-120 |
| authority main.cc:347, relay host.cc:140 | the loader on the parsed configuration path | the dump, by `main`'s argument |
| authority main.cc:333-338, relay main.cc:165-173 | `--status`: the target and the probe | operator.sh:44, :75-80 |
| authority main.cc:349, relay main.cc:180-185 | `fit_clients` | outside: host capacity (doc :18) |
| agent main.cc:308, authority :365, relay :187 | the pid file and its lock, by `--system` | the directory by operator.sh:50, :118-120; the lock's mode by nothing found |
| authority main.cc:396-399, :418 | `min(kShutdownGrace, shutdown_timeout)` into the limits and the stop | nothing found |
| agent main.cc:312, authority :371, relay :194 | the logging session from the parsed settings | the dump restates the logger's reading (3.2); the session's copy by nothing found |
| agent main.cc:298-300, :491-492 | refusals the agent makes outside its namespace | the cli goldens, not checked line by line here |

**The split, to operator-input-doors** (one more criterion; D242's terms stand): each program is
`run(configure(host, args))`. `configure` is the only function that receives `Args`, its result is
the only thing `run` receives, and the dumper prints that result whole (a structured binding per
struct, so a field without its line does not compile). Then the 56 lines read fields and nothing
else, by the compiler, and "nothing found" cannot recur. The relay is nearest: `run_host(settings,
ready, signals)` already takes the parsed host settings whole (main.cc:197). It is not a pure move:
some values are computed on one path only today (the publisher for a prepared read, main.cc:336),
so it needs its own differential. That is why it is not in the round.

**The read after a successful start** goes to the first of D239's quests whose read starts an agent
that publishes. Their criteria already require "every operator input or exit this quest adds has
its row in rc5-operator-values' by-value table and the candidate goldens"; for that path the
candidate golden is the record's.

**Three options the lead or the owner may take instead**:

1. Land the head as it is and run R1-R5 as a follow-up quest in the Release milestone. The eight
   quests waiting on this one (`campaign status`) are unblocked sooner. The cost: the 36 lines and
   the `exec:` protocol land on main and are deleted before the tag under the `--record` guard,
   every get row added in between carries a `process.launch.argv` line to delete, and the tool
   still wants a design APPROVE of the head with four findings open. I recommend the round first:
   five rows, two of them prototyped and run, one a deletion.
2. The owner rules the launch outside release 1's freeze (correctness r2 F4 offered it). R2 alone
   then closes D-F1, D-F2 and C-F1's site. The cost: a release whose get never starts its agent, or
   starts it without get's flags or environment, passes D9. I recommend keeping it: R3's seven
   cases have run.
3. The owner reads D236 as wider than the parse: an input whose parsed value `main` then drops is
   no longer honored. Then the census's rows held by nothing are release 1's, each needs a case on
   the shipped binary, and the split's output side moves before the tag, as D242 says of Q1. I
   recommend the rule as written: those rows are the behavior of running daemons, A4 lists the acts
   release 1 freezes, and the split lands before any release after v1.0.0 (D242).

## 5. Process causes

| Cause | Where | The change that stops it |
|---|---|---|
| A ruling moved a finding's fix into a witness that cannot run the code | Correctness r2 F4 asked for a case on the shipped binary; the first ruling's clause 3 said "in the dump". Five rows followed | A ruling that names a holder names the code path that holder runs. When the finding offers a fix on the shipped binary, the ruling takes it or says how a second program sees the same line |
| An architecture review judged only what it deleted | The first review kept "D5, the launch as a value" in what lands (its section 4) and D242 copied it | Every row an architecture review leaves in "what lands" gets the same three questions as the rows it deletes |
| A ruling with no boundary | "Every derived value is dumped". Design r1 N2 had named the boundary as a note | A note that names an edge of the quest's outcome goes to the lead as a question in that round. The ruling states the edge as a rule a reviewer applies |
| A design element dropped with no ruling, and a note closed with no test | Detent:f487a5e3's D5 had `starts_agent`; the code has none (design r4 F2). r3's N10-N11 "ride with D4-D7" (doc :126) and nothing changed (F3) | The fix table has one row per element of the ruled design, each with its test, and it is reviewed against the design before the code is |
| The kill table measures a mechanism from inside | 30 of 30 mutants killed at the head; five of design r4's survive, each one step outside a filter, a row set or the namespace, and two of the three I wrote for `run_agent`'s lines | A by-value mechanism's kill table has one mutant outside each of its lists, its row sets and its caller. Design r4 did this; the contributor's table should |
| Rounds on code, not on tables | Seven review rounds in nine hours (2026-12-21 15:41 to 2026-12-22 00:37); `campaign status` records the quest's rounds 5 to 7 at 5.6M, 11.7M and 5.5M weighted tokens | This round's table is five rows. Review it first |

## Notes

- **Probes.** The scripts are in `.scratch/detent/rc5-operator-values-architecture-r2/` (`.purpose`
  says what and until when). Each reruns as `campaign job submit --quest rc5-operator-values --level
  light --minutes 40 --cpus 4 -- bash SCRIPT ARGS`: `launch_probe.sh` with the six reviewer patches,
  `glue_probe.sh` with the three in `glue/` (`make_glue_patches.py` writes them), `managed_probe.sh`
  with design r4's `managed_system_default.patch`. `consumers.sh CHECKOUT` prints the census lines.
  261222-010728-ff4615 and 261222-011103-64289a are earlier submissions of the launch and managed
  probes that I cancelled; neither is evidence for a row here.
- **Limits.** Every probe ran on macOS x86_64 only; the stand-in and the cases have not run on
  Linux or FreeBSD. Not run: R4's prototype (queued, 3.2), the three store cases, any mutant of the
  census rows marked "nothing found" or "not checked", and operator.sh itself from a symlinked
  start directory. The record's control predicts that last one fails today, and corpus_env.sh:18
  is on main: a hunt row if it does.
- **This host has `/usr/local/bin/detent-agent` installed**, and operator.sh's `clean()` passes the
  host's `$PATH` (operator.sh:24). A launch case with a bare argv[0] under that PATH would start the
  installed agent. The launch cases need the closed PATH the probe uses.
- **Seven more tests outside `tests/release` name their root by `$PWD`** (tests/detent_authority's
  four test_daemon scripts, tests/detent_agent/test_secrets_mode.sh, tests/detent_delivery/
  test_managed_process.sh, tests/support/test_bound_port.sh). They are on main and not this
  quest's; a hunt row if the lead wants them on the helper.
- **A probe-time cost.** `tests/release/compat/mutant.sh` configures on every call. Under tonight's
  load one configure took 114 s and the build after it rebuilt all 63 objects of `detent` (the
  cancelled 261222-010728-ff4615's `out/build-get_launch_no_path.log`). `launch_probe.sh` configures
  once and ran 13 mutants in 182 s.
- **Design r4 N4 asks to delete `ACCOUNT=$(id -un)`** (config_dump.sh:30) as unread. It has a
  reader: `make_certificates` (config_dump.sh:35-36) runs `own "$ACCOUNT"` (lib.sh:104), which
  chowns under `AS_ROOT=1`; without the line the key goes to lib.sh:78's default, `detent`.
- I ran as a subagent of the lead, not in a session titled `detent · reviewer rc5-operator-values
  architecture`.
