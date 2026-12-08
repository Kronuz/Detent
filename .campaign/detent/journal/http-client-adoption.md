# http-client-adoption: journal

State: ready for review
Quest: .campaign/detent/quests/http-client-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3 (Detent:6a70eb4, main merged at Detent:0ba071d): consensus pinned at consensus:f584487
(its reactor pin is reactor:9e966bd, so one reactor pin serves Detent, http and consensus); the
security nits S1, S4, S5 folded in (docs and checks only, no library or Detent product code).

1. Native gate 261207-230137-266b8b failed with "no matching function for call to 'run'": the
   compile line included `ref-http/`, a stale http checkout in the job slot. Round 1's iteration
   jobs (e.g. 261207-175000-46d41b) configured the slot's shared `.scratch/build` with
   `-DFETCHCONTENT_SOURCE_DIR_HTTP_LIB=$JOB_REF_HTTP` (http:b994384, `std::stop_token`); the gate's
   command does not unset it, and it ran first in round 2. The round's other jobs pass `-U` and
   passed. No code change: the cache now has no override, and no job of mine sets one in
   `.scratch/build` again (Ruling 9). The next native run is a clean configure of the pins.
2. Pins gate 261207-230138-cd9891: "consensus declares reactor at d28e5e0; the manifest pins
   9e966bd". Fixed by the consensus pin (lead's pin wave).
3. S4: `client_adoption_checks.sh profiles HTTP OLD OUT` compares the server-only build's whole
   `_deps` set with http:24d2416's, and checks the comparison sees a difference (the plaintext
   client's set). S5: http:8d83536 (docs only, on http's quest branch above http:fb99151) points
   AGENTS.md and docs/TRANSPORT.md at `reactor::tls::Stream` and lists the client headers. S1:
   http-parser:f62ad38 (comment only, branch `quest/detent/http-client-adoption` on
   http-parser:38950a0, main) says what a single `chunked, gzip` list does. Neither moves a pin:
   Detent keeps http:fb99151 and http-parser:38950a0, both ancestors of those commits.
4. The relay test's failure line starts with "FAIL http upstream:" (it printed "http upstream:
   check failed at ..."; the detent-stop mutant job 261207-230128-64f610 shows the old line).

## Next

1. Read every round 2 job whole when it ends (grep FAIL, never tail); fix what fails. http CI run
   48006619911 at http:fb99151 is green on all nine jobs (Linux gcc, clang, arm64, asan, tsan:
   client_tls passed; macOS x86_64 and arm64 and FreeBSD build and pass). reactor CI 48003580738
   (reactor:9e966bd) green. Detent CI: the push of Detent:6f97671 (asan, tsan).
2. Pins plan (the lead's, not mine): once http and reactor CI are green, the lead fast-forwards
   reactor main to reactor:9e966bd and http main to http:fb99151, moves consensus's reactor pin
   after the consensus suite passes, and names the consensus commit; then I pin it in Detent's
   `cmake/dependencies.json` and rerun `campaign verify --for A1` (pins) and the affected jobs.
3. Bench smoke 261207-230620-a7382f (the mkdir fix, a probe) gives each workload's time per op; then the exclusive A/B: `campaign job submit --level
   exclusive --for A6,A13 --ref base=<home>@e7b40fa --build 'tests/detent_delivery/bench_client_paths.sh
   build $JOB_REF_BASE $JOB_OUT/bench' -- bash -c 'tests/detent_delivery/bench_client_paths.sh run
   $JOB_OUT/bench 5 ...'`, counts so one A/B/A pair of every workload fits 30 minutes.
4. Write `docs/perf/http-client-adoption.md` (A7) and EX-2's row in `docs/EXTRACTION_CHECKLIST.md`
   (A8). A14's inventory is written (Detent:e858230).

## Blocked on

1. The pins gate (lead): consensus at its pin consensus:00207af declares reactor reactor:d28e5e0, and
   http now declares reactor:9e966bd, so `tools/check_pins.py` cannot pass with any one reactor pin
   (jobs 261207-224502-3620c6, round 2's 261207-230138-cd9891). Options: (a) land reactor's branch on reactor main by fast
   forward (reactor:9e966bd's parent chain is on reactor:d28e5e0, main's head, so the SHA stays),
   then a one-line consensus commit moving its reactor pin to reactor:9e966bd and Detent's consensus
   pin to that commit; (b) hold the reactor change until consensus moves for another reason.
   Recommend (a), in the same pin wave as http (also a fast forward of http main http:24d2416 to
   http:fb99151, so Detent's pins already name main revisions after it, A1). Consensus is outside
   this quest's file set and repositories.
2. A2 and A9 are the lead's: land http and reactor on their mains with CI green and name the runs.

## Evidence

Round 2 jobs (Detent at Detent:de8e1c7, State ready for review; http at http:fb99151):

| Criterion | Evidence |
|---|---|
| A1 | 261207-225933-1fb493 (`client_adoption_checks.sh private`); gates native 261207-230137-266b8b, pins 261207-230138-cd9891 (blocked, below) |
| A2 | [manual] lead: http and reactor on their mains, CI runs named |
| A3 | gates: native 261207-230137-266b8b; asan, tsan in Detent CI on this push |
| A4 | 261207-225929-95b486 |
| A5 | 261207-225925-bd615f (Detent suites); 261207-225809-9b30aa (http suite at http:fb99151, reactor from its pin); fails-without: F1 261207-230036-be21b7, F2a 261207-224229-3532d8, F2b 261207-224233-efe56a, F3 261207-230040-9eb53c, F4 261207-230043-3a4aa2, F5 261207-230048-89ab47, F6 http 261207-230051-cc3f0c, F6 Detent 261207-230125-accac3, F7 261207-230055-a91e99, run's stop token 261207-230059-c1ab08, relay stop bridge 261207-230128-64f610; Linux `pending` and the macOS/FreeBSD builds: http CI 48003648347 failed at http:59505ef, 48006619911 green at http:fb99151 |
| A6 | pending: exclusive A/B (Next 3) |
| A7 | pending: `docs/perf/http-client-adoption.md` |
| A8 | pending: EX-2 row in `docs/EXTRACTION_CHECKLIST.md` |
| A9 | [manual] lead names the http commit (http:fb99151) and its CI run (48006619911, green) |
| A10 | 261207-225925-bd615f |
| A11 | 261207-225937-4bed2e (`client_adoption_checks.sh profiles`, http at http:fb99151) |
| A12 | 261207-225929-95b486 |
| A13 | pending: exclusive A/B (Next 3) |
| A14 | [artifact] `docs/EXTRACTION_CHECKLIST.md`, "EX-2 inventory" (Detent:e858230) |

Round 1 (superseded by round 2's heads, cancelled while queued): 261207-224429-635152,
261207-224433-44a5a1, 261207-224437-95d50c, 261207-224441-2f7330, 261207-224133-cc7c78 and the
http mutant jobs 261207-224153-12e4ec, -224158-df8ca8, -224203-f98e61, -224208-1bb0d8,
-224212-e6e500, -224218-3878bb, -224446-e7e8b3. Kept: the reactor mutants (reactor unchanged).
Earlier: 261207-174956-94069d, 261207-175000-46d41b (r4 iteration, passed); 261207-154126-bdf4e6
(reactor suite at reactor:9e966bd, passed); 261207-224455-0e445a (bench smoke: failed, no output
directory, fixed); 261207-224501-83a026 (native at Detent:daf8749, cancelled for 261207-230137-266b8b).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. The earlier candidate (http:bd3e8e1) is a source, not a base (quest Decision 2 allows it): it is
   pre-task and carries a second driver; one task driver serves blocking callers on a private loop.
2. The October prerequisites (http-parser repeated Content-Length, compressors bounded gzip,
   allocators unique owners) are dropped: their only user, the plain polling client, is deleted.
3. `include/detent_transport/await_io.hh` (`await_io`, `run_until_done`) stays: generic task
   helpers used by the authority, the agent and tests, not HTTP machinery.
4. tools/w5/w5_http_parser.cc stays: a pin-identity probe of http-parser, not a client.
5. The bench for A6/A13 lives in `tests/detent_delivery/bench_client_paths.cc` (in the file set),
   built only with `DETENT_BUILD_BENCHMARKS`, not under `benchmarks/` (outside it).
6. Error mapping kept by class, not by text: the relay's step names its UpstreamUnavailable
   ("connect: ...", "TLS handshake: ...", "deadline", "the response was cut", "invalid HTTP", "a
   response above its bound"); the session keeps SourceUnavailableError / SourceTrustError /
   std::invalid_argument; the probe keeps its four messages. The relay now also bounds heads (64 KiB,
   128 fields) and refuses HTTP versions other than 1.x, as UpstreamUnavailable.

7. One cancellation mechanism in http: `run()` takes `task::cancel_token` (cross-thread, the library's
   own), not `std::stop_token`; Detent, which requires stop tokens, bridges at its relay boundary.
8. The Linux `pending` failure was the fixture (Nagle on the test server), not the pool; the fix is
   TCP_NODELAY on the test server's sockets and the checks are unchanged. Observation for the lead,
   not changed here: neither reactor's servers nor http's client set TCP_NODELAY, so a response or
   request written in more than one send can wait on a delayed ACK (~40 ms on Linux).

## Messages

1. msg-1 (lead): done. The four conditions are recorded in `docs/SHARED_LIBRARY_DECISIONS.md`,
   "Shared HTTP clients and common TLS (December 7)"; the design review's F1-F7 are answered in
   http `docs/design/client.md` rev 2 (http:5529f6b); the widened file set is used.
2. Resume brief (lead): `docs/mechanisms/status-probe.md` brought to http's client (Detent:2961ff3);
   the failed builds were the job command (`cmake --build -k 0`), resubmitted as r3.
3. Lead (after r3): r3's two logs read whole and fixed (http:b994384, Detent:241e714), r4 submitted;
   `include/detent_delivery/namespace_session.hh` is now in the file set, so the widening is closed.
4. Lead (resume after the reboot): r4's logs read whole (both passed); the round's evidence and
   mutant jobs submitted, branches pushed, `campaign verify` run; no job of this quest needed a
   rerun (none timed out or was interrupted 18:15-21:55). The pins gate is blocked on consensus's
   reactor pin (Blocked on 1). Session not titled `detent · contributor http-client-adoption`: this
   contributor runs as a subagent of the lead.
5. Lead (round 2 brief: http CI 48003648347 failed): macOS/FreeBSD `std::stop_token` replaced by
   `task::cancel_token` (http:fb99151); Linux `pending` traced to Nagle on the test server, fixed
   by TCP_NODELAY there, checks unchanged; Detent pins http:fb99151 with a relay stop bridge and its
   test; jobs and CI in State. The pins plan is in Next 2.
