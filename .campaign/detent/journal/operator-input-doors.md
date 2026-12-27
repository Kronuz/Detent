# operator-input-doors: journal

State: working (round 3, architecture review 3.1-3.7)
Quest: .campaign/detent/quests/operator-input-doors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 2's entry: operator-input-doors-history.md.
- Round 3 (reviews/operator-input-doors-architecture.md at Detent:01591c31, adopted Detent:b0f80de5).
  Invariant (its section 2): every route by which operator input reaches program code passes one
  check the toolchain runs where the input is delivered; a named limit cites one of C1-C5.
  3.7 (D12) Detent:ca89ed07: `c bzero`; the authority's table takes the removed worker flag from
  detent_cli (kRemovedWorkers); freeze.md says Clang and GCC 16. check_docs.py (D12c) is outside the
  file set: msg-1614 asks the lead to widen it.

Design-review probes (r2 at Detent:f47f9d0b), each the finding it shows:

| Job | Finding |
|---|---|
| 261226-222033-123377 | D5: main's argv and envp, an initializer's (relay mutant survived) |
| 261226-220540-6ff674 | D6 (shapes 3-4), D7 (shape 5), D11 (shapes 1-2 take_logging), N7 (shape 6) |
| 261226-220541-a7a757 | D8: a shell through detent_cli::exec reading HOME (survived) |
| 261226-220542-7cd495 | D9: proc/self/environ as a literal's tail (survived) |
| 261226-220543-42a644 | N2: /proc/self/environ from two literals joined at run time (C2) |
| 261226-220544-e3fe6b | D11: the relay reads DETENT_RUNTIME_DIR (config_effective passes) |
| 261226-220545-a66567 | D11: the same, through test_release_imports (passes) |
| 261226-220546-6b33b0 | D10: a field under a shipped flavor's flag, against both bindings |
| 261226-223715-c301b1 | the architect's first P-probe run at Detent:2f367ba1 (superseded by 224209, 224212, 224221) |

## Next

1. The lead: the whole-mechanism design re-review at Detent:f47f9d0b, then `campaign accept
   operator-input-doors design --confirm D1=261226-210314-1b2a78 D2=261226-210317-10fe5a
   D3=261226-210336-f29a4d D4=261226-210358-78d82b` and correctness's F1-F3 (below). CI at
   Detent:fc5cf2e9 (A4) was running when I finished. Round 2's jobs, read whole: all 19 ended as
   expected. Each mutant was killed on its own rule's FAIL line (the /proc ones on `file /proc`,
   imports_dev_fd on `file /dev/fd`, imports_nsgetargv on `door _NSGetArgv`). The A1 jobs passed
   15 of 15 lines, the A5 probes 23 of 23, the suite 271 of 271, and the differential's B was 39 of 39 identical.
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
| A1 | at Detent:f47f9d0b (passed): 261226-210314-1b2a78 (clang++), 261226-210317-10fe5a (g++-16) |
| A2 | at Detent:f47f9d0b (passed): suite 261226-210404-ebc2c1; fails without: 261226-210319-1c5ffe (X7), 261226-210321-6e710f (X8), 261226-210323-ced786 (X9), 261226-210325-9f5868 (X10), 261226-210328-105fdd (getenv outside its owner), 261226-210330-a1f994 (proc_self_files), 261226-210332-cd356f (proc_pid_environ), 261226-210334-6eef23 (proc_self_auxv), 261226-210336-f29a4d (proc_unlisted), 261226-210338-f3aebd (dev_fd), 261226-210340-df4291 (nsgetargv), 261226-210343-410696 (census_environment_object) |
| A3 | at Detent:f47f9d0b (passed): suite 261226-210404-ebc2c1 (the golden, test_release_config_effective); fails without 261226-210345-3c57b4 (logging_flag_added); msg-1: test_set in slot detent-operator-input-doors-refused 261226-210402-0d9c2c; fails without at Detent:90f1fe5c: 261226-153618-a8551d, 261226-153625-b951e8, 261226-153632-c4f7b1 |
| A5 | at Detent:f47f9d0b (passed): 261226-210358-78d82b (binding probes, both flavors), 261226-210400-eb08ea (differential.sh against the branch base 3d6ca952) |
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
