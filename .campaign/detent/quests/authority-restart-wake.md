# authority-restart-wake: restart_wake: the stop excludes the shutdown's own write

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status authority-restart-wake`.

## Outcome

`test_restart_wake` passes reliably: its start and stop timings exclude the authority's own storage writes, read from published health, never from a loosened bound (D152).

## Acceptance criteria

- A1 The stop publishes a health snapshot after its drain loop (`service_runtime.cc`, after the `while (active || history_active || ...)` loop), and the test subtracts the stop's own write time as it does the start's. Probe 7fc958 (authority-test-reliability's journal) is the baseline: 3 of 32 stops took 216-358 ms, of which the shutdown's write was 196-308 ms.
- A2 A `--fails-without` job at main fails, and a repeat job passes 100 of 100 at the fix under light load, with the host unthrottled (`pmset -g therm` reads 100, or campaign-v3's thermal-gate).
- A3 The suite passes and CI is green at the landed commit.

## Context

Moved out of authority-test-reliability, whose branch carries the start correction (Detent:095ada27). Start this after relay-mirror-idle-wake lands, since it holds `service_runtime.cc`; voter-read-freshness's `src/detent_authority/**` must be narrowed before this starts if it is still parked.

## Decisions

Lead ruling on round-2 review R1 (2026-12-01; third round in the storage-wait mechanism, so V5 applies): the published storage wait counts only intervals the owner spends in its own syncs or asleep in the wait itself; a handler that runs between sleeps is owner time, never storage. Fix the counting, not the bound: in hooked passes the test checks each figure against the hook's owner-thread syncs plus 50 ms (upper and lower), and the reviewer's drive_block probe (`PROBE_BLOCK_MS=2000`) must fail at b385ef57 and pass at the fix. Table first: the journal lists every interval the figure can contain (each sync kind, each sleep site in start, ready, stop drain) with the check that bounds it; then a sweep of every sleep site for the same reap-delay class. R4: the Linux default pass asserts it used io_uring (`io_native_submitted > 0`). R2 (ready-loop forcing test) and R3 (macOS history delays never fire) are accepted as stated in the review. The 100-run soak runs as 4 x 25 exclusive at the fixed commit.
