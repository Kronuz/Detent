# journal-turnlog-shrink review: design

Commit: journal:32dd4f387bbb
Verdict: APPROVE
Date: 2026-12-26

This round reviews the lead's converge ruling (architecture review Detent:7f7776ad) at
journal:32dd4f3. The ruling says a turn at a stable group count allocates nothing once warm, on
every supported standard library, so the bound is 0. The code under review is journal:3b94359
(begin_segment keeps the filled segment's writer in `readers_`) and journal:32dd4f3 (the test checks
0 at forwarding starts and 0 elsewhere). The code and the 0 bound hold. The ruling's stated
descriptor cost does not hold: it is one descriptor per data segment, and forwarding lag pushes the
count past retain_segments (D1, not blocking: the lead or owner decides the cost).

## Evidence I relied on

- 261226-160433-1ff137 (libc++, Release): forwarding_starts_reuse_copies shows 0 allocations at
  8/42/4/31 starts and 0 on the other non-rotating turns, in all four cases. steady_turns_allocate_nothing
  is 0 at 8 and 64 groups, and the pool value tests pass.
- 261226-160446-a1a122 (g++-16, libstdc++): forwarding is 0/0 in all four cases, steady turns are 0,
  and spare_ring_steady is flat (7719..7719 and 7743..7743 B). This covers the "every library" part
  of the ruling for each turn-path site it names.
- 261226-160440-4d9628, fails-without at mutant 8c0419f. I checked that its diff against 32dd4f3 is
  exactly the two begin_segment lines (turn_log.h:467-468). It fails for the right reason: 5 FAIL
  lines, the start and elsewhere checks only. The counts are 16/84/8/62 at starts (2 per start, main's
  libc++ figure) and 66 elsewhere, which is the N3 count main's reader() opens make.
- CI 52015484751 at 32dd4f3: linux-x86_64-gcc, linux-x86_64-clang, linux-arm64-gcc, asan-ubsan, tsan,
  freebsd and macos-x86_64 succeeded. macos-arm64 was still queued when I read it, and the run had not
  finished.
- 261226-160451-fe589e (A3) and 261226-161133-ce91cb (park_count) passed. Suite d3ef46 and its rerun
  60fe68 are not mine to judge (the lead's brief).

## What I checked myself

Scripts are in `.scratch/detent/review-journal-turnlog-shrink-design/`: `readers.cc`, the
`readers` targets in `CMakeLists.txt`, and `run_readers.sh [case]`. The runner builds the probe
twice: once at the checkout, and once against a copy of its headers with begin_segment's
`try_emplace` line removed (the open-reader mutant). It counts real descriptors with `fcntl` over
PosixIO.

- **261226-170653-707d87 (descriptors, final; passes at head).** Over 2,000 turns at retain 2 and
  retain 4, with a `live()` of a hot group every 97 rounds and an evict plus restore of a cold group
  every 151:
  - Open descriptors minus data segments stay in [0, 2] (spares + a `live()` reader of the segment
    being written). On every turn that begins a segment the difference is exactly 0.
  - The most descriptors are 4 and 5, the same before and after round 1,000, so the count does not
    grow.
  - 306 and 292 segments are released, and 0 descriptors are left after the log closes.
  - The mutant falls to -2 and -4 (it opens only what it reads).
  - Earlier runs 261226-164552-cda49d and 261226-170509-4b81a3 failed two over-strict checks of mine.
    Root causes:
    1. "No growth" took its maximum after the round's `live()`, which counts that call's second
       reader. Measured before it, the count is flat.
    2. "Rotating" included turns that only reclaimed, while a `live()` reader of the current segment
       was still open. The mutant shows the same 2.
    Both checks pass as fixed in 707d87. Neither is a defect.
- **cda49d `reopen` (passes).** I closed and reopened a log twice with 4 segments found at
  recovery. Non-rotating turns allocate on 4 turns while a found segment is the oldest (212 and 214
  allocations: the fresh process's pools plus the found segments' first opens, last at round 14). After
  that, 0 allocations in 600 turns. The exclusion is once per found segment per process.
- **cda49d `regrow` (passes; see D2).** 80 groups halve to 40 by forget, then hold at 40. Each of 3
  cycles spends 2 allocations on 2 non-rotating turns within 11 to 17 turns, then 0. Back at 80
  groups there are 0 allocations past the first 100 turns. The count is bounded and does not drift.
- **cda49d `lag` (D1).** Retain 2, 1 spare, and 300 cold groups x 300 B (about 3 segments of live
  bytes), forwarded at 600 B per turn. Rounds 500 to 1,499 hold 26 data segments, and the head holds
  26 descriptors against the mutant's 2.
- **Code read** (turn_log.h at 32dd4f3):
  - `try_emplace` (:468) moves nothing when a `live()` reader already holds the segment, so
    `file_ = spares_.pop_front()` (:469) closes the writer. There is one descriptor per segment either
    way, as 707d87 shows.
  - `reclaim` erases the reader before it renames or removes the file (:435).
  - `Forward::open` (:418) holds `File&` into a `std::map` node, and inserting another node does not
    move it. forward_slice never copies from `segment_` (:390), so a rotation inside `encode` (:484)
    never touches a file that forwarding reads.
  - The writer is opened read-write: `create_exclusive` and `open_existing` use O_RDWR
    (completion posix.h:463), and MemoryIO shares the inode.
  - `readers_` has no other user (:435, :451, :468).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | no | gap | this branch | The ruling's kept cost, "up to 4 extra descriptors per TurnLog (16,384 at 4,096 loops)", holds only while a loop's data segments stay within retain_segments + 1. 3b94359 keeps one descriptor per data segment until reclaim. When live bytes or the write rate outrun forwarding, data segments exceed retain_segments, and the descriptors follow them: 26 against main's 2 at retain 2. The bound is the log's own segment files (its footprint divided by segment_bytes), not configuration. RLIMIT: main already needs about 2 to 3 descriptors per loop (writer, spare, the newest found segment's reader at start, :76), which is past Linux's default soft limit of 1,024 at 4,096 loops either way. The head's extra stays within systemd's default hard limit of 524,288 unless a host keeps more than about 100 segment files per loop. The doc (turn-log-pools.md item 3: "one descriptor per data segment until reclaim") is already correct. | cda49d `lag`; 707d87; turn_log.h:468, :435 | Owner's or lead's call (options): (a) keep it, and restate the ruling's cost as "one per data segment, the log's own files", so `accept` cites the true bound (recommended); (b) cap retained writers at retain_segments + 1 and close the rest, so a lagging log's forwarding starts reopen as on main; (c) the architecture review's option (b), an allocation-free reader(), as a follow-up quest. | steady turns allocate nothing | "" |
| D2 | no | nit | this branch | The exclusion "a pool's first growth to a new high" does not cover regrowth after a halving: at the stable count that follows, 2 allocations land on 2 turns in each cycle. `trim` shrinks `copies_` by the group share (:332), but the vector's need is the forward slice (forward_bytes, or segment_bytes / 4), not the group count, so the first slice after a halving regrows it. This is bounded (once per halving, the same every cycle), and halving is not a steady state. | cda49d `regrow`; turn_log.h:332, :386-399 | Word the exclusion as "a pool's first growth after it was sized or trimmed (once per halving)", or leave `copies_` out of the share rule and bound it by the slice cap. | steady turns allocate nothing | "" |
| N1 | no | nit | this branch | The journal's "Rulings I made" says "TurnLog is one per host" and "retain_segments + 1 by default, 5". It is one per loop (host.h:856-862), and the count is per data segment (D1). | journal Rulings | Fix the text when the journal is next touched. | | "" |

Risk answers:
1. begin_segment's retention keeps every invariant a reader had. It holds the position (the same
   inode, pread). Reclaim releases it (:435). A reopened or recovered log opens found segments lazily,
   once each. A segment that rotates while forwarding reads it is safe, because forwarding never reads
   `segment_` and map nodes are stable. There is no leak (0 descriptors after close) and no stale
   reader (none outlives its data segment).
2. The 0 bound is proven on both libraries for the sites the ruling lists. 4d9628 fails exactly at
   the open-reader line, with main's counts. trim and Nodes::trim run only at a halving (:327), so
   steady_turns_allocate_nothing covers them on both libraries.
3. The exclusions are bounded: found segments once per process (cda49d `reopen`), and regrowth once
   per halving (D2). `live()` restores change the count.
4. The descriptor cost is not bounded by retain_segments (D1).

## Not run

- macOS arm64 CI for 32dd4f3 was still queued when I read the run.
- The lag case on libstdc++, and at default options (64 MiB segments, forward_bytes 1 MiB). The
  descriptor count does not depend on the library. At default options the same lag needs live bytes
  above about 4 x 64 MiB per loop or a write rate above the forward rate.
- A Host-level descriptor count at 4,096 loops (bench/idle_cost.cc counts descriptors, but I did not
  run it at the head).
