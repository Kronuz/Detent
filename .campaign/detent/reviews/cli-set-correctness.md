# cli-set review: correctness

Commit: 749e7580
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This re-review covers fix round 4, Detent:a0efe676..Detent:749e7580, for F4 of the review at
Detent:a0efe676. The two commits after Detent:749e7580 change the journal only. This is cli-set's
fourth fix round, so I reviewed the request lifecycle as one mechanism: send, the answer,
`/result`, keep or clear, the resend, and `/open`'s nonce. F4 is closed on Linux and macOS, and
exactly once holds at every crash point and in every kill storm. F5 is new and blocking. `/result`
answers for a sequence, not for a request. So when the state file lags the authority, a set refused
with a 4xx prints another set's receipt and exits 0.

## Evidence I relied on

I read every log whole and grepped its FAIL lines.

- test_set 261223-102201-7b9c12 passed on macOS x86_64 at Detent:2c74fbaf, whose code is
  Detent:749e7580's. It runs `lowered` and the Answers matrix, including the lingering-close row.
- test_set_bound 261223-102654-63a72e, test_set_linkage 261223-102731-4c9ca6 and the door census
  261223-102737-47bdea passed.
- Each of these fails-without jobs was killed (exit 1, "MUTANT KILLED"):
  - bound_dropped aa28bd, by the 262099- and 600022-byte rows.
  - lowered_kept fbf604, with `lowered` alone: 16 FAIL, the fifteen size rows and the kept
    resend.
  - lowered_kept 3d82cf, with `answers` alone: 15 FAIL, including "the early 413: /result asked
    after it".
  - conflict_cleared 98e71f (2 FAIL), unlisted_consumed 4311f1 (1), transport_cleared 7e6cf8
    (6), framing_retried 053558 (1), fate_skipped c3adcc (69), fate_kept 1c5dba (99) and
    open_cleared 9f6d6a (2).
  - result_order d65318: 8 FAIL, the eight "out_of_order: refused, its answer printed" rows.
  - result_retry_kept ca06ed: 6 FAIL, the six "then /result's a 503: exit 75, the request kept"
    rows.
- The release goldens, 261223-102734-e7195a, ran under GNU bash 3.2.57 and passed 15 of 15.
  test_release_operator took 46.98 s.
- The suite, 261223-102739-7aa720, passed 266 of 267. The one failure is N10.
- CI run 51381823259 at Detent:749e7580, second attempt (logs saved in the probe directory):
  - test_set, test_set_bound and test_set_linkage pass on linux-x86_64-gcc, linux-x86_64-clang,
    linux-arm64-gcc, linux-asan-ubsan, linux-tsan, macos-x86_64 and macos-arm64.
  - Linux passes 267 of 267 (TSan 265) and macOS 268 of 268.
  - CI takes the http pin from `cmake/dependencies.json` (`cmake/DependencyPins.cmake:18`), so it
    built http:a0f833a.
  - `lowered` has no platform gate. test_set on linux-x86_64-gcc took 43.83 s, against 34.75 s
    before `lowered` existed (run 51356113574).

## What I checked myself

The scripts are under `.scratch/detent/review-cli-set-correctness-4/` in the home checkout.
`run.sh build head`, then `run.sh probe head [CASE...]`, runs probe.py with the interposer
powerloss.c. `vm.sh new` and `vm.sh old` run `lowered` in a Linux VM.

- Probe 261223-104231-ac6be2 (macOS x86_64, http:a0f833a): 527 PASS and 1 FAIL, which is F5.
  1. Power loss. Each run crashed before one durability or network event, had its state file put
     back to what the last directory sync made durable, and was rerun. All 239 crash points pass:
     - `pl_ungranted` (37 points) and `pl_narrowed` (41), round 3's two 400 cases, unchanged.
     - `pl_lowered`: 37 points each for a 100 KB and a 250 KB set over `request_bytes` 4096.
       Point 34 falls between the 413 and `/result`, and points 35-37 are the save after
       `/result`'s answer. Every rerun refuses and clears its own set, and from point 33 on the
       kept request first. The next set publishes exactly the next revision (31-38 and 68-75).
     - `pl_lowered_kept` (41): a kept 100 KB request, then `set svc:a`. Point 31 falls between the
       resend's 413 and `/result`. Points 32-37 come after `/result`'s answer and before the new
       transaction, and points 38-41 are the new transaction. Each revision is reported once,
       and the rerun publishes.
     - `pl_open` (46): a fresh state's first set (`/open`, then a 100 KB transaction), on a fresh
       authority per point. The rerun publishes revision 1 in generation 1: no open is lost or
       doubled.
  2. Kill storms of 200 sets each, every set SIGKILLed at a random point. `killstorm` flips the
     grants every 40 sets. In `storm_lowered`, 40% of the sets are 5 to 250 KB over
     `request_bytes` 4096.
     - Seed 3 ran in this probe and seed 11 in 261223-104239-db67a1 (29 PASS, 0 FAIL). `killstorm`
       killed 28 and 152 sets, and `storm_lowered` 110 and 96.
     - In every storm, no uncrashed set exits 75, no key reported applied is absent, no key
       reported refused is present, and nothing diverged.
     - The present keys plus the warm-up and final sets add up to the final revision (162 and 107;
       105 and 101). So no transaction applied twice and no big set applied.
     - A `get` of a big key proves nothing, because `detent get` refuses its long name as
       invalid_name. The proof is the revision count.
  3. `lowered`, as round 3 ran it: 25 of 25 cleared through `/result`.
- Probe 261223-113326-f4ab8c, `diverged_receipt`: F5, in both shapes.
- Linux: an Ubuntu 24.04 VM (kernel 6.8, g++ 13.3, 4 vCPUs under qemu/hvf), with the tree at
  Detent:749e7580.
  1. 261223-105215-3632b7, `lowered` at http:a0f833a: 17 PASS, 0 FAIL, test exit 0. The job's own
     exit 1 came from the script's last `grep '^FAIL'`, which matched nothing. vm.sh now ends on
     the test's exit.
  2. 261223-113327-43d308, `lowered` at http:2c2e688: also 17 PASS, 0 FAIL (N11).
  3. 261223-114413-4cb615, the same again, this time recording the rebuild. The control at
     http:a0f833a gives 17 PASS and 0 FAIL. Then 21 objects are recompiled against http:2c2e688,
     among them the authority's `service.cc`, `service_runtime.cc` and `main.cc`, and
     `build.ninja` names the fetched http 0 times. At that pin `lowered` runs twice, 17 PASS and
     0 FAIL each time.
- By reading:
  1. Round 3's eight points about `publish` still hold. This round changes one comment in
     `producer.cc`.
  2. `State::lookup` (`state.cc:408-429`) returns the receipt kept for a (generation, sequence)
     without comparing a digest. `/transactions` compares it (`state.cc:298`) and answers
     identity_conflict. That difference is F5.
  3. operator.sh's pad (`tests/release/compat/operator.sh:215`): /bin/bash 3.2.57 and bash 5.3
     print the same 131040 `v`s. test_release_operator passes in 39.9 to 74.2 s on CI's macOS jobs
     and in the suite. Before this change, CI's macos-x86_64 job killed it at 300 s.
  4. result_order moves the consumed and diverged returns ahead of the out_of_order check. The
     "refused, its answer printed" rows catch that. result_retry_kept turns a retry into kept,
     which the 503 rows' exit 75 catches.

The lead's four questions:

1. Linux: F4 is closed at http:a0f833a, on CI's five Linux jobs and in the VM. But `lowered` does
   not fail on Linux without the fix (N11).
2. Exactly once holds at 239 crash points and in four storms, including both kill windows the lead
   named. F5 misreports another set's receipt; it never applies a set twice.
3. Every site in the journal's class table has a value test, and each mutant named for a site is
   killed, at the rows the site names:
   - inside and past the buffers, and the kept resend: lowered_kept fbf604;
   - the producer's bound: bound_dropped aa28bd, plus bound_raised bb5921 from round 3;
   - the 413 at the head with a lingering close: lowered_kept 3d82cf;
   - a 413 after the whole body: fate_skipped c3adcc and fate_kept 1c5dba;
   - `publish`'s branches: result_order d65318 and result_retry_kept ca06ed;
   - a reset with no answer: transport_cleared 7e6cf8.

   Two gaps remain. The Linux entry has no fails-without (N11). The table also misses one site, a
   receipt at the request's sequence that belongs to another body (F5).
4. F1 to F3, N7 and N8 stay closed. operator.sh's change holds: the goldens pass under bash
   3.2.57. Both new mutants are killed: result_order by its eight rows, result_retry_kept by its
   six.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed. This range does not touch `main.cc` or `src/detent_cli`, and name_first was killed at the same `split_args`. | name_first 261223-092124-40c03c; test_set 7b9c12 | none | CLI argument order | |
| F2 | no | defect | this branch | Closed: `detent` still links no TLS. | test_set_linkage 4c9ca6; CI's test_set_linkage on seven jobs | none | get's startup cost | |
| F3 | no | gap | this branch | Closed. A5 is green on every platform that ran at Detent:749e7580: five Linux jobs, macOS x86_64, and macOS arm64 on the second attempt. bindings-macos-15 got no runner on either attempt, and the workflow skips FreeBSD and headers. RPM and Docs are green. Release install's one failure is its macOS arm64 install, cancelled with no runner. | CI 51381823259 (attempt 2), 51381822455, 51381822292, 51381822369 | none | CI green (A5) | |
| F4 | no | defect | this branch | Closed. http:a0f833a's lingering close reads out the 413 before it closes. `lowered` clears through `/result` on every platform. It covers 5 to 250 KB over `request_bytes` 4096 on a founded authority, three tries each, plus a kept request resent over the limit. The 413-then-close row is now one expectation: `/result` asked, the request cleared, `request_bytes` named. The fix's Linux fails-without is N11. | CI 51381823259, the five Linux logs; VM 3632b7; test_set 7b9c12; lowered_kept fbf604 and 3d82cf killed | none | a request cleared or kept from an HTTP code (D255) | |
| F5 | yes | defect | this branch | A set refused with a 4xx reports another set's receipt as its own when the state file lags the authority's mark, as a state restored or copied one set behind does. `/result` looks the receipt up by (generation, sequence) alone. `publish` takes any receipt as the request's (`producer.cc:503`). So `detent set` prints `applied revision=2` and exits 0 in two cases: a 100 KB set the authority refused with a 413, and a set in an ungranted namespace refused with a 400. Revision 2 is the other state's `svc:b`. A granted set from the same copy gets identity_conflict with the remedy named, which is what producer-state.md promises for "another state publishes with this credential". After the false receipt the copy's state advances, its next set applies as revision 3, and the divergence stays hidden from it. The architecture review's note ("one state file never needs it") holds for one file, but the design names a second. | probes f4ab8c (413 and 400) and ac6be2 (400); `state.cc:408-429` against `state.cc:298`; `docs/mechanisms/producer-state.md`, Answers, "then a receipt" | Make `/result` answer for the request, not only its sequence. Send the request's digest and answer identity_conflict when the kept receipt's differs: the rule `/transactions` applies at `state.cc:298`. The digest is either the canonical one the receipt already keeps (`state_codec.cc:174`), or a digest of the body the receipt would also have to keep; the resend is byte for byte, so the body's digest is stable. This needs the authority, which D255 keeps out of cli-set's set. A producer-only alternative: a receipt can be the request's own only when an earlier attempt sent it (a retry, or a kept request's resend), so after a first attempt it is diverged. That closes both probed shapes, but not a copy that carries a kept request. Fails-without: `diverged_receipt`'s shape in test_set. Restore a state one set behind, then send a set over `request_bytes` and a set in an ungranted namespace. Each must exit 1 naming identity_conflict, and neither may print `applied`. | a receipt reported as the request's own | fix round 3 (D255, Detent:f71b3772) |
| N6 | no | gap | this branch | Unchanged, and the owner's call: keep it and document it, or read `producer_path` only from `--config`, `--system`'s file or the user file. | probe 261223-051946-5ad7b2 | Owner's call | credential sources | |
| N7 | no | nit | this branch | Closed. producer-state.md says result_unavailable and identity_conflict leave the file behind a mark at or past the request's. | producer-state.md, Answers | none | terminal-outcome classification | |
| N8 | no | nit | this branch | Closed. The reset with no answer runs through `detent`: exit 75, `/result` not asked. | test_set 7b9c12; transport_cleared 7e6cf8 killed | none | exec lifecycle | |
| N9 | no | nit | this branch | Closed: `publish`'s own branches now have mutants, and the Answers matrix kills both. | result_order d65318 (8 FAIL), result_retry_kept ca06ed (6 FAIL) | none | a request cleared or kept from an HTTP code | |
| N10 | no | gap | main | A3's suite failed one test, test_relay_read_lease: "follower layouts answered 503" at idle, 11.8 s in, after startup peer resets, at a 15-minute load near 17. I do not attribute it to this branch. The branch touches no relay code. The pin's only server change is the linger, which runs only after a reply sent before its request's body was read; this 503 is the follower's own answer. CI passed the test on all seven jobs at Detent:749e7580, in 43 to 52 s. A 503 from `/history/layouts` is the transient the relay-service-test-flake quests chased. | suite 7aa720, log lines 1712-1748; `lingers` in `http_asio/connection.h` at http:a0f833a; CI 51381823259 | Rerun A3's suite at the fixed head. If it fails again at main, it is a hunt row. | relay lease at startup | |
| N11 | no | gap | this branch | `lowered` does not fail on Linux without the pin's fix. At http:2c2e688 it passes in the Linux VM too: 51 of 51 rows over three runs, two of them with the authority's server sources shown recompiled against that pin. The only Linux run that lost a 413 was the stand-in's SO_LINGER-0 reset row (CI 51356113574), which this round replaced. So the class table's Linux fails-without, "the old pin http:2c2e688 (Linux CI only; for the lead)", fails nothing, and no Detent test would catch the linger being lost on Linux. The fix is correct. What no run has shown is the Linux wedge with the real authority. | VM 43d308 (test-old.log); 4cb615 (build-old.log, test-old.log, test-old2.log) | Rest the pin's Linux claim on http's own limits_test (http:731977a, http:9ba985a), or find a Linux shape that fails at the old pin. Either way, correct the class table's row. | a request cleared or kept from an HTTP code (D255) | |

F5 is the only blocking row. Its class is new on this lens, but like F4 it is in D255's `/result`
path. Its fix needs the class sweep: every place `publish` takes a `/result` answer for the request
(`producer.cc:495-505`), and the authority's lookup, each with a test.

## Not run

- Power loss on Linux: the interposer is macOS-only, so the Linux runs are `lowered` only.
- F5 with a state more than one set behind. By reading, each 4xx set takes the receipt at its own
  sequence while the authority still keeps it, and a granted set then meets identity_conflict.
- F5 from the other state's side. By reading, the original state's next set meets
  identity_conflict, because the copy took its sequence.
- A quarantined or multi-voter authority behind `/result`.
- FreeBSD, which the workflow skips, and bindings-macos-15, which got no runner.
- I am a subagent, not a session of my own, so the session-title rule does not apply.
