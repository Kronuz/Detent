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
