# Resource adoption: measured costs

Detent's byte accounting, charged allocation, retirement and `DiskLedger` run on `allocators`.
This file holds the measurements behind that adoption (EX-1, D6, D162).

## D162: the out-of-line hot-path body

D162 takes the `allocators` change "one non-template out-of-line body for the hot paths"
(allocators:1567b18) only if an A/B of allocators' own benches and Detent's accounting hot paths,
at the change (B) against allocators main's line (A, allocators:73baa46), shows no row beyond the
A/A noise. Otherwise the template bodies stay and the numbers are recorded here.

Method: `benchmarks/resource_ab.sh` builds both arms from one Detent commit (Detent:13c4c68e),
then runs 5 rounds in rotating order A, B, A' (A' is A again). Per row, `B/A` is the median of
the per-round ratios; the A/A noise is the largest `|A'/A - 1|`; a row regresses when
`B/A - 1 > noise`. Both halves ran under `exclusive` on the macOS arm64 development machine
(Apple clang, RelWithDebInfo), split to fit the 10-minute bound.

### Verdict

Not taken. Two allocators rows regress beyond their A/A noise, so the template bodies stay and
allocators keeps them (allocators:73baa46; the adopted head allocators:51da477 adds only the
`ReservationBook::recount` order below). The likely cause is the forced call: `noinline` puts a
call on paths the templates inlined, about 1.4 ns on the root admit and 8.8 ns on
`allocate_shared`. It was not separately measured; removing `noinline` would undo the change itself.

### allocators' benches (job 261130-082035-e00abc: AB FAIL, 2 of 29)

| Row | A ns | B ns | B/A | A/A median | A/A noise | Regressed |
|---|---:|---:|---:|---:|---:|---|
| bench: vector<int> n=16 | 12.83 | 12.61 | 1.0071 | 0.9969 | 0.0682 | no |
| bench: vector<int> n=1000 | 1.09 | 1.04 | 0.9908 | 1.0600 | 0.1835 | no |
| bench: vector<int> n=100000 | 0.53 | 0.53 | 1.0000 | 1.0577 | 0.2075 | no |
| bench: vector<string> push_back(&&) n=16 | 81.71 | 79.62 | 0.9851 | 1.0131 | 0.2230 | no |
| bench: vector<string> push_back(&&) n=1000 | 122.46 | 120.74 | 1.0028 | 0.9943 | 0.0255 | no |
| bench: vector<string> push_back(&&) n=20000 | 133.76 | 132.23 | 1.0145 | 1.0047 | 0.0685 | no |
| pool: alloc+free steady (free list) | 0.918 | 1.117 | 1.1160 | 1.0447 | 0.2233 | no |
| pool: alloc+free steady, median of 9 placements | 1.345 | 1.490 | 1.0405 | 0.9978 | 0.0654 | no |
| pool: alloc n=2 then free n, reused | 1.962 | 2.190 | 1.0527 | 1.1347 | 0.3349 | no |
| pool: alloc n=1000 then free n, reused | 2.351 | 2.521 | 1.0723 | 1.0149 | 0.1324 | no |
| pool: alloc n=100000 then free n, reused | 2.932 | 3.086 | 1.0723 | 0.9855 | 0.1816 | no |
| pool: fresh pool, alloc n=1000 | 3.000 | 3.389 | 1.1622 | 1.0367 | 0.1704 | no |
| pool: fresh pool, alloc n=100000 | 2.325 | 2.748 | 1.1654 | 1.0146 | 0.2471 | no |
| pool: alloc n=100000, free in random order | 13.921 | 14.744 | 1.0467 | 1.0251 | 0.2455 | no |
| pool: control std::allocator alloc+free steady | 37.255 | 38.065 | 1.0495 | 1.0068 | 0.0885 | no |
| **resources: admit+release root** | **21.704** | **23.102** | **1.0854** | 0.9823 | **0.0291** | **yes** |
| resources: admit+release depth 8 | 87.312 | 89.851 | 1.0291 | 0.9941 | 0.0308 | no |
| resources: charged allocate+deallocate int | 57.336 | 60.464 | 1.0478 | 0.9915 | 0.0901 | no |
| resources: charged allocate+deallocate 48 B | 56.849 | 60.352 | 1.0545 | 1.0053 | 0.1055 | no |
| **resources: allocate_shared int** | **138.977** | **147.778** | **1.0471** | 0.9955 | **0.0114** | **yes** |
| resources: pmr allocate+deallocate 64 B | 66.519 | 67.544 | 1.0385 | 0.9838 | 0.0586 | no |
| resources: paged storage 512 B, 64 KiB pages | 59.692 | 52.018 | 0.8595 | 0.8896 | 0.3428 | no |
| resources: admit+release root, 2 threads | 96.074 | 102.291 | 1.0426 | 1.1015 | 0.4497 | no |
| resources: charged allocate+deallocate 48 B, 2 threads | 115.512 | 115.161 | 1.0018 | 0.9884 | 0.0537 | no |
| resources: admit+release root, 4 threads | 109.472 | 104.948 | 0.9605 | 0.9315 | 0.1010 | no |
| resources: charged allocate+deallocate 48 B, 4 threads | 134.535 | 134.519 | 0.9847 | 0.9509 | 0.0673 | no |
| tracked: new+delete small, 1 thread | 58.945 | 58.109 | 0.9734 | 1.0035 | 0.0845 | no |
| tracked: new+delete small, 4 threads | 87.846 | 79.632 | 0.8994 | 0.9465 | 0.1570 | no |
| tracked: new+delete small, 8 threads | 89.251 | 82.525 | 0.9127 | 0.9779 | 0.1045 | no |

The tracked rows are Xapiand's (msg-409): global `operator new`/`delete` under
`ALLOCATORS_TRACKED_MEM`, many small allocations from several threads. None regresses.

### Detent's accounting hot paths (job 261130-082037-55c841: AB FAIL, 1 of 9)

| Row | A ns | B ns | B/A | A/A median | A/A noise | Regressed |
|---|---:|---:|---:|---:|---:|---|
| ownership: account-construction | 52.087 | 51.520 | 0.9702 | 1.0308 | 0.2015 | no |
| ownership: root-admission | 25.523 | 21.298 | 0.8345 | 0.9973 | 0.2666 | no |
| ownership: depth-eight-admission | 94.474 | 92.555 | 0.9833 | 0.9645 | 0.3321 | no |
| ownership: shared-control | 148.979 | 150.357 | 1.0430 | 1.0449 | 0.1358 | no |
| ownership: overaligned-pmr | 85.781 | 79.042 | 0.9369 | 0.9561 | 0.1380 | no |
| ownership: single-page-arena | 90.006 | 98.814 | 1.0237 | 0.9943 | 0.1714 | no |
| retirement: creation per owner | 130.251 | 138.270 | 1.0561 | 1.0369 | 0.3522 | no |
| retirement: release per owner | 1070.243 | 1150.308 | 0.9807 | 1.0117 | 0.2327 | no |
| retirement: drain per owner | 0.136 | 0.115 | 1.4759 | 0.6191 | 0.4647 | yes (see below) |

The drain row's verdict carries no information. It measures 0.1 ns per owner, below one cycle,
so the whole drain is a few timer ticks. Its A/A disagrees with itself: the median `A'/A` is
0.62 and the noise 0.46, so A alone moves by up to 46 percent between rounds. B's median time is
lower than A's (0.115 against 0.136 ns) while the median of the per-round ratios is 1.48: the
ratio is dominated by which round lands on a tick. The row is below its own A/A resolution and
does not decide D162 (lead ruling, 2026-11-30): the two allocators rows alone take the "otherwise"
branch. Scaling the drain to more owners is a follow-up.

An earlier `strict` run of all 38 rows (job 261125-051931-4c08af, 7 regressed) ran beside 22
light holds and is superseded by these `exclusive` halves.

## A7: resident-data first reads (job 261130-185529-e8fcb3: PASS)

`resource_qualification.sh first-read` under `exclusive`, thermally gated and unthrottled, at
Detent:ff814541 (the final head) on the x86_64 development machine: six rotated rounds of main,
branch and main again, 200 reads each (1,200 samples per arm). A cell passes when the median paired
difference (branch minus main, over the six round medians) lies within the A/A band (the largest
`again - main`). Times in microseconds.

| Program | Namespaces | Median main | Median branch | p99 main | p99 branch | Under 1 ms main / branch | Paired shift | A/A band | Pass |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| first_read_core | 1 | 587.0 | 569.7 | 878.4 | 912.5 | 1196 / 1193 | -15.5 | 44.5 | yes |
| first_read_core | 1000 | 1198.8 | 1231.8 | 1701.4 | 1767.7 | 65 / 4 | +38.7 | 224.3 | yes |
| first_read_phases | 1 | 596.5 | 609.3 | 816.9 | 1108.8 | 1196 / 1182 | +23.5 | 39.9 | yes |
| first_read_phases | 1000 | 1174.3 | 1147.5 | 1848.3 | 1911.8 | 17 / 23 | -4.2 | 90.9 | yes |

The sub-millisecond target holds at one namespace in both arms. At 1,000 namespaces both arms
exceed 1 ms at the median, main as well as the branch; the adoption adds no measurable cost there.
The tightest cell is first_read_phases at one namespace: the shift is +23.5 against a band of 39.9
(59 percent of it), and the branch's p99 is 292 higher than main's. Every shift is inside its band,
and the A/A rows move as much as the arms do (core at 1,000 namespaces: main to again, -102).

The head differs from allocators:73baa46 (the A/B baseline) only in `ReservationBook::recount`,
which only `DiskLedger::observe` calls, in the agent store's writes; no first read calls it. An
earlier run at Detent:4b6dca63 (job 261130-103622-f7694b) passed too, and a run at Detent:7fb1663e
(job 261130-134428-134b7b) passed while the CPU was throttled; both are superseded by this run.

## A13/A14: costs (job 261130-185531-3e1b1c)

`resource_qualification.sh costs` under `exclusive`, thermally gated and unthrottled, at
Detent:ff814541 (the final head): five rotated rounds of main, branch and main again; each value is
the median over rounds. A/A is `again / main`.

Footprint (bytes, blocks; 4,096 accounts with one charge each):

| Row | Main | Branch | Branch/main |
|---|---:|---:|---:|
| account handle | 48 | 16 | 0.33 |
| charge | 16 | 24 | 1.50 |
| page header | 48 | 48 | 1.00 |
| allocator header | 32 | 32 | 1.00 |
| paged storage (arena) | 72 | 80 | 1.11 |
| owned buffer (review probe, not in this job) | 120 | 128 | 1.07 |
| live heap blocks, 4,096 accounts | 4,096 | 8,192 | 2.00 |
| live heap bytes, 4,096 accounts | 327,680 | 524,288 | 1.60 |
| residual blocks and bytes after release | 0 | 0 | |

An account is two heap blocks on the branch, the 16 B handle and the shared state that its charges
and paged storage also hold, against one 80 B block on main. Admitted heap stays apart from RSS,
mappings and allocator overhead in both.

Hot paths (ns per operation):

| Row | Main | Branch | Branch/main | A/A |
|---|---:|---:|---:|---:|
| account construction | 1.42 | 62.12 | **43.83** | 1.23 |
| root admission | 15.49 | 24.44 | **1.58** | 1.03 |
| depth-eight admission | 88.55 | 104.15 | **1.18** | 0.94 |
| shared control | 146.80 | 156.03 | 1.06 | 1.02 |
| overaligned PMR | 76.40 | 85.10 | 1.11 | 1.14 |
| single-page arena | 67.42 | 93.28 | **1.38** | 1.05 |

Account construction is +60.7 ns, one heap allocation for the shared state where main built the
account in place; D167 accepts that cost in 23.8 to 95.2 ns (PLAN.md). The single-page arena is
1.38 times main (D168). Overaligned PMR is +8.7 ns, but its A/A is 1.14, so it is inside the noise;
shared control is +9.2 ns (1.06) at A/A 1.02, a small shift outside the follow-up's four rows.

Retirement (100,000 owners, all destroyed; nothing remains):

| Row | Main | Branch | Branch/main | A/A |
|---|---:|---:|---:|---:|
| creation, s | 0.01305 | 0.01314 | 1.01 | 1.01 |
| release, s | 0.1026 | 0.1083 | 1.06 | 1.03 |
| drain, s | 0.0000143 | 0.0000133 | 0.93 | 0.68 |
| CPU, s | 0.2032 | 0.2140 | 1.05 | 1.04 |
| fixed heap, B | 432 | 432 | 1.00 | |
| peak, B | 8,800,352 | 8,800,352 | 1.00 | |

The drain row is below its own A/A resolution, as in D162. Release is 5.6 percent slower on the
branch against an A/A of 3.0 percent, and CPU 5.3 percent against 3.8 percent: about 5.7 ms of 103
ms, 11 ms of 203 ms, at 100,000 owners; neither is attributed here.

Authority durable acknowledgment (A14 timing):

| Row | Main | Branch | Branch/main | A/A |
|---|---:|---:|---:|---:|
| ack, ms per transaction | 2.062 | 2.045 | 0.99 | 0.99 |
| CPU, ms per transaction | 0.0839 | 0.0838 | 1.00 | 1.04 |
| load, ms | 610.4 | 615.7 | 1.01 | 1.01 |
| checkpoint, ms | 182.0 | 167.1 | 0.92 | 0.99 |
| peak RSS, B | 31,010,816 | 31,215,616 | 1.01 | 1.02 |

Losing cases: account construction (+60.7 ns), root admission (+8.9 ns), depth-eight admission
(+15.6 ns) and the single-page arena (+25.9 ns), plus one extra heap block and 48 B per account
(8,192 blocks and 524,288 B against 4,096 and 327,680 at 4,096 accounts). They are attributed and
recovered in the follow-up quest resource-admission-cost (Detent:cdec781f). Acknowledgment timing and
retirement are unchanged within the A/A. Earlier runs at Detent:4b6dca63 (job 261130-103624-2ea935)
and Detent:7fb1663e (job 261130-134431-65b2ea, throttled) are superseded by this one.
