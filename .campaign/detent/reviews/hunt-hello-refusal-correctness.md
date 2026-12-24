# hunt-hello-refusal review: correctness

Commit: consensus:210b9d4454f143ee4e6e547c775cc6fc454c8ccb
Verdict: CHANGES
Date: 2026-12-22

Asked first for consensus:14d4682. The lead moved the review to consensus:210b9d4 after
14d4682 failed to build (F4). 210b9d4 changes only `include/consensus/transport/links.h`, so
results at 14d4682 for every other file carry over.

## Evidence I relied on

- 261222-150641-acd752 (suite at 14d4682): failed to build. `links.h:350` has `co_await` inside a
  catch handler, and every target that includes links.h fails (F4).
- 261222-150627-c3dfc9 (N3 fails-without at 14d4682): it fails for the right reason. The log
  reads "the wire 2-2 end named 0 refusals". Its mutation reverts 14d4682's `links.h`, though, and
  210b9d4 changed that file, so the result no longer holds (F3).
- 261222-145727-67ae03 (N2 fails-without at 7ff94c1): it fails for the wrong reason. It stopped at
  `peers_test.cc:1355` ("5 ms hog: commits FAILED, slowest 2061 ms"), a timing check in an
  unrelated scenario, before `refused-hellos` ran. It is not evidence (F2).
- 261222-151832-073656 (suite at 210b9d4): still queued when I wrote this. It is not counted here.

## What I checked myself

Scripts are in `.scratch/detent/review-hunt-hello-refusal-correctness/` (home checkout).

- `p1-peers-short-hello-mutant.sh`, job 261222-151520-29d544 at 14d4682 (session.h and
  peers_test match 210b9d4). At the head, `refused-hellos` and `refused-dials` pass. With
  7ff94c1's session.h judge reverted:
  - `refused-hellos` fails at the short-hello block. The `refusal` helper's CHECK at :1489 reports
    2 later refusals where 3 are due.
  - `refused-dials` fails at :1604, the `version_refused >= longer + 3` check after the 100-byte
    reply.

  So the Peers half of N2 is tested and fails without its fix.
- `p2-connection-judge-mutant.sh`, job 261222-151818-d3fd30. It drops the `judge_hello_magic` line
  from `Connection::read_hello` (connection.h:138; links.h is reverted only so the tests build).
  These tests still pass: node_hello, hello_codec, hello_leader, links and connection. Only
  hello_version fails, and only because of the links.h revert ("the wire 2-2 end named 0
  refusals"). No test fails without the Links half of N2 (F1).

The five questions:

1. **N2 refusal and byte identity.**
   - Peers (session.h:131-133) reads exactly 8 bytes, judges them, then reads the other 112. The
     outgoing bytes do not change, and an admitted 120-byte hello decodes as before.
   - `read` is a full `asio::async_read` (session.h:227). A partial arrival cannot misjudge the
     magic, because 8 bytes are always complete before the judge runs.
   - `Connection::read_hello` judges before each fill, and only once at least 8 bytes are buffered.
     The current magic always passes. A magic split across reads judges nothing until its eighth
     byte arrives (node_hello_test's 7-byte case).
   - The refusal works in both readers, but only the Peers reader has a test that fails without it
     (F1).
2. **N3 (D247) reply and counting.**
   - `check_node_hello` raises `WireVersionRefused` last (node_hello.h:152-170), after the node,
     lane, cluster, connection-id and dialer-refused checks. Only disjoint ranges reach the reply.
   - The reply is `hello(lane)` (links.h:491-493): reason 0, this end's own `wire_min`/`wire_max`,
     with `refused` set. It is written once and the refusal is rethrown. The adopt catch counts it
     once (`++version_refused`), then aborts the connection.
   - The dialer's `offer` reads the reply. `check_node_hello(..., true)` passes the refused flag
     and raises on the ranges, and the offer catch counts one.
   - Nothing counts twice: `accept` counts only `read_hello`'s throws, and `adopt` runs only after
     a successful read.
   - Neither an admitted nor a boot-refused connection can become a version refusal: both share a
     range, so `check_node_hello` passes at both ends. The admitted path's bytes are unchanged.
   - The 210b9d4 `catch (...)` around the reply is right. Whatever `write_hello` throws (a socket
     error, the deadline, the abort at `stop()`) was already swallowed by adopt's outer
     `catch (...)`. Without the inner catch, the acceptor would lose its `version_refused`. With
     it, the refusal is still named and counted, the connection is still aborted, and stop does not
     hang. No error that was visible before becomes silent.
3. **Peers' dialer.** Confirmed. Peers' `Hello` (hello.h) carries node, lane, cluster, group,
   epoch, connection and profile. It has no flags and no version range, and `validate_hello`
   compares no range. Peers runs on session.h, not Links, so testing at the Links dialer is right.
4. **The proof.** hello_test's `>= 1` is a new check, not a loosened one, so D152 does not apply.
   The fixture resends and redials for up to 10 s, which makes an exact count timing-dependent. The
   name is checked by value at node_hello_test:183-188, through the same `check_node_hello` the
   dialer calls. The fails-without jobs: N3's fails for the right reason but no longer holds (F3).
   N2's fails for the wrong reason (F2).
5. **hello.md.** The new paragraph (47-49) matches the code. Lines 19, 29-30 and 61-62 lag the
   change (F6).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | `Connection::read_hello`'s magic judge (N2, the Links half) has no test that fails without it | probe 261222-151818-d3fd30; connection.h:138 | A connection_test or hello_test case: a dialer's later-major hello shorter than 180 bytes (`DTHL0004` plus 92 bytes), held open. The acceptor refuses it by name (`unsupported DTHL0004: this build reads DTHL0003 through DTHL0003`) well before the deadline, and Links counts `version_refused == 1`. Add a fails-without job that drops connection.h:138 | short later-major hello refused at once | "" |
| F2 | yes | gap | this branch | The N2 fails-without 261222-145727-67ae03 failed at `peers_test.cc:1355`, an unrelated timing check, before `refused-hellos` ran. The journal's claim that it "fails at the short-hello checks" is wrong | job 261222-145727-67ae03 log; probe 261222-151520-29d544 shows the right failures (:1489 via :1508, :1604) | Resubmit `--for A2 --fails-without` with only the scenarios: `consensus_transport_peers_test refused-hellos` and `refused-dials` (as p1 does) | fails-without fails for its own check | "" |
| F3 | yes | gap | this branch | The N3 fails-without ran at 14d4682 with a mutation reverting 14d4682's `links.h`. 210b9d4 changed links.h, so the result no longer holds | job 261222-150627-c3dfc9 spec; `git diff 14d4682 210b9d4` | Rerun at 210b9d4, reverting links.h to main, `-R consensus_transport_hello_version` | fails-without fails for its own check | "" |
| F4 | no | defect | this branch | At 14d4682, `co_await` sits in a catch handler (links.h:350) and the code does not compile. Fixed at 210b9d4, which still needs its suite to pass | job 261222-150641-acd752 log :266 | Done at 210b9d4. Suite 261222-151832-073656 must pass | builds | "" |
| F5 | no | gap | this branch | The reply's fields (flag bit 0, reason 0, its own range) and "one count per end" are shown by code (links.h:346-361, 491-493), not by a value test. hello_test checks only `two >= 1` | hello_test.cc:220-225 | Optional: after both stop, check `one.version_refused - two.version_refused` is 0 or 1 (only an in-flight handshake at stop separates them). Or add a Connection-level dialer that decodes the reply and asserts `refused`, `reason == 0`, `wire_min == wire_max == 1` | refusal named at both ends | "" |
| F6 | no | nit | this branch | hello.md lags the code in three places. Line 19's flag bit 0 lists "a duplicate lane, or `reason`" but not disjoint wire ranges. Lines 29-30 and 61-62 describe reading exactly 180 or 120 bytes but not that the magic is judged once its 8 bytes arrive, so a shorter later-major hello is refused at once (N2) | docs/mechanisms/hello.md:19, 29-30, 61-62 | Add both to those lines | doc matches code | "" |
| F7 | no | nit | this branch | `refused` now needs both ends, so a failing run prints "hellos refused by wire version on host 1: no" even when host 1 counted (c3dfc9's log) | hello_test.cc:220-227 | Print host 1's count on its own | diagnostics | "" |
| F8 | no | defect | main | Hunt candidate: `peers_test.cc:1355` ("5 ms hog: commits", slowest 2061 ms) failed under a light hold on main's code path. It is a timing check that can fail the suite | job 261222-145727-67ae03 log | A hunt row for the lead | timing-dependent check fails the run | "" |

## Not run

- The suite at 210b9d4 (261222-151832-073656, queued) and CI at 210b9d4.
- No sanitizer or Linux run: those belong to CI.
- No probe for a reply write that fails at the acceptor (the `catch (...)` path): I checked it by
  reading the code only.

Session: this reviewer ran as a subagent, not a titled session of its own.
