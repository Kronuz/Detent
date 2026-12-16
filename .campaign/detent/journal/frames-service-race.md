# frames-service-race: journal

State: waiting on jobs 261215-190237-17e359 261215-190239-7adde0 261215-190242-5df918 261215-190244-758523 261215-190246-1daf15 261215-190250-2ef53c
Quest: .campaign/detent/quests/frames-service-race.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code is unchanged (f8411f5f seal pin + diagnostics, 3957c69e seal_after = 1 min). Round 2
is evidence only, after merging main (dcd24523): the strict 25-run jobs all ended 124 because the
32 burners drove CPU_Speed_Limit to 70-74% (quiet invalidates). Their logs still read: head 25/25 +
25/25 pass (80ce82, 0928dd); base 4 of 5 workers FAIL at 389 on their first run (d33799), 5 of 5
(f05fdf). Light runs without burners pass 50/50 at both base and head (736f64, c843bc): load is
what reproduces it.

Mechanism (from the code, the probe confirms): D136 (service_runtime.cc ~1867) proposes a seal
entry once positioned changes stay unsealed for ServiceOptions::seal_after (1 s default). The test
ends its writes with 1-2 unsealed transactions (head > s is what gives it Entries answers), builds
the oracle from the layout at seal s, then walks head + 4 cursors over TLS. Alone the walk ends
inside the 1 s window; under load it does not, the idle seal lands, the service answers from the
new layout (ring_start = head), and the next comparison differs at line 389. The same seal before
the oracle's read would fail at 346 (the layout at s never shows) instead. Not a product bug: the
service answers correctly for the newer seal, which X-Detent-Seal names.

Round 2 result (all ended 124, invalid): the 32 burners trip the limit themselves. Each started at
CPU_Speed_Limit 100 and read 72-78% at the end, within 12-25 s. Logs: head 10/10 in each of
17e359, 7adde0, 5df918, 758523, 1daf15 (50 of 50); base 2ef53c 5 of 5 FAIL at 389 on the first run.

## Next

1. Probes (no --for), pending: base under 4, 8, 16 burners (20c497, 2b6d8e, 75605e): a load that
   fails at the base without tripping the limit; head with seal_after 100 ms and no load (ead4ae,
   fresh checkout): the deterministic hook. Then rerun A2 at that load or the hook, or ask the lead.

## Blocked on

Nothing.

## Evidence

Round 2, pending at 4cd3e063 (exclusive, 8 min each; each waits for CPU_Speed_Limit = 100, prints
`pmset -g therm` before and after, exits 3 "invalid" if below 100; 32 `yes` burners beside 5
workers x 2 runs):

| Criterion | Evidence |
|---|---|
| A1 | 261215-190250-2ef53c (fails-without at main 55238b25, 10 runs). Probe 261214-230041-ad8f91 at f8411f5f (pin, no fix): "cursor none answered at seal 50, the oracle's is 48" in 3 of 3 failures (run invalid: speed limit 72%). Base under burners: 261215-005732-d33799 4 of 5, 261214-230436-f05fdf 5 of 5 FAIL at 389 (both invalid: speed limit). The same failure at light suite load elsewhere: 261215-174445-c6659b, 261215-183638-d532a0 (reader-shared-chain-flake), 261215-170559-9c032f (voter-read-freshness). |
| A2 | 261215-190237-17e359, 261215-190239-7adde0, 261215-190242-5df918, 261215-190244-758523, 261215-190246-1daf15 (10 of 10 each, 50 total, at the head); fails-without 261215-190250-2ef53c |
| A3 | 261215-005735-96a96d (suite; `campaign verify` reuses it at 4e74961e, the merge touched none of its files) |

## Result

Pending.

## Rulings I made

1. The reproduction is load, not a hook: 32 `yes` burners beside 5 parallel workers running the
   test binary 10 times each (50 runs), strict, one job.
2. The fix keeps the byte-for-byte check and adds a check (D152): every compared answer's
   X-Detent-Seal equals the seal of the layout the oracle read. seal_after = 1 min is the largest
   value service.cc accepts; the walk takes well under it (6-13 s whole test under load).
