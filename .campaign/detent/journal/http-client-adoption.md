# http-client-adoption: journal

State: working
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

## Next

1. Fix what the iteration jobs show (http, Detent).
2. Mutants for F1, F3, F4, F5, F7 (http) and F6 (Detent); pins to the pushed quest branches.
3. EXTRACTION_CHECKLIST EX-2 row and inventory (A8, A14); measurements (A6, A7, A13).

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

## Messages

1. msg-1 (lead): done. The four conditions are recorded in `docs/SHARED_LIBRARY_DECISIONS.md`,
   "Shared HTTP clients and common TLS (December 7)"; the design review's F1-F7 are answered in
   http `docs/design/client.md` rev 2 (http:5529f6b); the widened file set is used.
