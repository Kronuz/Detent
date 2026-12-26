# authority-native-sync-timing: journal

State: ready to land (lead filled Evidence; correctness review waived by the lead for a 35-line change with a fails-without, the suite, x24 and Linux CI)
Quest: .campaign/detent/quests/authority-native-sync-timing.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 0a2929f5: slot_timer<Slot,Queue> replaces slot_fsync/fcntl/fdatasync (service_runtime.cc); run==call on the owner's thread = owner sync, else job_sync(Queue); it chains to the default seam's timer (the test's probe, as default_seam() calls chain to the test's calls). completion pinned at main head 9289796 (contains c81a601). AUTHORITY_READINESS.md: one rule. restart_wake: probe_timer counts queued start/end; the default pass must see >0 and equal counts when io_uring/aio ran.
- Mutant (drops time_syncs): 5dd0a563 on branch mutant/authority-native-sync-timing-drop.

## Next

1. Read the probe; then State "ready for review", submit A2 (x24 light), A1 fails-without at 5dd0a563, verify --for A4; push; CI is A1's Linux proof.
2. Pin-check (tools/check_pins.py) FAILS: journal, consensus, faultlab at their pins declare completion c4d6fab. See Blocked on.

## Blocked on

Resolved (lead): pin stays c4d6fab; pin-check passes. Was: pin-check (CI job) fails with completion at 9289796: the manifest's journal (9e507b4), consensus and faultlab declare completion c4d6fab, and the check never loosens (D152). Those libraries need a revision declaring a completion at or after c81a601, then manifest bumps (outside my files). Options: (a) lead bumps those three libraries' completion pins in their repos and I move their manifest pins here; (b) land after a pin-wave quest. Recommend (a). Note: completion main does not contain c4d6fab (diverged line), so the move is not a fast-forward of the old pin.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261226-132008-9aa037 (suite: restart_wake passes at the head); fails without: 261226-140652-60574f (mutant Detent:f000b86f drops `io.time_syncs`: restart_wake fails its own check, "published 0 ms of storage for 105 ms of syncs"); Linux io_uring: CI run 51996153493, linux-x86_64-gcc, linux-arm64-gcc, linux-tsan and linux-asan-ubsan pass test_authority_restart_wake, which requires the default pass to use io_uring and the timer to see as many native sync ends as starts |
| A2 | 261226-131959-ffc7f2 (restart_wake x24 light, 50 ms checks unchanged) |
| A3 | [artifact] `docs/AUTHORITY_READINESS.md`: "The service times every sync through completion's `SyncTimer`" |
| A4 | 261226-132008-9aa037 (suite); CI run 51996153493 green but bindings-macos-15, which got no runner (0 steps) |

Examined: 261226-132004-b1901b (invalid: built the mutant on the downgraded completion pin, a compile error); 261226-131616-b771fb (probe, cancelled).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
