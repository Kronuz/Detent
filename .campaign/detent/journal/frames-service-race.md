# frames-service-race: journal

State: waiting on jobs 261214-230041-ad8f91 261214-230433-b54bf1 261214-230436-f05fdf 261214-230438-9adb23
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
| A1 | 261214-230436-f05fdf (fails-without at main 4e48b881, pending); probe 261214-230041-ad8f91 |
| A2 | 261214-230433-b54bf1 (50 of 50 under load at the head, pending); 261214-230436-f05fdf |
| A3 | 261214-230438-9adb23 (suite, pending) |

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
