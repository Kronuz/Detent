# journal-turnlog-shrink: TurnLog's host-wide pools shrink as groups leave

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-turnlog-shrink`.

## Outcome

Xapiand's ask (msg-624): journal's TurnLog keeps host-wide pools at their peak after groups leave: two 6144 B stage vectors (TurnLog::Copy, TurnLog::Note, grown in TurnLog::stage from TurnDriver::start) and an 8192 B vector of TurnLog::Live node handles (TurnLog::Nodes::give), about 20 KB at a 64-row + 64-group peak. At millions of indexes per host a past peak stays resident. After this quest these pools shrink (or are bounded) as groups leave, without a per-turn allocation on the steady path.

## Acceptance criteria

- A1 A test checks by value that after groups leave the pools' retained bytes return to within a stated bound of the live need (not the peak), and fails without the fix.
- A2 No allocation on the steady path: a turn at a stable group count allocates nothing (counted), before and after.
- A3 Measured: retained bytes after a peak of 64 and of 4,096 groups that then leave, before and after; turn latency at steady state within noise (strict).
- A4 The suite, the sanitizers and CI pass.
- A5 Segment rotation allocates nothing: spares_ is a fixed ring sized by spare_segments (FIFO order kept: begin_segment derives segment_ from it). Done as a quick fix at journal:a2f10bf: `spare_ring_steady` holds the live heap constant over 300 rotations after 100 of warm-up at spare_segments 1 and 4 (6032..6032 and 6056..6056 bytes); without the fix (journal:9c4a458) every Linux and FreeBSD CI row fails it, 7494..8006 (FreeBSD 10144..14248), CI 47814872054 green with it, suite job 261207-035537-c6886e (msg-848; strata run 47789024843). Skipped under TSan, which owns operator new.

## Contracts

None changed.

## Decisions

- Lead, 2026-12-26 (design review CHANGES at journal:8a865ee, reviews/journal-turnlog-shrink-design.md):
  the converge ruling's class covers TurnLog's own pools (the stage vector, the spare map nodes,
  the byte buffer and Staged::bytes), not TurnDriver's queues. F1 blocks: a group that leaves while
  a turn is staged must still trim its share once the turn completes (a trim owed across stage and
  completed). Its test is the review's `inflight` probe (forget and evict mid-turn against after it),
  failing without the fix. F4: evict gets its own value test. F5: the doc's live-share bound states
  what holds for the byte buffer. F3 blocks only if the forwarding probe shows the head allocating
  on non-rotating turns where main does not. F2 (TurnDriver keeps its peak queues, at main) is a
  hunt row, not this quest.
Lead, 2026-12-02: after journal-found-power-atomic (shared turn_log.h).

Lead, 2026-12-26 (converge): ruling: The class is TurnLog::trim's share arithmetic over live groups. Every host-wide pool (the stage vector, the spare map nodes, Staged::bytes) is trimmed by one rule: the live-group share, taken when groups halve from the sized peak. Zero live groups, including a host that never ran a turn, is a defined case that keeps at most the log's own state (4096 B), with no division by a count that can be zero. Steady turns allocate nothing. Each pool site has a value-checking test (pools_shrink_as_groups_leave, forget_before_any_turn, steady_turns_allocate_nothing). A heap measurement across the shrink samples only the phase it claims (park_count after parking, proven by the park-leak mutant). The rest of the rounds were evidence plumbing (bench --build, sample point, a load timeout at main's speed), not code defects.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-26 (converge): ruling: Per the architecture review (Detent:7f7776ad): a turn at a stable group count allocates nothing once warm, on every supported standard library; the bound is 0, never a count measured on one library. Sites: forward_slice's start, whose reader open moved to begin_segment (turn_log.h:468), trim and Nodes::trim (only at a halving), Host::commit's orphans_ swap (off the turn path). Warm-up exclusions: a pool's first growth to a new high, the first read of a segment found at recovery (once per process), live() restores. Cost kept (lead): up to 4 extra descriptors per TurnLog, one per loop (16,384 at 4,096 loops). Proof: forwarding_starts_reuse_copies at 0 on libc++ (1ff137, c1fab6) and libstdc++ (e1414e, a1a122), fails-without 4d9628; CI 52015484751; correctness re-review of 98038f6..32dd4f3.; the count resets after a design-lens APPROVE reviewed after it.

## May land early

- A5 landed first, alone, at journal:a2f10bf for Xapiand's strata-refound-build pin (msg-848).

Not applicable.

## Tasks

One contributor: performance, strong tier, high effort; one correctness review.

## Input from Xapiand (msg-841)

Host::commit keeps 16 B per table slot first written (8 B nodes_[slot], 8 B orphans_[slot] capacity that clear() keeps; journal dbd0dc4 host.h:562-578): at most 4096 x 16 B = 64 KiB per host, plus ~481 B per destroyed group freed lazily into the next run. Measured by strata's footprint test (strata:a851295b, GROUP_FOOTPRINT_TRACE=8). Shrinking it is this quest's.
