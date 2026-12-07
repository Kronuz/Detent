# relay-service-test-flake-2 review: correctness

Commit: e70001ffc69a9f220b3c3d1e75db88de862eff3a (the code is that of 8b932c53; the later commits add only journal lines)
Verdict: CHANGES
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The code is approved: the cause is right, the wait is a precondition and not a loosened check, the
fails-without fails for the right reason, and no wait is unbounded. The one blocking row is A3's
evidence: the suite at this code failed, in a test this quest does not touch. No code change is
asked of the contributor.

## Evidence I relied on

- 261202-005355-e8a152 (failed, the quest's subject): worker 1 run 2's 40-line tail lists every
  endpoint's files, all four alike: a base 8, blocks 9-10, 11-12, 13-13; b base 5, blocks 6-6..9-9;
  c base 6, blocks 7-8, 9-10, 11-12; d base 1, blocks 2-2..4-4. The writes (churn(12, 0) + churn(27, 1))
  give heads a 13, b 9, c 13, d 4 (I recounted them), so only c's 13, the run's last write, is in no
  file. Relays A and C logged layouts 503 `not_ready` at 01:57:15-16, and the dump has term 2 and
  every voter `ready False`: an election near the end of the writes.
- 261202-023930-b7fda3 (done, exit 0): the converged() probe at the fix.
- 261202-024031-62c3fd (fails-without, exit 1): at the unsealed mutant the probe fails with
  `converged on e8a152's unsealed answer: {'base', 'block'}`. The command exits 127 unless that message
  is in the log, so it fails at that check and nowhere else (question 3).
- 261202-023939-8e1c75 (done, exit 0): the whole test at the fix with the knob 17 schedule reaches A5,
  heads {'a': 13, 'b': 9, 'c': 13, 'd': 4}.

## What I checked myself

Scripts are in `.scratch/detent/review-relay-service-test-flake-2-correctness/` in the home checkout.
Rerun each with `campaign job submit --quest relay-service-test-flake-2 --slot
review-relay-service-test-flake-2-correctness --build "bash <dir>/build_slowseal.sh" --force -- bash
<dir>/slowseal.sh fix|mutant` (P3 needs no build: `-- bash <dir>/sweep.sh`).

- P1, 261202-024953-e57123 (`slowseal.sh fix`, exit 0). The real authority built with `seal_after`
  15 s (probe-only edit of service.hh), the knob's pause raised to 16 s so it still makes the idle seal
  after write 17, and every probe logged (`wrap.py`). After "writes done" two whole rounds agree
  (digest 61989a966043 at the leader and relays A, B and C) with c at files 12 and head 13, kinds
  base and block: e8a152's layout, at the real endpoints. converged() kept probing; at 58 s the idle
  seal lands, all four agree on kinds base, block and section, and the test passes A1, A2 (where the
  second converged() waits 34 s for a's 14 the same way), A3 and A5.
- P2, 261202-024955-f9cea7 (`slowseal.sh mutant`, exit 0: the probe passes when the failure is
  reproduced). The same build with the unsealed mutant applied: the first round agrees on c (12, 13)
  at the leader and relays A, B and C, converged() returns it, and the test fails with
  `AssertionError: the layouts reach only {'base', 'block'}`, e8a152's message, with the same 17 files.
  This run also met an election (term 3, layouts 503 `not_ready` at relays A and C).
- P3, 261202-024957-796fb3 (`sweep.sh`, exit 0). The contributor's layout simulation (copied from the
  worktree): an idle seal after write 38 gives e8a152's file list exactly before the final idle seal,
  and c's section 13-13 after it; after write 17 gives the same. Over every triple of mid-run idle
  seals (9,139; the script also ran some invalid ones from macOS `seq`, harmless): 0 lack a kind once
  the final seal lands. With the contributor's 0, 39 and 741 cases, every schedule of up to three idle
  seals ends with all three kinds.
- Code read: test_relay_service.py:594-638 (`unsealed()`, `converged()`), :507-534 (the knob: it fires
  only when set, since `sequence` starts at 1), :897-947 (the probe), :1035-1037 (the settle loop
  removed), the A5 converged() calls :804-830; relay_probe.cc:113-121 (`heads` is the W6 answer's
  reached position, read after layouts and files, so files can never be newer than heads within one
  probe); service_runtime.cc:1851-1865 (the idle seal: a leader proposes it after `seal_after`,
  whatever its `ready`); namespace-delivery.md:116 (D136: the unsealed tail lasts up to `seal_after`
  by design) and :212 (D7: relays mirror the ring live, so they agree on heads before the seal).

Answers to the lead's questions:

1. A precondition, not a hidden defect. D136 makes an unsealed tail of up to `seal_after` the
   product's design, and D7 has relays mirror the ring, so endpoints agreeing on an unsealed layout is
   correct behavior (P1, P2 show it on the real binaries). The kinds check is about the layout of all
   the writes, which exists only once they are sealed. The check itself is unchanged and exact (D152);
   converged() only adds a condition. An authority that never seals still fails: converged() gives up
   at 60 s and names the unsealed namespaces. What the test does not assert is how promptly the seal
   comes (N3); it did not before either.
2. Yes. e8a152's file list is exactly the simulation's for an idle seal after write 38 (P3), the
   last write is c's, and the 503s and term 2 put an election near the end of the writes, which
   explains both the stall that made the mid-run idle seal and the relays' backoff. P2 reproduces the
   failure end to end through the real endpoints, with the same files and message.
3. Yes. 62c3fd fails at the probe's kinds check on the message, and P2 shows the probe models the
   real system faithfully: real heads do run ahead of the files at the leader and at every relay while
   a write is unsealed.
4. No. converged() has a 60 s deadline; each probe subprocess has a 60 s timeout whose
   `TimeoutExpired` propagates and fails the test; the knob's sleep is fixed; the probe's iterator
   raises `StopIteration` if converged() asks for a third round, so it fails instead of looping. The
   worst case (60 s plus one round of four 60 s timeouts) can exceed ctest's 240 s, which then kills
   the test: still bounded.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| G1 | yes | gap | A3 has no passing suite: 261202-023944-c0f453 failed (exit 8), 236 of 237 passing, `test_authority_restart_wake` failing (round 0: start 498 ms, stop 256 ms). Not this quest's: the diff is test_relay_service.py and a patch, and restart_wake reads neither; it is authority-restart-wake's subject, whose landed c664fd54 is not on main. test_relay_service passed in that run (106 s). CI run 46863461936 was in progress. | c0f453 log, `campaign status authority-restart-wake` | Lead: merge main once c664fd54 is on it (the branch needs `--merge-main` anyway), rerun the suite, and wait for CI. No code change. |
| N1 | no | gap | The fails-without test, `RELAY_SERVICE_CONVERGED_PROBE`, is not registered in ctest, so the suite would not catch a converged() that loses the wait; it takes a second and needs no binaries. | tests/detent_relay/CMakeLists.txt:75-79 | One `add_test` with `ENVIRONMENT RELAY_SERVICE_CONVERGED_PROBE=1`. |
| N2 | no | nit | The journal's "whatever the schedule" rests on at most two idle seals; P3 extends it to three. More stalls in one run stay unchecked. | journal, Doing; P3 | Say "up to three idle seals" or leave it. |
| N3 | no | nit | Nothing end to end asserts that the idle seal comes within `seal_after`; converged() accepts one up to 60 s late. This is the old test's behavior too. | service_runtime.cc:1851-1865; P1 | Owner's call: keep it, or log the seal's delay in converged() as a reported figure. |

## Not run

- A2 half b: 261202-023926-b2c311 was still queued when I wrote this. Half a, 261202-023922-cc5408, passed 25 of 25 (`done 25 runs rc=0`). Land waits for b2c311; if it fails, that blocks.
- CI at the head (run 46863461936 in progress), sanitizers, Linux.
- An end-to-end fails-without with the real 1 s `seal_after`: P2 used 15 s. The contributor's knob run reports that the mutant passes at 1 s on a quiet machine, because a probe round outlasts the seal.
