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
  DETENT_READER_SWITCH_READERS set, its spinning readers number at most 2 and every phase
  together finishes inside 300 s; the 16-reader stress run stays, as a deferred strict check.
  Jobs: the test's wall time at the head inside a ctest -j4 suite run, and the soak at 16.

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

## May land early

None.
