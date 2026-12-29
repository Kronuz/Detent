# journal-turnlog-shrink review: architecture

Commit: journal:32dd4f387bbb
Verdict: rule the lead's ruling, amended: a turn at a stable group count, after warm-up, allocates nothing on every supported standard library, so the bound is 0 and never a count measured on one library; keep journal:3b94359 and state its descriptor cost; land 32dd4f3 once its pending jobs and CI are green
Date: 2026-12-26

I read the quest file, both reviews (design rounds 1 and 2, correctness), the journal, `git log
main..32dd4f3` and its diffs, and the job logs ecb6b0, e1414e, c1fab6 and 1ff137 whole for the
forwarding, rotation and steady cases. I ran no probes of my own.

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| Before the converge ruling (de2bbe8..8a865ee) | 1: SIGFPE, 46c8322's byte-buffer trim divided by groups_ = 0 (suite b92379; fixed 92398ec) | 0 | 0 | 3: park_count sample window (269885d), load timeout (8a865ee per-case ctest), bench --build | 0 |
| Design r1 at 8a865ee | 0 | 0 | 1: F1, leaves during a turn in flight | 1: F4 (F3 was unprobed, not blocking) | 0 (F2 is not blocking, hunt.md:101) |
| Design r2 + correctness at 11e3111 | 0 | 1: F3, copies_ released on idle turns (class: steady turns allocate nothing) | 0 | 1: F7, the zero-only mutant passed | 0 (N3 noted, hunt.md:108) |
| Suite 41c97a at 7b33ef7 | 1: the round's own "elsewhere == 0" check. Main makes the same 66 (3b5a0d) | 0 | 0 | 0 | the 66 are N3 |
| CI 52009024842 at 98038f6 | 1: the F3 test's bound of "main's 2", measured on libc++ (a7d37f) | 0 | 0 | 0 | the third allocation is N3 on libstdc++ |
| 32dd4f3 | pending: d3ef46, 4d9628, a1a122, fe589e, ce91cb, CI 52015484751 (FreeBSD row green) | | | | |

Since the design-lens APPROVE, only one blocking row was a code defect: F3, fixed at 16dfff0. It has
held since: 38447f matches main's 3b5a0d on libc++, and 9e1b33 fails without the fix. The other two
rows were tests whose bound was main's own count (N3), and that count changes with the standard
library and the workload.

## 2. The invariant the current shape cannot hold

A2 says it: a turn at a stable group count allocates nothing. Through 98038f6 the code could not hold
it on forwarding turns, and neither could main.

- `Forward::open` (turn_log.h:418) reads the oldest segment through `reader()` (:450-453). On a
  segment's first read, `reader()` allocates a readers_ map node, a File (`io_.open_existing`) and the
  22-char `segment_name`.
- That string fits libc++'s 22-char small-string buffer but not libstdc++'s 15.
- So a turn that starts forwarding allocates 2 times on libc++ and 3 on libstdc++. ecb6b0 shows
  24/126/12/93 allocations over 8/42/4/31 starts, and 99 on the other non-rotating turns against
  libc++'s 66.

Every bound tied to main's count was a measurement, not an invariant. Each round moved the break to
the next library or workload: first the 66 elsewhere, then 3 per start. journal:3b94359 ends it at
the source. begin_segment keeps the filled writer in readers_ (:467-468), so the node and the File
come into being on the rotating turn, and no name is built. A2 excludes rotating turns, and those turns
already allocate in reclaim (:439, `open_existing` for a recycled spare). With it, every case shows 0
allocations at starts and 0 elsewhere: e1414e on libstdc++ (g++-16), c1fab6 and 1ff137 on libc++.
spare_ring_steady stays flat at 6464..6464 and 6488..6488 B (c1fab6).

## 3. The design that ends it

I found no deletion that does better. Reverting 3b94359 brings back a bound per library, which is
what kept the loop going. A test that isolates copies_ cannot see a private member without new test
hooks. Keep the two lines and rule on the invariant. The amendments to the lead's ruling:

1. Sites:
   - Forwarding's reads (turn_log.h:418, :450-453). begin_segment holds this site (:468); the
     lead's text names reader(), but the cost now sits in begin_segment.
   - `trim` and `Nodes::trim`, only at a halving (:330, :318-321).
   - `Host::commit`'s orphans_ swap (host.h:584, :616), which is off the turn path.
2. Named exclusions (warm-up, which the test's `round >= 200` (turn_log_test.cc:843) already skips):
   - A pool growing to a new high-water mark (copies_, the spare nodes).
   - The first read of a segment found at recovery. recover() opens it and drops it (:565-566), and
     reader() reopens it once per segment per process.
   - live() restoring an evicted group, which changes the count, so its turn is not at a stable count.
3. State the cost of 3b94359, which the docs leave out:
   - Each loop now holds a descriptor for every filled data segment until reclaim. Main opened only
     the segment forwarding read. That is up to retain_segments more per loop: 4 at the defaults
     (turn_log_format.h:49-50).
   - TurnLog is one per loop, not one per host as the journal's Rulings say (host.h:856-862). Loops
     run from 1 to 4,096 (host_table.h:49), so a host at 4,096 loops holds up to 16,384 more.
   - turn-log-pools.md item 3 and host-layout.md "What the host holds" should give the number per loop.
4. Tests:
   - forwarding_starts_reuse_copies checks 0 at starts and elsewhere (turn_log_test.cc:851-852).
   - Fails without: 4d9628 at open-reader 8c0419f must FAIL (2 per start on libc++).
   - libstdc++: a1a122 and CI's Linux rows must pass.
   - The two checks state one claim ("turns that rotate nothing allocate nothing"). Folding them is
     not blocking.

The descriptor cost is the owner's call (options):
- (a) Keep it. I recommend this: at most 4 descriptors per loop, 2 lines, and A2 holds on every library.
- (b) Spend no descriptors. Revert 3b94359 and make reader() allocate nothing instead: reuse the
  File reclaim frees through the IO's `_into` opens (host.h:69), pool readers_ nodes with `Nodes<>`
  (turn_log.h:308-322), and format the name into a fixed buffer. That is three mechanisms for one
  site, so it would be a follow-up quest, not this round.

## 4. What lands now and what splits

Lands now, at 32dd4f3:
- The quest as it stands, once suite d3ef46, fails-without 4d9628 (must FAIL), libstdc++ a1a122,
  A3 fe589e, A4 ce91cb and CI 52015484751 are green.
- Correctness was accepted at 98038f6, so it needs a re-review of 98038f6..32dd4f3 only: 2 code lines
  (turn_log.h:467-468) and the test's 2 checks.
- The fails-without jobs 404f34, 9e1b33 and acb9da ran on 98038f6's mutants. Their code paths did not
  change, and the tool rules whether they carry.

Closes with it: N3 (hunt.md:108), because 3b94359 fixes main's forwarding allocations, and the F3 row
(hunt.md:103).

Stay hunt rows, not this quest: F2, TurnDriver's peak vectors (hunt.md:101); N1, byte-buffer
oscillation (:104, the owner's call); F6, evict slack (:105).

New hunt rows:
1. Recovered segments open lazily, while live segments hold their writer. One shape would have
   recover() keep the File it scans in readers_ (:566).
2. `reader(segment_)` opens a second descriptor for the segment being written (:450-453).
3. Option (b), if the owner picks it.

## 5. Process causes

| Cause | Change that stops it |
|---|---|
| The bound came from one platform: the F3 test used main's 2, measured on macOS libc++ (a7d37f), while A2's text says "nothing" | A bound comes from the criterion's text, or from a baseline arm on the same platform in the same job; never from a count measured elsewhere |
| Accepted before CI: the confirm line for F7/F3 was written at 98038f6 before CI 52009024842 ran Linux, which then failed | Confirm or accept only at a head whose CI is green, as reviewers already do |
| A main row entered through a test: the F3 test counted every allocation on turns where main already allocates (N3), so main's behavior became the quest's blocker | A fails-without test isolates its defect's own quantity, or a ruling takes the main row in by name (as this one does) |
| A check beyond the finding: the fix round added "elsewhere == 0" at 7b33ef7, and suite 41c97a failed on main's behavior | A fix round adds only the finding's fails-without test |
