# frames-service-race: journal

State: ready for review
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

Round 2 result: host-invalid (thermal), not failures. The 32 burners drive CPU_Speed_Limit from
100 to 72-78% within one 12-25 s run, so quiet voids every strict or exclusive run at that load
(17e359, 7adde0, 5df918, 758523, 1daf15 at the head; 2ef53c at the base). Their logs, for the
record: head 50 of 50 pass, base 5 of 5 FAIL at 389. The lead ruled: no more local burner jobs.

Round 3 (a20536d0): a deterministic hook instead of load. DETENT_FRAMES_SEAL_GAP holds the walk
after the oracle's read until the layout's seal moves (D136's idle seal) or 3 s pass. Probe
261215-213245-ead4ae (head, seal_after 100 ms, no load) already shows the interleaving: 5 of 5
"cursor none answered at seal 50, the oracle's is 48" (and 53/51).

Round 3 result: the hook reproduces with no load. Head: 50 of 50 pass, each "seal gap: layout at
seal 48 after the oracle's 48" (4ef016: the 1 min seal_after holds the seal through a 3 s stall).
Mutant (seal_after and pin calls reverted, as main): 10 of 10 FAIL at the byte-for-byte check
(line 422 there, 389 at main), each "seal gap: layout at seal 50 after the oracle's 48", "cursor
none: answer 4, 265 bytes served, 288 expected" (884115). Suite at 4d67879f: 248 of 248 (18363b).

A1 check (ff7669, seal_after reverted, pin and hook on): 10 of 10 "answered at seal 50, after the
oracle's 48".

## Next

1. Nothing: `campaign brief` says ready to land. The lead lands.

## Blocked on

Nothing.

## Evidence

Round 3 at 4d67879f, A1's check at f4870bda (light, no burners, DETENT_FRAMES_SEAL_GAP=1):

| Criterion | Evidence |
|---|---|
| A1 | 261215-225033-ff7669 (seal_after reverted, pin kept: 10 of 10 answer at seal 50, the oracle's 48); 261215-214939-884115 (fails-without: head with seal_after = 1 min and both pin calls reverted, so the byte-for-byte check fires as at main; 10 runs). Probe 261215-213245-ead4ae (seal_after 100 ms, no load): 5 of 5 "cursor none answered at seal 50, the oracle's is 48". Load: base 5 of 5 FAIL at 389 under 32 burners (2ef53c, f05fdf; host-invalid, thermal). Same failure at light suite load: 261215-174445-c6659b, 261215-183638-d532a0, 261215-170559-9c032f. |
| A2 | 261215-214934-4ef016 (50 of 50 with the hook at the head); fails-without 261215-214939-884115 |
| A3 | 261215-214944-18363b (suite at the head) |

## Result

Test race, not a product bug. The test built its oracle from the layout at seal s and then walked
head + 4 cursors; D136's idle seal (seal_after, 1 s default) lands whenever that walk outlasts
1 s, as it does under suite load, and the service correctly answers from the newer layout. Fix
(tests/detent_authority/test_frames_service.cc): seal_after = 1 min for the walk, every compared
answer pinned to the oracle's seal by X-Detent-Seal, byte-for-byte check unchanged (D152), and the
DETENT_FRAMES_SEAL_GAP hook that forces the interleaving without load. Burner runs are
host-invalid on this i9 (thermal: speed limit 72-78% within 25 s); the hook replaces them.

## Rulings I made

1. (Superseded by 3.) The reproduction is load, not a hook: 32 `yes` burners beside 5 parallel workers running the
   test binary 10 times each (50 runs), strict, one job.
2. The fix keeps the byte-for-byte check and adds a check (D152): every compared answer's
   X-Detent-Seal equals the seal of the layout the oracle read. seal_after = 1 min is the largest
   value service.cc accepts; the walk takes well under it (6-13 s whole test under load).
3. The reproduction is the seal-gap hook (lead's path 1): a 3 s stall after the oracle's read,
   3x the default seal_after, so the idle seal lands every time at the base and never at the fix.
   The A2 fails-without reverts seal_after and both pin calls, so the byte-for-byte check is what
   fails, as on main.
