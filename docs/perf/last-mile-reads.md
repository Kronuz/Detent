# Last-mile reads: the baseline (R2, D193)

Release item R2: a last-mile read, warm and cold, under 1 ms at p50 and p99 on the release workload.
The workload, the paths and the states (W, C1 to C4) are defined in
[`docs/design/last-mile-reads.md`](../design/last-mile-reads.md). Probes: `last-mile-reads.sh` (build,
stores, cells), `last-mile-reads.py` (the A/A driver), `last-mile-reads-probe.cc` (the C core, the
publisher, process spawns and the profile hook), `last-mile-reads-python.py` and
`last-mile-reads-rust.rs` (the bindings).

## Verdict

At the quest head (code Detent:b2d990d6: steps 1, 3, 6 and 7 in, 2a reverted, residency and the layout
rule built), measured against `main` (Detent:299d16cf) in one exclusive job per row group at
Detent:2712cdd6 ("Release table" below): 29 of the 31 in-process cases meet 1 ms at p50 and p99; 2 miss
it, both C3 without the agent's residency:

1. C3 S4, the first read after eviction: 1.87 ms p50, 3.46 ms p99 (`main` 1.88 / 3.45 ms).
2. C3 S1000: 2.14 ms p50, 4.05 ms p99 (`main` 2.38 / 4.47 ms; 72 samples a side, p99 is the maximum).

C2 S4's unchanged knob, over at `main` (413 us p50, 1.06 ms p99), meets it at head: 346 us p50, 921 us
p99, five of six rounds' p50 34 to 188 us under `main`'s, beyond both A/As (at most 6.3 us). Its tail is
thin: 79 us of margin at pooled p99, 2 of the head's 12 runs with a p99 over 1 ms (16.8 and 18.1 ms).
Step 3's own share (C2 S4, head against its parent Detent:e372732b) is in "Step 3" below.

Residency (D201 a), measured at Detent:bdac811b against Detent:a9f59af6 (C3p, no residency; the
round since changed no code macOS builds): C3 resident S4 0.61 ms p50, 0.97 ms p99 (p99.9 1.28 ms),
from 2.12 / 3.88 ms; S1000 0.45 / 0.89 ms (p99.9 1.17 ms), from 2.19 / 3.79 ms; every round 1.46 to
1.88 ms faster at p50 (91b18f, 1d0ef8). S4 is not settled: its 32 us margin at p99 is inside its 284 us
head A/A, and 3 of its 12 runs have a p99 over 1 ms. S1000's 109 us margin is beyond its head A/A
(11 us) and inside `main`'s (234 us); 1 of its 12 runs is over 1 ms.

C2 S1000, over at `main` (1.11 ms p50, 1.69 to 1.74 ms p99), meets it at head (0.43 ms p50, 0.75 to
0.90 ms p99). `detent get`'s spawn to exit (5.26 ms resident, 7.38 ms evicted) is reported
beside the bar, not held to it (D200); its in-process read is the C1 and C3 cells. What each miss needs
is in "The misses" below.

The baseline jobs (below "The runs") found, at `main` earlier the same day, 27 of 34 cases under the bar
and 7 over it, in three groups:

1. C3, the first read after eviction, in the core: 2.27 ms p50 (S4) and 2.82 ms (S1000).
2. C2, the first read after a republish, in the core: S1000 at 1.06 to 1.07 ms p50, 1.56 to 1.82 ms p99;
   S4's unchanged knob at 1.06 ms p99 (477 us p50).
3. `detent get`, spawn to exit: 5.19 ms p50 resident, 7.06 ms evicted.

Everything else meets it: every W cell (every path) is under 1.2 us at p99, every C1 cell under 0.8 ms
at p99, C4 under 37 us at p99.

The shell path cannot meet a 1 ms spawn-to-exit bar on this host: spawning `/usr/bin/true` alone takes
1.93 ms p50.

## Release table (A3)

Head Detent:2712cdd6 (code Detent:b2d990d6: steps 1, 3, 6 and 7, residency and the layout rule;
residency is the agent's and off in these cells) against `main` Detent:299d16cf, seven exclusive jobs, each six rounds
of base, head, head', base' (the driver's `compare`, "Steps measured" below), each arm on its own
build's probes, binding and stores; every job exit 0, logs read whole (no `FAIL`). Each side pools its
two arms; A/A is the second arm minus the first, p50 / p99. Jobs, prefixed 261214-0714: 11-28ffcd (S4 W,
C1, C4), 12-cbd6bc (S4 C3, C2), 12-569a20 (S1000 W), 13-6afe3a (S1000 C1), 13-437c59 (S1000 C3),
14-1f0dab (S1000 C2), 14-d3151d (Python, Rust, `detent get`).

| Path | State | Shape | Publisher | Case | n | Head p50 / p99 | Main p50 / p99 | A/A head | A/A main | Head - main | Bar, head | Bar, main | Job |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C, C++ | W | S4 | stopped | hot | 1,200,000 | 562 ns / 722 ns | 555 ns / 712 ns | -6 ns / -50 ns | -15 ns / -131 ns | +7 ns / +10 ns | met | met | 28ffcd |
| C, C++ | W | S4 | stopped | scattered | 1,200,000 | 651 ns / 1.0 us | 628 ns / 1.0 us | -6 ns / -110 ns | -28 ns / +24 ns | +23 ns / +43 ns | met | met | 28ffcd |
| C, C++ | W | S4 | stopped | hashed | 1,200,000 | 917 ns / 1.3 us | 902 ns / 1.4 us | -6 ns / -90 ns | +5 ns / +115 ns | +15 ns / -116 ns | met | met | 28ffcd |
| C, C++ | W | S4 | publishing | hot | 1,200,000 | 560 ns / 678 ns | 556 ns / 833 ns | +3 ns / +84 ns | -1 ns / -266 ns | +4 ns / -155 ns | met | met | 28ffcd |
| C, C++ | W | S4 | publishing | scattered | 1,200,000 | 650 ns / 1.2 us | 627 ns / 1.1 us | -31 ns / +153 ns | +10 ns / +29 ns | +23 ns / +140 ns | met | met | 28ffcd |
| C, C++ | W | S4 | publishing | hashed | 1,200,000 | 904 ns / 1.4 us | 902 ns / 1.5 us | -9 ns / -131 ns | +9 ns / -131 ns | +2 ns / -96 ns | met | met | 28ffcd |
| C, C++ | C1 | S4 | stopped | read | 2,400 | 484 us / 690 us | 509 us / 692 us | -3.8 us / +32 us | -2.8 us / -110 us | -24 us / -2.5 us | met | met | 28ffcd |
| C, C++ | C1 | S4 | publishing | read | 2,400 | 529 us / 759 us | 564 us / 852 us | -1.9 us / +112 us | -8.3 us / +190 us | -35 us / -92 us | met | met | 28ffcd |
| C, C++ | C4 | S4 | - | first_touch | 4,800 | 22 us / 40 us | 22 us / 36 us | -623 ns / -14 us | -602 ns / -4.2 us | -38 ns / +3.4 us | met | met | 28ffcd |
| C, C++ | C3 | S4 | - | read | 1,200 | 1.87 ms / 3.46 ms | 1.88 ms / 3.45 ms | +17 us / +86 us | +26 us / -121 us | -4.2 us / +1.0 us | **over** | **over** | cbd6bc |
| C, C++ | C2 | S4 | - | changed | 600 | 299 us / 818 us | 321 us / 854 us | +2.6 us / +37 us | -8.2 us / -13 us | -22 us / -36 us | met | met | cbd6bc |
| C, C++ | C2 | S4 | - | unchanged | 600 | 346 us / 921 us | 413 us / 1.06 ms | +2.5 us / +14 us | -6.3 us / -7.6 us | -67 us / -143 us | met | **over** | cbd6bc |
| C, C++ | C2 | S4 | - | second | 1,200 | 3.5 us / 8.9 us | 3.5 us / 8.1 us | +30 ns / +181 ns | -178 ns / -1.0 us | -77 ns / +798 ns | met | met | cbd6bc |
| C, C++ | W | S1000 | stopped | hot | 1,200,000 | 335 ns / 396 ns | 330 ns / 367 ns | +6 ns / +18 ns | +3 ns / +10 ns | +5 ns / +29 ns | met | met | 569a20 |
| C, C++ | W | S1000 | stopped | scattered | 1,200,000 | 484 ns / 922 ns | 469 ns / 858 ns | +10 ns / -125 ns | -1 ns / +55 ns | +15 ns / +64 ns | met | met | 569a20 |
| C, C++ | W | S1000 | stopped | hashed | 1,200,000 | 677 ns / 833 ns | 653 ns / 857 ns | +15 ns / +4 ns | +6 ns / +21 ns | +24 ns / -24 ns | met | met | 569a20 |
| C, C++ | W | S1000 | publishing | hot | 1,200,000 | 342 ns / 426 ns | 339 ns / 363 ns | +1 ns / -51 ns | +2 ns / -1 ns | +3 ns / +63 ns | met | met | 569a20 |
| C, C++ | W | S1000 | publishing | scattered | 1,200,000 | 478 ns / 792 ns | 470 ns / 709 ns | -13 ns / -68 ns | -5 ns / -44 ns | +8 ns / +83 ns | met | met | 569a20 |
| C, C++ | W | S1000 | publishing | hashed | 1,200,000 | 668 ns / 891 ns | 645 ns / 1.1 us | -17 ns / -137 ns | -4 ns / -213 ns | +23 ns / -180 ns | met | met | 569a20 |
| C, C++ | C1 | S1000 | stopped | read | 2,400 | 378 us / 671 us | 397 us / 674 us | +431 ns / -35 us | +23 us / +17 us | -18 us / -3.4 us | met | met | 6afe3a |
| C, C++ | C1 | S1000 | publishing | read | 2,400 | 380 us / 686 us | 406 us / 734 us | -9.6 us / -43 us | +10.0 us / -29 us | -26 us / -48 us | met | met | 6afe3a |
| C, C++ | C3 | S1000 | - | read | 72 | 2.14 ms / 4.05 ms | 2.38 ms / 4.47 ms | +7.4 us / +244 us | -62 us / -461 us | -236 us / -419 us | **over** | **over** | 437c59 |
| C, C++ | C2 | S1000 | - | changed | 600 | 432 us / 748 us | 1.11 ms / 1.74 ms | +7.5 us / +86 us | -31 us / -24 us | -676 us / -996 us | met | **over** | 1f0dab |
| C, C++ | C2 | S1000 | - | unchanged | 600 | 431 us / 903 us | 1.11 ms / 1.69 ms | -5.9 us / +103 us | -27 us / +278 us | -678 us / -782 us | met | **over** | 1f0dab |
| C, C++ | C2 | S1000 | - | second | 1,200 | 3.5 us / 5.8 us | 3.2 us / 6.2 us | -23 ns / +38 ns | -206 ns / +7.0 us | +274 ns / -351 ns | met | met | 1f0dab |
| Python | W | S4 | - | hot | 1,200,000 | 571 ns / 919 ns | 570 ns / 754 ns | -79 ns / -216 ns | +102 ns / +68 ns | +1 ns / +165 ns | met | met | d3151d |
| Python | W | S4 | - | scattered | 1,200,000 | 644 ns / 921 ns | 633 ns / 970 ns | +17 ns / -2 ns | +80 ns / +91 ns | +11 ns / -49 ns | met | met | d3151d |
| Python | C1 | S4 | - | read | 1,200 | 469 us / 583 us | 499 us / 633 us | +223 ns / -18 us | +581 ns / +429 ns | -30 us / -51 us | met | met | d3151d |
| Rust | W | S4 | - | hot | 1,200,000 | 539 ns / 599 ns | 536 ns / 580 ns | -12 ns / -13 ns | -14 ns / -24 ns | +3 ns / +19 ns | met | met | d3151d |
| Rust | W | S4 | - | scattered | 1,200,000 | 553 ns / 770 ns | 515 ns / 771 ns | -47 ns / +13 ns | -70 ns / -115 ns | +38 ns / -1 ns | met | met | d3151d |
| Rust | C1 | S4 | - | read | 2,400 | 526 us / 603 us | 561 us / 680 us | -3.2 us / +18 us | +3.9 us / -13 us | -34 us / -77 us | met | met | d3151d |
| `detent get` | C1 (process) | S4 | - | process | 2,400 | 5.26 ms / 7.36 ms | 4.76 ms / 6.46 ms | +961 us / +181 us | -604 us / +11 us | +500 us / +893 us | reported (D200) | reported | d3151d |
| `detent get` | C3 (process) | S4 | - | process | 600 | 7.38 ms / 9.77 ms | 7.73 ms / 11.42 ms | -199 us / +1.46 ms | -211 us / +956 us | -348 us / -1.65 ms | reported (D200) | reported | d3151d |

29 of the 31 in-process cases meet the bar at head; `main` meets 26. The differences beyond both
builds' A/A:

1. C2 S1000 (step 1): -676 / -996 us changed, -677 us / -1.04 ms unchanged, every round -615 to
   -715 us at p50. Head p99.9 unchanged is 1.06 ms (1 of its 12 runs has a p99 over 1 ms; every one
   of `main`'s 12 does, 1.41 to 9.73 ms).
2. C2 S4 unchanged (steps 6, 7 and 3): -67 us p50 (five of six rounds -34 to -188 us, one +4 us),
   -143 us p99, against A/As of at most 6.3 us. Head 921 us p99 meets the bar with 79 us of margin;
   2 of its 12 runs have a p99 over 1 ms (16.8 and 18.1 ms, one preemption each), against all 12 of
   `main`'s (1.01 to 5.13 ms). C2 S4 changed moves -22 / -36 us, inside `main`'s round spread.
3. C3 S1000: -236 us p50 (five of six rounds -259 to -703 us, one +141 us), beyond both p50 A/As; its
   p99 is its maximum (72 samples a side), inside both builds' spread of run p99s: no difference.
4. C1, Python and Rust first reads: -18 to -35 us p50 at head, beyond both p50 A/As except C1 S1000
   stopped (-18 us, inside `main`'s +23 us). Not attributed to a step.

C3 S4 moves -4 us p50 (four of six rounds -42 to -108 us, two +77 and +186 us) and +1 us p99, inside
both builds' spread of run p99s (2.8 to 4.8 ms): no change. `detent get`'s process rows
are spawn to exit; the bar holds its in-process read (D200), which is C1 and C3. Steps 1, 6 and 7's
own before/afters are in "Steps measured"; step 3's alone is C2 S4 head against Detent:e372732b
("Step 3" below).

The previous round (head Detent:d6251ad5, steps 1 and 6 only, jobs 261208-1618 b9d646, 2913e7,
f63b51, 3c65db, aac2b3, 941bfe, eca74c) had 28 of 31: C2 S4 unchanged was over at 540 us / 1.08 ms,
and its Python `main` side imported the head's binding (the driver now builds each arm's own).

**C3 with the agent's residency (D201 a).** Head Detent:71bcffee (residency built, `core-resident`:
the agent store wires its reader files, then each sample pages the store out and a fresh process
reads) against Detent:a9f59af6 (no residency, the same cell runs C3p), one exclusive job a shape,
six rounds of base, head, head', base'; exit 0, logs read whole (no `FAIL`).

| Path | State | Shape | Case | n | Head p50 / p99 | Before p50 / p99 | p99.9 head | A/A head | A/A before | Head - before | Bar, head | Job |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C, C++ | C3 resident | S4 | read | 1,200 | 643 us / 942 us | 1.70 ms / 2.32 ms | 1.11 ms | -2.3 us / -30 us | -180 us / -306 us | -1.06 ms / -1.38 ms | at the bar: pooled p99 58 us under, outside the 30 us A/A; 6 of 12 runs over | 261209-045157-d47571 |
| C, C++ | C3 resident | S1000 | read | 300 | 470 us / 927 us | 1.94 ms / 3.77 ms | 1.03 ms | +11 us / -213 us | -65 us / -701 us | -1.47 ms / -2.84 ms | within the A/A: pooled p99 73 us under, inside the 213 us A/A | 261209-045158-9f1ce8 |

Every round's difference is -0.79 to -1.37 ms p50 (S4) and -1.27 to -1.86 ms (S1000): beyond both
A/As. The pooled p99 meets the bar with 58 and 73 us of margin; the tail does not: 6 of S4's 12 runs
and 1 of S1000's 12 have a p99 over 1 ms (1.02 to 1.75 ms; 100 and 25 samples a run), and p99.9 is
1.11 and 1.03 ms. Head's phases (median): S4 open 304 us, get 342 us, 0 major faults; before, 2 and
5 major faults.

### The misses

**C3 S4 and S1000 (over by 1.07 and 1.03 ms at p50, 2.9 and 5.0 ms at p99).** Phase medians over the
head's twelve runs (9d885c, e346b2): S4 open 0.91 ms (user 107 + system 366 us, 2 major faults), get
1.14 ms (106 + 332 us, 5 major faults); S1000 open 1.25 ms (116 + 348 us, 3), get 0.82 ms (87 + 268 us,
3). CPU is 0.91 ms (S4) and 0.82 ms (S1000); the rest, 1.16 and 1.21 ms, is waiting on 7 and 6 serial
major faults, about 0.17 to 0.2 ms each. Against `main` the head's get is 66 us (S4) and 267 us
(S1000) shorter and the fault counts are the same: step 3 removes one open and its checks, not a
wait. The p99 is the same faults with the CPU doubled (the previous round's S4 head, Detent:d6251ad5:
its 60 slowest reads spent 2.23 ms CPU, median, and 1.82 ms waiting, still 7 major faults; the CPU's
low clock state, as in "Step 4"). So the bar needs both halves cut: the waits overlapped or removed,
and the cold CPU (0.82 to 0.91 ms, against C1's 0.40 to 0.56 ms) reduced, before p50 reaches 1 ms;
p99 needs the work at p50 to be about half the bar.

**C2 S4 unchanged (met at head: 935 us p99; over at `main`, 1.09 ms).** Over before steps 7 and 3:
every run's slowest unchanged read was 1.04 to 1.10 ms at both builds, the slow mode of "Step 4" (the
median work at the CPU's lowest clock), and the unchanged read mapped and verified a second segment
the changed read did not ("Step 6"). Step 7 took it to 1.03 ms ("Step 7's remainder"), step 3 under
the bar; 1 of the head's 12 runs still has a p99 over 1 ms (1.51 ms).

### What would move each miss under 1 ms

Estimates from the phases above until a before/after measures them.

1. C2 S4 unchanged, p99: met at head by steps 7 and 3 (estimated 0.94 to 0.96 ms; measured 935 us
   pooled p99, "Release table").
2. C3 S4 and S1000 (1.0 to 1.1 ms over at p50, 2.9 to 5.0 ms at p99). Waiting is 1.16 to 1.21 ms on
   6 to 7 serial faults, CPU 0.82 to 0.91 ms. Advice issued just before each fault won nothing (2a), so
   page-in has to overlap or shrink:
   - Parallel page-in (plan step 2b): issue `change` and `selected` together, then `.image`, `.lease`
     and `.read` together, then the segment page. The names form three dependent levels, so at best
     three waits of about 0.2 ms remain: about 0.6 ms of wait plus the CPU, 1.5 ms p50 (S4). Cost: one
     round in five reader files, no format change.
   - One read for the segment's first 64 KB page instead of its five serial faults (`page.verify`,
     486 us of S4's 2,028 us marks): about 0.3 ms. Cost: small, in `lazy_page_access.cc`.
   - Plan step 3, built: one cold file fewer. Against `main` the head's get phase is 66 us (S4) and
     267 us (S1000) shorter at the median, with the same major faults; estimated 0.2 to 0.25 ms.
   - Together, C3 S4 lands near 1.0 to 1.2 ms p50; p99 stays over, since it is the same work at half
     clock (2.2 ms CPU alone in the slowest 60 reads). The oracle ("C3's bounds" below) measures the
     best any overlap reaches: S4 0.72 / 0.98 ms, S1000 1.30 / 2.10 ms.
   - Not a reader change: the agent keeps the live generation's reader files resident (`mlock`, 2.8 MB
     at S4, about 20 MB at S1000, or the reader's pages only), so C3 happens only before the agent
     maps them; or the owner sets the cold bar apart from 1 ms. Both are owner decisions.

### C3's bounds: the oracle and residency

**Oracle (parallel page-in at its best).** Detent:7dd4f233, exclusive 261208-172930-226fa0 (smoke
261208-172923-9f0acf), six A/A pairs a shape, exit 0, log read whole (no `FAIL`). Each sample reads
one fresh clone cold (`cold`, as C3), lists the page ranges that read pulled in (`resident`: 6 ranges,
30 KB at S4, 44 KB at S1000), then reads a second fresh clone with every range preread by its own
thread from the timed start (`oracle`); `prefetch` is when the last preread ended. Microseconds,
pooled p50 / p99; A/A is arm b minus arm a.

| Shape | n | Cold | Oracle | Oracle p99.9 | Prefetch ended | A/A oracle | Oracle open + get (medians) |
|---|---|---|---|---|---|---|---|
| S4 | 1,200 | 1,683 / 3,327 | 724 / 984 | 1,070 | 387 / 614 | -5 / +39 | 494 + 226 |
| S1000 | 72 | 2,440 / 4,547 | 1,301 / 2,102 | 2,102 | 995 / 1,782 | +3 / -277 | 1,109 + 187 |

1. It is the ceiling of any overlap: every range known at the start, none waiting on another. A
   reader cannot know them all at the start: the names form three dependent levels (the estimate
   above, 1.5 ms p50 at S4).
2. S4 meets the bar at the oracle with no margin: p99 0.98 ms pooled, p99.9 1.07 ms, and 5 of the 12
   runs' p99 over 1 ms (1.01 to 1.17 ms). It is C1 (0.49 ms in the release table) plus one parallel
   wait (the prereads end at 0.39 ms p50) and six thread starts.
3. S1000 misses at the oracle: 1.30 / 2.10 ms, every run's p99 over 1 ms. Its six prereads, 44 KB,
   take 1.0 ms to end against S4's 0.39 ms for 30 KB, and the open stays at 1.1 ms. A candidate, not
   measured: each preread opens its file by name in the clone's 1,000-namespace directory, which is
   itself cold and which the ranges (file data only) do not cover.

So no page-in overlap brings C3 S1000 under 1 ms, and at S4 the best case sits at the bar's edge.

**Residency.** Exclusive 261208-181231-5e1aeb (smoke 261208-181217-66a7b6), probe Detent:2cf936e0,
exit 0, log read whole (no `FAIL`). `lmr_probe lock` maps and wires (`mlock`) every file of the store,
as the agent holding its index would, and holds it while `core-locked` runs C3p (each sample pages the
store out, then a fresh process reads); the job runs `core-pageout` (no lock) and C1 beside it, both
shapes, six A/A pairs each. Microseconds, pooled p50 / p99; phases are medians of the twelve runs.

| Shape | Cell | n | p50 / p99 | p99.9 / max | A/A p50 / p99 | Open: wall, user + system, major | Get: wall, user + system, major |
|---|---|---|---|---|---|---|---|
| S4 | page-out (C3p) | 1,200 | 1,647 / 2,491 | 3,353 / 3,462 | -4 / -671 | 593, 100 + 280, 2 | 1,043, 112 + 300, 5 |
| S4 | locked | 1,200 | 564 / 828 | 1,246 / 1,500 | -30 / +19 | 261, 86 + 177, 0 | 307, 89 + 219, 0 |
| S4 | C1 (resident) | 2,400 | 488 / 772 | 918 / 1,090 | -3 / +37 | 252, 84 + 172, 0 | 209, 85 + 123, 0 |
| S1000 | page-out (C3p) | 300 | 2,277 / 4,378 | 4,605 / 4,605 | -27 / +517 | 1,282, 110 + 301, 3 | 1,070, 98 + 293, 3 |
| S1000 | locked | 300 | 426 / 700 | 914 / 914 | +0.5 / +23 | 261, 82 + 179, 0 | 165, 64 + 101, 0 |
| S1000 | C1 (resident) | 2,400 | 388 / 759 | 1,238 / 1,535 | +8 / -206 | 227, 77 + 152, 0 | 162, 62 + 99, 0 |

1. Wired, the cold read is a resident one: 0 major faults, every page-out left all of the store's
   pages resident (the driver fails the cell otherwise), and both shapes meet the bar at p50 and p99
   (S4 564 / 828, S1000 426 / 700), against 1,647 / 2,491 and 2,277 / 4,378 paged out.
2. What it wires: S4 2,802,822 bytes in 27 files, locked in 0.93 ms; S1000 4,762,618 bytes in 6,003
   files, locked in 121 ms (one open, map and `mlock` a file). The estimate of about 20 MB at S1000 was
   the allocated size (`du`, 4 KB a file), not the bytes wired. No lock was refused on this host.
3. Locked S4 sits 76 us over C1 at p50, all of it in the get's system time (219 against 123 us, the
   same 29 minor faults); S1000 shows none of it (165 against 162). Not attributed.
4. Locked S4's tail is not clean: p99.9 1.25 ms, two runs' p99 at 1.25 and 1.50 ms (the C1 cell
   beside it reaches 1.09 ms at its maximum).

So residency, not overlap, is what brings C3 under the bar at both shapes; the owner decides whether
the agent wires the store ("Residency, if the owner takes it" below).

**Residency, if the owner takes it.** Not built. What a best-effort lock needs:

1. Linux. `mlock(2)`: since 2.6.9 an unprivileged process may lock up to its `RLIMIT_MEMLOCK` soft
   limit (the limit counts `mlock`, `mlockall` and `MAP_LOCKED`); a process with `CAP_IPC_LOCK` has no
   limit. Past the limit the call fails with `ENOMEM`; with a zero limit and no capability, `EPERM`;
   `EAGAIN` when some of the range could not be locked. The kernel's default limit is 8 MiB since
   5.16 (64 KiB before); service managers and container runtimes set their own, so the agent reads
   `getrlimit` rather than assume. S4's 2.8 MB and S1000's 4.8 MB fit 8 MiB; a 64 KiB limit
   fits neither. `mlock2(MLOCK_ONFAULT)` (4.4) wires only pages once touched, so the agent could
   wire just what readers reach instead of whole files. Locked pages also count against the agent's
   memory cgroup and cannot be reclaimed under its pressure.
2. macOS. `mlock(2)`: a process can wire the minimum of the system's wired-pages limit and its
   `RLIMIT_MEMLOCK`; past either, `EAGAIN`. On this host `ulimit -l` is unlimited (soft and hard) and
   `vm.user_wire_limit` = `vm.global_user_wire_limit` = 27.1 GB of 32 GB, so the store always fits.
3. Locks are per mapping: they end at `munmap`, `exec` or exit and are not inherited by `fork`. The
   agent holds one read-only mapping per live generation file and unlocks (unmaps) a generation's
   files when it collects that generation; a reader's own mappings share the wired pages without
   wiring anything themselves.
4. Refusal is never an error: the agent keeps serving and readers keep working, cold reads paged in
   as today. A file whose lock fails is left mapped unlocked (or unmapped) and the agent stops
   wiring further files of that generation once one is refused, so a limit costs one failed call, not
   one a file.
5. Reporting: the agent counts bytes wired, files wired and locks refused with the last `errno`,
   in its status (beside its other counters) and once in its log when the first refusal of a
   generation happens, so an operator sees "residency off: RLIMIT_MEMLOCK 65536, store 2.8 MB" and
   can raise the limit; the C3 numbers above are then what they buy.
6. Cost: the store's bytes in RAM for as long as it is current (2.8 MB at S4, 4.8 MB at S1000), and
   the lock time at each publish for the new generation's new files only (a delta adds one segment
   and its records; the whole store took 0.93 ms at S4 and 121 ms at S1000 from cold).

## The runs

Host `kronuz` (the reference host of the design note: i9-9980HK, macOS 15.6, APFS), Homebrew LLVM
23.1.2, Release, `DETENT_READ_COUNTERS=OFF`, Python 3.15.2, cargo 1.99.0. Every job runs `main` with the
probes from this quest's branch (`--ref PROBE`). Six interleaved A/A pairs per cell; pooled over both
arms; the A/A column is arm b minus arm a at p50 / p99.

| Job | Level | Code (`main`) | Probes | Cells |
|---|---|---|---|---|
| 261208-080528-fe0fc1 | exclusive | Detent:96be7b26 | Detent:e119516b | S4: W, C1 (stopped, publishing), C3, C2, C4 |
| 261208-080531-0a601b | exclusive | Detent:96be7b26 | Detent:e119516b | S1000: W, C1 (stopped, publishing) |
| 261208-080535-50b50f | exclusive | Detent:96be7b26 | Detent:e119516b | S1000: C3, C2 |
| 261208-080539-104a2d | exclusive | Detent:0e5fc329 | Detent:e119516b | Python, Rust, `detent get`, spawn references |

`src/`, `include/` and `bindings/` are identical at Detent:96be7b26, Detent:0e5fc329 and
Detent:d5347372 (the profiles' commit), so the four jobs and the profiles measure one reader.

## Every cell

Samples are nanoseconds per read (`steady_clock` around the call; Python `perf_counter_ns`). W cells
pool 100,000 timed calls per run; C1 runs are 200 fresh processes (Python 100); C3 runs are 100 fresh
clones (S4) or 6 (S1000: each clone copies 1,000 namespaces); C2 runs are 100 publishes, half read a
changed knob and half an unchanged one, each followed by a `second` read of the same key.

| Path | State | Shape | Publisher | Case | n | p50 | p99 | p99.9 | max | A/A p50 / p99 | Bar | Job |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C, C++ | W | S4 | stopped | hot | 1,200,000 | 535 ns | 697 ns | 915 ns | 103 us | -9 ns / -110 ns | met | fe0fc1 |
| C, C++ | W | S4 | stopped | scattered | 1,200,000 | 605 ns | 960 ns | 1.2 us | 73 us | -12 ns / -23 ns | met | fe0fc1 |
| C, C++ | W | S4 | stopped | hashed | 1,200,000 | 866 ns | 1.2 us | 1.8 us | 792 us | +0 ns / -68 ns | met | fe0fc1 |
| C, C++ | W | S4 | publishing | hot | 1,200,000 | 535 ns | 750 ns | 1.1 us | 90 us | +7 ns / -139 ns | met | fe0fc1 |
| C, C++ | W | S4 | publishing | scattered | 1,200,000 | 615 ns | 1.1 us | 7.8 us | 611 us | +29 ns / +41 ns | met | fe0fc1 |
| C, C++ | W | S4 | publishing | hashed | 1,200,000 | 845 ns | 1.2 us | 3.1 us | 461 us | +96 ns / +83 ns | met | fe0fc1 |
| C, C++ | C1 | S4 | stopped | read | 2,400 | 489 us | 753 us | 867 us | 953 us | -7.7 us / -46 us | met | fe0fc1 |
| C, C++ | C1 | S4 | publishing | read | 2,400 | 545 us | 796 us | 1.11 ms | 1.17 ms | +14 us / +94 us | met | fe0fc1 |
| C, C++ | C3 | S4 | - | read | 1,200 | 2.27 ms | 4.42 ms | 5.97 ms | 6.13 ms | +74 us / -51 us | **over** | fe0fc1 |
| C, C++ | C2 | S4 | - | changed | 600 | 404 us | 870 us | 20.64 ms | 20.64 ms | +69 us / -81 us | met | fe0fc1 |
| C, C++ | C2 | S4 | - | unchanged | 600 | 477 us | 1.06 ms | 1.09 ms | 1.09 ms | -3.6 us / +14 us | **over** | fe0fc1 |
| C, C++ | C2 | S4 | - | second | 1,200 | 4.1 us | 24 us | 32 us | 33 us | +160 ns / -2.6 us | met | fe0fc1 |
| C, C++ | C4 | S4 | - | first_touch | 4,800 | 20 us | 37 us | 45 us | 68 us | +936 ns / +141 ns | met | fe0fc1 |
| C, C++ | W | S1000 | stopped | hot | 1,200,000 | 322 ns | 357 ns | 488 ns | 67 us | -4 ns / -2 ns | met | 0a601b |
| C, C++ | W | S1000 | stopped | scattered | 1,200,000 | 456 ns | 750 ns | 1.5 us | 109 us | +0 ns / +69 ns | met | 0a601b |
| C, C++ | W | S1000 | stopped | hashed | 1,200,000 | 637 ns | 777 ns | 15 us | 118 us | +0 ns / -22 ns | met | 0a601b |
| C, C++ | W | S1000 | publishing | hot | 1,200,000 | 350 ns | 421 ns | 521 ns | 82 us | +51 ns / +13 ns | met | 0a601b |
| C, C++ | W | S1000 | publishing | scattered | 1,200,000 | 477 ns | 780 ns | 1.2 us | 1.35 ms | +63 ns / +60 ns | met | 0a601b |
| C, C++ | W | S1000 | publishing | hashed | 1,200,000 | 660 ns | 1.0 us | 15 us | 117 us | +77 ns / +280 ns | met | 0a601b |
| C, C++ | C1 | S1000 | stopped | read | 2,400 | 406 us | 725 us | 1.00 ms | 1.23 ms | +2.0 us / -7.8 us | met | 0a601b |
| C, C++ | C1 | S1000 | publishing | read | 2,400 | 464 us | 775 us | 9.51 ms | 12.73 ms | -15 us / +89 us | met | 0a601b |
| C, C++ | C3 | S1000 | - | read | 72 | 2.82 ms | 5.39 ms | 5.39 ms | 5.39 ms | -107 us / +687 us | **over** | 50b50f |
| C, C++ | C2 | S1000 | - | changed | 600 | 1.07 ms | 1.56 ms | 1.96 ms | 1.96 ms | -18 us / +12 us | **over** | 50b50f |
| C, C++ | C2 | S1000 | - | unchanged | 600 | 1.06 ms | 1.82 ms | 2.11 ms | 2.11 ms | -19 us / +27 us | **over** | 50b50f |
| C, C++ | C2 | S1000 | - | second | 1,200 | 3.1 us | 5.8 us | 18 us | 19 us | -19 ns / -77 ns | met | 50b50f |
| Python | W | S4 | - | hot | 1,200,000 | 665 ns | 876 ns | 1.0 us | 65 us | +13 ns / +154 ns | met | 104a2d |
| Python | W | S4 | - | scattered | 1,200,000 | 749 ns | 1.1 us | 1.3 us | 97 us | +41 ns / +92 ns | met | 104a2d |
| Python | C1 | S4 | - | read | 1,200 | 473 us | 703 us | 1.22 ms | 8.47 ms | +5.9 us / -2.9 us | met | 104a2d |
| Rust | W | S4 | - | hot | 1,200,000 | 456 ns | 568 ns | 15 us | 105 us | -15 ns / -41 ns | met | 104a2d |
| Rust | W | S4 | - | scattered | 1,200,000 | 508 ns | 810 ns | 15 us | 73 us | +22 ns / +136 ns | met | 104a2d |
| Rust | C1 | S4 | - | read | 2,400 | 481 us | 715 us | 827 us | 864 us | +3.5 us / -101 us | met | 104a2d |
| `detent get` | C1 (process) | S4 | - | process | 2,400 | 5.19 ms | 6.11 ms | 7.85 ms | 8.91 ms | +56 us / -356 us | **over** | 104a2d |
| `detent get` | C3 (process) | S4 | - | process | 600 | 7.06 ms | 9.61 ms | 11.48 ms | 11.48 ms | +24 us / -1.15 ms | **over** | 104a2d |
| reference | `detent --help` | S4 | - | process | 2,400 | 3.92 ms | 6.26 ms | 6.87 ms | 7.06 ms | -40 us / +314 us | - | 104a2d |
| reference | `/usr/bin/true` | S4 | - | process | 2,400 | 1.93 ms | 2.90 ms | 3.81 ms | 4.32 ms | +53 us / +121 us | - | 104a2d |

Every A/A difference is far inside the 1 ms bar; no cell's verdict depends on its arm. C3 S1000 has 72
samples, so its p99 is its maximum. C2 S4's `changed` p99.9 is one 20.6 ms read (run a5).

## Where the time goes

### C1 for reference (met)

The resident first read's phases (fe0fc1, medians of 2,400): `detent_open` 265 us (86 us user, 183 us
system, 39 minor faults), the first `detent_get` 221 us (91 us user, 130 us system, 31 minor faults). A
marked light run (smoke 261208-080523-734423, loaded host) puts `trust_walk` (the directory trust walk in
`detent_open`, `x::open_publisher_directory`) first at 182 us of the open, then `store_table` 64 us and
`change_open` 45 us; the get spends `select_entry` 41 us, `attach.lease` 28 us, `attach.metadata`
33 us, `seg.open_fstat` and `seg.mmap` 24 us each and `page.verify` 41 us.

### How the profiles were taken

Four jobs at `main` Detent:d5347372 with the probes at Detent:12d3801d, every one exit 0:

| Job | Level | Cells |
|---|---|---|
| 261208-101859-127c8e | light | smoke of every profiled cell (loaded host; checks the instrument only) |
| 261208-101905-28056a | strict | marked: C3 S4, C2 S4, C3 S1000 |
| 261208-101910-3c4120 | strict | marked: C2 S1000; hooked `detent get` resident and evicted, `detent --help`, spawn-first |
| 261208-101916-731a64 | exclusive | spawn-first S4, unmarked, unhooked |

The marked build inserts first-read-probe.py's wall-clock marks into `src/detent_reader/core.cc`,
`src/detent_local/prepared_reader.cc` and `src/detent_local/lazy_page_access.cc` (and five into
`src/detent_agent/main.cc`); each mark names the span that ends at it. Tables give the median over the 12
runs of each run's median, in microseconds, and its share of the sum of the marks. Marks cost a few
microseconds each and the jobs were strict, so the totals sit near, not on, the exclusive baselines.
The hook (`DYLD_INSERT_LIBRARIES`) makes dyld load an extra image: hooked `exec` spans (6.6 ms) are far
above the unhooked process totals (3.92 ms for `--help`), so only the spans after `main` are read from
the hooked runs.

### C3, after eviction: serial cold reads of six files

The first read after eviction reads, one after another, `change`, `selected`, the generation's
`.image`, `.lease` and `.read`, and its segment page; each cold file costs its name lookup and its data
read. CPU is about 1.0 ms of it (fe0fc1: user 103 + system 352 us in the open, 125 + 450 us in the
get, against C1's 490 us in all), and the rest, about 1.6 ms at S4, is device wait (2 major faults in
the open, 5 in the get).

| Span (S4, 28056a) | Where | us | Share |
|---|---|---|---|
| `page.verify` | `lazy_page_access.cc`, the first 64 KB page faulted in (5 major faults) and hashed | 486 | 24% |
| `select_entry` | `generation.cc` `select_entry`: open `.image`, read its 320 bytes | 349 | 17% |
| `store_table` | `generation.cc` `read_table`: open `selected`, map it, hash header and index | 299 | 15% |
| `attach.metadata` | `prepared_reader.cc` `attach`: open `.read`, read its 192 bytes | 243 | 12% |
| `sequences` | `core.cc` `read_table`: the first loads from the `change` mapping (major fault) | 221 | 11% |
| `trust_walk` | `core.cc` `open_store`, `x::open_publisher_directory` (as in C1) | 141 | 7% |
| segment open | `lazy_page_access.cc`: open, checks, `mmap`, `fstatat`, bitmap | 92 | 5% |
| `attach.lease` | `prepared_reader.cc` `attach`: open `.lease`, `flock`, `fstatat` | 68 | 3% |
| `change_open` | `core.cc` `open_store`, `ChangeMapping::open` | 61 | 3% |
| the rest | | 68 | 3% |
| sum of the marks | | 2,028 | |

S1000 (28056a, sum 2,954 us) has the same files with different weights: `sequences` 867 us (29%; its
`change` holds 1,000 sequences, 8,008 bytes, so the loads fault two pages), `store_table` 576 us (20%;
`selected` is 143 KB), `get.to_attach` 441 us (15%: `PagedTable::find` in `store_table.cc` reaching the
namespace's table page, a major fault and its check), `select_entry` 277 us (9%), `attach.metadata`
225 us (8%), `page.verify` 178 us (6%: a 100-knob namespace's page is small), `trust_walk` 123 us (4%).

### C2, after a republish: S1000 walks every attached namespace

`refresh_locked` (`core.cc`) builds the new view by walking every installed entry: for each,
`table->store.find(name)` on the new table and the `attach` lambda's generation check, then a
`std::sort` of the entries. The probe attaches all namespaces first, so at S1000 the walk visits 1,000
entries and reaches all 36 pages of the new 143 KB `selected` (36 minor faults per read); each page's
first reach hashes it (SHA-256 of 4 KB) and checks every entry on it (`PagedTable::check`). The marks
split the walk at the changed namespace (`get.to_attach` before it, `get.refreshed` after it), so the
two together are the walk.

| Span (S1000, 3c4120) | Where | changed us | unchanged us | Share |
|---|---|---|---|---|
| the walk (`get.to_attach` + `get.refreshed`) | `core.cc` `refresh_locked`; `store_table.cc` `find`, `check` | 815 | 801 | 71% |
| `store_table` | `generation.cc` `read_table`: the new `selected` | 97 | 97 | 9% |
| the new generation's records | `select_entry` 52, `attach.lease` 44, `attach.metadata` 35 | 133 | 133 | 12% |
| the segment and page | `lazy_page_access.cc` | 81 | 80 | 7% |
| sum of the marks | | 1,139 | 1,125 | |

The tail is the same walk: the 60 slow reads the job keeps (five per run, 1.39 to 2.15 ms and one
17.2 ms outlier in `get.refreshed`) spend 0.84 to 1.6 ms in it, with about 1.0 ms user CPU and no
major fault. The marks do not split the walk between page hashing, entry checks, the 1,000 finds and
the sort.

S4's walk is four entries. Its unchanged knob's median read (28056a, sum 546 us) spends `store_table`
84 us (15%), the segment's open, checks and map 143 us (26%), `page.verify` and the first touch 69 us
(13%), `select_entry` 63 us (11%), `attach.lease` 63 us (12%), `attach.metadata` 47 us (9%) and
`get.refreshed` 54 us (10%). Its p99 (1.06 ms) is a slow mode, not a phase: of the 33 reads at or over
1 ms the job keeps (five per run at most), 32 are unchanged reads, CPU-bound (user about 280 + system
about 770 us, wall equal to CPU, 0 major faults), and every phase in them runs about 2.2 times its median (`store_table` 188 against 84 us,
`seg.open_fstat` 130 against 76, `attach.lease` 102 against 63). Unmeasured candidates: the core's clock
after the probe's 2 ms sleep, and the probe's `collect` every 16th publish, which always precedes an
unchanged read. The exclusive baseline shows the mode in every run (each run's maximum 1.03 to 1.09 ms).

### `detent get`

Spawn to exit, exclusive and unhooked (104a2d): `/usr/bin/true` 1.93 ms, `detent --help` 3.92 ms,
`detent get` 5.19 ms resident and 7.06 ms evicted. The hooked runs (3c4120, strict) split the process:

| Span | Resident us | Evicted us |
|---|---|---|
| spawn to the hook's constructor (exec, dyld; inflated by the hook) | 6,642 | 8,439 |
| to `main` (static initialisers) | 74 | 94 |
| `main` to the print: the read in process | 430 | 2,337 |
| - configuration (`cli.config`) | 52 | 81 |
| - the core's `detent_open` | 200 | 947 |
| - the core's first `detent_get` | 156 | 1,269 |
| - the print | 19 | 35 |
| the print to the exit handler (teardown) | 99 | 106 |
| exit to reap | 150 | 186 |

In process, `detent get` reads in 0.43 ms resident, under the bar; evicted it pays C3 (2.34 ms, with
the same spans: `page.verify` 618, `store_table` 388, `sequences` 332, `select_entry` 231,
`attach.metadata` 204 us). Spawn to exit, the process costs the rest: `true` alone is 1.93 ms, and
`--help` (no read) 3.92 ms, so 2.0 ms of `detent get` is exec and loading of the 817 KB binary
(`libc++` and `libSystem` only). A C client process is no faster here: spawn-first (`lmr_probe first`,
exclusive 731a64) is 6.54 ms p50 (A/A -0.80 ms), and `lmr_probe` also loads Homebrew's `liblz4` and
`libzstd`, outside the shared cache.

The owner's ruling (D200): `detent get`'s 1 ms bar is the read in process (open the handle, look up,
the value), not spawn and exec; spawn to exit is reported beside it, not held to the bar. That read is
the core's `detent_open` and first `detent_get`, the calls the C1 and C3 cells time (`lmr_probe first`):
0.43 ms in `detent get` resident (hooked, strict), as C1's 0.49 ms p50; evicted it is C3.

## Steps measured

Each before/after is one exclusive job of six rounds, each round base, head, head', base' (the
driver's `compare`): every build has its own A/A beside the difference, and the round differences show
whether one round carries it. Microseconds unless marked; A/A is the second arm minus the first, p50 /
p99.

### Step 1: carry the entries whose slot did not move (kept)

Base Detent:7d26757b (`main` merged), head Detent:bc88219c. C2 S1000: 261208-113223-a3cb9d; C2 S4:
261208-113226-a7b219.

| Cell | Case | Base p50 / p99 | Head p50 / p99 | A/A base | A/A head | Round p50 differences |
|---|---|---|---|---|---|---|
| C2 S1000 | changed | 1,164 / 1,803 | 474 / 728 | +15 / -547 | -28 / -48 | -588 to -724 (all six) |
| C2 S1000 | unchanged | 1,141 / 1,818 | 479 / 934 | +28 / -568 | -7 / +78 | -626 to -725 (all six) |
| C2 S1000 | second | 3.3 / 5.1 | 3.2 / 5.2 | +0.1 / -0.4 | +0.0 / +0.4 | -0.2 to +0.2 |
| C2 S4 | changed | 475 / 873 | 424 / 882 | +4 / -58 | -78 / -1 | -197 to +130 |
| C2 S4 | unchanged | 606 / 1,082 | 512 / 1,065 | -101 / +19 | -27 / -16 | -178 to +93 |

C2 S1000 falls 0.69 ms at p50 and 1.08 ms at p99 (changed), far past every A/A: the walk no longer
reaches the new table's pages (minor faults per read 36 to 4). C2 S4 does not move beyond its A/A
(four entries, no sort to save worth measuring). The unchanged knob's head' arm reached 1.01 ms p99,
so S1000's unchanged p99 meets the bar with little margin.

### Experiment 2a: advise each cold range before faulting it (reverted)

Base Detent:bc88219c, head Detent:5ddb61d4 (`F_RDADVISE` on `selected`, `MADV_WILLNEED` on the
`change` words and a first touch's page). C3: 261208-113528-5bc997; regressions: 261208-113530-bb0691.

| Cell | Case | Base p50 / p99 | Head p50 / p99 | A/A base | A/A head | Round p50 differences |
|---|---|---|---|---|---|---|
| C3 S4 | read | 1,689 / 2,896 | 1,708 / 2,963 | -6 / -238 | -9 / -52 | -24 to +85 |
| C3 S1000 | read | 2,403 / 3,615 | 2,219 / 5,007 | +14 / -191 | -59 / +1,371 | +171 to -874 |
| C4 S4 | first touch | 18 / 41 | 18 / 38 | -0.6 / -9.5 | -0.6 / +3.6 | -0.5 to +0.2 |
| C1 S4 stopped | read | 427 / 657 | 418 / 654 | -10 / -29 | +37 / +7 | -60 to +43 |
| C2 S4 | changed | 317 / 895 | 331 / 868 | -6 / -7 | +11 / +10 | -160 to +167 |
| C2 S4 | unchanged | 398 / 1,102 | 415 / 1,088 | -7 / +20 | +7 / -6 | -89 to +95 |

No row wins beyond its A/A. C3 S4 keeps its 2 major faults in the open and 5 in the get at head, so
the advice did not change how the pages arrive. C3 S1000's -184 us is one round's -874 us (the other
five +171 to -170): the `selected` advice moved about 120 us into the open and took about 270 us out of
the get, a phase shift within the cell's spread. Reverted at Detent:49de01cd. The advice runs just
before the fault it serves, so there is nothing for it to overlap; overlap needs the reads issued
before the first of them waits (plan step 2b), and the clones' CPU alone is near the bar (below).

C3 S4 at this base is 1.69 ms p50, against 2.27 ms in the baseline job hours earlier at the same
cold-path code; within each job the arms agree, so cross-job differences of this size are the host's.

### Step 4: what C2 S4's slow mode is

Detent:4f45531a, exclusive 261208-113634-681910 with `LMR_CALIBRATE=1`: a fixed 20,000-step xorshift
loop timed just before each read. C2 S4 there: changed 358 / 839 us (A/A +32 / +22), unchanged 466 /
1,030 us (A/A +41 / +24).

The loop's time takes four values, 30.4, 46.4, 60.3 and 92.8 us (ratios 1 : 1.53 : 1.98 : 3.05): the
core's clock states. Of the 37 unchanged reads at or over 0.9 ms among each run's five slowest, 35 ran
right after a loop of 92.8 us or more, twice its run median of about 46 us; the other two are a 1.05 ms
read after 60.3 us and one 18 ms preemption. In three of the four runs whose slowest reads ran at
faster states, p99 is 0.69 to 0.76 ms (the fourth's is that preemption). A preceding `collect` is not
the cause: 27 of those 35 reads followed none. So C2 S4's p99 is its median work (about 0.47 ms) run at half clock after the probe's
2 ms sleep, the state an idle reader process wakes in. Under the bar it needs its work cut by 10% at
least, 20% for margin: about 100 us at full clock.

The marks (28056a) show where an unchanged read spends that 100 us more than a changed one: it opens,
checks and maps two segments to the changed read's one (`seg.*` 126 against 62 us) and verifies the
pages it reaches there again (`page.verify` 52 against 21, first touch 8 against 1). The delta publish
writes the changed path into a new segment and keeps the rest in the segments earlier generations
wrote, which the reader already holds mapped and verified under the previous generation's page table;
the new generation's table opens, checks, maps and hashes them again. Plan step 6 shares them.

### C3's attribution: page-in, not vnodes

Detent:3b576520, exclusive, six A/A pairs: S4 261208-131414-966a98, S1000 261208-131429-4ec5e1 (smoke
261208-131410-d1d32a). C3 reads a fresh clone (new vnodes, uncached data); C3p pages out the same files'
data (704 pages at S4, 5,037 at S1000; none resident after) and keeps their vnodes; C1 is the resident
first read. Pooled p50 / p99 in microseconds, A/A b minus a; phases are medians of the twelve runs.

| Cell | C3 (clone) | C3p (page-out) | C1 (resident) | A/A C3 / C3p / C1 (p50) |
|---|---|---|---|---|
| S4 | 2,185 / 4,154 | 2,235 / 3,907 | 382 / 655 | +123 / -161 / +5 |
| S1000 | 2,370 / 6,294 | 2,585 / 4,451 | 381 / 684 | -85 / -59 / +18 |

| Phase (median) | C3p S4 | C1 S4 | C3p S1000 | C1 S1000 |
|---|---|---|---|---|
| open: wall, user + system us, major faults | 1,021, 104 + 298, 2 | 203, 68 + 138, 0 | 1,493, 112 + 309, 3 | 221, 77 + 146, 0 |
| get: wall, user + system us, major faults | 1,272, 126 + 385, 5 | 171, 70 + 102, 0 | 1,098, 108 + 377, 3 | 155, 60 + 95, 0 |

The clone's new vnodes cost nothing measurable: C3 minus C3p is -50 us at S4 (inside the A/A) and
-215 us at S1000 (C3 there has 72 samples); the clone is never the slower. All of C3's excess over C1 (1.85 ms at S4, 2.2 ms at S1000) is paging in
uncached file data: about 1.4 to 1.6 ms waiting on seven (S4) or six (S1000) serial major faults, and
about 0.53 ms more CPU, nearly all system time on the fault path (683 against 240 us at S4). The
levers are the ones plan steps 2b and 3 name: overlap the faults, fault fewer files. The cold CPU
alone is 0.91 ms, so C3 stays near the bar even with every wait hidden.

### Step 6: segments shared across a namespace's generations (kept)

Base Detent:aeaf2bd2, head Detent:bc51db1d (step 6 and its tests; `src/` differs only in
`lazy_page_access.cc` and `.hh` and `core.cc`). C2 S4 and W S4: 261208-141813-5994ca; C2 S1000:
261208-141813-72fad4; C4, C1 and C3 S4: 261208-141813-99536c; every one exit 0, logs read whole.
Microseconds unless marked.

| Cell | Case | Base p50 / p99 | Head p50 / p99 | A/A base | A/A head | Round p50 differences |
|---|---|---|---|---|---|---|
| C2 S1000 | changed | 453 / 740 | 425 / 673 | +13 / +70 | +8 / -208 | -54 to +7 (five of six below 0) |
| C2 S1000 | unchanged | 447 / 813 | 415 / 707 | +6 / +248 | +5 / +9 | -61 to +4 (five of six below 0) |
| C2 S1000 | second | 3.2 / 5.5 | 3.1 / 5.2 | +0.02 / -0.6 | +0.01 / +0.1 | -0.27 to +0.10 |
| C2 S4 | changed | 339 / 841 | 349 / 837 | -8 / -30 | +9 / +6 | -82 to +132 |
| C2 S4 | unchanged | 437 / 989 | 430 / 1,020 | +5 / +59 | -13 / -61 | -86 to +96 |
| C2 S4 | second | 3.5 / 7.4 | 3.6 / 7.4 | +0.08 / -0.01 | -0.09 / -0.36 | -0.59 to +0.65 |
| C4 S4 | first touch | 20.4 / 34.3 | 19.4 / 32.9 | +0.03 / +4.2 | +0.45 / +0.43 | -3.0 to -0.2 (all six) |
| C1 S4 stopped | read | 453 / 695 | 428 / 697 | +27 / +136 | +22 / -19 | -69 to +44 |
| C3 S4 | read | 2,008 / 3,817 | 2,005 / 3,609 | -21 / +70 | +0.3 / +198 | -218 to +211 |
| W S4 stopped | hot (ns) | 552 / 595 | 554 / 600 | 0 / 0 | -1 / 0 | -4 to +19 |
| W S4 stopped | scattered (ns) | 606 / 817 | 601 / 813 | -1 / +4 | -16 / -16 | -53 to +8 |
| W S4 stopped | hashed (ns) | 881 / 1,100 | 873 / 1,081 | +9 / +28 | +8 / +50 | -52 to +69 |

Kept on the rule (a win beyond the A/A, no row regressing beyond its A/A): C2 S1000 falls 29 us
(changed) and 32 us (unchanged) at p50, past both arms' A/A (13 and 6 us at most), in five of six
rounds each; C4 falls 1.0 us at p50 past its A/A (0.45 us), in all six. The largest increase is C2 S4
unchanged at p99, +31 us against A/As of 59 and 61 us.

The step's target did not move: C2 S4's unchanged read, expected about 100 us faster, is 7 us faster
at p50 (inside its A/A) and its p99 stays at the bar (0.99 ms base, 1.02 ms head). By the rule, a table is offered only the segments its donor mapped, and a changed read maps
only its delta's segment: in this probe, which alternates changed and unchanged reads over random
namespaces, about half the unchanged reads follow a changed read in their namespace and find the full
segment not offered. The unchanged read's leaf, one of 25,000 random knobs, was never verified under
any table, so its `page.verify` stays. Neither share is measured (the build has no read counters). C2
S1000's changed reads gain as much as its unchanged ones though they reach only the new segment, so
adoption is not the whole of S1000's gain; a candidate, not measured, is the refresh releasing the
previous generation without unmapping the segments the new one holds.

### Step 7: offers carried forward (C2 S4 unchanged)

Step 6 offers a new table only what its donor mapped, so an unchanged read that follows a changed
read in its namespace maps and checks the full segment again. Step 7 carries the donor's unadopted
offers forward too, while the store still holds their files: the unchanged read then opens one
segment, as the changed read does. Lifecycle of a shared segment S across a namespace's generations
(A the installed one, B built from it; each slot and offer holding S is one reference):

| S, when B is built | B built from A | Miss in B on S | A freed | S's file collected | B freed |
|---|---|---|---|---|---|
| In A's slot (A mapped or adopted it) | offered to B, +1 | adopt (name check) | A's reference dropped | B keeps its reference | released |
| Offered to A, not adopted; the directory names its file | offered to B, +1 (carried) | adopt (name check) | A's reference dropped | B keeps it; the next table is not offered it | released |
| Offered to A, not adopted; its file gone or replaced | not offered | opened as a miss | A's reference dropped; unmapped if last | - | - |

Owner: every generation holding a reference; S is unmapped when the last of them is freed. The
newest generation passes S on while the directory names S's file (device, inode and size as at its
open). Collection removes a segment file that neither the current generation nor a generation a
reader holds reaches; the table built after that is not offered S, which leaves when the last table
holding it is freed. `detent_refresh` and a change of identity offer nothing, as in step 6.

Code and tests Detent:5b4c85f0. `test_reader_core` passes there (261208-181825-2e9f28, exit 0, "ok").
Fails-without, each read whole: 261208-184951-f0683d at mutant Detent:c6dc01ab (no carry) fails
"FAIL shared_segments: carried: the unchanged knob's read verified 3 pages, want none";
261208-184952-cc1260 at mutant Detent:7fd65a47 (carried without the name check) fails "FAIL
shared_chain: publish 12 holds 526780 mapped bytes, more than the tenth delta's 522436: a collected
delta's segment is still offered".

Before/after: exclusive 261208-184958-fac827, head Detent:d642c147 against Detent:9e397527 (step 6),
C2 S4, six rounds, exit 0, log read whole (no `FAIL`). Microseconds.

| Case | Base p50 / p99 | Head p50 / p99 | A/A base | A/A head | Round p50 differences | Reads at or over 1 ms, base / head |
|---|---|---|---|---|---|---|
| changed | 376 / 858 | 398 / 883 | +1 / +31 | -56 / +5 | -88 to +74 | 0 / 0 |
| unchanged | 451 / 1,105 | 432 / 1,027 | -23 / +36 | -5 / -16 | -129 to +74 (four of six below 0) | 45 or more / 19 |
| second | 3.9 / 8.7 | 3.9 / 17.8 | -0.2 / -9.4 | -0.2 / +0.1 | -0.2 to +0.5 | 0 / 0 |

Kept: the unchanged read's p99 falls 78 us, past both A/As (36 and 16 us), and its reads at or over
1 ms fall from at least 45 (six base runs fill the driver's five-read list) to 19 of 600; no row regresses past its A/A (changed +25 us at p99 against A/As
of 31 and 5; `second`'s p99 is its sixth slowest of 1,200, which a preemption moves). It is still
over: 1,027 us, not the 0.93 to 0.96 ms expected. Every slow read is CPU at the slow clock (user +
system 980 to 1,030 us of 1.00 to 1.03 ms; one 20.5 ms preemption at head); the RNG is seeded, so
each run reads the same keys in the same order, and the slow reads recur at the same indices in
both builds. Why the unchanged read still costs more than the changed one: "Step 7's remainder"
below.

### Step 7's remainder: why C2 S4 unchanged stays at 1.03 ms

Strict 261208-192437-c7d73e (Detent:4c489d1e), exit 0, log read whole (no `FAIL`): the profile build
(the marks) with `DETENT_READ_COUNTERS=ON`, `core-replace:S4`, six A/A pairs at head (step 7, the
code of Detent:5b4c85f0) and then at base Detent:9e397527 (step 6). Each first read records how often
each mark ran: `seg.mmap` is a segment opened, `seg.bitmap` one published (opened or adopted),
`page.verify` a page hashed; `bytes_hashed` counts every SHA-256 input (pages, the image, the
metadata, the table). The marks build replaces the `pages_verified` counter with its mark, so that
counter reads 0. Reads per value, of 600 a kind and build:

| Build | Case | Segments opened | Segments published | Pages verified | Bytes hashed |
|---|---|---|---|---|---|
| head | changed | 1 (600) | 1 (600) | 1 (600) | 4,092-4,093 |
| head | unchanged | 1 (600) | 2 (600) | 1 (12), 2 (264), 3 (252), 4 (72) | 4,093-9,218, mostly 7,537-8,743 |
| base | changed | 1 (600) | 1 (600) | 1 (600) | 4,092-4,093 |
| base | unchanged | 1 (276), 2 (324) | 2 (600) | 2 (192), 3 (264), 4 (144) | 7,537-9,218 |

Step 7 did what it was built for: at head no unchanged read opens a second segment (324 of 600 did at
base); the full segment is adopted. What still separates the unchanged read from the changed one,
mark by mark (microseconds; "full" is the median over the twelve runs' medians, "slow" the median of
the head's 16 slowest unchanged reads, 1.00 to 1.19 ms, all from the slow clock):

| Mark | Changed, full | Unchanged, full | Unchanged, slow | Base unchanged, slow | What it is |
|---|---|---|---|---|---|
| `page.verify` + `page.first_touch` | 21.2 | 53.8 | 142.3 | 127.3 | 1 to 3 more pages hashed (about 4 KB more) |
| `seg.bitmap` | 2.5 | 13.6 | 32.2 | 12.0 | the adoption's name check (`fstatat`) |
| `generation` | 16.4 | 17.6 | 52.2 | 6.7 | step 7's name check of each carried offer, at every table built |
| `seg.open_fstat` .. `seg.fstatat` | 61.1 | 59.5 | 135.8 | 246.3 | one segment opened, checked, mapped (two at base) |
| sum of all marks | 358.6 | 403.4 | | | |

1. The pages. The unchanged knob is one of 25,000 picked at random, so its leaf (and often an
   interior page above it) in the full segment has never been verified by this process: that is a
   first touch (C4's 22 / 33 us) on top of the publish's cost, and the trust model hashes every page
   before its first use. 32 us at full clock, about 75 us more at the slow clock. No reader change
   removes it short of not verifying.
2. The checks. Step 7 added one `fstatat` per carried offer to every table built, changed or
   unchanged (`generation` 3.9 to 16.4 us full; 6.7 to 52.2 us slow: about two offers a table, the
   full segment and the superseded deltas collection has not removed yet), and the adoption checks
   the name again (11 us full, 20 us slow). The changed read pays the first (its p99 858 to 883 us).
3. Net: the second segment's open (about 110 us slow) is gone, the checks put back about 65 us slow,
   and the first-touch pages stay. 1,105 to 1,027 us, against the 0.93 to 0.96 ms estimate, which
   assumed the unchanged read would cost what the changed one does; it costs a first touch more.

**What a reader change could still take.** None closes the 27 us with margin while keeping the tests
(D152):

- Checking a carried offer only at adoption (no `fstatat` at construction) saves about 45 us slow on
  every C2 read, but carries collected deltas' mappings along the chain: `shared_chain` requires the
  next table to drop them (the `carry-unnamed` mutant is that change, and fails it). Bounding the
  carry by age instead fails `shared_chain`'s last step (an unchanged read after twenty changed ones
  must map nothing more).
- Skipping the adoption check for offers the construction already checked: about 20 us slow on the
  unchanged reads whose donor did not map the full segment (about half), so p99 about 1.01 ms
  (estimated). It
  rests on the lease (a leased generation's segment files are never collected) instead of the name
  check `replaced` asserts; not built.
- A store-wide collection count in `change`, so a table checks its carried offers only after a
  collection: about 45 us slow on every C2 read. A format change (design review), like step 3.

**Step 3, sized.** `.read` folded into `.image` removes one record's lookup, open, owner and ACL
check, and read from every attach: `attach.metadata` is 36 us full and 83 us slow in this job, on
both reads. Expected after it: unchanged about 0.94 to 0.96 ms p99, changed about 0.80 ms. Size: the
writer (`paged_publication_artifacts.cc`), the census and recovery (`trusted_restart.cc`,
`disk_store.cc`), `names.hh`, `reader_metadata.cc` and `.hh` (decode from the record's tail),
`generation.cc` (`select_entry` reads 512 bytes) and `prepared_reader.cc` (`attach` drops the open):
about 40 sites in 8 source files, and about 60 in 12 test files that name or forge the metadata record
(`test_reader_metadata.cc`, `test_reader_core.cc`, `test_agent_store.cc`, `trusted_records.hh`, ...);
a diff of 300 to 500 lines. Cost: a design review of the record layout first (the quest's contract),
then one round with its own exclusive before/after; greenfield, so no reader of the two-file layout
stays. Most of it is outside this quest's file set (the writer, recovery, names, their tests).
## Plan

Ranked by what each step closes. Gains are estimates from the marks until an exclusive A/A before and
after measures them; each step lands with its own. Status: step 1 done (C2 S1000 met); 2a reverted;
step 2's attribution done (C3 is page-in, not vnodes: "C3's attribution" above);
step 4's probe done (the slow mode is the clock); step 3 built after its design review ("Step 3"
below); step 5 ruled
(D200, no code); step 6 kept on its exclusive before/after ("Step 6" above: C2 S1000 -30 us p50; C2
S4's p99 did not move).

1. Done. C2 S1000 (changed and unchanged, p50 and p99): refresh only what moved. `refresh_locked` carries
   each installed entry whose slot sequence has not moved into the new view as it is (no `find`, so no
   table page reached or hashed), finds and attaches only the moved ones and `want`, and merges into
   the sorted entries instead of sorting. The walk's 0.80 ms becomes a copy of 1,000 entries (tens of
   microseconds): C2 S1000 from 1.13 ms to about 0.35 ms p50, its p99 under 1 ms. It also removes
   S4's sort. It changes the reader's refresh mechanism, so it starts with its lifecycle table in
   `docs/mechanisms/reader-core.md` and a design check; the rule to prove there is that every publish
   that changes, removes or reassigns a namespace moves its slot's sequence, as lookups already trust
   (`core.cc`, the entry's `sequence` check). Files: `src/detent_reader/core.cc`,
   `docs/mechanisms/reader-core.md`.
2. Open. C3 S4 and S1000: overlap the cold reads, no format change. 2a (advice before each fault) won
   nothing; 2b would issue the reads of `.image` and `.read` before either waits. First, the attribution
   `core-pageout` measures: C3 clones the store, so each file is a new vnode as well as uncached data;
   C3p evicts the pages of the same files and keeps their vnodes. C3 minus C3p is the vnode cost, which
   no overlap removes; C3p minus C1 the page-in cost overlap can hide. Advise `change` and `selected` together
   at open (`F_RDADVISE` or `MADV_WILLNEED` on both before the first load; at S1000 the whole 8 KB of
   `change`), and in `attach` open `.image`, `.lease` and `.read` and advise them together before
   reading any, then advise the segment page as soon as the root names it. Expected: two to three of
   the five serial waits overlap, 0.5 to 0.9 ms. Name lookups stay serial, so the step starts with one
   more probe mark between each `openat` and its read to split lookup from data. Files:
   `src/detent_reader/core.cc` (`open_store`, `read_table`), `src/detent_local/generation.cc`
   (`read_table`, `select_entry`), `src/detent_local/prepared_reader.cc` (`attach`),
   `src/detent_local/lazy_page_access.cc`, `src/detent_local/store_table.cc` (`PagedTable::map`).
3. C3: fewer cold files, a format change (design review first, per the quest's contract): the
   192-byte reader metadata (`.read`) in the 320-byte `.image` record, so attach opens one record, not
   two. Expected 0.2 to 0.25 ms (`attach.metadata`). Files: `src/detent_local/generation.cc`,
   `src/detent_local/generation_file_access.hh`, `src/detent_local/prepared_reader.cc` and the
   publisher's writer of the records. With 2 and 3, C3 S4 is about 1.2 to 1.4 ms p50: its CPU alone
   is about 1.0 ms, so C3 is the likely A4 gap unless the cold CPU (system 0.80 ms against C1's
   0.31 ms) also falls.
4. Probed: the slow mode is the CPU's lowest clock state ("Step 4" above); the lever is step 6. C2 S4
   unchanged, p99: first find the slow mode's cause, probe only: tag each C2 record with its
   publish index and whether `collect` preceded it, and time a fixed calibration loop just before the
   read. If it is the clock, the lever is the per-publish fixed path of about 0.45 ms (`store_table`
   84, the three record opens 173, the segment 143 us): cutting 100 to 150 us puts the slow mode
   under 1 ms; step 1 removes `get.refreshed`'s sort, step 3 one record open. Files:
   `docs/perf/last-mile-reads-probe.cc`, then as steps 1 and 3.
5. Ruled (D200): `detent get`'s bar is the in-process read, which C1 and C3 measure; spawn to exit is
   reported beside it. No code. In process it meets the bar resident (0.43 ms) and follows C3 evicted.
   Had the bar included spawn, no step reaches it (`true` alone is 1.93 ms); what remains is the 2.0 ms the
   binary adds over `true` and the 0.1 ms teardown: leave without teardown after the print, then
   split exec with a minimal binary of the same link line before choosing between dead-stripping, a
   smaller text and fewer initialisers. Files: `src/detent_agent/main.cc` and the `detent` target in
   `src/CMakeLists.txt`.
6. C2 unchanged (S4 p99, S1000 p99 margin): a namespace's generations share the segments they both
   reference. A new generation's page table takes the previous generation's mapped segments, each with
   its verified bitmap, and adopts one at its first reference to it instead of opening, checking,
   mapping and hashing it again. Expected: about 100 us off an unchanged read at full clock (the
   second segment's 62 us and the 38 us of re-verifying its pages), so the slow mode falls from about
   1.0 to about 0.8 ms. It adds a mechanism (segments outlive the page table that mapped them), so
   its lifecycle table comes first: `docs/mechanisms/reader-core.md`, "Proposed: segments shared
   across a namespace's generations". Files: `src/detent_local/lazy_page_access.cc` and `.hh`,
   `src/detent_reader/core.cc`, `tests/detent_reader/test_reader_core.cc`.

### Step 3: the reader metadata in the image record (built)

Built at Detent:143ea8e6 after its design review approved it at Detent:e372732b
([`last-mile-step3.md`](../design/last-mile-step3.md)); the store's layout is 4, and any other layout
is refused once and refetched. Measured: C2 S4 (`core-replace`), head against Detent:e372732b in one
exclusive job, 261214-030231-f1f6d2 at Detent:bdac811b (smoke 261213-215004-8588ec, light, exit 0):
unchanged 352 us p50, 948 us p99 against 377 us / 1.03 ms, changed 306 / 828 us against 328 / 906 us.
The p50 moves -25 us (unchanged) and -22 us (changed) but its rounds run +72 to -29 us and +38 to
-43 us: four of six rounds faster, no difference settled beyond the rounds' spread; the p99 differences
(-84 and -77 us) are beyond both A/As (at most 21 us). Against `main` the head's C2 S4 unchanged read
is 921 us p99 ("Release table"), which includes steps 6 and 7. The proposal as reviewed:

- **Today.** A generation's first attach reads two records after its lease: `.image` (the 320-byte
  paged root, whose SHA-256 the table entry carries) in `select_entry`, then `.read` (the 192-byte
  reader metadata: generation id, root checksum, counts, physical bytes) in `PreparedReader::attach`.
  Each is its own name lookup, open, owner, link and ACL check, and data read: `attach.metadata` is
  243 us of C3 S4's 2,028 us (12%), 225 us at S1000, and 35 to 47 us of every C2 read.
- **Proposed.** One record: `.image` holds the root, then the reader metadata (512 bytes). The table
  entry's root checksum still covers the root's 320 bytes alone; the reader checks the metadata
  against the root exactly as now (`metadata.root_checksum == descriptor.checksum`, the counts against
  the root's). The `.read` file goes away; the publisher writes and syncs one file fewer per
  generation, and collection and recovery count one name fewer.
- **Expected.** C3 0.20 to 0.25 ms p50 less (one cold lookup, open and read gone); C2 35 to 47 us.
- **Touches.** The writer (`paged_publication_artifacts.cc`, `agent_store.cc`), the store's census and
  recovery (`disk_store.cc`, `trusted_restart.cc`), the names (`names.hh`), the readers
  (`generation.cc` `select_entry`, `prepared_reader.cc` `attach` and `metadata_ready`), and the image
  extent the record check requires. Greenfield: no reader of the two-file layout remains.
- **Without it.** Plan step 2 can overlap the two reads (advise `.read` before reading `.image`), which
  keeps the second lookup and check but hides most of its device wait.
