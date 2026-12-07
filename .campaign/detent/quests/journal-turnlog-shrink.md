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
- A5 Segment rotation allocates nothing: spares_ is a fixed ring sized by spare_segments (FIFO order kept: begin_segment derives segment_ from it), and a test counting allocations over 1,000 rotations at spare_segments 1 and 4 reads 0, failing without the fix (msg-848: libstdc++'s deque frees and allocates a 512 B node every 64 rotations; strata run 47789024843).

## Contracts

None changed.

## Decisions

Lead, 2026-12-02: after journal-found-power-atomic (shared turn_log.h).

## May land early

- A5 first, alone: Xapiand's strata-refound-build pin prefix waits on it (msg-848).

Not applicable.

## Tasks

One contributor: performance, strong tier, high effort; one correctness review.

## Input from Xapiand (msg-841)

Host::commit keeps 16 B per table slot first written (8 B nodes_[slot], 8 B orphans_[slot] capacity that clear() keeps; journal dbd0dc4 host.h:562-578): at most 4096 x 16 B = 64 KiB per host, plus ~481 B per destroyed group freed lazily into the next run. Measured by strata's footprint test (strata:a851295b, GROUP_FOOTPRINT_TRACE=8). Shrinking it is this quest's.
