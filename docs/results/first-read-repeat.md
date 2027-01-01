# First-read repeatability on main (RC-2, reader.md T2)

Measures whether main's fresh-process first read with resident data repeats below 1 ms, with no code
change. Driver: `docs/perf/first-read-repeat.py`. It reuses the first-read gate's programs, stores
and toolchain checks (`docs/perf/first-read-gate.md`) and times main's reader core alone.

## What it times

Each sample is one process, `first_read_core --core DIR NAME EXPECTED`
(`tests/detent_system/first_read_phases.cc`), timed with `steady_clock` from `detent_open` entry to
the first checked value. Process launch and dynamic loading are excluded. Each sample prints its
phases (open, lookup) with wall time, user and system CPU and minor faults.

A run does the following:

1. It clones the cell's store with `cp -c`.
2. For a running cell, it starts the test writer's publisher over the clone: a one-knob delta every
   20 ms, collected every 16 publications, to `n0` (`first_read_phases --publish`) or to the 5M
   store's `primary` (`--publish-into`). The run records the publisher's CPU time.
3. It reads every store file into the page cache, so the data is resident.
4. It starts five warmup processes, then takes 200 samples over 40 keys in turn.

Per run, it reports the count below 1 ms (strictly), the median, the nearest-rank p99 (the 198th of
200), the maximum, each phase's median, and the five slowest samples with their phases (every
sample at or over 1 ms when more miss). `first-read-repeat.py selftest` checks that counting rule
on fixed numbers.

Each job is one cell, two runs back to back: an A/A pair at one commit, whose difference (second
minus first) is the cell's noise floor. Five jobs per cell give ten runs.

## The stores

`first-read-repeat.py prepare OUT 10k 5m` builds the tree with Homebrew LLVM 23.1.2, Release,
`DETENT_READ_COUNTERS=OFF` and the SDK named by LLVM's config file, checks the CMake cache for each,
and adds its targets through `CMAKE_PROJECT_detent_INCLUDE`, so no tree file is edited.

- 10k: the gate's stores, 10,000 int knobs `n<i % N>:k<i>` = 3i + 1 plus `n0:tick`, for N = 1 and
  1,000, written by `first_read_phases --generate`.
- 5m: the `5000000-restore-r12` records. The r12 store directory no longer exists; its records are
  the pinned corpus `.scratch/dense/corpus-5m.bin` (SHA-256 `bb87ae5d...52bc835`), extracted from
  `5000000-restore-r12/agent-0/generations` by `docs/design/dense-pages-model.py`. prepare checks
  the hash, converts the bodies to main's varint body (`docs/perf/one-knob-type-corpus.py`) and
  exports one namespace, `primary`, with main's `first_read_export`. The 40 keys are integer knobs
  without overrides, sampled from the corpus with seed `0x524541444552`.

## How to run it

```sh
campaign job submit --quest rc2-first-read-repeat --for A1,A3 --level strict --minutes 10 --env REPEAT=1 \
  --build '/usr/local/bin/python3 -I docs/perf/first-read-repeat.py prepare .scratch/first-read-repeat 10k' \
  -- /usr/local/bin/python3 -I docs/perf/first-read-repeat.py measure .scratch/first-read-repeat stopped:1
```

`REPEAT` only separates the five jobs of a cell. `first-read-repeat.py report LOG...` turns the
jobs' `REPEAT cell` lines into the table's rows.

## Results

Two rounds of the same twenty 10K cell jobs, strict, each job an A/A pair (two runs back to back), so
each cell has ten runs of 200 samples per round. Times in us; p50, p99 and max are ranges over the
ten runs; the A/A columns are the absolute difference between the two runs of a job (median, with the
max over the five pairs in parentheses). Total: 15,994 of 16,000 samples below 1 ms, and p99 below
1 ms in 79 of 80 runs. Both misses of the rule are one stall each, below.

Round 1, at 6ce44687:

| Cell | Runs | Below 1 ms (min/max of 200) | p50 | p99 | max | A/A p50 | A/A p99 |
|---|---|---|---|---|---|---|---|
| stopped:1 | 10 | 200/200 | 352-472 | 509-712 | 605-804 | 49 (113) | 62 (113) |
| running:1 | 10 | 200/200 | 338-494 | 496-763 | 510-927 | 83 (115) | 101 (239) |
| stopped:1000 | 10 | 199/200 | 340-431 | 476-873 | 509-1,128 | 11 (37) | 59 (353) |
| running:1000 | 10 | 200/200 | 340-446 | 513-700 | 559-899 | 70 (101) | 78 (155) |

Round 2, at f77b8617 (the probe fix; the reader code is unchanged):

| Cell | Runs | Below 1 ms (min/max of 200) | p50 | p99 | max | A/A p50 | A/A p99 |
|---|---|---|---|---|---|---|---|
| stopped:1 | 10 | 195/200 | 331-463 | 469-3,710 | 484-16,736 | 96 (113) | 49 (3,050) |
| running:1 | 10 | 200/200 | 332-480 | 492-718 | 522-905 | 95 (136) | 136 (219) |
| stopped:1000 | 10 | 200/200 | 346-474 | 513-662 | 564-854 | 13 (80) | 40 (58) |
| running:1000 | 10 | 200/200 | 335-440 | 479-671 | 525-869 | 6 (25) | 87 (192) |

Round 1 missed 1 ms once in 8,000 samples (stopped:1000, job 261229-200355-c8de18 run 2, 1,128 us:
open 788 us with system 514 us, the cell's open median 232 us at the same 41 faults). Round 2 missed
five times in 8,000, all in one run: stopped:1 job 261229-224433-f6340c run 1 (195/200, p99 3,709 us,
max 16,736 us); its second run was 200/200. The other 39 runs of round 2 hit 200/200. The five
slowest samples of that run (us; CPU is user plus system):

| Total | Open wall / CPU / faults | Lookup wall / CPU / faults |
|---|---|---|
| 16,736 | 16,478 / 438 / 50 | 258 / 259 / 31 |
| 6,521 | 6,325 / 333 / 44 | 197 / 194 / 31 |
| 3,710 | 3,399 / 447 / 44 | 311 / 312 / 31 |
| 2,262 | 297 / 299 / 37 | 1,965 / 309 / 36 |
| 2,126 | 1,942 / 286 / 37 | 184 / 184 / 27 |

The run's medians are open 256 us wall at 248 us CPU and 37 faults, lookup 180 us at 178 us CPU and
27 faults. The slow phases keep the median CPU time (286-447 us for open, 309 us for lookup) and
within 13 faults of the median, while their wall time is 8-64x longer in open and 11x in lookup: the
process was off the CPU, a stall, not extra work. Round 1's miss has the same shape.

Jobs, round 1 (prefix 261229-20, at 6ce44687): stopped:1 0247-b7a531 0253-f675e0 0258-0f86d1
0304-6b8bbc 0310-5f16d0; running:1 0315-97c3d6 0320-6a02cb 0325-45c986 0330-5f2fd2 0335-bdf343;
stopped:1000 0340-76387f 0345-2f4a12 0350-48dae7 0355-c8de18 0400-a3b1c8; running:1000 0405-059420
0410-37d047 0416-0a1d64 0422-389938 0427-e1db53. Round 2 (prefix 261229-22, at f77b8617): stopped:1
4430-1e2fb1 4433-f6340c 4437-1b5237 4441-7a32cf 4445-3c71ed; running:1 4449-9242e6 4452-0eeee6
4455-42a770 4458-a94e16 4503-0dcd72; stopped:1000 4507-286734 4513-0ba190 4516-d80de2 4518-970d1e
4521-5f954a; running:1000 4410-60482a 4523-469e54 4526-e7b16f 4528-6fded5 4531-018edd. Selftests:
261229-200241-0d8694 and 261229-224427-542c41. The 5M cells moved to rc2-first-read-5m (A2).

The gate profile (A4), stopped, 1 and 1,000 namespaces: job 261230-014826-21b4ed at the head (and
261229-213659-ac254b before it). Every mark's median and p90 is under 160 us (largest: trust_walk,
p90 153 us at 1 namespace and 155 us at 1,000); open and lookup medians are 252 and 163 us (1
namespace) and 237 and 129 us (1,000), p99 636 and 696 us. No phase has a millisecond tail in the
profile, so the 2-17 ms samples above are not a slow phase.

### At the landed merge (f350c503)

Merging main brought in a test-library change, so every repeat ran again at
f350c5035f91 (each job below is the rerun of its round-2 job, same cell and repeat).

| Cell | Repeat | Job | Below 1 ms | p50 us | p99 us | Max us |
|---|---|---|---|---|---|---|
| running:1 | 1a | 261230-025617-215f15 | 200/200 | 341 | 499 | 598 |
| running:1 | 1b | 261230-025617-215f15 | 200/200 | 428 | 499 | 544 |
| running:1 | 2a | 261230-025618-b491fd | 200/200 | 332 | 598 | 800 |
| running:1 | 2b | 261230-025618-b491fd | 200/200 | 429 | 606 | 625 |
| running:1 | 3a | 261230-025619-5a0f43 | 200/200 | 343 | 553 | 673 |
| running:1 | 3b | 261230-025619-5a0f43 | 200/200 | 339 | 570 | 708 |
| running:1 | 4a | 261230-025620-f6c4f4 | 200/200 | 336 | 578 | 673 |
| running:1 | 4b | 261230-025620-f6c4f4 | 200/200 | 342 | 478 | 772 |
| running:1 | 5a | 261230-025621-3df1df | 200/200 | 437 | 602 | 617 |
| running:1 | 5b | 261230-025621-3df1df | 200/200 | 467 | 567 | 726 |
| running:1000 | 1a | 261230-025626-1e2470 | 200/200 | 432 | 493 | 548 |
| running:1000 | 1b | 261230-025626-1e2470 | 200/200 | 433 | 488 | 697 |
| running:1000 | 2a | 261230-025627-32f905 | 200/200 | 432 | 488 | 514 |
| running:1000 | 2b | 261230-025627-32f905 | 200/200 | 432 | 480 | 517 |
| running:1000 | 3a | 261230-025628-88270d | 200/200 | 476 | 756 | 812 |
| running:1000 | 3b | 261230-025628-88270d | 181/200 | 430 | 6087 | 8036 |
| running:1000 | 4a | 261230-025629-f2febb | 200/200 | 422 | 511 | 698 |
| running:1000 | 4b | 261230-025629-f2febb | 200/200 | 353 | 610 | 812 |
| running:1000 | 5a | 261230-025611-1b1162 | 200/200 | 405 | 546 | 585 |
| running:1000 | 5b | 261230-025611-1b1162 | 200/200 | 384 | 513 | 632 |
| stopped:1 | 1a | 261230-025612-cbc57a | 200/200 | 386 | 564 | 606 |
| stopped:1 | 1b | 261230-025612-cbc57a | 200/200 | 365 | 499 | 552 |
| stopped:1 | 2a | 261230-025613-6e42d0 | 200/200 | 337 | 488 | 635 |
| stopped:1 | 2b | 261230-025613-6e42d0 | 200/200 | 446 | 494 | 502 |
| stopped:1 | 3a | 261230-025614-0fe4de | 200/200 | 346 | 601 | 643 |
| stopped:1 | 3b | 261230-025614-0fe4de | 200/200 | 416 | 642 | 670 |
| stopped:1 | 4a | 261230-025615-009758 | 200/200 | 379 | 662 | 676 |
| stopped:1 | 4b | 261230-025615-009758 | 200/200 | 437 | 496 | 521 |
| stopped:1 | 5a | 261230-025616-2d730b | 200/200 | 337 | 672 | 921 |
| stopped:1 | 5b | 261230-025616-2d730b | 200/200 | 431 | 548 | 667 |
| stopped:1000 | 1a | 261230-025622-5c8551 | 200/200 | 423 | 475 | 487 |
| stopped:1000 | 1b | 261230-025622-5c8551 | 200/200 | 413 | 480 | 485 |
| stopped:1000 | 2a | 261230-025622-eb3025 | 200/200 | 358 | 587 | 676 |
| stopped:1000 | 2b | 261230-025622-eb3025 | 200/200 | 378 | 680 | 841 |
| stopped:1000 | 3a | 261230-025623-b5d93f | 200/200 | 326 | 607 | 877 |
| stopped:1000 | 3b | 261230-025623-b5d93f | 200/200 | 330 | 593 | 710 |
| stopped:1000 | 4a | 261230-025624-601e8d | 200/200 | 434 | 505 | 569 |
| stopped:1000 | 4b | 261230-025624-601e8d | 200/200 | 433 | 497 | 623 |
| stopped:1000 | 5a | 261230-025625-88e127 | 200/200 | 432 | 482 | 557 |
| stopped:1000 | 5b | 261230-025625-88e127 | 200/200 | 442 | 565 | 581 |

7,981 of 8,000 samples below 1 ms; p99 below 1 ms in 39 of 40 runs; p50 326-476 us, p99
475-756 us in those 39. The miss is running:1000 repeat 3, second run (181/200, p99 6,087 us,
max 8,036 us). It is a stall like round 2's: its slowest samples spend 290-444 us of CPU in
open (median 286) at the median 41-50 faults, while their wall time is 2.5-7.8 ms.


### At the second landed merge (54f8f679)

Main gained the S9.1 image writer's code, so every repeat ran again at 54f8f679b35d.

| Cell | Repeat | Job | Below 1 ms | p50 us | p99 us | Max us |
|---|---|---|---|---|---|---|
| running:1 | 1a | 261230-065724-7bd2c1 | 200/200 | 430 | 581 | 638 |
| running:1 | 1b | 261230-065724-7bd2c1 | 200/200 | 337 | 524 | 815 |
| running:1 | 2a | 261230-065724-0664b1 | 200/200 | 372 | 603 | 732 |
| running:1 | 2b | 261230-065724-0664b1 | 200/200 | 449 | 701 | 748 |
| running:1 | 3a | 261230-065725-0824ed | 200/200 | 385 | 511 | 725 |
| running:1 | 3b | 261230-065725-0824ed | 200/200 | 458 | 510 | 596 |
| running:1 | 4a | 261230-065726-675d8d | 200/200 | 344 | 565 | 636 |
| running:1 | 4b | 261230-065726-675d8d | 200/200 | 442 | 579 | 848 |
| running:1 | 5a | 261230-065726-2bbe83 | 200/200 | 346 | 540 | 561 |
| running:1 | 5b | 261230-065726-2bbe83 | 200/200 | 456 | 564 | 612 |
| running:1000 | 1a | 261230-065730-0b0d2b | 200/200 | 382 | 721 | 865 |
| running:1000 | 1b | 261230-065730-0b0d2b | 200/200 | 346 | 629 | 849 |
| running:1000 | 2a | 261230-065731-574199 | 200/200 | 342 | 555 | 715 |
| running:1000 | 2b | 261230-065731-574199 | 200/200 | 337 | 751 | 929 |
| running:1000 | 3a | 261230-065732-736159 | 200/200 | 460 | 637 | 681 |
| running:1000 | 3b | 261230-065732-736159 | 200/200 | 349 | 697 | 712 |
| running:1000 | 4a | 261230-065733-f73e60 | 199/200 | 393 | 676 | 1978 |
| running:1000 | 4b | 261230-065733-f73e60 | 199/200 | 421 | 808 | 1715 |
| running:1000 | 5a | 261230-065720-e14ae3 | 200/200 | 322 | 429 | 530 |
| running:1000 | 5b | 261230-065720-e14ae3 | 200/200 | 324 | 539 | 800 |
| stopped:1 | 1a | 261230-065720-823d78 | 200/200 | 331 | 545 | 771 |
| stopped:1 | 1b | 261230-065720-823d78 | 200/200 | 431 | 478 | 512 |
| stopped:1 | 2a | 261230-065721-73b24f | 200/200 | 332 | 500 | 624 |
| stopped:1 | 2b | 261230-065721-73b24f | 200/200 | 438 | 543 | 688 |
| stopped:1 | 3a | 261230-065722-bdd97f | 200/200 | 334 | 473 | 522 |
| stopped:1 | 3b | 261230-065722-bdd97f | 200/200 | 436 | 529 | 617 |
| stopped:1 | 4a | 261230-065723-67e0b3 | 200/200 | 421 | 598 | 897 |
| stopped:1 | 4b | 261230-065723-67e0b3 | 200/200 | 387 | 628 | 763 |
| stopped:1 | 5a | 261230-065723-825902 | 200/200 | 437 | 501 | 609 |
| stopped:1 | 5b | 261230-065723-825902 | 200/200 | 462 | 679 | 716 |
| stopped:1000 | 1a | 261230-065727-190aae | 200/200 | 337 | 705 | 831 |
| stopped:1000 | 1b | 261230-065727-190aae | 200/200 | 340 | 555 | 693 |
| stopped:1000 | 2a | 261230-065728-ce66c2 | 200/200 | 348 | 482 | 611 |
| stopped:1000 | 2b | 261230-065728-ce66c2 | 199/200 | 326 | 660 | 1102 |
| stopped:1000 | 3a | 261230-065728-49aea6 | 200/200 | 326 | 497 | 572 |
| stopped:1000 | 3b | 261230-065728-49aea6 | 200/200 | 401 | 596 | 666 |
| stopped:1000 | 4a | 261230-065729-24242d | 200/200 | 336 | 542 | 741 |
| stopped:1000 | 4b | 261230-065729-24242d | 200/200 | 327 | 576 | 577 |
| stopped:1000 | 5a | 261230-065730-9ede83 | 200/200 | 381 | 584 | 879 |
| stopped:1000 | 5b | 261230-065730-9ede83 | 200/200 | 424 | 484 | 523 |

7,997 of 8,000 samples below 1 ms; p99 below 1 ms in 40 of 40 runs; p50 322-462 us, p99
429-808 us. Three single samples are over 1 ms (1,102-1,978 us), in stopped:1000 repeat 2 and
running:1000 repeat 4.

All four rounds: 31,972 of 32,000 samples below 1 ms, p99 below 1 ms in 158 of 160 runs.

## 5M (rc2-first-read-5m)

The pinned 5M corpus exported as one table entry per namespace (D8): 5,099,900 records in
1,000 namespaces. A1: job 261230-111627-8476ac reads sampled keys of every namespace by value.
Strict runs at 05de4b219c6d, 200 fresh reads each (A2), the slowest samples' phases in each log (A3):

| Cell | Repeat | Job | Below 1 ms | p50 us | p99 us | Max us |
|---|---|---|---|---|---|---|
| 5m-running | 1a | 261230-111548-1cbcf8 | 198/200 | 565 | 916 | 1175 |
| 5m-running | 1b | 261230-111548-1cbcf8 | 200/200 | 595 | 796 | 984 |
| 5m-running | 2a | 261230-111555-cb8293 | 196/200 | 641 | 1223 | 2665 |
| 5m-running | 2b | 261230-111555-cb8293 | 199/200 | 588 | 987 | 1444 |
| 5m-running | 3a | 261230-111603-c7f352 | 198/200 | 522 | 927 | 1060 |
| 5m-running | 3b | 261230-111603-c7f352 | 199/200 | 491 | 784 | 1024 |
| 5m-running | 4a | 261230-111610-7a239b | 200/200 | 506 | 823 | 993 |
| 5m-running | 4b | 261230-111610-7a239b | 200/200 | 504 | 846 | 901 |
| 5m-running | 5a | 261230-111619-3a946b | 199/200 | 626 | 875 | 1011 |
| 5m-running | 5b | 261230-111619-3a946b | 200/200 | 624 | 775 | 839 |
| 5m-stopped | 1a | 261230-111517-54dbd6 | 200/200 | 601 | 874 | 906 |
| 5m-stopped | 1b | 261230-111517-54dbd6 | 199/200 | 502 | 918 | 1003 |
| 5m-stopped | 2a | 261230-111525-e513a5 | 199/200 | 574 | 883 | 1114 |
| 5m-stopped | 2b | 261230-111525-e513a5 | 200/200 | 624 | 790 | 918 |
| 5m-stopped | 3a | 261230-111531-1e1cbb | 200/200 | 577 | 731 | 791 |
| 5m-stopped | 3b | 261230-111531-1e1cbb | 200/200 | 520 | 919 | 975 |
| 5m-stopped | 4a | 261230-111536-9a3bf3 | 199/200 | 498 | 715 | 1166 |
| 5m-stopped | 4b | 261230-111536-9a3bf3 | 200/200 | 517 | 786 | 952 |
| 5m-stopped | 5a | 261230-111542-d501f3 | 199/200 | 521 | 983 | 1081 |
| 5m-stopped | 5b | 261230-111542-d501f3 | 200/200 | 505 | 942 | 989 |

Publisher stopped: 1,996 of 2,000 samples below 1 ms; p99 below 1 ms in 10 of 10 runs; p50
498-624 us, p99 715-983 us. Publisher running: 1,989 of 2,000 below 1 ms; p99 below 1 ms in 9
of 10 runs; p50 491-641 us, p99 775-987 us in those 9, and 1,223 us in running repeat 2a.

At 5M the tail is work, not stalls: in 261230-111555-cb8293 the slowest samples spend 617-776
us of CPU in lookup against a median of 376, with up to 53 faults against 36 (one 2,665 us
sample adds a 1.8 ms stall to that). p50 is about 0.1-0.2 ms above the 10K cells' and p99 sits
at 0.7-1.0 ms, so the 1 ms p99 bound holds at 5M with little margin.
