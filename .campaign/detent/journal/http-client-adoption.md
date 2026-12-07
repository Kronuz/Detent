# http-client-adoption: journal

State: blocked on lead: Xapiand lead agreement on the http client API, design check of the pool lifecycle table, and a wider file set
Quest: .campaign/detent/quests/http-client-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Design gate. The design is http `docs/design/client.md` on http branch
`quest/detent/http-client-adoption` (http:60e952e, pushed), worktree
`/Users/kronuz/code/Kronuz/http-wt/detent/http-client-adoption`; a reactor worktree for the
`TlsStream` move is at `/Users/kronuz/code/Kronuz/reactor-wt/detent/http-client-adoption` (branch
`quest/detent/http-client-adoption`, at reactor main d28e5e0, no commits yet).

Findings that shape it (read at Detent:f517a8f, http:24d2416):
1. Detent has three private clients now, not the October ones: the W5 delivery session
   (`src/detent_delivery/namespace_session.cc` + `connection_cache.cc`, coroutine, TLS, pooled),
   the relay upstream (`src/detent_relay/http_upstream.cc`, blocking, TLS, an io_context per
   attempt) and the health probe (`include/detent_transport/https_client.hh`, used by
   `src/detent_relay/main.cc` and `src/detent_authority/main.cc`). The plain polling client the
   +13.2% / 8-9 us gap was measured on is deleted (legacy removal); the gap's path no longer exists.
2. `track/http-integration` (http:bd3e8e1) is 144 commits behind http main, predates http on task,
   and carries a second (POSIX) driver, a double head scan and a 4 KiB body copy. Not ported; its
   tests seed the qualification list. Its http-parser/compressors/allocators prerequisites served
   only the deleted polling client: not needed (Kronuz/http-parser is strict by default).
3. http's server `TlsStream` (http_asio_tls.h) is the common TLS to move into reactor.

## Next

1. On the lead's go: reactor `reactor::tls::Stream` (+ `pending()`), http server onto it; http
   `Request::serialize`, `ResponseParser`, `http::client` driver and `Pool`, with the tests the
   quest's A9 lists; library CI.
2. Baseline measurements on Detent main (A6/A13 arms) with a driver under tests/detent_delivery.
3. Detent adoption, deleting the inventory in the design's "Detent adoption" table; pins.

## Blocked on

Lead, three items:
1. The quest's contract: "Library API changes are shared with Xapiand and need the Xapiand lead's
   agreement first." Ask the Xapiand lead to read http `docs/design/client.md` (branch above):
   `Request::serialize`, `ResponseParser`, `http::client`, the `TlsStream` move to reactor (Xapiand
   rebuilds; no behavior change) and the CMake split (`HTTP_BUILD_SERVER`, `HTTP_BUILD_CLIENT`).
   Recommendation: agree as written; record in `docs/SHARED_LIBRARY_DECISIONS.md` (not my file).
2. A design check (design lens) of the pool lifecycle table and of Limit 2 (header bytes charged
   to the ledger at headers-complete rather than per callback; bounded by 64 KiB per exchange).
3. File set: the relay upstream and the health probe's callers are outside it. Need
   `src/detent_relay/http_upstream.cc`, `src/detent_relay/CMakeLists.txt`, `src/detent_relay/main.cc`,
   `src/detent_authority/main.cc`, `tests/detent_relay/**` (test_http_upstream.cc, its mutant
   patches, relay_probe.cc) and `tests/detent_authority/test_transport_https.cc` (only that
   directory's CMakeLists.txt is in the set). Without them A1 cannot hold.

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
