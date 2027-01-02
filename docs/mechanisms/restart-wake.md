> Status: CURRENT (2027-01-01) how `test_authority_restart_wake` checks a start's published storage time against the syncs it sees, and where that comparison and the runtime's figure part under load; read from `tests/detent_authority/test_restart_wake.cc` and `src/detent_authority/service_runtime.cc`.

# Restart wake: a start's storage figure and the test's window

The authority publishes how long a start waited on storage (`start_storage_wait_ns`) and how long the start took (`start_ns`). Both are fixed by the last snapshot before the start completes. `StorageWait` in `service_runtime.cc` counts the owner's own syncs whole. It counts a sleep only while an awaited sync runs, in 10 ms slices, each to its due time plus 2 ms (`docs/AUTHORITY_READINESS.md`, "storage_wait_ns"). The test checks that figure against the syncs its seam hook records.

## What the test compares

For each round's start, the test reads the first snapshot after the `Service` constructor returns, then takes the hook's syncs over windows that bound where the start ran:

| Check | Fails when | Measured quantity |
|---|---|---|
| lower (hooked pass) | storage + 50 < syncs | journal syncs and the owner's history syncs in the lower window, less the owner's blocks |
| upper (hooked pass) | storage > syncs + 50 | the same, in the union window |
| cap (every pass) | storage > cap + 50 | the owner's syncs in the union window, plus the journal jobs' drive (`io_original_drive_ns`, published when a job's last primitive is reaped) |
| wall (every pass) | storage > min(elapsed, start_ns) + 50 | the start's length |

`started` is read just before the constructor and `elapsed` when it returns. The runtime's start runs somewhere inside `[started, started + elapsed]` and lasts `start_ns` (capped at `elapsed`): the constructor sets things up before the owner runs `Runtime::run`, whose clock (`run_began`) `start_ns` counts from. The difference, `elapsed - start_ns`, is the start's slack. The union window, `[started, started + elapsed]`, holds every placement of the start, so no sync the figure counted lies outside it. The lower window, `[started, started + start_ns]`, holds only the start's syncs: it ends no later than the start does, and the time it adds before the start, `[started, run_began)`, runs no awaited sync (the constructor syncs nothing before it spawns the owner, and the start's first I/O, the parent directory's fsync, follows `run_began`). Each check reads the window that cannot blame the figure for the placement: a figure too small for syncs that are surely the start's, or too large for every sync that could be.

## Slack under load (macOS, TSan, 24 burners)

A window anchored at `started` and `start_ns` long, `[started, started + start_ns]`, covers the start only when the slack is small. When the owner thread starts late, the slack grows, that window ends before the start's end, and the owner's last syncs fall outside it. Numbers from the hooked pass's round 0 with that window (a fresh directory, about 107 ms of the owner's own syncs):

| Job | Runs | Failed | Slack in failing rounds | Syncs in the window | Syncs over `[started, started + elapsed]` | Storage |
|---|---|---|---|---|---|---|
| 261231-170407-2260d6 (E1) | 16 | 1 | about 90 ms (elapsed 223 ms) | 24 ms, cap 45 ms | not measured | 111 ms: owner 91.0 ms, one job 20.7 ms (its drive 21.4 ms) |
| 261231-180659-d35e7a (E2) | 40 | 2 | 66 and 60 ms (elapsed 185 and 179 ms, start_ns 119 ms) | 50 and 56 ms, cap 70 and 76 ms | 107 and 106 ms, cap 106 ms | 107 ms |

In every run the runtime's figure agrees with the syncs behind it. The runtime probe (`.campaign/detent/probes/hunt-restart-wake-timing/runtime-probe.patch`) splits it into the owner's own syncs and asleep-on-a-job time, and the job part never exceeds that job's drive. What moves is where the start sits. Over the 160 rounds of E2, the upper and cap checks over the union window fail none (`test-window-probe.patch` prints them), and no soak before or after the change failed the lower check; the test reads the union for the upper and cap and the lower window for the lower check.

No start on macOS ended with storage counted for a job still in flight. In 1104 probe lines, the in-flight counted time is 0 in every start: 16 starts end with the first append after leading dispatched 168 to 172 us earlier, and the owner never slept on it. No start slept in replay.

## Linux: the recovery's device flush

Journal recovery ends with a device flush in every mode (`journal.h`, `flush_device`), which on Linux is `syncfs` on the journal's directory, issued by the owner inside the start. The runtime times it as the owner's own sync (the slot timer, `SyncRun::call`). The test's hook replaced only `fsync` and `fdatasync` on Linux, so it recorded none of it: the upper and cap checks compared the owner's `syncfs` time against 0 ms of syncs. `syncfs` flushes every dirty page of the filesystem, so it is slow when anything else writes, such as a build or another test on a CI runner, and the first restart (round 1) pays for what ran before it.

Shown on CI linux-tsan with a probe that prints each start sleep and the start's end state (`.campaign/detent/probes/hunt-restart-wake-linux/linux-probe.patch`, run 53224653834): 12 of 60 runs failed, 1 of 30 plain and 11 of 30 beside 4 CPU burners and an `fsync` burner. In every failing round-1 start, no journal job was dispatched and the owner never slept (`jobs 0`, no sleep line), yet the figure held almost the whole start (447.9 ms of a 450.0 ms start); the hook saw 0 ms. The failing round 2s read 1160 to 1194 ms of storage over the 1100 to 1103 ms of the delayed sync the hook saw.

The test now hooks `syncfs` too, and every sync call the runtime times must be one the hook recorded: the timer's start and end of a call on a thread bracket one hooked call there, or the test fails, naming how many it missed. The cap and the upper check then cover the owner's device flush like any other of its syncs.
