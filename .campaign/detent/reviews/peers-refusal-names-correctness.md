# peers-refusal-names review: correctness

Commit: consensus:c2b249e
Verdict: APPROVE
Lead, 2026-12-17: the review approved pending six jobs; they ended: caaff5, 66e284, 53ca34 killed or failed as wanted (FAIL lines), suite 5a00a1 passed 210/210; 148bf6 cancelled by the guard ruling (msg-1), 9c99ce replaced by d7c5ff at 45d84b6 (killed). The reviewer's text below is unchanged.
Date: 2026-12-17

## Evidence I relied on

- 261217-024205-cdbff9 (done): the drops-the-name mutant is killed by a FAIL line from a test that
  ran (`FAIL ../../test/transport/peers_test.cc:1489: CHECK failed: done()`, the first listener
  refusal's exact-text wait).
- 261217-023844-7f8b3b (done, at consensus:cd86c1a): refused-hellos passes; c2b249e changes only the
  CHECK macro's prefix. The earlier failures 261217-021443-9041b7 and 261217-023247-04a6af are
  root-caused in their logs ("peer did not return a certificate": the raw endpoint's stream was
  built before its context had the certificate), fixed by consensus:cd86c1a.
- Still queued or running, and named in the verdict: the four A3 site/classification mutants, the
  A1 fails-without at base, and the suite at c2b249e. Their substitutions (job env OLD0/NEW0) are the
  right mutants: version counted as rejected, and each of the three sites reduced to a bare
  `++rejected`. CI on the branch is queued.

## What I checked myself

Read peers.h, session.h, hello.h and the journal error types at the pinned journal commit, and the
whole diff.

1. Risk 1, every refusal through `refuse()`: the only `stats_.rejected`/`version_refused` write is
   `refuse()` (peers.h:482). The three former sites call it: accept's limit (peers.h:540), run's
   catch (peers.h:738-741), launch's completion (peers.h:505-506). The other catches in peers.h are
   not peer refusals (send's `dropped` 210, answer's fetch 469, lookup 602, reader/writer 804/860
   rethrow into run's catch). session.h's failures all throw into `authenticate`'s caller, run.
   No silent drop of a peer remains, except the pre-existing F1 path (counted twice, not zero).
2. Risk 2, classification: `journal::Unsupported` and `journal::Corruption` are unrelated
   `std::runtime_error`s (journal codec.h:36, 76), `validate_hello` throws `std::invalid_argument`,
   timeouts and I/O throw `asio::system_error`: only another magic counts as `version_refused`;
   garbage and truncation (Corruption) count as `rejected`. Correct. `HelloRefused` is unreachable
   from Peers (F4).
3. Risk 3, the callback: called synchronously from Peers' members on its executor, the same
   discipline as `stats_`, so never concurrently with itself; never after destruction (launch's
   completion holds `owner`, peers.h:501) nor after `stop()` (`stopping_` gates peers.h:505, 528,
   739). A throwing callback terminates the process (F5); a slow one blocks the executor, as every
   host hook does.
4. Risk 4, the test: the listener half checks exact reason strings (received magic and `DTHL0001`)
   and exact counters after every hello; the dialer half checks the exact dial-site text, the counter
   split, and that every reason carries its site. A name-dropping mutant is killed (cdbff9); a
   version-as-rejected mutant fails `version_refused == 1 && rejected == 0` (job caaff5 pending).
5. Risk 5, the Bulk `close()` throw: pre-existing at main (F1). The branch does not touch run's
   tail (peers.h:743-746 are diff context), and main's catch counted it the same way.
   Probes queued to show it by run, at head and at base: 261217-030258-01940e (c2b249e) and
   261217-030304-5e62d4 (consensus:8f4d5e0), script
   `.scratch/detent/review-peers-refusal-names-correctness/leak_probe.sh` (adds scenario
   `probe-leak`: six Bulk hellos to a listener whose host channel throws; prints `rejected`,
   `version_refused`, `occupancy().connections` and the reasons after each). Expected at both: two
   counts per hello and one leaked connection each, until the accept limit (2 x 2 addresses + 1)
   refuses every later connection. They gate nothing; F1 rests on file:line.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | main | A connection whose `Peers::close()` throws (the host channel's `session_open`/`session_closed`, peers.h:339-341) escapes run(): it stays in `connections_` (peers.h:744 skipped), its one failure is counted twice ("peer listener: X" then "peer task: X"), a dialer's `connect()` loop ends so that lane never redials, and the leaked entries count toward accept's limit (peers.h:538-539). The branch's test pins the double count (`rejected == 3` after one Bulk hello). | peers.h:735-746, 335-352; peers_test.cc refused-hellos Bulk case; probes 261217-030258-01940e, 261217-030304-5e62d4 | Hunt row: make run's tail unconditional (close and erase in a catch-all, or `close()` noexcept around the host calls), with a test that one Bulk hello to a throwing channel counts once and leaves `connections == 0`. | each refusal counted once; connection lifecycle | "" |
| F2 | no | nit | this branch | "counts it once" (hello.md "Refusals", peers.h:67-68) is contradicted by F1 and by the branch's own test asserting two counts for one connection. | peers_test.cc refused-hellos, `rejected == 3` | Drop "once" or note the exception until F1 lands. | each refusal counted once | "" |
| F3 | no | nit | main | Every admitted lane that later ends (EOF, a frame timeout, "bulk session closed") is reported as a refusal at "peer listener" or "peer dial to N" and counted in `rejected` (run's catch, peers.h:738, catches reader/writer's rethrows, 804-807, 860-863); the counting is main's, the report is new. hello.md's table omits this row, so an operator reads "peer listener: End of file" for an ordinary disconnect. Options (owner's call): keep and add the row; or report it under its own site and stop counting it as `rejected`. | peers.h:735-742 | Doc row, or owner ruling | refusal reporting | "" |
| F4 | no | nit | this branch | `refuse()`'s `HelloRefused` branch (peers.h:489) cannot fire in Peers: `authenticate` reads exactly `hello_size` bytes (session.h `std::array<char, hello_size>`), so `judge_hello`'s longer-hello throw is unreachable; harmless and matches links.h's shape, untested. | session.h authenticate; hello.h:23 | None needed | classification | "" |
| F5 | no | nit | this branch | `refuse()` is `noexcept`, so a throwing `refused` callback (or a failed allocation of the reason) terminates the process; documented "must not throw", same as `wake` (peers.h:357). | peers.h:481-485 | None needed, or say "terminates" in the comment | host hooks | "" |
| F6 | no | nit | this branch | The handshake-limit case holds a raw TCP connection under a 2000 ms deadline; on a host slow enough that more than 2 s pass before `rejected == 4` is checked, the held handshake's timeout adds a refusal and the CHECK fails. The dialer's 121-byte reply is indistinguishable from the 120-byte one (the dialer reads 120). | peers_test.cc refused-hellos, `options.deadline = 2000ms`, `rejected == 4` | Raise the listener's deadline for that case | test timing | "" |

## Not run

- The leak probes 261217-030258-01940e and 261217-030304-5e62d4 had not started when I wrote this;
  F1's attribution rests on the diff and file:lines above. Read their `PROBE` lines when they end.
- Whether the real host's channel (`SnapshotChannel::session_closed` via `Worker::source_peer_failed`
  / `source_failed`) can throw: F1 is reached here only through a test host.
- No TSan or concurrency stress: Peers runs on one executor and the change adds no shared state.
- CI and the suite at c2b249e: pending, named in the verdict.
