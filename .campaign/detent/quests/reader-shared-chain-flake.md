# reader-shared-chain-flake: test_reader_core shared_chain: a collected delta's segment stays offered

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status reader-shared-chain-flake`.

## Outcome

`test_reader_core`'s shared_chain passes on linux-x86_64-gcc as reliably as elsewhere, and the cause
of "publish N holds 492028 mapped bytes, more than the tenth delta's 487692: a collected delta's
segment is still offered" is named: a test oracle reading a mapping total before collection is
due (a test race), or a reader that keeps offering a collected delta's segment (a product bug).
Seen twice, both on linux-x86_64-gcc CI with the same byte counts: rc5-platforms run 49514603132
(publish 21, Detent:ea59731f) and main run 49573331060 (publish 15, Detent:a6f8211a). Not
reader-segment-release-race's class (its review C4). Hunt row: .campaign/detent/hunt.md.

Also, main's own macos-arm64 hang in the same file: `fork_adoption` and `fork_after_lookup` (from
Detent:17e2ea86, reader-segment-release-race) wait for `thread_count()` to return to a `before`
taken just after `writer.reset()`, while macOS can still list the joined retirement worker; the
count then never returns and the test spins until the hang watchdog kills it (CI 49630143305;
probe run 49648607146 on main's tree: 10 of 33 runs hung idle, 10 of 54 beside 6 CPU hogs, every
one `before=2 now=1`). When this quest lands, neither test waits on a thread count a joined
thread can inflate.

## Acceptance criteria

- A1 [manual] The cause, with evidence in the journal: a reproduction (repeats under load, or a
  hook that forces the ordering) failing at main, and the mechanism with file:line.
- A2 The fix's test fails at main and passes at the fix (a job each), and shared_chain passes 50 of
  50 at the fix under the Linux gcc build (a job, or the CI leg rerun at the head).
- A3 The suite, and CI green at the head.
- A4 fork_adoption and fork_after_lookup end on macOS arm64 whatever the thread list lags: the
  probe's rates rerun at the fix (no hang in at least 100 runs idle and 100 beside CPU hogs, a CI
  run on a probe/ branch, cited by a job checking that run at the fix's test code), and a hook or
  injected lag that hangs main's wait and passes the fix (a job each, fails-without at main).

## Contracts

None: the reader's offered segments keep their documented bound (reader.md).

## Decisions

- Lead (2026-12-15): A4 folded in: main's fork_adoption hang lives in this quest's file, and one
  CI round lands both. The fix waits on the reader thread itself (its own id leaving the list, or
  a count taken once the list settles), never on a looser count.
- Lead (2026-12-15): main's CI is red on this flake; release quests land after it is fixed or
  named. A check is never loosened (D152).

Lead, 2026-12-15 (converge): ruling: Class: a reader test compares the kernel thread list (or a lease set) by count at one instant while a joined thread or a superseded lease is released late (macOS task_threads lag; retirement worker up to 20 ms). Design: tests wait on identities, polled to a deadline: thread waits compare thread_ids() sets (A4, Detent:41710f7d/15a87f15); lease checks run collection until the expected leases remain (A1). No test asserts a single-instant count. Sites in this quest: test_reader_core shared_chain, fork_adoption, fork_after_lookup (fixed). Sites outside its file set: test_reader_switch.cc:113, :254-265, :335 go to follow-up quest reader-switch-thread-identity.; the count resets after a design-lens APPROVE reviewed after it.

## May land early

None.

## Tasks

None yet.
