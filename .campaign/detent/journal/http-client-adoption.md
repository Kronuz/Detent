# http-client-adoption: journal

State: waiting on jobs 261207-224429-635152 261207-224433-44a5a1 261207-224437-95d50c 261207-224441-2f7330 261207-224133-cc7c78 261207-224501-83a026 261207-224502-3620c6 261207-224455-0e445a 261207-224153-12e4ec 261207-224158-df8ca8 261207-224203-f98e61 261207-224208-1bb0d8 261207-224212-e6e500 261207-224218-3878bb 261207-224229-3532d8 261207-224233-efe56a 261207-224446-e7e8b3
Quest: .campaign/detent/quests/http-client-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 of the implementation, after the design review's fix round (`.campaign/detent/reviews/
http-client-adoption-design.md`, CHANGES; F1-F7 answered in http `docs/design/client.md` rev 2,
http:5529f6b). Worktrees (branch `quest/detent/http-client-adoption` in each, all pushed): http
`/Users/kronuz/code/Kronuz/http-wt/detent/http-client-adoption` (head http:59505ef), reactor
`/Users/kronuz/code/Kronuz/reactor-wt/detent/http-client-adoption` (head reactor:9e966bd), Detent
(this one; code head Detent:38cf876, pins http_lib http:59505ef and reactor reactor:9e966bd).

Done this session: r4 iteration logs read whole (261207-174956-94069d: http 16/16; 261207-175000-46d41b:
Detent client paths 11/11; warnings only Asio's OpenSSL 4.1 deprecations and LZ4's); reactor branch
pushed; http pins reactor:9e966bd (http:59505ef) and is pushed; Detent pins both (Detent:65e0814);
`tests/detent_delivery/client_adoption_checks.sh` (A1 `private`, A11 `profiles`; Detent:288c8d1);
the bench builds both arms with Apple Clang and reports the ledger's peak (Detent:38cf876). No job
of this quest was cut by the 18:15-21:55 freeze (none timed out or was interrupted).

Mutants (local branches `mutant/http-client-adoption/*`, one commit on each head):
http on http:59505ef: f1-unopened bf2f5f9, f3-past 9fb2c5f, f4-closed 54914a9, f5-executor 6b5886a,
f6-admit 658b8ca, f7-thread 8e00a2e; reactor on reactor:9e966bd: p2-ssl-pending 0acc425,
p3-fionread 30d9b39; Detent on Detent:38cf876: detent-f6-admit eb0ee68 (drops `set_head_admission`).
Remake with `.scratch/detent/http-client-adoption/mutant.py` (home) if a head moves.

## Next

1. Read every job below whole when it ends (grep FAIL, never tail); fix what fails.
2. The bench smoke (261207-224455-0e445a) gives each workload's time per op: pick counts so one
   A/B/A pair of every workload fits an exclusive hold (30 min cap; split by workload if not), then
   `campaign job submit --level exclusive --for A6,A13 --ref base=<home>@e7b40fa --build
   'tests/detent_delivery/bench_client_paths.sh build $JOB_REF_BASE $JOB_OUT/bench' -- bash -c
   'tests/detent_delivery/bench_client_paths.sh run $JOB_OUT/bench 5 ...'`. Base is the quest's
   merge base with main (Detent:e7b40fa), so the A/B is this change alone.
3. Write `docs/perf/http-client-adoption.md` (A7: before/after with the A/A, caller CPU per op, the
   +13.2% and 8-9 us questions answered or the gap to the owner with numbers), then EX-2's row in
   `docs/EXTRACTION_CHECKLIST.md` (A8). A14's inventory is written (Detent:e858230).
4. CI: Detent run 48004803983 (asan, tsan; push of Detent:daf8749), http run 48003648347 (http:59505ef),
   reactor run 48003580738 (reactor:9e966bd, success).

## Blocked on

1. The pins gate (lead): consensus at its pin consensus:00207af declares reactor reactor:d28e5e0, and
   http now declares reactor:9e966bd, so `tools/check_pins.py` cannot pass with any one reactor pin
   (job 261207-224502-3620c6 shows it). Options: (a) land reactor's branch on reactor main by fast
   forward (reactor:9e966bd's parent chain is on reactor:d28e5e0, main's head, so the SHA stays),
   then a one-line consensus commit moving its reactor pin to reactor:9e966bd and Detent's consensus
   pin to that commit; (b) hold the reactor change until consensus moves for another reason.
   Recommend (a), in the same pin wave as http (also a fast forward of http main http:24d2416 to
   http:59505ef, so Detent's pins already name main revisions after it, A1). Consensus is outside
   this quest's file set and repositories.
2. A2 and A9 are the lead's: land http and reactor on their mains with CI green and name the runs.

## Evidence

Round 1 jobs, at Detent:38cf876 unless noted (State ready for review at Detent:daf8749):

| Criterion | Evidence |
|---|---|
| A1 | 261207-224437-95d50c (`client_adoption_checks.sh private`); pins gate 261207-224502-3620c6 (blocked, above) |
| A2 | [manual] lead: http and reactor on their mains, CI runs named |
| A3 | gates: native 261207-224501-83a026; asan, tsan in CI run 48004803983 |
| A4 | 261207-224433-44a5a1 (`test_delivery_client_wire`, `test_http_upstream`, `test_authority_transport_https`, session tests) |
| A5 | 261207-224429-635152 (Detent suites); 261207-224133-cc7c78 (http suite at http:59505ef, reactor from its pin); fails-without: F1 261207-224153-12e4ec, F2a 261207-224229-3532d8, F2b 261207-224233-efe56a, F3 261207-224158-df8ca8, F4 261207-224203-f98e61, F5 261207-224208-1bb0d8, F6 http 261207-224212-e6e500, F6 Detent 261207-224446-e7e8b3, F7 261207-224218-3878bb |
| A6 | pending: exclusive A/B (Next 2) |
| A7 | pending: `docs/perf/http-client-adoption.md` |
| A8 | pending: EX-2 row in `docs/EXTRACTION_CHECKLIST.md` |
| A9 | [manual] lead names the http commit (http:59505ef) and its CI run (48003648347 in progress) |
| A10 | 261207-224429-635152 (session, relay, health probe callers; authority and relay servers; managed system tests) |
| A11 | 261207-224441-2f7330 (`client_adoption_checks.sh profiles`, http at http:59505ef) |
| A12 | 261207-224433-44a5a1 |
| A13 | pending: exclusive A/B (Next 2) |
| A14 | [artifact] `docs/EXTRACTION_CHECKLIST.md`, "EX-2 inventory" (Detent:e858230) |

Other jobs examined: 261207-174956-94069d, 261207-175000-46d41b (r4 iteration, passed);
261207-154126-bdf4e6 (reactor suite at reactor:9e966bd, passed); 261207-224455-0e445a (bench smoke,
a probe). Cancelled as superseded by the bench commit: 261207-224056-c93050, 261207-224106-c35a59,
261207-224111-a5ad72, 261207-224121-baf9db, 261207-224240-eb9a85.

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
