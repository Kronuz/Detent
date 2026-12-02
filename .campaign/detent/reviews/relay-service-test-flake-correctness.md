# relay-service-test-flake review: correctness

Commit: 9094f4e9c0df929928757b19f742655f9e1daf7d (the code is that of 98e640a8; 9094f4e9 only adds journal lines)
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-220222-c866c1 (done, exit 0): test_http_upstream with `moved` passes at the fix.
- 261201-220224-f2d5e1 (fails-without, exit 8): test_http_upstream fails at mutant d52af87f. My Q4 probe shows it fails for the right reason.
- 261201-220226-7496ef (fails-without, exit 1): test_relay_service at alpha 8 fails. Its command greps "the layouts reach only" and exits 127 otherwise, so it fails at :818 and nowhere else.
- 261201-204127-cab26f (repro, failed, as intended): in the failing run, slot log `.scratch/loop-1-5.log` has committed 16 "before C" and 17 "after C" on all three voters. No entry committed in any passing run. relay-c.log has `/v2/history/file answered 404 {"error":"not_found"}` from the voter. So an entry, the seal, committed during C's first sync. That supports the :784 diagnosis.
- 261201-220228-258d94 (A2, **timeout**, exit 124): 46 of 46 completed runs passed. Each finished log ends at "A5: ... converged with the quorum". The 30-minute bound stopped 4 runs mid-way (loop-{1,2,3,5}-10). None failed. A2 is not proven at 50 (G1).
- 261201-220243-a4912c (suite, **failed**, exit 8): 236 of 237 tests passed. The one failure is test_authority_restart_wake ("round 3 stopped in 324 ms"). That test is on main, and this quest changes no file under src/detent_authority or tests/detent_authority. It is a timing flake outside the diff, and A3 stays unmet until a green suite (G2).

## What I checked myself

Scripts are in `.scratch/detent/review-relay-service-test-flake-correctness/` in the home checkout. Rerun each with `campaign job submit --quest relay-service-test-flake --build <the quest build> --force -- bash <script>`.

- Q1, 261201-220806-4283e1 (`q1_404.sh` + `inject_probe.py`, exit 0). Two endpoints point at one server, and the voter answers every file request 404.
  - At the fix: `UpstreamMoved`, layouts read 3 times, 0 rotations, `what` = "relay upstream: /v2/history/file answered 404: {"error":"not_found"}".
  - At the mutant (old behavior): `UpstreamUnavailable`, layouts read once, 1 rotation.
  - A namespace dropped between the layouts read and the file request: at the fix the sync succeeds with 2 layouts reads, the name is dropped and the mirror is at seal 11. At the mutant the sync fails.
- Q4, 261201-220809-296065 (`q4_mutant_reason.sh`, exit 0). At mutant d52af87f, test_http_upstream passes `exact` and `resume`. It then fails with "http upstream: relay upstream: /v2/history/file answered 404" and never prints `moved:`. It fails at `moved`, for the 404.
- Q3, 261201-220811-e3a9d8 (`q3_enable_first.sh`, exit 0). At alpha 8, with `positioned()` replaced by a 3 s sleep (enabling precedes the first write, and the test makes no layouts request), 3 of 3 runs fail with `AssertionError: the layouts reach only {'section', 'block'}`. Enabling before the first write leaves no base at alpha 8 even without `positioned()`, so the ordering is the cause, not the wait itself.
- Code read:
  - http_upstream.cc:358-363
  - namespace_relay.cc:322-345 (the retry loop; `UpstreamMoved` after 3 attempts reaches `MirrorService::sync` as a `runtime_error`, which counts `sync_failures` and sets `error`; mirror_service.cc:303-330)
  - authority service.cc:597-622 and layout_export.cc:62-81 (a voter answers 404 `not_found` only when its table lacks the namespace or its layout does not name the file)
  - service.cc:360-376 (an unknown route answers `unknown_endpoint`; grant failures are `check`s, not 404s)
  - relay mirror_service.cc:258-266 (404 `not_found` when the relay's own table lacks the file)
  - the test diff, and its `kinds` check at :853-854

Answers to the lead's questions:
1. Within the contract (namespace-s8.md:76), every 404 from /v2/history/file means the source's current layout does not name the file. That covers a seal that moved it and a namespace no longer live, and the re-read handles both: Q1's dropped case adopts the drop. Auth and grant failures are not 404s. A wrong route would 404 `/v2/history/layouts` first, which still fails as `UpstreamUnavailable`. Only a 404 on the file route alone, such as a proxy that routes layouts but not files, is now misread as moved. Such a sync fails after 3 attempts with an error that names the route, the status and the body. The difference is N1: it no longer rotates.
2. Alpha is the test's layout input, not a check. No check is loosened, and the diff only adds logging. `kinds == {"base", "block", "section"}` stays exact. The comment at :50-52 states why. Alpha 1 is the design's stated α until T9 (namespace-delivery.md:143, Q2).
3. Yes. Q3 shows enabling first gives no base at alpha 8 without `positioned()`. 7496ef shows the same with it. A2's 46 completed runs pass at alpha 1. For :784, the committed 16→17 in cab26f's failing run fits a seal mid-sync, and no passing run shows it.
4. Yes. 7496ef greps the :818 message. f2d5e1 fails at `moved` on the 404 (Q4).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| G1 | no | gap | A2's 50-run loop hit its 30-minute bound: 46 of 46 completed runs passed, and 4 were stopped mid-run, with no failure. A2 has no passing job, and land waits for one. | 261201-220228-258d94 log; slot `.scratch/loop-*-10.log` | Resubmit as two jobs of 5×5, or `--long`. No code change. |
| G2 | no | gap | The suite failed only in test_authority_restart_wake (stop 324 ms under load). That test is on main, outside this diff, and in authority-restart-wake's area. A3 waits for a green suite. | 261201-220243-a4912c log:2579 | Rerun `campaign verify`. If it recurs, it belongs to authority-restart-wake, not here. |
| N1 | no | nit | Every 404 on the file route is now `UpstreamMoved`, which neither rotates nor goes through `require`. A source that 404s files persistently while serving layouts (out of contract: a partial proxy, `unknown_endpoint`) now costs 3 layouts reads per sync and pins the relay to that source. Before, the relay moved to the next one. | Q1 261201-220806-4283e1: rotations 0 at the fix, 1 at the mutant | Owner's call: keep it; treat only `"error":"not_found"` as moved; or rotate when the last attempt fails. |
| N2 | no | nit | Docs do not state the new client behavior. The `UpstreamMoved` comment (namespace_relay.hh:57) still says "between its layout and its frames". `HttpUpstream::fetch`'s comment (http_upstream.hh) and namespace-s8.md's HttpUpstream paragraph (:72) do not say that a file 404 re-reads the layouts. | file:line | One clause in each. |
| N3 | no | nit | `diagnosis()` runs first in the failure handler, and calls `/v1/health` with a 10 s timeout on every voter, SIGSTOPped ones included. A failure in A5 can add up to 30 s before the logs print. | test_relay_service.py:228-237, :958 | Skip `self.paused` voters, or lower the timeout. |
| N4 | no | nit | With `positioned()`, the test no longer reaches the path where a namespace is written before the enabling entry (first bases at seal 0). It was the racy half before. | test_relay_service.py:823 | None needed here, unless no other test covers first bases. |

## Not run

- CI (running at the brief), sanitizers, Linux.
- A 50-of-50 run myself (G1 asks the contributor to rerun).
- Whether any other test covers first bases for namespaces written before enabling (N4).
- Range fetches (files above `range_bytes`) that hit a 404 mid-file. I read the code: the prefix is kept, and the next fetch of another file resets it, as before the change. I did not probe it.
