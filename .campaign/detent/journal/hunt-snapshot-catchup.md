# hunt-snapshot-catchup: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-snapshot-catchup.md (the lead's; never edit it)

## Doing

- Target confirmed on main: test_multivoter.py:300 (`recovered = successful("/read", ...)`, was /v2/read at dce27686; only the prefix rename differs) runs right after `children[index].kill()` kills the leader, so the read waits on a NEW leader's election and read lease. `settled` (:70-85) retries 10 s and discards every status/body, so the CI log (job 153193213435, linux-tsan, 17.5 s test) cannot say what the authority answered.
- Same class as frames-next-slot-flake is plausible (lease gate service_runtime.cc:603-614 refuses until a quorum answers an append after the election; design doc voter-read-freshness.md: 100-200 ms unconfirmed window) but NOT shown: no refusal is visible and 10 s is far past that window.
- Probes (TSan clang build, instrumented copy printing refusals): 261222-004854-b0f4d0 (2x6, 6 loops) 12/12 ok; 261222-005125-baf1bb (3x6, 16 loops) 18/18 ok; 261222-005425-cd0f62 (6x8, 32 loops, runs 40 s vs 20 s idle) 48/48 ok. Not reproduced in 78 runs.
- Change: `settled`'s failure message now carries the refusal count and the last three (status, body) answers. No check loosened; no fails-without (diagnostic).

## Next

1. Lead: next CI sighting names the answer; if `not_ready`/`source_not_leader` with a rising lease_refusals, apply frames-next-slot-flake's counted retry (wait lease_ms, count refusals).

## Blocked on

Nothing.

## Evidence

A1: no reproduction (jobs above); A2: n/a; A3/A4 not run (diagnostic only).

## Result

Cause not found; ruled out: plain load up to 32 busy loops + 6 TSan streams on 16 CPUs.
