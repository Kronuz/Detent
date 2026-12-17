# peers-refusal-names review: correctness

Commit: consensus:514f008
Verdict: APPROVE
Date: 2026-12-17

Re-review of the round-2 fix, consensus:c2b249e..45d84b6; 514f008 adds only a clean merge of
consensus main 008482d, which touches none of the quest's files (CHANGELOG.md, CMakeLists.txt,
admission_join.h, admission_mutants.py, admission_nodes_test.cc).

## Evidence I relied on

- Suite 261217-031600-c0174a at 45d84b6: 210/210, consensus_transport_tls 2.21 s and
  consensus_transport_pipe 4.04 s (the control for my probe below).
- 261217-031557-f9467d: refused-hellos ok (40 ms), refused-dials ok (697 ms).
- F1 listener 261217-031521-1ac623 (c2b249e's peers.h under head's test): FAIL peers_test.cc:1489,
  the Bulk case's `connections == 0` wait, log showing `peer listener: host channel unavailable`
  then `peer task: host channel unavailable`, rejected 3. F1 dialer 261217-031525-6d2904: FAIL
  peers_test.cc:1600, the Bulk lane never redials. F3 261217-031529-cd5222: FAIL
  peers_test.cc:1489, the drop reported as `peer listener: Connection reset by peer`. Each is a FAIL
  line from a test that ran, on the check the fix targets. A1 ca1dc4 and the run-site mutant d7c5ff
  as the lead lists them.

## What I checked myself

1. The diff, whole: close() (peers.h:336-357), refuse() (491-501), run (711-756), the test split
   into refused-hellos and refused-dials, hello.md "Refusals".
2. The connection lifecycle, every state and event:
   - Accept (527-552): refused at the limit before `make`, so no connection exists; the pending
     count is `incoming && !ready` over `connections_`, which run's tail is the only eraser of
     (753). The Bulk and Control-drop cases now leave `connections == 0`, and the limit case's exact
     text "1 handshakes pending of 1, 1 connections" proves neither leaked a slot.
   - Handshake and admission (717-741): a throw before `admitted = true` (authenticate, ownership,
     register_session, session_open) is a refusal, counted once by refuse(); `ready` is set before
     the Bulk registration, so a dialer's refused Bulk lane does not `skip_past` its address (578).
   - Session open/close: close() calls the channel at most once per connection (`notified`,
     341-342); a throw sets `lost` and wakes the host. The real SnapshotChannel's session_open is a
     const lookup (snapshot_channel.h:71) and session_closed returns early for an unregistered
     session (72-73), so a register_session refusal (length_error, 58) closes cleanly too.
   - Drop: reader (757-817) re-checks `closing`/`stopping_` after every suspension and throws, so
     `reader && writer` never returns normally except under stop; every non-stop end reaches run's
     catch with `admitted` set and counts in `dropped` (746-747), never in `rejected`.
   - Released twice: no. close() is idempotent (Connection::close is flags and cancels, fetching is
     cleared once, the channel is guarded by `notified`); stop() (154-155), admit's Fenced close
     (263-264) and end() (360-362) only close, and the one erase is run's tail, once per run.
   - Released while in use: no. The tail runs after `reader && writer` has completed both
     coroutines; await_reply's timer holds a weak_ptr (374); admit() iterates `connections_`
     without suspending.
   - Lane neither dialing nor connected: run now throws only on allocation (the catch's string
     concatenation 749, fail()'s post in close()), so connect()'s loop (566-585) continues to its
     pause and redials; refused-dials shows at least three redials of a refused Bulk lane.
   - Stop: stop() is `noexcept` and calls close(); before the fix a throwing channel there would
     terminate, now it is caught.
3. F6: the handshake-limit case still tests the count limit for real (a raw TCP connection held in
   its handshake, `occupancy().handshakes == 1`, then the exact accept refusal), and with a 1 h
   deadline nothing races the clock. The handshake deadline itself is tested elsewhere: probe
   261217-035719-57a713 (`.scratch/detent/review-peers-refusal-names-correctness/deadline_mutant.sh`,
   Session::authenticate's handshake with no deadline, session.h:124) is killed by
   consensus_transport_tls and consensus_transport_pipe, both timing out at 30 s (2.2 s and 4.0 s
   in the suite), while every peers test passes.
4. F2: hello.md and PeerStats now say each refused hello or admission is counted once and an
   admitted lane's end counts in `dropped`; true at head (2 above). F4: the HelloRefused catch is
   gone; `unsupported DTHL0002` still counts in `version_refused` (refused-hellos checks
   `version_refused == 2`).
5. Class closure: the journal's F1 class lists run's tail at listener and dialer (tested, each with
   a fails-without) and stop() and admit's close as sharing close()'s one catch (F7 below).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | main | Closed: a Bulk lane whose channel throws is released, counted once, frees its accept slot; a dialer's lane redials. | 1ac623, 6d2904, f9467d; peers.h:342-348 | Done | each refusal counted once; connection lifecycle | "" |
| F2 | no | nit | this branch | Closed: the docs state the counting as the code does it. | hello.md "Refusals"; peers.h:67-69 | Done | each refusal counted once | "" |
| F3 | no | nit | main | Closed: an admitted lane's end counts in `dropped` and reports nothing. | cd5222, f9467d; peers.h:744-751 | Done | refusal reporting | "" |
| F4 | no | nit | this branch | Closed: the dead HelloRefused catch is removed. | peers.h:491-501 | Done | classification | "" |
| F5 | no | nit | this branch | Left as documented: a throwing `refused` callback terminates. | peers.h:63, 491 | None | host hooks | "" |
| F6 | no | nit | this branch | Closed: no wall-clock race; the handshake deadline stays covered by tls and pipe. | f9467d; 261217-035719-57a713 | Done | test timing | "" |
| F7 | no | gap | this branch | stop() and admit's Fenced close reach close()'s catch with no test of their own; they share the one catch the F1 tests kill, and reaching it needs a channel that throws after admission, which SnapshotChannel's session_open cannot (snapshot_channel.h:71). | peers.h:154-155, 263-264 | None needed | connection lifecycle | 2 |
| F8 | no | nit | this branch | When session_open throws inside close(), session_closed is skipped, so a channel that throws there keeps its registration; unreachable with SnapshotChannel (const lookup). | peers.h:344-345 | None needed, or call session_closed in its own try | connection lifecycle | 2 |

## Not run

- CI at 514f008: queued (run 50046073300) when I wrote this; the lead checks it before landing.
- The "peer task" guard (launch, peers.h:503-516) by a run: it stays untested per the lead's
  ruling (msg-1). I did not check that resolve() and dial() in connect() cannot throw outside
  allocation; a throw there would end that lane's loop at main as before.
