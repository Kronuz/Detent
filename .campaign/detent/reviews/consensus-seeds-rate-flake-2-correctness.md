# consensus-seeds-rate-flake-2 review: correctness

Commit: consensus:228bbaac47ba1646ed50c090d99b879a4acb4939
Verdict: CHANGES
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261202-070808-630ac0, the suite at 228bbaa: passed (exit 0).
- CI run 46910956281 at 228bbaa: every platform green except macos-x86_64, which failed
  `consensus_transport_groups_fetch-alongside-consensus` and `-leader-sync` (groups_test.cc:3066).
  The same two tests failed on macos-x86_64 in main's run 46872116991 (2026-12-02), and the quest
  changes only seeds_test.cc and seeds.md. The failure comes from main, but CI is not green (R3).
  All eleven seeds cases passed there, rate in 1.57 s.
- Not relied on, still queued or waiting on the host's load (75 to 240 most of the afternoon):
  261202-070749-7f052c (the A1/A2 fails-without at main), 261202-070753-4d8865 (head beside
  flood.py), 261202-070757-d0cba5 (mutant c752f19), 261202-070803-4e2578 (50 runs beside 4
  burners). None has a result. `land` waits for them. The lead reads each log whole.

## What I checked myself

Scripts are under `.scratch/detent/review-consensus-seeds-rate-flake-2-correctness/` (`build.sh`
builds into `.scratch/review-build` and takes an optional patch script).

1. **The sender filter is as strict as before for this source.** A Seeds draws its `sender` once,
   at construction (seeds.h:105-106). It encodes `datagram_` once, at setup (seeds.h:252), and
   sends those same bytes every time. Every datagram this Seeds sends decodes to `seeds.sender()`
   and is timed, so an early send is timed exactly as it was at main. The burst, gap and count
   bounds are byte-identical to main. Foreign senders are drawn from `minstd_rand`, so a
   collision with this sender is about 1 in 2^31 per foreign Seeds. Probe 261202-071805-4bbfc2
   (`early85.py`, `early85.sh 5`) checks this by run: one 85 ms gap at head, 5 runs plain and 5
   beside flood.py, passing only if every run aborts at `gap >= 90ms`. It is still queued
   (exclusive), so the argument is unconfirmed by run.
2. **Production has no exposure.** `Seeds::received` drops another cluster's announcement
   (`stats_.cluster`) and its own (`stats_.own`) before anything is seeded (seeds.h:373-376). Two
   clusters on one group and port only count each other. Same-cluster announcements from another
   sender are real peers by design (docs/mechanisms/seeds.md, lines 49 and 95-100). The collision
   is a test artifact: the rate case's raw socket was the only receiver with no cluster filter.
3. **The fails-without proves nothing (R1).** Probe 261202-102414-adc2e9 (`vacuous.sh`, light, at
   main 854507b) ran the contributor's foreign.sh unchanged beside a flood.py that sends nothing.
   All 5 rate runs passed ("14 datagrams in 1.5 s, 14 sent"), and foreign.sh still exited 1. It
   counts "N from other sources", which main's printf never prints, so at main `heard` is always 0
   and the script fails whatever rate does. 7f052c will "fail at main" by construction.
4. **The sibling cases share the cause (R2).** seeds_test.cc:57 says "A port and cluster of this
   run's own, so concurrent runs never hear each other". The port is random and the cluster is a
   fixed letter per case, and `drops`, `forged` and `forged_rotating` all use 'K' (lines 211 and
   416). `drops` waits for `voters.stats().received == 4` and asserts `s.cluster == 1` (lines
   224-226). `received` counts every datagram on the port, of any cluster (seeds.h:365), so the
   rate case's own announcements on a colliding port break drops just as they broke rate.
   `forged_rotating` asserts `seeds().size() == 1` (line 460), which drops' 'K' host, announcing
   `node`, breaks. The journal's ruling ("every other case's Seeds already drops other-cluster
   datagrams") does not hold for drops. Probe 261202-071810-72cdf2 (`siblings.sh 5`: drops and
   forged_rotating beside `floodK.py`, then drops beside flood.py) shows this by run. It is still
   queued (exclusive).
5. **The mutant c752f19** halves the post-burst interval (50-100 ms). Nearly every one of about 20
   gaps per run is under 90 ms, and the gap loop runs before the count check, so it should abort
   at the gap line. d0cba5 has not run, and repeat.sh does not check which assertion fired (N1).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | gap | The A1/A2 fails-without 7f052c fails at main whatever the rate case does: foreign.sh also fails when fewer than half the runs print "from other sources", and main never prints that. Its result cannot show that main aborts beside flood.py. | 261202-102414-adc2e9: 5 of 5 rate runs pass at main, foreign.sh exits 1, "VACUOUS" | Make the fails-without command fail only on the rate abort, e.g. a wrapper that exits nonzero only if a run's log has `gap >= 90ms` (or line 576). Keep the "heard" check for the head job only. Resubmit it tagged `--for A1,A2 --fails-without`. |
| R2 | yes | defect | The cause, cases sharing a random port while ctest runs them in parallel, is fixed only in rate. drops counts every datagram on its port (`received == 4`, `cluster == 1`), and drops, forged and forged_rotating share cluster 'K' (`seeds().size() == 1`). The comment at seeds_test.cc:57 claims an isolation the code does not have. | seeds_test.cc:57, 211, 224-226, 416, 460; seeds.h:365; probe 261202-071810-72cdf2 (queued) | Options for the lead: (a) give each case a private cluster (a random per-run identity instead of a fixed letter) and make drops count only its forger's and host's datagrams; (b) a ctest `RESOURCE_LOCK` on the seeds cases, which serializes them within one ctest at a few seconds of wall time but not across concurrent suites on one host, plus (a) for those; (c) a follow-up quest for the siblings, with the comment at :57 corrected now. The fails-without for any of them is `siblings.sh` at 228bbaa. |
| R3 | yes | gap | A4: CI at 228bbaa is red on macos-x86_64. The failure is groups fetch-alongside, which also failed on main (run 46872116991) and is unrelated to this quest. | CI 46910956281 job 143566018951; main run 46872116991 | Rerun the failed job, or the lead lands with `--no-ci` and names the main failure. |
| N1 | no | nit | repeat.sh and foreign.sh pass or fail on any nonzero exit, so a mutant job does not show which bound killed it. | repeat.sh, foreign.sh | Grep the expected assertion in mutant and fails-without runs. |
| N2 | no | nit | The flood jobs (4d8865, 7f052c) at strict send to every port 20000-39999 on this host's loopback group. A light suite running alongside, from any quest, can fail its drops case (R2). | flood.py; level strict | Run flood jobs exclusive (my probes do). |
| N3 | no | nit | The half-interval mutant is ad hoc (a ref under refs/mutants/). seeds_mutants.py already keeps rate mutants (`no-interval`, `no-burst`). | test/transport/seeds_mutants.py | Add `half-interval` there, so there is one way to make mutants. |

## Not run

- 4d8865, d0cba5, 4e2578 and 7f052c: queued or waiting on load. I have read none of their
  results.
- My probes 4bbfc2 (early85) and 72cdf2 (siblings): built, waiting for an exclusive slot. Their
  logs are under ~/.scratch/campaign/jobs/<id>/a1/.
- No local runs. No sanitizer or Linux runs beyond CI.
- This reviewer ran as a subagent, not in its own `claude -n` session.
