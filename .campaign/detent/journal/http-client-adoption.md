# http-client-adoption: journal

State: waiting on jobs 261207-174956-94069d 261207-175000-46d41b (iteration builds, r4)
Quest: .campaign/detent/quests/http-client-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix round 1 of 2 of the design review (`.campaign/detent/reviews/http-client-adoption-design.md`,
CHANGES), then the implementation. Worktrees (branch `quest/detent/http-client-adoption` in each):
http `/Users/kronuz/code/Kronuz/http-wt/detent/http-client-adoption`, reactor
`/Users/kronuz/code/Kronuz/reactor-wt/detent/http-client-adoption`, Detent (this one).

1. Design rev 2: http `docs/design/client.md` (http:5529f6b) answers F1-F7 (and F8-F11 as notes).
2. reactor: `reactor_tls_stream.h` (`reactor::tls::Stream`, `pending()`), its tests: reactor:43b0b07,
   reactor:9e966bd (includes). Suite green, job 261207-154126-bdf4e6 (iteration).
3. http: `Request::serialize`, `http_response_parser.h`, `http_client.h` (connect, exchange, run),
   `http_client_tls.h` (TLS connect, Pool), CMake targets `http::client`, `http::client_tls`,
   `HTTP_BUILD_SERVER`/`HTTP_BUILD_CLIENT`; server onto `reactor::tls::Stream`; tests: http:f3aa973.
   Iteration job 261207-154217-7beca0.
4. Detent: delivery session on `Pool` + `ResponseParser` (Detent:dbf7c28, the previous session's
   uncommitted work, kept); relay upstream and health probes on `run` (Detent:461d122);
   `test_connection_pool.cc` rewritten, `test_session_head_admission.cc` (F6). Iteration job
   261207-154818-267068 (refs to the http and reactor worktrees).

Mutants for the round's fails-without jobs (local branches `mutant/http-client-adoption/*`):
reactor P2 `0acc425` (pending() on SSL_pending; `reactor_tls_stream_test read_ahead`), P3 `30d9b39`
(pending() on FIONREAD; `peer_fin`). Held until State is ready for review.
http mutants on http:b994384 (`mutant/http-client-adoption/*`, remake if the base moves): f1-unopened
b752ab4 (`client_tls_test connect`), f3-past 3f1ee9a (`reuse`), f4-closed 21c764d (`lifecycle`),
f5-executor 9cdecd6 (`executor`), f7-thread 948b3cb (`client_test blocking`), f6-admit 8b793bd
(`client_test callbacks`). Detent F6 (drop `parser.set_head_admission`) is made on the green head.

## Next

1. Read iteration jobs 261207-174956-94069d (http suite at http:b994384, reactor 9e966bd) and
   261207-175000-46d41b (Detent client paths at Detent:241e714, refs http b994384, reactor 9e966bd);
   fix what they show. r3 (261207-165823-262b07, 261207-165825-47c470) failed to compile:
   `ResponseParser(Limits limits = {})` (clang: a nested class's member initializers in the
   enclosing class's default argument; every TU including the parser), client_test copied the
   move-only `http::Request`, and the bench's `Discard::Frame` lacked `piece`. Fixed in
   http:b994384 and Detent:241e714. The other suites of http passed in r3 (14 of 16; client and
   client_tls not built).
2. Mutants (`.scratch/detent/http-client-adoption/mutant.py`) on the green http head: F1 handshake
   builds the stream on an unopened socket (`client_tls_test connect`); F3 bytes past the response
   accepted (`client_tls_test reuse`); F4 release ignores close() (`lifecycle`); F5 no executor
   check (`executor`); F7 no task-thread check (`client_test blocking`); F6 http no admit()
   (`client_test callbacks`); F6 Detent no `set_head_admission` (`test_delivery_session_head_admission`).
   Edits (http_client.h / http_client_tls.h / http_response_parser.h): F1 `Stream stream(std::move(socket),`
   -> a fresh unopened socket; F3 `if (n && parser.feed(input.data(), n) < n) {` -> feed without the
   check; F4 drop `&& !closed_` in release(); F5 drop the `caller != executor_` line; F7 drop the
   `task::current()` line in run(); F6 `if (admission_) { admission_(bytes); }` -> nothing.
3. Push the http and reactor quest branches; pin `cmake/dependencies.json` http_lib and reactor to
   them; then State ready for review and the round's jobs: A1 build-and-grep (no http_parser,
   connection_cache, asio::ssl::stream in the client paths), `campaign verify --for A3`, A4/A12
   (`test_delivery_client_wire`, `test_http_upstream`, `test_authority_transport_https`), A5/A10
   (client paths, coordinator, relay, authority suites), A11 (configure per profile: Detent
   managed-agent-only fetches no radix_router; http `HTTP_BUILD_SERVER=OFF` fetches neither router
   nor compressors, and with OpenSSL disabled builds `http::client` without `http::client_tls`;
   `HTTP_BUILD_CLIENT=OFF` fetches what main does), and the fails-without jobs.
4. A6/A7/A13: `tests/detent_delivery/bench_client_paths.cc` (written, Detent:cd1d42c; A/B driver
   `bench_client_paths.sh build|run`; compile-checked by 261207-161837-b1863b) (caller CPU per op on the client
   thread, allocations, connections; workloads pooled open, 100K next raw and zstd, relay fetch,
   health TLS and plain), A/B against main with `--ref base=`, exclusive; `docs/perf/http-client-adoption.md`.
5. EX-2 row in `docs/EXTRACTION_CHECKLIST.md` (A8) once the pins and numbers exist.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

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
