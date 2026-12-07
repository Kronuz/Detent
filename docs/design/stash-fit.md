# Where does stash fit?

Quest `stash-fit` (campaign `detent`, PLAN.md D187(4)). `stash-niche.md` measured stash against
the wheel on uniform fire-and-forget keys (1 s and 24 h, 1,000 and 1,000,000 keys, 1 to 14
producers, fill then drain) and found one region ahead, 24 h x 1,000 keys at P = 1 and 4, which no
use registered. `stash-scheduler-verdict.md` found no user outside the Kronuz repositories. This
note searches the shapes those two left unmeasured, measures the ones with a user and a mechanism
reason stash could win, and gives the owner a verdict and a recommendation.

**Verdict: stash wins no measured shape. Recommendation: archive it with scheduler.** The wheel
is 3.1x to 32x cheaper per key than stash in all 19 rows, and stash's bytes per key are 1.24x to
29x the best alternative's. The one region stash won before (sparse 24 h keys, 1,000 of them) now
loses 4.5x to 5.5x to the wheel. Details are in [Verdict](#verdict-a3) and
[Recommendation](#recommendation-a4).

Libraries read at their current mains: stash:5288b9b (`stash.h` unchanged since stash:b7d8876, the
pin of every earlier row) and wheel:075a40a. The wheel changed since the earlier rows (wheel:bfd72bc):
wheel:36e9c20 walks occupied slots by bitmap word in `expire`, cutting a sparse wake from 2.0 us to
0.18 us at 1,000 keys over 24 h by its own commit message, and the wheel's docs say the row where
stash measured ahead "was not rerun against stash here" (wheel `docs/timer-wheel.md`, Sparse
wakes). So the one region stash won has not been measured against the wheel that exists today.

## The bound

Many producers, one consumer, delivery in key order at 1 ms resolution. The least a key can cost:

- **Producer**: hand the key over, one atomic exchange or compare-and-swap on a line the producer
  mostly owns, about 10 to 30 ns on this host (the wheel's `arm_remote`: 10.4 to 33.4 ns,
  `docs/perf/wheel-vs-stash.md`).
- **Consumer**: place the key in an ordered bucket (O(1) for integer keys at a fixed resolution)
  and deliver it, about one cache miss on the item when the set outgrows the cache (about 100 ns
  here), near nothing when it fits.
- **Memory**: the key and a link, 16 bytes, plus whatever the structure fixes up front.

The wheel sits near that bound on dense keys (10 to 33 ns insert, 107 to 205 ns drain at
1,000,000 keys). Stash's insert is 96 to 7,221 ns in every measured row, 10 to 100 times the bound,
because each add descends four levels of atomic chunk pointers, boxes the value on the heap, and
announces itself to the walker. Its drain was 137 to 1,486 ns. So stash can only win where its
opponents pay something far above the bound that stash does not: wakes over empty time and
cascades on a sparse wide horizon, the consumer serializing all filing when producers overlap it,
or a fixed preallocation spread over few keys. The candidates below are the shapes where one of
those could apply.

## A1: the candidates

Stash's design: many producers insert lock-free by integer key; one consumer walks in key order
up to a key (or peeps without consuming); levels and chunks are allocated on first use, so memory
follows the distinct slots in use; no remove, no re-arm; keys past the outermost span (24 h on
Xapiand's levels) are refused.

| # | Shape | Real or credible user | Why stash could win | Why it may not | Shortlist |
|---|---|---|---|---|---|
| C1 | **Sparse wide horizon**: N keys uniform over 24 h, fill then drain, N = 1,000, 10,000, 100,000 (between the 1,000 and 1,000,000 already measured) | Lease and session TTL expiry, retention drops days out (stash `ARCHITECTURE.md`, "Which timers fit" 2), delayed jobs and scheduled sets (the Sidekiq/Resque "scheduled set" pattern), sparse calendar timelines | The walk skips empty key ranges by its atomic bounds and never cascades; the wheel cascades upper levels and wakes per occupied slot. The only region stash ever measured ahead (24 h x 1,000, P = 1 and 4, r = 2.30 and 1.73) | wheel:36e9c20 removed the 2 us empty walk that made the wheel's wakes expensive there; stash's insert is 50x the wheel's at every P; stash's memory was 7.4x the wheel's at 1,000 keys | **yes** (S1), against wheel:075a40a |
| C2 | **Consumer that waits on `next()` and a wake**, on C1's keys | Every event loop: task's drivers sleep until `wheel->next()` (`task/task/drivers.hh:267`); Xapiand's scheduler peeps stash for its next wakeup (`scheduler.h:241-247`, `:519`) | Stash's peep may find the next key cheaply, as its walk skips empty ranges | Stash has no `next()`; each wake costs a peep plus a walk, so C1's single walk (which stash-niche.md gave stash) is the cheapest stash consumer and C2 can only cost it more. Kronuz/scheduler's own loop peeps at most 30 s ahead and wakes at least that often (`scheduler.h:513`, 100 ms while finishing) | **yes**, as S1's stash arm `bp` (peep then walk), the realistic timer consumer; S1's `b` keeps the single walk for batch consumers |
| C3a | **Mostly near, long tail**: 90% of keys within 1 s, 10% spread to 24 h | TTL caches with mostly short TTLs and a few long ones; request deadlines plus idle-session expiry on one structure | The wheel's tail keys cascade down through upper levels (re-filed once per level crossed); stash files them once at their level | The near 90% is the dense 1 s region, where stash lost 3x to 20x (`stash-niche.md`) | **yes** (S2, 100,000 keys) |
| C3b | **Clustered**: keys at a few fixed delays, 1, 2, 4, ... 64 s, plus up to 10 ms of jitter, so about N / 70 keys per finest slot | Retry and exponential backoff schedules (consensus seeds back off 1 s doubling to 60 s, `consensus/include/consensus/transport/seeds.h:43-45`); rate-limit refills at fixed periods; flush deadlines a fixed delay after a write | Many keys per finest slot amortize stash's ~170 bytes per distinct slot, so its memory falls toward its 8-byte slot plus value box, where it was 1.35x the wheel's at 1 s x 1,000,000 | Keys converging on one slot contend on one leaf's append cursor (stash `ARCHITECTURE.md`, Complexity: "degrade the leaf append toward O(b)") | **yes** (S2, 100,000 keys) |
| C3c | **Bursty**: many keys arrive at once at one deadline | Flush-all at shutdown, a thundering herd of retries | As C3b | Same structure as C3b at the slot level; the producer side is the overlap row's | folded into C3b and S3 |
| C4 | **Producers overlap the consumer**, paced arrival, keys now + 1 ms to 1 s | Deferred logging (Xapiand's `L_DELAYED` reached stash through scheduler; logger now files deferred lines in its own heap or a wheel, `logger/docs/perf/wheel-ab.md`); delayed message queues; retry queues fed by worker threads | Stash files on the producers, so the consumer only walks; the wheel's owner files every key from its inbox, serially. The wheel's owner falls behind above about 110 million arms a second (wheel `docs/timer-wheel.md`, lateness 3.4 to 4.5 ms against stash's 1.02 at P = 4 and 14) | Stash's drain per key was above the wheel's filing plus drain in every dense row (257 against 107 ns at 1 s x 1,000,000); no user approaches 110 million arms a second, and stash's producers (100 to 300 ns an arm) cannot reach it either | **yes** (S3), on consumer and producer busy time and lateness |
| C5 | **More than 14 producers**: many mostly idle threads | Thread-per-connection or large worker pools arming deadlines (stash's own `bench_bursty`, "many mostly-idle producers") | Lock-free insert without a lock to queue behind | The wheel's insert is lock-free too (one CAS on one of 64 stripes); stash's insert grew with P in every row (96 to 286 ns at 1 s x 1,000,000; 598 to 6,753 at 24 h x 1,000) and more than 64 inserts in flight pin its walker | **yes**, as S3's P = 64 (paced, so threads mostly sleep and the host's 16 hardware threads are not oversubscribed) |
| C6 | **Reorder by timestamp**: events from many threads drained in timestamp order below a watermark | Log shippers merging per-thread buffers; stream processors' watermarks; logger merges its per-thread queues by call time | The drain is exactly a walk to a key, with no wake per key | Keys sit just behind the watermark, the dense near region stash lost 3x to 20x; when each producer's stream is already ordered, a k-way merge of per-producer FIFOs needs no shared structure at all | no: the dense near region is measured (`stash-niche.md`, 1 s rows: r = 0.05 to 0.34) and the merge beats any shared structure by construction |
| C7 | **Non-intrusive values**: a producer hands a pointer and forgets it | Delayed message queues, retry queues of requests | Stash boxes the value itself; the wheel needs a 32-byte entry per key, which a non-intrusive caller must allocate | One allocation (tens of ns) does not close a 3x to 20x cost gap; a heap of (key, pointer) pairs holds 16 bytes a key, below stash's 27 or more | no: arithmetic on measured numbers; S1 to S3 report memory both with and without the caller's entry |
| C8 | **A handful of keys** (N below about 100) | Per-object timers, a process with few deadlines | The wheel fixes 65,552 bytes at construction, stash 9,248 | Stash's own README sends this shape to a binary heap ("A handful of timers ... a binary heap owned by that thread"); a heap of 100 pairs is under 2 KB | no: stash's own docs rule it out |
| C9 | **Keys past 24 h** | Retention drops weeks out | none: stash refuses them (`past_horizon`) unless a level is added | The wheel reaches `UINT64_MAX` ns | no |

The shortlist is S1 (C1 and C2), S2 (C3a and C3b) and S3 (C4 and C5). Linux is not in scope
(no Linux host in this campaign's queue); every row runs on the Intel host the earlier rows used,
so the numbers compare.

## Arms

- **b**: stash as it is, Xapiand's four levels with the top level one slot wider (4,801 x 18 s,
  as `stash-niche.md`), values that point at the caller's item. Nothing cancels, so unlike
  `stash-niche.md`'s `cand_nb` the item carries no armed flag and the walk checks none: the
  cheapest stash a fire-and-forget user would write. The consumer drains with one walk to the
  horizon's end (fill-then-drain rows) or walks to now on each tick (S3). **b2** is b again, the
  A/A twin.
- **bp**: b with an event-loop consumer: peep from the first valid key with no upper bound to find
  the next value, walk to the end of its tick, repeat until the peep finds nothing.
- **w**: `wheel::timer_wheel` at wheel:075a40a, intrusive 32-byte entries, `arm_remote` from the
  producers, the consumer loop `expire(t)`, `t = next()` until `never` (as `stash-niche.md`).
- **h**: a 64-stripe intrusive inbox (a producer's stripe is its thread's, one CAS, as the wheel's)
  feeding a 4-ary min-heap of (key, item) pairs the consumer owns; the consumer moves the inbox into
  the heap and pops what is due, waking at the heap's top.
- **m**: `std::priority_queue` of (key, item) behind one `std::mutex`, stash's own README baseline.

The alternatives have one consumer each: w steps by `next()`, the way the wheel is driven
(`stash-niche.md`'s (w), task's drivers), and h and m pop in key order either way, so a batch
consumer of them is the same loop. A batch consumer of the wheel is not built: it can only lower
w's cost. Each arm's per-key caller storage is its entry: b and m an
8-byte item (the deadline), h a 16-byte node (link and deadline), w the 32-byte `timer_entry`.

A radix or bucket queue is not built: it can only make the alternatives cheaper, so it matters only
if stash beats w and h, and then it is added before any verdict.

## Workload

- **S1**: 24 h, keys uniform in [1 ms, 24 h), N = 1,000, 10,000 and 100,000, P = 1, 4 and 14.
- **S2**: N = 100,000, P = 1, 4 and 14, two distributions: `tail` (90% uniform in [1 ms, 1 s),
  10% in [1 s, 24 h)) and `cluster` (a delay of 2^k s, k uniform in 0 to 6, plus uniform [0, 10 ms)).
- **S1 and S2 are fill then drain on a manual clock**, as `stash-niche.md`: P producers on a start
  barrier each insert N / P keys; then one consumer drains every key. Insert ns is the median
  producer's wall time per key; drain ns is the consumer's wall time per key delivered; cost per
  key is their sum.
- **S3, overlap**: steady clock; P = 1, 4, 14 and 64 producers together insert 500,000 keys a second
  for 1 s, each key now plus uniform [1 ms, 1 s), in batches of 64 with a sleep between batches;
  the consumer runs concurrently, waking every 1 ms to drain what is due (every arm the same
  ticker, as a scheduler thread runs). Producer ns is the producers' busy time (inside the insert
  calls) per key, consumer ns the consumer's busy time (inside its drain calls, empty ticks
  included) per key; cost per key is their sum. Lateness is the worst delivery after its deadline,
  in real time.
- **Valid** only if every key is delivered exactly once, none before its deadline on the clock the
  consumer holds, and delivered ticks never decrease (S1, S2; S3 checks once and never early).
- **Memory**, counting build (`probe.hh`), S1 and S2 at P = 1 and 14: the structure's peak heap per
  key over fill and the first drain step (h's heap fills there), plus the per-key bytes the design
  needs in the caller's storage (the entry: b and m 8, h 16, w 32). Both are reported: entry plus
  heap, and heap alone.

## Decision rule (fixed before the first measured run)

1. Each round runs every arm once, each run its own process, the arm order rotated per round. A
   ratio is X / b on cost per key, the median over rounds with the distribution-free 95% interval
   of the wheel's `bench/wheel_bench_summary.py` (D77); the A/A band is b2 / b's interval's farther
   end from 1. For bp, the ratio is X / bp.
2. Stash (b or bp) **wins a row** when, against every alternative X in {w, h, m}, the X / stash
   interval lies wholly above
   1 + band and the median is at least 1.10; it **loses a row** when against any X the interval lies
   wholly below 1 - band; otherwise the row is a wash. Every run must be valid.
3. A **use** is a shape (S1 at one N, an S2 distribution, S3) with all its producer counts. Stash
   **keeps a use** when it wins every row of it and its bytes per key (entry plus peak heap) are
   within 1.5x of the smallest alternative's, by either accounting. A use won on cost but not memory
   is reported with the trade (who would pay what), as A3 asks; it is not a kept use.
4. b's wins count only for a batch consumer (drain to a watermark), bp's for a timer consumer; the
   verdict names which.
5. If stash keeps no use, the recommendation is between leaving it available and archiving; if it
   keeps one, its README narrows to exactly that use.

## Results

Intel i9-9980HK (8 cores, 16 hardware threads), macOS, Apple clang 17, `-O2 -DNDEBUG`, stash:5288b9b
and wheel:075a40a. Every run below was valid: every key delivered once, none early, in order.

### Memory per key

Job 261207-083904-9054a3 (`stash_fit.sh --mem`, the counting build, two repetitions, identical).
Bytes per key: the caller's entry plus the structure's peak heap, at P = 1; P = 14 is within 1%
of it in every row.

| Shape | b (stash) | w (wheel) | h (inbox + 4-ary heap) | m (mutex + heap) | b / best, entry + heap | b / best, heap only |
|---|---|---|---|---|---|---|
| S1 uniform 24 h, 1,000 keys | 8 + 708 = 716 | 32 + 66 = 98 | 16 + 21 = 37 | 8 + 17 = 25 | 29.2x | 42.9x |
| S1 uniform 24 h, 10,000 | 8 + 587 = 595 | 32 + 6.6 = 39 | 16 + 27 = 43 | 8 + 26 = 34 | 17.4x | 89.5x |
| S1 uniform 24 h, 100,000 | 8 + 469 = 477 | 32 + 0.7 = 33 | 16 + 21 = 37 | 8 + 21 = 29 | 16.5x | 711x |
| S2 tail, 100,000 | 8 + 84 = 92 | 33 | 37 | 29 | 3.16x | 127x |
| S2 cluster, 100,000 | 8 + 28 = 36 | 33 | 37 | 29 | 1.24x | 42.5x |

Stash's heap follows the distinct slots in use, not the keys: about 470 to 710 bytes for every key
on its own slot (S1), falling to 28 bytes when about 1,400 keys share each finest slot (cluster).
So the rule's memory bar (within 1.5x of the best, by either accounting) rules out S1 at every N
and S2 tail before any timing: those shapes cannot be kept uses whatever their cost. Only S2
cluster passes it, and only with the caller's entry counted (1.24x against m).

### Cost per key

Ratios are X / b (X / bp in the bp lines) on cost per key: the median over rounds with its 95%
interval. Below 1 means X is cheaper than stash. Every run of every row was valid, and the CPU
speed limit read 100 in every round.

**S1, sparse 24 h**, job 261207-093438-9fa497 (40 rounds, 2,160 runs). Cost in ns per key:

| N | P | b | bp | w | h | m | w / b | h / b | m / b | best / bp | band | b, bp |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1,000 | 1 | 2,050 | 2,695 | 452 | 113 | 152 | 0.223 [0.220-0.226] | 0.055 [0.053-0.056] | 0.074 [0.072-0.075] | h 0.041 | 2.2% | loss, loss |
| 1,000 | 4 | 2,610 | 3,334 | 470 | 128 | 683 | 0.181 [0.179-0.186] | 0.049 [0.046-0.051] | 0.264 [0.237-0.282] | h 0.038 | 4.1% | loss, loss |
| 1,000 | 14 | 9,306 | 9,837 | 650 | 303 | 5,176 | 0.070 [0.066-0.076] | 0.032 [0.030-0.035] | 0.565 [0.513-0.627] | h 0.030 | 7.4% | loss, loss |
| 10,000 | 1 | 1,926 | 2,485 | 305 | 116 | 155 | 0.157 [0.148-0.164] | 0.059 [0.058-0.060] | 0.080 [0.076-0.084] | h 0.046 | 6.9% | loss, loss |
| 10,000 | 4 | 2,221 | 2,771 | 306 | 117 | 561 | 0.134 [0.126-0.140] | 0.052 [0.051-0.055] | 0.253 [0.239-0.290] | h 0.042 | 3.3% | loss, loss |
| 10,000 | 14 | 5,134 | 5,698 | 328 | 138 | 2,752 | 0.063 [0.059-0.065] | 0.027 [0.026-0.027] | 0.541 [0.522-0.563] | h 0.024 | 1.7% | loss, loss |
| 100,000 | 1 | 2,183 | 2,389 | 139 | 152 | 185 | 0.063 [0.061-0.065] | 0.068 [0.061-0.070] | 0.082 [0.075-0.085] | w 0.058 | 4.4% | loss, loss |
| 100,000 | 4 | 2,407 | 2,593 | 137 | 150 | 579 | 0.057 [0.054-0.059] | 0.060 [0.057-0.063] | 0.243 [0.227-0.255] | w 0.052 | 4.6% | loss, loss |
| 100,000 | 14 | 4,644 | 4,798 | 145 | 154 | 2,479 | 0.031 [0.028-0.033] | 0.032 [0.030-0.034] | 0.531 [0.513-0.550] | w 0.030 | 3.7% | loss, loss |

The one region stash won in `stash-niche.md` (24 h x 1,000 keys, w / b = 2.30 at P = 1 and 1.73
at P = 4, against wheel:bfd72bc) is now 0.223 and 0.181: the wheel's drain there fell to 437 ns
a key with wheel:36e9c20's bitmap-word walk, while stash's drain alone is 1,276 to 1,340 ns. Stash's
insert, 641 to 7,960 ns, is 39x to 182x the wheel's.

**S2, near with a tail and clustered**, job 261207-093438-980b94 (40 rounds, 1,440 runs), 100,000 keys:

| Shape | P | b | bp | w | h | m | w / b | h / b | m / b | best / bp | band | b, bp |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tail | 1 | 445 | 489 | 68 | 144 | 176 | 0.157 [0.145-0.187] | 0.323 [0.298-0.360] | 0.424 [0.392-0.449] | w 0.138 | 11.9% | loss, loss |
| tail | 4 | 553 | 601 | 65 | 138 | 648 | 0.121 [0.114-0.137] | 0.269 [0.238-0.286] | 1.223 [1.168-1.316] | w 0.110 | 6.7% | loss, loss |
| tail | 14 | 774 | 838 | 73 | 153 | 2,501 | 0.096 [0.089-0.102] | 0.192 [0.184-0.210] | 3.214 [3.155-3.339] | w 0.086 | 12.7% | loss, loss |
| cluster | 1 | 209 | 206 | 64 | 151 | 179 | 0.310 [0.300-0.317] | 0.681 [0.651-0.778] | 0.873 [0.816-0.929] | w 0.317 | 6.6% | loss, loss |
| cluster | 4 | 291 | 301 | 69 | 149 | 670 | 0.230 [0.218-0.256] | 0.516 [0.493-0.558] | 2.247 [2.168-2.383] | w 0.228 | 4.3% | loss, loss |
| cluster | 14 | 427 | 432 | 69 | 158 | 2,487 | 0.163 [0.159-0.178] | 0.357 [0.333-0.416] | 5.762 [5.494-5.949] | w 0.160 | 2.5% | loss, loss |

Clustering is stash's best shape: its insert falls to 87 to 305 ns and its drain to 119 ns, because
about 1,400 keys share each finest slot. The wheel gains more from the same clustering: 75 wakes
for 100,000 keys and a 55 ns drain.

**S3, producers overlapping the consumer**, jobs 261207-093438-c43215 (P = 1, 4) and
261207-093438-bf6dae (P = 14, 64), 10 rounds each, 500,000 keys over 1 s, 1 ms ticks, steady clock.
Busy ns per key (producer + consumer) and the worst lateness, both medians over rounds:

| P | b | w | h | m | w / b | h / b | m / b | band | b late, ms | w late | h late | b |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 220 + 289 = 511 | 16 + 142 = 157 | 16 + 303 = 320 | 72 + 226 = 303 | 0.313 [0.294-0.335] | 0.622 [0.558-0.798] | 0.586 [0.527-0.726] | 18.4% | 1.5 [1.4-11.6] | 1.4 | 2.6 | loss |
| 4 | 249 + 295 = 547 | 18 + 148 = 166 | 18 + 310 = 327 | 106 + 243 = 346 | 0.318 [0.260-0.337] | 0.613 [0.553-0.637] | 0.624 [0.556-0.704] | 9.2% | 1.6 [1.5-12.6] | 1.4 | 2.6 | loss |
| 14 | 292 + 298 = 591 | 22 + 166 = 189 | 22 + 350 = 370 | 311 + 246 = 565 | 0.302 [0.278-0.399] | 0.633 [0.547-0.680] | 0.998 [0.884-1.067] | 22.1% | 1.5 [1.4-2.5] | 1.5 | 2.7 | loss |
| 64 | 383 + 313 = 686 | 26 + 165 = 191 | 30 + 363 = 395 | 1,307 + 280 = 1,587 | 0.286 [0.209-0.372] | 0.532 [0.489-0.643] | 2.291 [2.034-2.681] | 20.7% | 1.6 [1.4-12.8] | 1.4 | 2.5 | loss |

C4's premise does not hold: filing on the producers does not make stash's consumer cheaper. Its
consumer spends 289 to 313 ns a key walking, about twice the wheel owner's 142 to 166 ns, and the
wheel owner also files every key from its inbox. On top of that, stash's producers spend 13x to 15x
the wheel's. Lateness is a tie with the wheel at the median, but stash's interval reaches 11.6 to
12.8 ms at P = 1, 4 and 64 against the wheel's 1.9 ms at most.

## Verdict (A3)

**Stash wins no row.** All 19 rows (9 S1, 6 S2, 4 S3) are losses for b, and the 15
fill-then-drain rows are losses for bp too, under the rule fixed in advance. In each, the wheel's
interval lies wholly below 1 - band, with medians of 0.03 to 0.32. So stash keeps no use, as a batch
consumer (b) or as a timer consumer (bp):

| Use | Cost, best alternative / stash | Memory, stash / best | Verdict |
|---|---|---|---|
| S1 sparse 24 h, 1,000 keys | h 0.032 to 0.055 (18x to 31x cheaper) | 29.2x | loss on both |
| S1 sparse 24 h, 10,000 keys | h 0.027 to 0.059 (17x to 37x) | 17.4x | loss on both |
| S1 sparse 24 h, 100,000 keys | w 0.031 to 0.063 (16x to 32x) | 16.5x | loss on both |
| S2 mostly near, long tail | w 0.096 to 0.157 (6.4x to 10.4x) | 3.16x | loss on both |
| S2 clustered (backoff schedules) | w 0.163 to 0.310 (3.2x to 6.1x) | 1.24x (passes) | loss on cost |
| S3 overlap, P = 1 to 64 | w 0.286 to 0.318 (3.1x to 3.5x) | not measured live | loss on cost |

These are the honest magnitudes. Stash's narrowest gap is 3.1x to 3.2x behind the wheel, on the
overlap row and on the clustered shape at P = 1. The widest is 37x behind the inbox plus heap, on sparse
keys at 14 producers.

**The only trade stash buys.** It beats the mutex plus `std::priority_queue` (m) when producers
contend: on S2 at P = 4 and 14 (m / b 1.22 to 5.76) and on S3 at P = 64 (2.29). That is the
lock-free insert, and it buys nothing for anyone. The same lock freedom at one CAS, h's 64-stripe
inbox with a consumer-owned heap, is 1.5x to 37x cheaper than stash in every row. Its bytes per key are
within 3% of stash's on stash's best shape (cluster) and far below them on every other shape. The wheel is cheaper still. Anyone who needs many producers and one ordered
consumer is better served by either.

**What the candidates predicted and what happened.** C1's mechanism (skipping empty time) no
longer separates the two, because wheel:36e9c20 made the wheel's empty walk cheap. C2's peep consumer
(bp) costs -1% to +31% against b, never measurably less. C3b's clustering lowers stash's memory to within the
bar but lowers the wheel's cost more. C4's offload to producers makes stash's consumer twice the
wheel's, not cheaper. C5's 64 producers widen stash's insert cost (383 ns) while the wheel's stays
at 26. No row came close enough to the alternatives to need a radix or bucket queue as a further
baseline.

## Recommendation (A4)

**Archive stash, together with scheduler, which depends on it.** It is not a fit anywhere this study
could find, leaving it available costs a little and buys nothing archiving does not keep, and
archiving breaks nothing that is still used. The owner holds this call (D187(4)).

The options, with what each costs and breaks:

1. **Keep, with the README narrowed to a won use.** No use was won, so there is nothing to narrow
   to, and the README's current claims are contradicted by these rows: "Reach for it when you
   build a scheduler, debouncer, or timer queue" (the wheel is 3.1x to 32x cheaper per key) and
   "Memory follows what is live" (470 to 710 bytes per key on sparse keys, 16x to 29x the best
   alternative). Keeping it as a maintained library also means a split quest for the 1,095-line
   `stash.h` under the 1,000-line rule, and a CI slot in the central nightly. That was about 18
   runner minutes a run (548 minutes over 30 runs, `stash-scheduler-verdict.md`), with 9 runs
   since 2026-11-07. It also means a third timer mechanism beside wheel and `task::debounce`
   against one shape per mechanism (D70, D72).
2. **Leave available, unarchived, with a "superseded by wheel for timers" note.** One README
   commit. It breaks nothing and keeps accepting issues and pull requests, but there have been
   none from outside: 0 stars, 0 forks, 0 open issues on stash, and scheduler's #1 is the owner's.
   It keeps the nightly CI cost unless it is taken off the dispatch list, and it stays under the
   1,000-line rule and the one-shape rule unless they are waived for it explicitly.
3. **Archive.** `gh repo archive Kronuz/stash` and `Kronuz/scheduler`, after a README note naming
   wheel and `task::debounce` as their replacements. Every URL, clone and FetchContent pin keeps
   resolving: scheduler's pin of stash b7d8876, Detent's evidence harness
   (`docs/design/async-drivers-bench/CMakeLists.txt:22`, stash b7d8876), and the blog posts' links,
   two of them pinned at stash:a42e173. The central nightly skips archived repositories by itself.
   Archiving breaks only new commits, issues and pull requests to the two repositories.

`stash-scheduler-verdict.md`'s preconditions for archiving now hold, as checked on 2026-12-07:
- Xapiand dropped scheduler and stash at Xapiand:9068ca7ee, and its main (Xapiand:f715c04ab)
  names neither.
- http-log pins logger 455cad0, which is after logger:b121f2e dropped scheduler.
- No Kronuz main checkout fetches stash or scheduler, except scheduler itself and Detent's
  evidence harness.

Its remaining steps are the README notes, closing scheduler #1 as superseded, the cpp-libraries
listing, and the line in Who Owns the Wheel that says "neither repository is archived". If the
owner prefers option 2, take stash and scheduler off the nightly dispatch too, so that leaving them
available costs nothing.
