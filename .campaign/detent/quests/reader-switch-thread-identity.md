# reader-switch-thread-identity: test_reader_switch waits on thread identities, not an instant's count

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status reader-switch-thread-identity`.

## Outcome

`test_reader_switch` waits on thread identities polled to a deadline, the design ruled for
reader-shared-chain-flake: no check compares the kernel thread list's size at one instant. On macOS
a joined thread stays in `task_threads` for a while; fork_adoption hung in 10 of 33 CI arm64 runs on
that lag until reader-shared-chain-flake's A4 (Detent:41710f7d, Detent:15a87f15) made its waits
compare `t::thread_ids()` sets. The same pattern remains at `test_reader_switch.cc:113` (waits for a
count), `:254-265` (primer count, then `CHECK(thread_count() == before)`) and `:335` (end report).
Test code only.

## Acceptance criteria

- A1 Each site waits on identities: a thread started since a `before` set is gone, or a named set
  is listed, polled to a deadline with a message naming the ids. A hook that keeps a joined thread
  listed (as A4's `*_lagging_list` variants do) makes each site's test fail at main's count check
  and pass at the fix: a `--fails-without` job per site at a mutant restoring the count, and a job
  at the fix.
- A2 `git grep -nE "thread_count\(\) *(==|!=|<|>)" -- tests` names no line outside
  `tests/detent_reader/thread_count.hh`, in a job.
- A3 The suite at the head.
- A4 [ci] CI green at the landed commit.
- A5 Under a suite, test_reader_switch keeps to one test's share of a light hold: with no
  DETENT_READER_SWITCH_READERS set, its spinning readers number at most 2; the default run's slowest
  measured total, alone and 4 at once under light holds on the shared host, is at most half of its
  ctest TIMEOUT (450 s of 900 s), else the suite publish default is lowered. The 16-reader stress run
  stays, as a deferred strict check. Jobs: the review's
  `.scratch/detent/review-reader-switch-thread-identity-design-2/phase-margin.sh` at the head,
  reading the T3 `published in` lines, and the soak at 16.
- A6 A hang ends with a FAIL line and a slow run does not fail: one no-progress window of 60 s,
  re-armed by the main thread only (at each publish and on each switching-loop pass, `done` set or
  not), prints `FAIL <phase>`, kills the tracked children and exits nonzero; no per-phase wall-clock
  budget, stress multiplier or per-step publisher-progress check remains. Jobs: a fails-without at
  the stall mutant (7405f1ad's stall) printing the FAIL line within the window, plain and under TSan,
  and phase-budget.sh inverted (200,000 publishes: no FAIL line before 330 s) passing at the head.
- A7 Where sanitizers run, T3 keeps docs/design/reader.md's 16 readers: test_reader_switch's ctest
  entry sets DETENT_READER_SWITCH_READERS=16 when the build's flags carry `-fsanitize=` (the match
  tests/CMakeLists.txt uses for DETENT_TSAN), and 2 otherwise; reader.md's T3 row names the
  2-reader suite default and where the 16-reader run lives (the sanitizer legs and soak16). Jobs:
  `ctest --show-only=json-v1` of a configure with `-fsanitize=address,undefined` showing the
  variable at 16, and of a plain configure showing it absent; the CI sanitizer legs are A4's.

## Contracts

Consumes `tests/detent_reader/thread_count.hh` (`thread_ids()`, `threads_started_since()`, the
`ListedThenGone` lagging-list hook and `await_started_gone`, moved there by reader-shared-chain-flake's
design finding D1) as reader-shared-chain-flake lands it. Product code unchanged.

## Decisions

- The ruling (campaign converge reader-shared-chain-flake, 2026-12-15, lead): tests wait on
  identities polled to a deadline; no test asserts a single-instant count.
- Lead (2026-12-26, xapiand msg-1562): test_reader_switch ran at 930% CPU inside a light suite
  job (16 spinning readers by default) while xapiand's suite timed out three times beside it, and
  it timed out its own suite (2bd3f2, 900 s). Suites get a small reader count; the stress
  configuration runs alone as a deferred strict check. No check or case is removed (D152).

Lead, 2026-12-26 (converge): ruling: The class is a test that can outlive its budget: an unbounded wait, or a load sized for a lone run inside a shared suite. The design that ends it: every wait in test_reader_switch.cc has a deadline that ends in a FAIL line (thread-identity waits at 30 s, the T3 start gate at 120 s, publisher progress at 60 s without a step); the default load is one test's share of a light hold (2 readers), and every phase together finishes inside 300 s; the 16-reader stress stays as the deferred strict soak16. The sites are listed in the journal, each with a test or a mutant.; the count resets after a design-lens APPROVE reviewed after it.

- Lead, 2026-12-26 (design review CHANGES at 64fdc30b, reviews/reader-switch-thread-identity-design.md):
  D1 becomes A6 (a per-phase watchdog, not per-step deadlines); D2 becomes A7 (sanitizer legs keep
  16 readers, chosen in CMake, as CI's runners are not a shared light hold; reader.md says where
  each count runs). The file set adds tests/detent_reader/CMakeLists.txt and docs/design/reader.md.
  soak16 configures with D224's asserts-on flags. Confirms: D1=the A6 probe job, D2=the A7 job.

Lead, 2026-12-26 (converge, architecture review Detent:5c00f57b): the watchdog bounds stalls,
not wall time. Round 1's slow-progress half is reversed on purpose; c2a594 is retired as A6
evidence. N5 (record `published` after the loop when unset) folds in.

Lead, 2026-12-26 (converge): ruling: Architecture review Detent:5c00f57b: test_reader_switch's watchdog bounds stalls, not wall time. One 60 s no-progress window, re-armed by the main thread only at each publish and on each switching-loop pass, ends a hang with a FAIL line; the per-phase budgets, the 4x stress multiplier, switch_budget and the per-step publisher-progress check are deleted. Total time is a measured margin (slowest default run alone and 4 at once <= 450 s of the 900 s TIMEOUT), not a budget. Round 1's slow-progress half is reversed on purpose; c2a594 retired as A6 evidence; N5 folds in. A5/A6 rewritten (Detent:505a978a).; the count resets after a design-lens APPROVE reviewed after it.

## May land early

None.
