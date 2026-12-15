# frames-service-race: journal

State: waiting on jobs 261215-005724-80ce82 261215-005728-0928dd 261215-005732-d33799 261215-005735-96a96d
Quest: .campaign/detent/quests/frames-service-race.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 is in (18253cd9): the seal pin and mismatch diagnostics (f8411f5f), seal_after = 1 min
(3957c69e). Waiting on the jobs below.

Mechanism (from the code, the probe confirms): D136 (service_runtime.cc ~1862) proposes a seal
entry once positioned changes stay unsealed for ServiceOptions::seal_after (1 s default). The test
ends its writes with 1-2 unsealed transactions (head > s is what gives it Entries answers), builds
the oracle from the layout at seal s, then walks head + 4 cursors over TLS. Alone the walk ends
inside the 1 s window; under load it does not, the idle seal lands, the service answers from the
new layout (ring_start = head), and the next comparison differs at line 389. The same seal before
the oracle's read would fail at 346 (the layout at s never shows) instead.

## Next

1. When the jobs finish: fill Evidence from `campaign brief`, write Result, push.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261215-005732-d33799 (fails-without at main 4e48b881, 5x5 runs, line 389); probe 261214-230041-ad8f91: "cursor none answered at seal 50, the oracle's is 48" in 3 of 3. The test builds the oracle from the layout at seal s, then walks head + cursors; under load the walk outlives seal_after (1 s), D136 proposes a seal, the layout moves (ring_start = head) and the service answers at the newer seal. seal_after = 1 min pins the seal for the whole walk. |
| A2 | 261215-005724-80ce82, 261215-005728-0928dd (25 of 25 each under 32 burners at the head) |
| A3 | 261215-005735-96a96d (suite at the merged head) |

Probe (no --for), pending: 261214-230041-ad8f91 at f8411f5f (the pin, no fix), 32 `yes` burners
beside 5 workers x 10 runs: expect "answered at seal X, the oracle's is Y" with X > Y.

## Result

Pending.

## Rulings I made

1. The reproduction is load, not a hook: 32 `yes` burners beside 5 parallel workers running the
   test binary 10 times each (50 runs), strict, one job.
2. The fix keeps the byte-for-byte check and adds a check (D152): every compared answer's
   X-Detent-Seal equals the seal of the layout the oracle read. seal_after = 1 min is the largest
   value service.cc accepts; the walk takes well under it (6-13 s whole test under load).
