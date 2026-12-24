# cli-set review: design

Commit: a97284ba
Verdict: APPROVE pending 261223-165906-a26a9a 261223-165909-d7ef14 261223-165913-c3b469 261223-170046-f4db72 261223-170050-97426b 261223-170054-865b6d 261223-170008-df217c 261223-170015-f89218 261223-170019-502aee 261223-170023-619709 261223-165936-073179
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This re-reviews cli-set at Detent:a97284ba, the code at Detent:ab0b8d57: fix round 8, the range
Detent:97f11b5a..a97284ba (Detent:1090d663, Detent:1a95aedb, Detent:ab0b8d57, journal commits). It
replaces the review at Detent:97f11b5a (CHANGES, F2) and keeps its ids.

The range touches no product file: `git diff --stat d1594829..ab0b8d57 -- src` is empty, so the
mechanism reviewed at Detent:97f11b5a is the one at this head, and that review's answers 1 and 2
(F1 closed, rulings 35 and 36) hold unchanged. F2 is closed: `Writers.open` is the system harness's
one opener, every Writers user reaches it, the model authority issues from a counter and refuses a
request naming another session, and CI at the code-identical Detent:67952527 passes the four tests
that failed. N14 and N15's sites each have a value test and a mutant that dies to it. No finding
blocks; the verdict waits only on the round's fails-without jobs, all queued.

## Evidence I relied on

- Suite 261223-170116-bb6cda at Detent:6101719c (code ab0b8d57), passed.
- test_authority_state 261223-165858-bd3152 and test_authority_service 261223-165902-a72da9 at
  Detent:6101719c, passed: the one-entry carry case and the foreign identity checks run unmutated.
- CI 51459150366 at Detent:67952527, which differs from a97284ba only in the journal: ci /
  linux-x86_64-clang, linux-x86_64-gcc, linux-arm64-gcc, linux-tsan, linux-asan-ubsan and
  macos-x86_64 succeeded, with bindings, benchmarks, read-counters, source-checks and pin-check.
  These are the jobs whose Test step failed at Detent:97f11b5a with F2's four tests. macos-arm64 is
  queued (rerun); freebsd and headers are skipped by plan.
- My predecessor's probes at Detent:97f11b5a, whose `src` equals this head's:
  - 261223-162333-be1e1b: three opens in one entry issue 1, 2, 3 on apply_batch, advance and
    start/step with equal images. The mutant `apply_exhausted_by_expected`, whose changed lines are
    identical to the committed patch, is killed at `test_state.cc:1189`: `spent.apply(...).status ==
    Status::Exhausted && !spent.producer("third")`, a value check that already exists at this head.
  - 261223-164120-a5eb14: a constant nonce is killed by `remedy`'s value check "before the remedy:
    the open meets the live session, session_fenced". In `lost_reopens` it hit only a setup
    `RuntimeError`, which the round turned into a check (below).
  - 261223-162332-cf0b09: its own `rename.py` passes every property (`forgotten_reopens`,
    `lost_reopens`, `copy_joins`, `kept_after_rename`, `renamed_back`, `backup_after_reopen`); the
    "FAIL" lines in its first half are the predecessor's unchanged D258-era script, informational.
- Pending, the fails-without jobs this verdict names, all queued at Detent:6101719c:
  - F1's regression: application_generation_per_name by `renamed` a26a9a, `lost_reopens` d7ef14,
    `copy_joins` c3b469.
  - F2: `writers-generation-derived` by test_system_runner_runtime f4db72 and by
    test_system_authority_writers 97426b; `relay-pages-seed-unrecorded` by test_system_relay_pages
    865b6d.
  - N14: `nonce_constant` by `remedy` df217c and by `lost_reopens` f89218; `state_unkeyed` by
    `planted_state` 502aee; `identity_unchecked` by test_authority_service 619709.
  - N15: `apply_exhausted_by_expected` by test_authority_state 073179.

## What I checked myself

I submitted no probe: every doubt is answered by a finished job above, by reading, or by a queued
job this verdict waits on.

I read the following at Detent:a97284ba:

- The whole range's diff (36 files): tests, `docs/mechanisms/producer-state.md`, the journal.
- `tests/detent_system/writers.py:121-190`: `transaction` sends `self.generations[producer]` and
  checks the receipt names it; `open` takes the answer, refuses a non-integer, below 1 or one
  another producer holds; `prepare` calls `open`.
- Every Writers user in tests/ and bench/ (grep `Writers(`, `.prepare(`, `.open(`, `successful(`).
  `run_writers`, `run_partition`, `run_outage`, `run_fleet` and `stop_scale` reach `prepare`
  (`writers.py:254`, `stop_scale.py:71`). `run_relay_pages`, `run_agent_build_sites` and
  `run_agent_sigterm` reach `seed`, which calls `writers.open(0)` (`run_relay_pages.py:134`).
  `test_restart_capacity.py:86` calls `writers.open(0)`, and its retry sends `writers.generations[0]`
  (`:154`). `MixedWriters.prepare` calls `self.open` (`mixed.py:214`). The other `successful`
  callers send a recorded generation (`mixed.py:146`, `:339`) or none (`/read`). The only `"/open"`
  in tests/detent_system is `writers.py:161`.
- test_mixed's `ModelAuthority` (`test_mixed.py:30-33`, `:56-60`, `:78-79`, `:139`) and
  test_writers' new case (`test_writers.py:81-120`: answers 7 and 9, sends 9 then 7, refuses a
  second producer answered 7).
- The other in-set clients the journal's class 3 lists: test_daemon.sh, test_multivoter.py,
  test_multi_voter_idle.py, test_history_ranges.cc, test_relay_service.py's `Run.write`, services
  lib.sh, operator.sh, peers.sh, transcript.py `authority_steps` and `publish` (N13). Each takes the
  open's answer. test_service.cc and test_service_wire.cc keep fixed bodies with generation 1 and
  assert the open answered 1 (`test_service.cc:375`, `test_service_wire.cc:72`; ruling 38): a
  checked founding assumption, not a derivation.
- A grep over tests/ and bench/ for a literal generation sent in a body. What remains is the
  generation-from-open quest's sites (D263) plus two it does not name (N18).
- The four N14 and N15 mutants against the tests that kill them:
  - `nonce_constant` against `lost_reopens`' new check (`test_set.py:1073-1076`): exit 1, the
    session_fenced text and `svc:b` absent by strong read.
  - `identity_unchecked` against `test_service.cc:376-389`: 400 and "foreign request authority"
    for another cluster, group or epoch on `/open`, `/transactions` and `/result`. With the check
    gone, the open replays to 200.
  - `state_unkeyed` against `planted_state`'s `(case.state / "producer" / cluster).is_file()`
    (`test_set.py:322-323`).
  - `apply_exhausted_by_expected` against `test_state.cc:1189`.
- The carry case (`test_state.cc:1195-1223`): two opens in one entry must answer 1 and 2 on
  apply_batch, advance and start/step, with equal checkpoints. A counter that does not carry
  answers 1 twice, which `issued` refuses.
- producer-state.md's diff: N11's sentence and N12's Checks now match the code and the tests.

## Answers

1. **F2 is closed: one opener, and every system harness that opens takes its answer.**
   - Opener: `Writers.open` (`writers.py:156-172`). A generation enters `self.generations` only
     there, and only from the open's answer, never derived.
   - Users: every Writers and MixedWriters user opens through it, directly, through `prepare`, or
     through `seed`.
   - Model authority: it issues from a counter that starts above any per-name or ordinal value
     (5, 6, ...) and raises on a request naming another session's generation. A harness that
     derived 1 or its ordinal plus one would fail there: the `writers-generation-derived` mutant
     (f4db72).
   - Test clients outside the system harness that cli-set's set holds take the answer too, or
     assert the founded value 1 they send.
   - Sites outside the set are the generation-from-open quest's (D263); two of its kind are
     missing from it (N18).
2. **Yes: N14 and N15's mutants each die to a value check.**
   - `apply_exhausted_by_expected`: already shown killed by be1e1b at `test_state.cc:1189`.
   - `nonce_constant`: `remedy`'s check, shown by a5eb14, and now `lost_reopens`' check.
   - `identity_unchecked`: the status code and body assert at `test_service.cc:386`.
   - `state_unkeyed`: the state file's path at `test_set.py:322-323`. That check pins the file's
     name rather than two authorities' states staying apart (N19).
   - Their jobs at this code are queued; this verdict names them.
3. **No product file changed.** `src` is identical at Detent:d1594829, Detent:97f11b5a's code, and
   at Detent:ab0b8d57. The range changes tests, mutant patches, producer-state.md and the journal
   only. No part of the mechanism needs a re-check.
4. **The mechanism's verdict holds.** The previous review's answers 1 and 2 hold as written: one
   counter on both application paths, the image's counter and `previous`, the replay rule,
   DTACMD02 and DTAIMG04, the stamp. Their evidence is f1dcfc, cf0b09 and be1e1b. The round adds
   tests to the class-1 sites the predecessor found unguarded (N14, N15), and the docs now say
   what the code does (N11, N12).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed, unchanged since the review at Detent:97f11b5a: one counter numbers every session (`state.cc:274`, `state_application.cc:171`), the image keeps it, and every other state of a renamed credential meets unknown_session or session_fenced and forgets its session. `src` is unchanged since. | f1dcfc; cf0b09 (every property holds); suite bb6cda | None | exactly once across a producer rename: a body applies only in the session it was made for | test_set `renamed`, `lost_reopens`, `copy_joins`; fails-without a26a9a, d7ef14, c3b469 (queued) |
| F2 | no | defect | this branch (d1594829) | Closed. `Writers.open` (`writers.py:156-172`) is the one opener: it keeps the open's answer and refuses one another producer holds. `prepare`, `MixedWriters.prepare` (`mixed.py:214`), `run_relay_pages.seed` (`:134`) and test_restart_capacity (`:86`, `:154`) use it. The model authority issues from a counter and refuses a request naming another session (`test_mixed.py:56-60`, `:78-79`). test_writers' cases open first and check that answers 7 and 9 are sent back as 9 and 7. | CI 51459150366 at Detent:67952527: the four tests pass on the six platforms where they failed (macos-arm64 rerunning); suite bb6cda | None | every opener in the system harness records the generation the authority issued (D262) | `test_each_producer_sends_the_generation_its_open_answered`; fails-without f4db72, 97426b, 865b6d (queued) |
| N3 | no | gap | this branch | Carried. Ruling 32's "the new session publishes the set without a second run" has no test_set case; cf0b09's `kept_after_rename` shows it holds (unknown_session, then `applied revision=3`, exit 0). | cf0b09 | Optional: a test_set row | the remedy works from every state | |
| N4 | no | gap | this branch | Carried: `result_order` by `answers`, now 3454e5, queued. | `campaign job list --quest cli-set` | Read it when it ends | test strength | fix round 6 (13c22f00) |
| N6 | no | nit | this branch | Carried; the lead made it a hunt row (D263). Two live states or two credentials of one cluster on one host end in a diverged status whose remedy moves both; exactly once holds. | `copy_joins` (f1dcfc); `producer.cc:441-444`, `:500` | The hunt row | the remedy works from every state | |
| N11 | no | nit | this branch | Closed: producer-state.md:112-115 now says the first state of the credential to run under the new name takes its session and every other meets `unknown_session` or `session_fenced`. | Read | None | doc exactness | |
| N12 | no | nit | this branch | Closed: the Checks section names `renamed`, `lost_reopens`, `copy_joins`, `open_diverged_kept`, `nonce_constant`, `state_unkeyed` and `application_generation_per_name`. | Read | None | doc exactness | |
| N13 | no | nit | main | Closed: transcript.py's `publish` takes `--expected-generation E` and sends the answered generation, refusing one not above E (`transcript.py:330-355`); `authority_steps` sends the open's answer (`:213-215`). | Read | None | one replay rule | |
| N14 | no | gap | this branch | Closed. The nonce: `lost_reopens` now checks the removed file's open is session_fenced and applies nothing (`test_set.py:1073-1076`), and the `nonce_constant` mutant dies to it and to `remedy`. The state file keyed by cluster: the `state_unkeyed` mutant dies to `planted_state` (N19). The identity check: `test_service.cc:376-389`, and the `identity_unchecked` mutant dies to it. | a5eb14 (`remedy` kills a constant nonce); bd3152, a72da9 (unmutated pass) | None | no state file can address a session it did not open | df217c, f89218, 502aee, 619709 (queued) |
| N15 | no | gap | this branch | Closed. State::apply's exhaustion: the `apply_exhausted_by_expected` mutant, the same lines be1e1b killed at `test_state.cc:1189`. The carry between one entry's commands: `test_state.cc:1195-1223` checks 1 and 2 on all three paths with equal checkpoints. | be1e1b; bd3152 | None | no state file can address a session it did not open | 073179 (queued) |
| N16 | no | nit | this branch | Moved to quest generation-from-open (A2, D263): `docs/SCALE_TARGETS.md:52` budgets 177 bytes per producer; the bound is 185. | Read | That quest | doc exactness | |
| N17 | no | nit | this branch | Declined by the lead (D263): the image decoder accepts two producers at one generation (be1e1b prints it); images come only from the authority's own checkpoints. | be1e1b | None | no state file can address a session it did not open | |
| N18 | no | gap | this branch | generation-from-open's site 1 names `pair.py` and three relay callers, but two more `Pair` callers send a literal 1: `bench/idle-wakeups/seal_window.py:149` and `relay_latency.py:92`. They pass today because each opens the authority's one producer. | grep of tests/ and bench/ | Add both to generation-from-open's site 1 (the lead's call) | every client sends the generation its open answered | |
| N19 | no | nit | this branch | `state_unkeyed` dies to `planted_state`'s check that the file is `producer/<cluster>` (`test_set.py:322-323`), which pins the name, not the property: two authorities' credentials on one host keep separate sessions. | Read | Optional: a case that founds a second authority, sets through both credentials, and reads each exactly once | no state file can address a session it did not open | |

Carried unchanged from the review at Detent:749e7580, as the review at Detent:7f12ad14 listed them:

- Its N2, the dead `case Outcome::ask:` (`producer.cc:430`).
- Its N6: `/result` is asked with `saved.generation` (`producer.cc:511`).
- Its N7 (producer-state.md:61-62), N8, N9 and N10.

## Not run

- The eleven pending fails-without jobs above, and the round's other queued jobs (bcdd32 running;
  3736e3, the class-1 and class-2 resubmissions, the A4 jobs b36a12 and c0a376).
- CI's macos-arm64 at Detent:67952527, and CI at Detent:a97284ba itself (running); A5 is the
  land gate's, not this verdict's.
- A behavioral two-authority case for the state file's keying (N19).
- Linux or FreeBSD runs of the probes; every probe ran on macOS x86_64.
- An authority restore and a multi-voter authority behind `/result`, as before: no restore tool
  exists (`PRODUCTION_CONTRACT.md:61`).

I am a subagent, not a session of my own, so the session-title rule does not apply.
