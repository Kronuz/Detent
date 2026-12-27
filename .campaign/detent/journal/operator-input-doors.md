# operator-input-doors: journal

State: waiting on jobs 261226-210314-1b2a78 261226-210317-10fe5a 261226-210319-1c5ffe 261226-210321-6e710f 261226-210323-ced786 261226-210325-9f5868 261226-210328-105fdd 261226-210330-a1f994 261226-210332-cd356f 261226-210334-6eef23 261226-210336-f29a4d 261226-210338-f3aebd 261226-210340-df4291 261226-210343-410696 261226-210345-3c57b4 261226-210358-78d82b 261226-210400-eb08ea 261226-210402-0d9c2c 261226-210404-ebc2c1
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix round 2 (design review Detent:d29c6948, D1-D4; the class, not the instance). Table first:
  freeze.md "Doors of operator input" (Detent:8673060d), every route x what stops it or a named
  limit. Then Detent:cfebf6fe, 5f01aa80. Classes and sites:
  D1 "the program's words reach only the tables it names": `as<Other>()` requires
  `Table::hands_to::holds<Other>` (sites: relay, authority Inputs, AgentInputs {Config, Set},
  GetInputs, SetInputs, all {Config}); `Entry`'s constructor consteval (a run-time entry in any
  table). Shapes 12 (as<Spy>), 13 (run-time entry).
  D2 "no template a file can specialize reads words": Forwarded's one friend is `exec`; shape 14.
  Refusal text, specializations of detent_cli templates, an Args' bytes: named limits in the table.
  D3 "a /proc path in any spelling": `file PATH` lines are paths (path_pattern: after `/` or at a
  string start, to `/` or NUL; a bare one-word name is an identifier); `file /proc` (owner
  detent-reader main.cc), `file /dev/fd`; the leaf lines go. Sites: absolute, `//`, `/dev/../proc`,
  relative to `/`, a /proc dir for openat, /dev/fd/..: test_release_imports_names (26 values);
  mutants imports_proc_unlisted (the reviewer's), imports_dev_fd, imports_nsgetargv.
  `__getauxval` joins getauxval as a named limit.
  D4 narrowed: the compiler binds configure's result and its inner structs; loader structs are
  the census's and the golden's (freeze.md census note). Flavor: reader_bindings.cc (OBJECT lib,
  every build) binds Get, Settings<GetInputs>, ExecSet with DETENT_READER; binding_probes.py
  probes a READER_ONLY field in each (first error a binding's in reader_bindings.cc).

## Next

1. Read fix round 2's jobs at Detent:f47f9d0b (Evidence) whole, each mutant's kill line included
   (the /proc mutants must name `file /proc`, imports_dev_fd `file /dev/fd`, imports_nsgetargv
   `door _NSGetArgv`); paste `campaign brief`'s table; CI on the push (A4). Then the lead's
   whole-mechanism design re-review and `campaign accept`.
2. For the lead: about 45 mutant patches of landed quests no longer apply (round 2's note); a rerun
   gives 126, never a kill. Of release/compat's, get_*/launch_*/managed_run_*/start_* name the old
   g_settings, launch_plan and vector shapes and stay stale.

Per finding, its confirming job (at Detent:f47f9d0b; before the fix in brackets):
- D1: A1 261226-210314-1b2a78 (clang++), 261226-210317-10fe5a (g++-16), shapes 12 (as<Spy>) and
  13 (run-time entry) [261226-202405-83f244 shapes 1-2 compiled].
- D2: the same A1 jobs, shape 14 (Args<Friend> reading Forwarded) [83f244 shape 4]; refusal text,
  specializations and an Args' bytes are named limits in freeze.md's doors table [83f244 3, 5].
- D3: 261226-210336-f29a4d (imports_proc_unlisted, the reviewer's patch) [261226-202406-966c69
  survived], 261226-210338-f3aebd (imports_dev_fd), 261226-210340-df4291 (imports_nsgetargv);
  test_release_imports_names in suite 261226-210404-ebc2c1.
- D4: 261226-210358-78d82b (binding_probes.py: 18 structs, and 3 DETENT_READER-only fields in
  reader_bindings.cc) [261226-202407-812edd: all seven compiled]; the claim narrowed in freeze.md.
- F1: the A1 jobs, shapes 7-11, test_set_sources in suite 261226-210404-ebc2c1.
- F2: 261226-210330-a1f994, 261226-210332-cd356f, 261226-210334-6eef23 (now `file /proc`).
- F3: 261226-210358-78d82b.
Probe (examined, not evidence): 261226-205540-b81c28 at Detent:5f01aa80 passed: build, both
compilers' 14 shapes, 21 binding probes, 8 targeted tests. In it, the reviewer's args_class.sh
now stops at its Spy::named (consteval) for every shape, and f3_bindings.py's loader probes
compile (the narrowed claim) and its READER_ONLY ones compile in the dumper's flavor (held by
reader_bindings.cc instead).

## Blocked on

Nothing. msg-1 (lead, test_set.py reads the case root's path): fixed as the class, Detent:57ac9fc5;
its fails-without at the base and the run at the head in the slot named "refused" are in Evidence.
msg-1607 (lead: widen the set by tests/detent_agent/test_private_config.cc): sent, open. msg-1573:
answered by using it.

## Evidence

Jobs prove criteria by their tags (`--for A1`); a row cites only what proves its criterion.

| Criterion | Evidence |
|---|---|
| A1 | at Detent:f47f9d0b (pending): 261226-210314-1b2a78 (clang++), 261226-210317-10fe5a (g++-16) |
| A2 | at Detent:f47f9d0b (pending): suite 261226-210404-ebc2c1; fails without: 261226-210319-1c5ffe (X7), 261226-210321-6e710f (X8), 261226-210323-ced786 (X9), 261226-210325-9f5868 (X10), 261226-210328-105fdd (getenv outside its owner), 261226-210330-a1f994 (proc_self_files), 261226-210332-cd356f (proc_pid_environ), 261226-210334-6eef23 (proc_self_auxv), 261226-210336-f29a4d (proc_unlisted), 261226-210338-f3aebd (dev_fd), 261226-210340-df4291 (nsgetargv), 261226-210343-410696 (census_environment_object) |
| A3 | at Detent:f47f9d0b (pending): suite 261226-210404-ebc2c1 (the golden, test_release_config_effective); fails without 261226-210345-3c57b4 (logging_flag_added); msg-1: test_set in slot detent-operator-input-doors-refused 261226-210402-0d9c2c; fails without at Detent:90f1fe5c: 261226-153618-a8551d, 261226-153625-b951e8, 261226-153632-c4f7b1 |
| A5 | at Detent:f47f9d0b (pending): 261226-210358-78d82b (binding probes, both flavors), 261226-210400-eb08ea (differential.sh against the branch base 3d6ca952) |
| A4 | CI on the push of the branch head (code at Detent:f47f9d0b; journal commits after it) |

Superseded by round 2 (examined, passed at Detent:d29c6948): suite 261226-200617-8829ce, A1
6574ac/17b81f, A2 7a5c82 16b3b4 fc8bef 516ff4 1d2564 efbdcd 6f47b9 2a5409 09295c, A3 251e1c
a09456, A5 7f07e2 29dd4d; 261226-200709-b0c896 (probe, failed: the correctness reviewer's
vectors, only --version lines differ). The design review's probes at d29c6948: 83f244 (failed),
966c69 (survived), 812edd (failed): the findings, D1-D4. Older: see the history file.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- F1: positionals are `Entry<Table>`s of `Kind::positional` (their flag is the usage name), listed
  in `Table::positionals`, never in `all` (a static_assert); one entry type, not a second class.
  A flag entry passed to `positional` throws logic_error (a program bug, not an input).
- F1: Host loses `executable`; tests/detent_agent/test_private_config.cc (outside the set) drops its
  fourth initializer, the one edit there; msg-1607 asks the lead to widen the set.
- F1: args_escape's shapes 4 (take_logging's map by a computed key) and 5 (a refusal's text) are
  outside the class: the map holds only LoggingWords' own spellings, and a refusal is the
  program's answer.
- F2: the scan skips `toolchain:` objects (crt, compiler runtime), as shared libraries are the
  platform's (Q1); a stated miss in the doc.
- F3: the class's sites include what run derives from the result and the dumper prints
  (ManagedRun, ManagedSettings) and the dumper's own Host; a bound field may print no line (N2).

- Rulings of the rounds before the correctness review: operator-input-doors-history.md.
- Round 2 (D4): the ruling's "every struct the dumper prints is bound whole" narrows to
  configure's result and each struct inside it (the review's recommendation); ServiceOptions,
  NodeOptions, HostOptions, ManagedOptions and Credential stay the census's and the golden's.
- Round 2 (D3): the leaf lines `/cmdline`, `/environ`, `/auxv` go: every route they held runs
  through `/proc` or `/dev/fd`, which the path lines hold; a bare `proc` under a descriptor of `/`
  is a named limit (debug information spells identifiers so). getauxval/__getauxval stay `c` lines
  (named limit): an owner door holds callers, never the entry (AT_HWCAP vs AT_EXECFN), and its
  Linux callers are uncensused here.
- Round 2 (D2): Forwarded's constructor is public (building one from words reads nothing); its
  one friend is `exec`. Refusal text stays the program's answer (named limit).
- Round 2: the Python files keep their own widths (imports.py 100, binding_probes.py 110) under
  ruff format, so the diff holds only the doors.
- Stale mutants regenerated: only those this quest's criteria cite (imports_getenv_outside_owner,
  imports_x7, x8, x9); x10 patches the logger's _deps source and still applies.
