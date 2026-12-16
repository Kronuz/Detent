# reader-test-thread-count: One thread counter for the reader tests, FreeBSD included

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status reader-test-thread-count`.

## Outcome

The reader tests count the process's threads through one helper, `tests/detent_reader/thread_count.hh`,
on macOS (Mach task threads), FreeBSD (`KERN_PROC_INC_THREAD`) and Linux (`/proc/self/task`).
`test_reader_core`'s fork_adoption, added by reader-segment-release-race (Detent:17e2ea86), read
`/proc/self/task` on every platform but macOS and failed on FreeBSD ("No such file or directory
[/proc/self/task]", freebsd-storage-policy's A2 run 261215-081449-4b18b5); `test_reader_switch` had
its own copy with the FreeBSD path. No product code changes.

## Acceptance criteria

- A1 FreeBSD's suite passes `test_reader_core` and `test_reader_switch`: a job running
  `tests/release/platform/gh_run.sh freebsd-suite` at the head.
- A2 Both tests pass on macOS: the suite.
- A3 `threads()` has one definition: `git grep -n "proc/self/task" -- tests src` names only
  `tests/detent_reader/thread_count.hh`, in a job.

## Contracts

None: test code only.

## Decisions

- Lead (2026-12-15): split out of freebsd-storage-policy's A2 failure; freebsd-storage-policy
  lands after it.

## May land early

None.

## Tasks

None: the lead's own edit.
