# http-client-adoption: journal

State: blocked on lead: the consensus commit that pins journal:804b671 (consensus-journal-pin, Blocked on 6); waiting on job 261208-081357-95b59b
Quest: .campaign/detent/quests/http-client-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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

1. Read round 3's jobs whole when they end (grep FAIL, never tail); fix what fails. Round 2's
   were read whole: all passed or killed their mutant except the two gates (Doing 1, 2). F1's
   mutant dies by an uncaught `system_error` (a crash, no FAIL line); the rest print FAIL lines.
2. Once the lead rules on Blocked on 1, pin the consensus commit named and rerun the pins gate.
3. Bench smoke 261208-005504-d64ac5 (probe, light) gives each workload's time per op; then the
   exclusive A/B, at most 10 minutes per job, split by workload: `campaign job submit --quest
   http-client-adoption --level exclusive --minutes 10 --for A6,A13 --ref
   base=<home>@e7b40fa --build 'tests/detent_delivery/bench_client_paths.sh build $JOB_REF_BASE
   .scratch/bench' -- bash -c 'tests/detent_delivery/bench_client_paths.sh run .scratch/bench 5
   WORKLOAD:COUNT ...'`, counts from the smoke.
4. Write `docs/perf/http-client-adoption.md` (A7) and EX-2's row in `docs/EXTRACTION_CHECKLIST.md`
   (A8). A14's inventory is written (Detent:e858230).

## Blocked on

1. The pins gate (lead): consensus:00207af declares reactor:d28e5e0 against the manifest's
   reactor:9e966bd, and consensus main (consensus:f584487) carries a journal, completion and
   faultlab wave Detent has not taken (Doing 2). Options: (a) a one-line consensus commit on
   consensus:00207af moving only its reactor pin to reactor:9e966bd, pushed as a consensus branch or
   tag, and Detent pins it: Detent's consensus code is unchanged, the gate passes, but the pin is
   off consensus main until consensus-journal-pin's wave; (b) move Detent's consensus, journal,
   completion and faultlab pins together now (consensus-journal-pin's planned "Detent's pins move
   together", 93 consensus and 35 journal commits, and faultlab's journal declaration must agree
   first); (c) land with the pins gate waived, recorded, until (b). Recommend (a): smallest, and
   it keeps the gate unloosened (D152).
2. A2 and A9 are the lead's: land http and reactor on their mains with CI green and name the runs.
3. The pins gate (lead, ruled (a) on msg-943): faultlab:0d1d33d's CMakeLists.txt declares
   `journal_src` at journal:a412175 against the manifest's journal:a2f10bf. The lead reapplies
   pin-wave's move as faultlab:86f9ce0 (suite 261208-073820-b770b0), pushes faultlab main, then
   re-pins faultlab in consensus and pushes consensus main. Waiting for those two commits: they
   go in one more pin commit (f3cf908 is already committed; no rewrite), with http_lib at
   http:c483bc0 (lead: http main; `git diff db4e734 c483bc0` touches only CMakeLists.txt, the
   TSan skip and FreeBSD libexecinfo of client_alloc_test, so the A6 probes at db4e734 hold).
4. Ruled by the lead (resume brief 3): widen the files, adapt with behavior unchanged (Doing,
   round 6). Was: consensus:dacab03 does not build with Detent (build probe 261208-073451-bc328e, Detent:b4ba9fa):
   transport-budgets (consensus:99016dc..775a356) makes FetchReader return
   optional<FetchFile{size, read}>; src/detent_authority/peer_history.cc:8,
   tests/detent_authority/test_history_transport.cc:126-133 and test_history_large_base.cc:80 use
   optional<string>. None is in this quest's files, and the adoption (size without reading, read
   lazily, so the serving pool counts the reply first) is an authority mechanism change. Options
   (msg-945): (a) pin only http c483bc0, keep consensus a631751 and its wave pins (the pins gate
   passed there, 6c170f), the wave and FetchFile go to consensus-journal-pin; (b) widen the files
   and adopt FetchFile here; (c) consensus 83cb64e, off main with a faultlab re-pin. Recommend (a). The final-head evidence
   (verify, A1, A4/A12, A5/A10, A11, A13, the exclusive A/Bs) waits for them; A6's probes go on.
5. Ruled (a) on msg-946 (lead, closed): the set holds test_history_large_base.cc; its line 80
   reads `file->read()` (Doing). Was: tests/detent_authority/test_history_large_base.cc is outside the widened file set and fails to
   build at consensus:dacab03 (probe bc328e, line 80: `bytes = read(name)` assigns
   optional<FetchFile> to optional<string>). The fix, behavior unchanged, replaces line 80
   `bytes = read(name);` with `if (auto file = read(name)) bytes = file->read();` (the size check
   on the next lines stays). Options: (a) widen the set by that one file and I commit it; (b) the
   lead commits it on this branch. Recommend (a). Sent as msg-946. The round's build waits for it.
6. Ruled (lead, msg-951): journal:804b671 (journal main 10168c3 + the faultlab pin) -> consensus-
   journal-pin pins it on consensus main -> this quest pins journal:804b671 and that consensus
   commit, then the final-head evidence; this quest lands after consensus-journal-pin. Was: tools/check_pins.py reports "journal
   (CMakeLists.txt) declares faultlab at 0d1d33d; the manifest pins 86f9ce0". journal:a2f10bf
   (and journal main) declares faultlab only inside `if(CMAKE_SOURCE_DIR STREQUAL
   CMAKE_CURRENT_SOURCE_DIR)`, never configured as Detent's dependency. Options: (a) check_pins.py
   skips that top-level-only block (tools/, outside the set); (b) journal re-pins its test faultlab,
   then consensus and Detent re-pin journal; (c) waive the one mismatch, recorded. Recommend (a).

## Evidence

Round 6 superseded (lead, Blocked on 6): pins 261208-081218-69a5b3 failed on journal's faultlab
declaration alone, as expected; cancelled while queued: 261208-081217-4afda9, -081219-60dcdd,
-081222-bceba6, -081224-6d447d, -081226-537ea1, -081228-fdb0ec, -081230-f5254f. Probe for the
coming journal pin: 261208-081357-95b59b (whole build and native suite with journal at journal
main 10168c3 by FetchContent override, own build directory under $JOB_OUT, light).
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

## After release

1. A6: the pool's two MSG_PEEK `pending()` checks per pooled open cost at most about 4% of open
   beyond the A/A spread (8d3da7). http's to weigh, not this quest's.
