# hunt-snapshot-catchup: journal

State: ready for review (round 3)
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

| Criterion | Evidence |
|---|---|
| A1 | path: `.campaign/detent/journal/hunt-snapshot-catchup.md`, "## Result" |
| A2 | see Round 2 jobs below |
| A3 | suite via `campaign verify`, see Round 2 jobs |

## Result

Not reproduced; a diagnostic landed instead. Target: test_multivoter.py:300, the read after the leader is killed, waits on a new leader's election and lease; `settled` hid every refusal, so CI job 153193213435 (17.5 s, linux-tsan) cannot say what was answered.

78 runs on a TSan clang build, instrumented copy, all passed:
- 261222-004854-b0f4d0: 2 streams x6, 6 busy loops, 12/12.
- 261222-005125-baf1bb: 3x6, 16 loops, 18/18.
- 261222-005425-cd0f62: 6x8, 32 loops (runs 40 s vs 20 s idle), 48/48.

Ruled out: slow TSan builds and plain CPU oversubscription (up to 32 loops on 16 CPUs) as the trigger; the 100-200 ms unconfirmed-lease window (voter-read-freshness.md) as the whole story, since 10 s is far past it. Remaining hypothesis: a CI-only condition (ctest parallelism, 2-4 vCPU runner), unshown.

Change: `settled`'s failure carries the refusal count and the last three (status, body); `--settled-failure` checks it with a read aimed at a closed port. The hunt row stays open until the next CI sighting: a counted `not_ready`/`source_not_leader` means frames-next-slot-flake's retry; anything else points to production code.

## Round 2 jobs

A2 261222-010216-7b4c6c (`--settled-failure`), A2 fails-without 261222-010220-b1bc58 (base message, no refusals), A3 suite via `campaign verify` (see `campaign brief`).

Round 3 (port fix, head 9f830925): A2 261222-012133-1aab5c, A2 fails-without 261222-012137-9ce9b0, A3 suite 261222-012141-ef0004. Supersedes round 2 ids (suite 261222-010224-0482a8 failed test_support_ports at the released port).
