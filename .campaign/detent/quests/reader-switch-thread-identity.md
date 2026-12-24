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

## Contracts

Consumes `tests/detent_reader/thread_count.hh` (`thread_ids()`, `threads_started_since()`, the
`ListedThenGone` lagging-list hook and `await_started_gone`, moved there by reader-shared-chain-flake's
design finding D1) as reader-shared-chain-flake lands it. Product code unchanged.

## Decisions

- The ruling (campaign converge reader-shared-chain-flake, 2026-12-15, lead): tests wait on
  identities polled to a deadline; no test asserts a single-instant count.

## May land early

None.
