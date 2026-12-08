# http-client-adoption: journal

State: ready for review
Quest: .campaign/detent/quests/http-client-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 7 (resume brief, lead: consensus-journal-pin landed at consensus:8b10980 on journal:804b671):
pins at Detent:042b564 (consensus 8b10980, journal 804b671; http c483bc0, reactor 9e966bd,
faultlab 86f9ce0 unchanged); consensus b5c70f2..8b10980 changes no public header.
tools/check_pins.py there: 32 libraries, 43 shared declarations, 0 mismatches. `campaign pin
--push` does not apply: Detent main pins consensus 00207af and reactor d28e5e0, and 8b10980 needs
this quest's reactor move and FetchFile adaptation, so the pin lands with the quest. Main merged
at Detent:03f9cee (docs only). EX-2's row brought to the final pins (A8). Evidence: the round 6
jobs rerun at this head, `campaign verify`; A7's A/B section is written from the A/B's logs.

Round 6 (resume brief, lead rulings): D193 release cut, finish as scoped, non-blocking findings
go to "After release". Pins: http_lib -> http:c483bc0; faultlab:86f9ce0 and consensus:b5c70f2
(dacab03 + the faultlab re-pin) come from the lead by message; final-head evidence (verify, the
exclusive A/Bs) waits for that message. Blocked on 4 ruled (b): the file set now holds
peer_history.{cc,hh} and test_history_transport.cc (Detent:7faf8136). Adaptation, behavior
unchanged: `history_reader` still reads the file whole through `history::serve` and offers it as
`transport::in_memory(bytes)`; the transport test reads `file->read()` inside its timed region,
flips voter two's byte as before, and returns `in_memory`. The probe's other error,
tests/detent_authority/test_history_large_base.cc:80, is outside the widened set (Blocked on 5).
Adaptation committed at Detent:5e1dab9. Local check under `quiet light` at consensus:dacab03
(`.scratch/hca/build`): detent_authority_service and test_authority_history_transport build with
no errors; authority_tls_certificates and test_authority_history_transport pass (2/2).
Blocked on 3 cleared (lead): pins committed at Detent:55dc203 (http_lib http:c483bc0, consensus
consensus:b5c70f2 = consensus main, faultlab faultlab:86f9ce0 = faultlab main); the large-base fix
at Detent:8599fab; main merged at Detent:ea35e7d (campaign files only). Whole local build at
consensus:dacab03 passed and the ten authority history tests passed (`ctest -R authority_history`).
tools/check_pins.py at the final pins: one mismatch, journal's top-level-only faultlab declaration
(Blocked on 6, msg-951). Was planned, once the lead's message names the final commits: one pin commit (http_lib http:c483bc0,
consensus final, faultlab 86f9ce0 or as named), the large-base line (Blocked on 5), then the round:
State ready for review, `campaign verify --for A1`, the evidence jobs (A1, A4/A12, A5/A10, A11)
and the exclusive A/Bs (A6/A13), State waiting on jobs.

Round 5 (resume brief, lead): main merged (Detent:d59f86b); pins at Detent:f3cf908: http
db4e734 (one read buffer per connection), consensus dacab03 (main), journal a2f10bf, completion
9ca83cc, faultlab 0d1d33d; reactor 9e966bd, task 477a7d3 unchanged. tools/check_pins.py at that
commit: one mismatch, "faultlab (CMakeLists.txt) declares journal at a412175; the manifest pins
a2f10bf" (Blocked on 3). Bench (Detent:b4ba9fa): both arms clear stale http/reactor overrides,
the build prints each arm's http commit, and BENCH_TRACE_ALLOCATIONS traces one extra op's
allocations after the measured loop. A6 experiment 1: 261208-073438-555ef3 (strict probe:
open's allocations by caller, main-thread `sample` profile, main e7b40fa vs head). Build probe
at the new pins: 261208-073451-bc328e. Lead's A/B e57d27 summarized (median of per-pair ratios):
open B/A 0.906 (59.6 -> 54.6 us), 41,074 -> 10,402 B, 30 allocations both; next-raw 1.026.
Round 4's 8ec10a vs main: open A 47.0 us, B 57.9 us (B/A 1.224); 27 vs 30 allocations, 8,068 vs
41,074 B.

Round 4 (lead's answer to Blocked on 1, then msg on d80a96): consensus suite 261208-005709-d80a96 at
consensus:2ea23c9 failed 178/180 on a test race (two fetch-alongside cases sharing a journal
directory), not the pin; the lead cherry-picked consensus main's fix onto the pin branch:
consensus:a631751 (00207af + reactor:9e966bd pin + that test fix). Pin target is now
consensus:a631751c9caccfedaa14e4b91f51ec83f57d5ded, committed at Detent:5fa7492 (suite 261208-024117-13cdd3 passed
180/180, read whole). Round 3's jobs at Detent:29f7f33 all passed, read whole (grep FAIL): A4/A12 172662 8/8,
A5/A10 53fc43 46/46, A1 29b3ac PASSED (4 ok), native ef04bb 242/242 (test_local_trusted_paths
skipped, as its own condition). The pin changes the authority's build inputs, so they are
resubmitted at the pin commit with `--inputs` so the A7/A8 docs commits keep them.
Bench smoke d64ac5 (1 pair, light): B/A caller CPU open +23% (151 vs 122 us; 41 KB vs 8 KB
allocated per op, 30 vs 27 allocations), next-raw -3%, next-zstd -2%, relay -2%, health-tls ~0,
health-plain ~0. Profile probe 261208-024337-809606 (light, `sample` 4 s of open, 30000 ops per arm): A 139 us,
B 160 us caller CPU per open; B alone shows `madvise` (78 samples, A none) and 41 KB vs 8 KB
allocated per op. Lead candidate: http's `client::exchange` keeps `std::array<char, 16384>` in
its coroutine frame, so each exchange allocates and frees a >16 KiB frame (macOS's small zone
returns its pages by madvise on free). Closing it is an http change after the security
acceptance and shared with Xapiand, so it is the owner's call (A6), not made here.
Round 4 submitted at Detent:3162c0e (code Detent:5fa7492), inputs src, include, tests, tools,
cmake, benchmarks, examples, bindings: A1 261208-032304-a3c669, A4/A12 261208-032307-8610cf,
A5/A10 261208-032309-bf4b38, A11 261208-032312-f8628a; A6/A13 exclusive A/B (9 rotating pairs,
base Detent@e7b40fa = main's code): session paths open:2000 next-raw:20 next-zstd:20
261208-032323-8ec10a, relay and probes relay:200 health-tls:500 health-plain:2000
261208-032326-ec92f4; gates native 261208-032332-5e80b5, pins 261208-032332-6c170f; CI
48049315265 (Docs 48049314718). CI 48024240056 at Detent:29f7f33 failed only pin-check (the
reactor mismatch this pin fixes); asan, tsan and the platform jobs passed there.
Superseded, all ended (nothing to cancel): round 3's 29b3ac, 172662, 53fc43, 23ee1b, ef04bb,
44f8cd (pins, failed), smoke d64ac5.
Lead (A6): the http fix (one read buffer per connection) is the lead's, on http
`fix/client-exchange-buffer` from http:fb99151; a pin bump and a security re-acceptance follow.
A7/A8 written at Detent:b5461f7 (docs only): EX-2's row, and docs/perf/http-client-adoption.md
with method, smoke and the open profile; its A/B section waits on 8ec10a and ec92f4. That
commit changes the code tree, so the gates at Detent:3162c0e (native 261208-032332-5e80b5, pins
261208-032332-6c170f) no longer count; the evidence jobs and the A/B keep counting (inputs). The
gates run once at the head after the http pin bump.

Round 3 (Detent:add9cb1, main merged at Detent:0ba071d): the security nits S1, S4, S5 folded in
(docs and checks only, no library or Detent product code). The consensus pin stays at
consensus:00207af (item 2, Blocked on 1).

1. Native gate 261207-230137-266b8b failed with "no matching function for call to 'run'": the
   compile line included `ref-http/`, a stale http checkout in the job slot. Round 1's iteration
   jobs (e.g. 261207-175000-46d41b) configured the slot's shared `.scratch/build` with
   `-DFETCHCONTENT_SOURCE_DIR_HTTP_LIB=$JOB_REF_HTTP` (http:b994384, `std::stop_token`); the gate's
   command does not unset it, and it ran first in round 2. The round's other jobs pass `-U` and
   passed. No code change: the cache now has no override, and no job of mine sets one in
   `.scratch/build` again (Ruling 9). The next native run is a clean configure of the pins.
2. Pins gate 261207-230138-cd9891: "consensus declares reactor at d28e5e0; the manifest pins
   9e966bd". Pinning consensus:f584487 (Detent:6a70eb4, as the lead asked) does not build: Docs CI
   48022969781 at Detent:82c7380 fails in `consensus/worker.h` (`journal::Close`,
   `Store::found`, `Frontier::closed`). consensus:f584487 is 93 commits past consensus:00207af and
   also pins journal:a2f10bf, completion:9ca83cc and faultlab:0d1d33d (Detent: journal:e860d7b,
   completion:834bbbd, faultlab:0b7a0b0), and faultlab:0d1d33d declares journal:a412175. Reverted
   to consensus:00207af (Detent:add9cb1); its round 3 jobs were cancelled before they ran.
3. S4: `client_adoption_checks.sh profiles HTTP OLD OUT` compares the server-only build's whole
   `_deps` set with http:24d2416's, and checks the comparison sees a difference (the plaintext
   client's set). S5: http:8d83536 (docs only, on http's quest branch above http:fb99151) points
   AGENTS.md and docs/TRANSPORT.md at `reactor::tls::Stream` and lists the client headers. S1:
   http-parser:f62ad38 (comment only, branch `quest/detent/http-client-adoption` on
   http-parser:38950a0, main) says what a single `chunked, gzip` list does. Neither moves a pin:
   Detent keeps http:fb99151 and http-parser:38950a0, both ancestors of those commits.
4. The relay test's failure line starts with "FAIL http upstream:" (it printed "http upstream:
   check failed at ..."; the detent-stop mutant job 261207-230128-64f610 shows the old line).
5. The bench hung at teardown (smoke 261207-230620-a7382f, cancelled): `sample` of the B arm's
   `open 200` showed main in `~Replay` joining the server thread, which sat in a blocking TLS read
   of the pool's kept-alive connection; the pool outlives `server` (declared before it). The bench
   now drops `options.connections` before returning and flushes its line (Detent:71d2c9d). Smoke
   again: 261208-005504-d64ac5 (probe, builds into the slot's `.scratch/bench` so the A/B's build
   step is incremental).

## Next

1. CI 48158690510 at Detent:1719860 completed green (macOS x86_64 and arm64, Linux gcc/clang/
   arm64, asan-ubsan, tsan, pin-check, bindings; freebsd and headers skipped by its plan). Later
   commits are docs and journal only.
2. The lead's review and the owner's call on A6's open gap (Result).

## Blocked on

Nothing. (6 cleared: consensus-journal-pin landed at consensus:8b10980, pinned at Detent:042b564.)

## Evidence

Round 6 superseded (lead, Blocked on 6): pins 261208-081218-69a5b3 failed on journal's faultlab
declaration alone, as expected; cancelled while queued: 261208-081217-4afda9, -081219-60dcdd,
-081222-bceba6, -081224-6d447d, -081226-537ea1, -081228-fdb0ec, -081230-f5254f. Probe for the
coming journal pin: 261208-081357-95b59b (whole build and native suite with journal at journal
main 10168c3 by FetchContent override, own build directory under $JOB_OUT, light): passed,
242/242; Detent needs no code change for that journal.
A6 probe experiment 2, 261208-074007-8d3da7 (exclusive, 9 rotating pairs, open:2000, median of
per-pair ratios to b = http db4e734): A/A b2 0.973, c (no release-time MSG_PEEK) 0.961, d (no
MSG_PEEK at all) 0.935; medians b 59.1, b2 61.4, c 59.8, d 56.5 us; allocations 30 and 10,402 B
in every arm. The peeks cost at most about 4% of open beyond the A/A spread: after release.
Was: round 6 (code Detent:ea35e7d, State ready for review at Detent:10ed0fa; http:c483bc0,
consensus:b5c70f2, faultlab:86f9ce0; inputs src, include, tests, tools, cmake, benchmarks,
examples, bindings): gates native 261208-081217-4afda9, pins 261208-081218-69a5b3 (expected to
fail on Blocked on 6 alone); A1 261208-081219-60dcdd; A4/A12 261208-081222-bceba6; A5/A10
261208-081224-6d447d; A11 261208-081226-537ea1 (http ref http:c483bc0, old http:24d2416); A6/A13
exclusive A/B, base Detent@83e510c (main's code), 9 rotating pairs: session paths
261208-081228-fdb0ec, relay and probes 261208-081230-f5254f. A6 probe experiment 2:
261208-074007-8d3da7 (running). CI: the push of this head.

Round 3 jobs (Detent at Detent:71d2c9d, State at Detent:29f7f33; http at http:fb99151):
A1 261208-005529-29b3ac, A4/A12 261208-005528-172662, A5/A10 261208-005528-53fc43, A11
261208-005532-23ee1b, gates native 261208-005536-ef04bb and pins 261208-005537-44f8cd (fails:
Blocked on 1), Detent CI 48024240056 (asan, tsan). Round 3 cancelled before running (superseded):
261208-004723-*, 261208-004726-e2f4e7, 261208-004728-*, 261208-005313-*, 261208-005316-cac552,
261208-005319-1e25e9; 261208-005319-d5d3a2 (pins at Detent:4582e22: the same reactor mismatch).
The table below is round 2's until round 3's jobs pass.

Round 7 (code Detent:49a1ca3; pins Detent:042b564: http c483bc0, reactor 9e966bd, consensus
8b10980, journal 804b671, faultlab 86f9ce0). Round 2's table (Detent:de8e1c7) is superseded; its
mutant jobs stay A5's fails-without.

| Criterion | Evidence |
|---|---|
| A1 | 261208-125131-ec4726 (`client_adoption_checks.sh private`: PASSED, 4 ok); gate pins 261208-125124-a6d4c1 (32 libraries, 43 shared declarations, 0 mismatches) |
| A2 | [manual] lead: http and reactor on their mains, CI runs named |
| A3 | gate native 261208-125123-6369b2 (242/242, test_local_trusted_paths skipped by its own condition); asan, tsan: Detent CI 48158690510 at Detent:1719860, linux-asan-ubsan and linux-tsan green |
| A4 | 261208-125134-27554c (8/8) |
| A5 | 261208-125137-26a48d (46/46); fails-without: F1 261207-230036-be21b7, F2a 261207-224229-3532d8, F2b 261207-224233-efe56a, F3 261207-230040-9eb53c, F4 261207-230043-3a4aa2, F5 261207-230048-89ab47, F6 http 261207-230051-cc3f0c, F6 Detent 261207-230125-accac3, F7 261207-230055-a91e99, run's stop token 261207-230059-c1ab08, relay stop bridge 261207-230128-64f610 |
| A6 | exclusive A/B, base Detent@83e510c (main's code), 9 rotating pairs: 261208-125142-9b934e, 261208-125145-75f221. The +13.2% full copy is closed (next-raw 0.924, next-zstd 0.910); the open's gap remains, 1.234 (56.2 -> 65.6 us, A/A 0.160), brought to the owner (Result) |
| A7 | [artifact] `docs/perf/http-client-adoption.md`, "Exclusive A/B (A6, A13)" (Detent:3bc5a0d) |
| A8 | [artifact] `docs/EXTRACTION_CHECKLIST.md`, EX-2's row (Detent:49a1ca3) |
| A9 | [manual] lead names the http commit (http:fb99151) and its CI run (48006619911, green) |
| A10 | 261208-125137-26a48d (46/46) |
| A11 | 261208-125139-935a5d (`client_adoption_checks.sh profiles`: PASSED, 16 ok; http ref http:c483bc0, old http:24d2416) |
| A12 | 261208-125134-27554c (8/8) |
| A13 | 261208-125142-9b934e, 261208-125145-75f221: allocations, bytes, connections, peak RSS and admitted ledger peak per path (`docs/perf/http-client-adoption.md`) |
| A14 | [artifact] `docs/EXTRACTION_CHECKLIST.md`, "EX-2 inventory" (Detent:e858230) |

Round 1 (superseded by round 2's heads, cancelled while queued): 261207-224429-635152,
261207-224433-44a5a1, 261207-224437-95d50c, 261207-224441-2f7330, 261207-224133-cc7c78 and the
http mutant jobs 261207-224153-12e4ec, -224158-df8ca8, -224203-f98e61, -224208-1bb0d8,
-224212-e6e500, -224218-3878bb, -224446-e7e8b3. Kept: the reactor mutants (reactor unchanged).
Earlier: 261207-174956-94069d, 261207-175000-46d41b (r4 iteration, passed); 261207-154126-bdf4e6
(reactor suite at reactor:9e966bd, passed); 261207-224455-0e445a (bench smoke: failed, no output
directory, fixed); 261207-224501-83a026 (native at Detent:daf8749, cancelled for 261207-230137-266b8b).

## Result

Detent's private HTTP clients are deleted; the session, the relay upstream and the probes run on
`http::client` (http:c483bc0) over `reactor::tls` (reactor:9e966bd), with consensus:8b10980 and
journal:804b671. Round 7's jobs all passed, each log read whole (grep FAIL): native 242/242, A1
and A11 PASSED, A4/A12 8/8, A5/A10 46/46, pins 0 mismatches. Costs against main
(`docs/perf/http-client-adoption.md`, 9b934e and 75f221): the 100K-record copy 8-9% less caller
CPU (A6's +13.2% closed); relay and probes within A/A noise.

For the owner (A6): the session open still costs a median 9.4 us (+23%) more caller CPU than main
(56.2 -> 65.6 us, A/A noise 0.160, per-pair 1.00-2.02), 30 vs 27 allocations, 10,402 vs 8,068 B.
The pool's MSG_PEEK checks explain at most about 4%; the rest is not attributed. An open runs
once per session, not per record. Options: (a) land with the gap recorded and attribute it in
http after release (recommended); (b) hold the landing for an attribution round (a `sample`
profile and allocation trace of open at http:c483bc0 vs main).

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

9. No job of this quest configures the slot's shared `.scratch/build` with a FetchContent source
   override: a job that builds against a ref uses its own build directory under `$JOB_OUT`. Round
   1's overrides outlived their jobs in the CMake cache and failed round 2's native gate.
10. S2 (no-certificate check) is not taken: it is an http code change after the security
    acceptance, Detent's contexts cannot meet it (`configure` offers no aNULL suites), and its test
    needs anonymous TLS 1.2 suites at security level 0, which CI's OpenSSL builds may not offer.
    Recommend it as a follow-up in http.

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
6. Lead (round 3 brief: pins, native failure, S1-S5, A6/A7/A8/A13): consensus:f584487 pinned and
   reverted, it does not build with Detent's journal (Doing 2, Blocked on 1); the native failure
   was the slot's stale FetchContent override, not code (Doing 1, Ruling 9); round 2's jobs read
   whole (Next 1); S1 http-parser:f62ad38, S4 the profiles check, S5 http:8d83536 (all docs or
   checks), S2 not taken (Ruling 10); the bench's teardown hang fixed (Doing 5), A/B next.
7. msg-943 (mine to the lead, the faultlab journal_src pin): answered by the lead, option (a):
   faultlab:86f9ce0 and a consensus re-pin come; final-head evidence waits for them (Blocked on 3).
8. msg-946 (mine to the lead, test_history_large_base.cc outside the set): ruled (a), closed by
   the lead; the one-line fix is committed (Doing, round 6).
9. msg-951 (mine to the lead, journal's faultlab declaration): ruled, the journal wave (Blocked
   on 6); superseded jobs cancelled; the journal 10168c3 probe submitted (95b59b).

10. msg-2 (lead: Blocked on 3 answered, final pins; Blocked on 1 ruled earlier): pins committed
    at Detent:55dc203; Blocked on 1-5 removed as ruled, only 6 stays open.

11. msg-1 and msg-2 (lead, re-listed at the round 7 resume): both already answered above (1 and
    10); round 7 changes nothing for either.

## After release

1. A6: the pool's two MSG_PEEK `pending()` checks per pooled open cost at most about 4% of open
   beyond the A/A spread (8d3da7). http's to weigh, not this quest's.
