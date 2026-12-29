# crossing-dials review: correctness

Commit: 498a0470a4aa71281a9e8fbb37b5cfac3721f7d0
Verdict: CHANGES
Date: 2026-12-27

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- A1 261227-122824-4459ce (the 5 crossing ctests and boot_crossed pass at head); fails-without
  261227-122828-70b77c (links.h at 4116748): each crossing case fails on its own row's check
  (links_test.cc:800 `failed1 == 0 && failed2 == 0` for rows 6, 7, 10, 13, printing "established
  2 and 1, refused 0 and 1, failed 1 and 0" and the like; crossed_rotation at :835 `answered ==
  moved`); 261227-122831-6d455c (no-offer-guard): boot_crossed's new row fails at :690.
- A2 261227-122834-12e433 (model passes); 261227-122837-cfc204 (clears-offered: FAIL line, 1397 to
  52703 aborting orders per pass).
- A3 261227-122903-24929b, 261227-122905-78662d (TSan 20 of 20); A4 suite 261227-122908-8222df.
  CI 52152608508: freebsd, plan, linux-tsan green; asan-ubsan, gcc, clang, macOS legs still running
  when I read it.

## What I checked myself

Scripts in `.scratch/detent/review-crossing-dials-correctness/` (`build.sh`, `build-fix.sh`,
`run.sh`, `review_probe.cc`, which includes links_test.cc and adds two cases).

- Risk 1, every exit of the wait (links.h:600-615). `stopping_`: stop() wakes every `changed`
  (links.h:471). The own dial's end: offer wakes `changed` on every exit (links.h:265), and
  unroute()/remove() abort the offered connection, which ends the offer. A rotation: reload(rotate)
  wakes every slot (links.h:162), and the re-check sees the rotation differ. Deadline: `until` starts
  when the wait does, after the own offer began with the same 5 s handshake deadline, so the offer
  ends first; D2's refusal fires only if check_boot overruns its contract. No mutual wait: `answer`
  needs `peer < local`, so only the higher node waits, and the lower node, with its own dial out,
  holds no counting link (offer starts only when find() is null, and adopt refuses every hello while
  `offered` is out, the lapsed boot aside), so its D3 wait cannot hold its answer. A new own dial
  that takes `offered` before the waiter resumes only re-arms the wait, which the lower node
  answers at once. Nothing strands; the model's held and stops passes agree (0 stalls).
- Risks 2 and 3: the model keeps one rotation counter per node; links.h keeps one per Links (one
  per loop) and compares an accept's `Since::rotation`, taken on the loop that accepted it, with the
  owning loop's by `==` (links.h:549, :608), while HostTransport calls a link moved by `<`
  (host_transport_links.h:70). Probe 261227-131345-e4523e: node 2 runs two Links on one loop
  (A serves, B owns Bulk), the rotating reload applied at A and not yet at B (the moment between
  HostTransport::reload's posts, host_transport_hosting.h:113-115), row 7 otherwise. B answers
  node 1's dial at once, though the link counts at B, then the offer's guard (links.h:246) aborts
  node 2's dial that node 1 accepted: "established 2 and 1, refused 0 and 1, failed 1 and 0: FAIL",
  the F2 outcome. Control row (rotation at A and B): ok. With `>=` in both places, probe
  261227-131456-1fc378: both rows ok, and links_test's 19 cases pass.
- Risk 4: the four new cases and crossed_rotation's counts row check dial outcomes, established
  and refused at both ends, failed at both ends, and the link left (same_link or none) by value;
  each fails at 4116748 on its own row's check (above).
- Risk 5, cost (light, indicative; 100 runs each, offer spawn to end, loopback), head
  261227-131345-e4523e against links.h of 4116748 261227-131346-6aa43f: a lone dial 0.279 ms
  median against 0.294 (unchanged: `answer` is false without an offered dial); a crossing, the
  winning lower dial 0.464 ms against 0.375 (+0.09 ms), both settled 0.464 against 0.392 ms. Off
  loopback the lower node's dial waits for the higher node's hello to reach it and its refusal to
  return, up to one round trip, and at most the 5 s handshake when the higher node's own dial goes
  to a peer that stopped answering.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| R1 | yes | defect | this branch | An accept moved from a loop that applied a rotating reload to the owning loop that has not yet counts as "moves at once" in the D1 wait and in `wins` (`since.rotation == rotations_`, links.h:549 and :608), while HostTransport counts it as a link that counts (`<`, host_transport_links.h:70). The higher node answers the lower dial at once with its own dial out, and the offer's guard (links.h:246) then aborts the link the lower node accepted: F2's outcome. | probe 261227-131345-e4523e (FAIL row); fix probe 261227-131456-1fc378 | `since.rotation >= rotations_` in both places (moves at once only when lower, as Link::rotation is read); a links_test case with two Links on node 2 and the reload at the accepting one only (review_probe.cc `split_row(true)`), failing at 498a047 | crossing settles with no abort | |
| R2 | no | nit | this branch | host-connection.md rule 3 says a dialer never aborts an accepted connection "unless its own `reserve` fails"; the offer's guard also aborts one (the boot table's "the dial gives up" row), which the rule should name. | links.h:246; docs/mechanisms/host-connection.md:125-132 | name the guard in rule 3 | docs match the guard | |

## Not run

- An end-to-end HostTransport run with several loops that hits the reload skew of R1 by timing;
  the probe sets the state directly. R1's test should do the same, deterministically.
- The model has no per-loop rotation counter; R1's fix makes the code's "counts" the model's
  `sa == rot` for every reachable value, so I did not extend it.
- Cost at exclusive level and off loopback.
