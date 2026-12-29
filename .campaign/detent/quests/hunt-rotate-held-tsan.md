# hunt-rotate-held-tsan: consensus rotate_held-caller and -server pass under TSan

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-rotate-held-tsan`.

## Outcome

consensus transport rotate_held-caller and rotate_held-server pass under TSan: they fail 5 of 5 on this Mac at consensus main 9093b49 (a 64 MiB held stream misses its checks; p99 echo 4.1-5.0 s; up to 66 echoes not ok, jobs 261226-102031-a1e879, -102033-573159, -102035-a0ad85) and fail in linux-tsan CI; release builds pass. Find whether TSan exposes a real ordering defect or only its slowdown, and fix the cause. D152: no check is loosened; if TSan's slowdown alone explains it, the journal shows the numbers and the lead decides.

## Acceptance criteria

- A1 The journal names the cause with file:line and the numbers behind it (a race report, or echo latency under TSan versus release).
- A2 rotate_held-caller and rotate_held-server pass 5 of 5 under TSan on this Mac at the fix, and fail at main (a fails-without job).
- A3 The suite check passes at the landed code.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead: exploration from hunt.md row 110, 2026-12-27; it keeps split-consensus-tests' deferred ci check red.

Lead, 2026-12-27, after fix round 1 (CI 52103348039 at consensus:6b2c2ba): with the test's per-byte work gone, the 64 MiB stream is a 0.14-0.26 s burst on Linux CI, and echoes on the new link during the drain take 18-50 ms against 5-10 ms on the shared link outside it (arm64-gcc 10.2 vs 41.5 ms). Pacing the held tests' stream (the contributor's option 1) is refused: it changes the load the check was written for and would hide that rise. Round 2 finds whether the new link's echoes wait on the old link (a head-of-line wait in connection.h, a defect) or only on CPU time on a 2-4 core runner (scheduling), using CI as the Linux machine (diagnostic pushes of the quest branch). A change to connection.h raises this quest to high risk with a correctness review. Release CI must stay as green as main's.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>
