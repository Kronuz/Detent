# completion-darwin-aio-wake--spin: journal

State: blocked on owner: D184(2), spin or no spin (exclusive confirm 261207-031217-c158c5: no spin 15.3/24.3 us p50/p99, loop-50 16.8/59.2, worker 28.5/54.5; lead recommends no spin, dropping this task)
Quest: .campaign/detent/quests/completion-darwin-aio-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Rows 1 and 2 pooled; FINDINGS s10 note committed (completion:c5c78ae). Exclusive confirm of
loop-50 queued: 261207-031217-c158c5 (inline-loop, worker, worker-aa, loop-50; 24x500 at gap
500, then gap 0; at completion:7a2897d).

## Next

1. When c158c5 ends: pool it (pool.py on its log), add its row to Result, and say whether
   loop-50's gap-500 p50 win clears the A/A band; correct the FINDINGS note if it does not hold.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A2 (task spin, measurement) | strict rows 261206-224332-470f32, 261206-224338-4276cb (exit 0); exclusive 261207-031217-c158c5 pending |

## Result

Spin arms (task branch only; the lead and owner decide the merge): `CompletionSpin{loop, worker}`
on BsdCompletionQueue, off by default (completion:7a2897d); probe arms and CPU accounting in
bench/write_latency_probe.cc; note in completion docs/PLATFORM_FINDINGS.md section 10
(completion:c5c78ae). Strict, macOS 15.8 x86_64, 24 trials x 500 writes, 4 KiB, each trial
interleaving every arm. Gap = paired median of trial p50/p99 over inline-loop, us; vs none =
paired p50 vs no spin (q25..q75); catch = primitives the spin reaped; CPU us per write and per
idle second (getrusage, all threads). Pool: ~/.scratch/detent/completion-darwin-aio-wake--spin/pool.py.

Row 1, 500 us gap (261206-224332-470f32):

| arm | p50 gap | p99 gap | p50 vs none | catch | CPU/write | idle/s |
|---|---|---|---|---|---|---|
| no spin | +23.2 | +61.5 | - | - | 115.5 | 174 |
| A/A twin | +23.2 | +68.4 | -1.7 (-7.7..+3.6) | - | 113.9 | 176 |
| loop-20 | +21.0 | +64.5 | -1.4 (-8.6..+7.5) | 36% | 121.7 | 216 |
| loop-50 | +19.7 | +57.2 | -6.4 (-9.1..-1.2) | 61% | 120.2 | 203 |
| loop-100 | +17.7 | +56.1 | -6.2 (-16.0..+4.2) | 81% | 124.2 | 191 |
| worker-50 | +25.6 | +106.4 | +0.2 (-18.6..+17.3) | 0% | 165.4 | 178 |
| both-50 | +23.9 | +91.0 | -6.7 (-17.7..+8.8) | 63%/0% | 176.2 | 191 |

Row 2, back to back (261206-224338-4276cb):

| arm | p50 gap | p99 gap | p50 vs none | catch | CPU/write | idle/s |
|---|---|---|---|---|---|---|
| no spin | +14.7 | +34.7 | - | - | 44.9 | 208 |
| A/A twin | +15.3 | +27.1 | +0.3 (-1.7..+4.0) | - | 43.6 | 196 |
| loop-50 | +3.4 | +32.1 | -13.0 (-14.9..-8.1) | 85% | 28.2 | 229 |
| worker-50 | +6.7 | +47.0 | -9.1 (-10.9..-4.8) | 97% | 36.0 | 205 |
| both-50 | +1.7 | +11.4 | -13.3 (-15.3..-8.4) | 77%/100% | 25.9 | 191 |

inline-loop: CPU 64.5 / 14.7 us per write, idle 228 / 183 us/s. Paired CPU vs no spin: row 1
loop-50 +8.0 (A/A -4.5, q25..q75 -19..+15: noise), worker-50 +39.2, both-50 +62.2; row 2
loop-50 -15.6, worker-50 -10.0, both-50 -18.3 (A/A +0.9).

Findings:
1. Idle cost is zero for every arm: spins are bounded and start only after a submit or a
   primitive; idle CPU sits in one 174-229 us/s band, inline's included.
2. At a 500 us gap no spin closes D184(2)'s gap: the best (loop-50/100) leaves +18-20 us over
   inline, a -6 us win at the A/A band's edge. The worker's semaphore wake (~9 us) cannot be
   spun away without spinning through the idle gap; a worker spin there is pure cost (+39 us
   CPU/write, p99 +33). Wake stage with loop-50: 13.3 -> 7.5 us (the reap's kevent remains).
3. Back to back (a multi-primitive operation's case) the spins catch 77-100%: loop-50 cuts the
   gap 15 -> 3 us and saves 16 us CPU per write; both-50 brings p50 within 2 us of inline (inside
   the A/A band) and p99 from +35 to +11.
4. Against Xapiand's 0.93 ms write: the gap is 2.5%; loop-50 recovers ~6 us (0.7%) per isolated
   write and ~13 us per chained primitive.
5. Uncounted cost: a loop spin holds the loop's other work (sockets, timers) up to its budget
   per primitive, and spends its whole budget on any long primitive (a sync, ms-scale).

Recommendation (D184(2)): the isolated-write gap is not within spread and no spin brings it
there, so spin is not the fix for it; accept that gap. If the owner wants the chained-primitive
win, take loop-50 alone (never loses p50 or CPU in either row, no idle cost); not the worker
spin (pure cost on isolated writes). Exclusive confirm of loop-50: 261207-031217-c158c5, pending.

## Rulings I made

1. Spin arms run the worker-only (stamped) file, so stages are comparable; the quest showed
   driver vs worker within 1.6 us (noise).
2. Budgets 20/50/100 for the loop (submit to ready is ~45 us, so 20 catches a third) and 50
   for the worker; worker spin also measured back to back (gap 0), the only case it can catch.
3. The loop spins once per primitive, not after each spurious wake.
4. Context switches (ru_nvcsw) read 0 on macOS: the probe prints them, the tables omit them.
5. The FINDINGS note went in on the lead's request (msg via coordinator), with the
   recommendation left to the journal and the owner.
