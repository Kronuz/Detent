# http-client-adoption review: design

Commit: http:60e952e (`docs/design/client.md`; Detent quest branch at Detent:ba0859f, journal only)
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The shape is right: one parser and one task driver, blocking callers on a private loop, one TLS
stream in reactor, and the earlier candidate used for tests only. This is one text fix round on
the pool lifecycle, `pending()`, the client's TLS construction and Limit 2; disputes after it go
to probes run as jobs.

## Evidence I relied on

No job proves a criterion yet (`campaign status http-client-adoption`: 0 of 14). The design is
judged against the code it cites: http:60e952e `http_asio_tls.h`, `http_message.h`; reactor:d28e5e0
`reactor_tls.h`; task:477a7d3 `task_asio.hh`, `task/scheduler.hh`, `docs/mechanisms/transfers.md`;
Detent main `connection_cache.cc`, `namespace_session.cc`, `http_upstream.cc`, `https_client.hh`,
`await_io.hh`, `mirror_service.cc`, `coordinator.cc`; consensus main `admission_join.h`,
`session.h`; Xapiand main (no source use of `TlsStream` or `http_asio_tls.h`). The quest's Contracts
(msg-911: the Xapiand lead's four conditions) are read as binding.

## What I checked myself

Probe job 261207-150537-804925 (exit 0; 261207-145144-0cf633 failed to compile the probe itself, a const `X509_NAME` in my code, fixed), `.scratch/detent/review-http-client-adoption-design/` (`probe.cc`, `run.sh`;
asio from the consensus build's FetchContent copy, Homebrew OpenSSL 3), rerunnable on a fix:

1. P1: `socket.non_blocking(true)` on an unopened `asio::ip::tcp::socket`, as `TlsStream`'s
   constructor does, throws "non_blocking: Bad file descriptor" (F1).
2. P2: client with `SSL_read_ahead(1)`, the server writes an 8-byte response and a 5-byte record
   in one flight; after the client reads the 8 bytes, `SSL_pending=0`, `SSL_has_pending=1` (F2).
3. P3: loopback connection whose peer closes (FIN, no bytes): `available()=0`,
   `recv(MSG_PEEK|MSG_DONTWAIT)=0`, that is, EOF (F2).

## Answers to the four questions

1. Pool lifecycle: not complete. The table covers acquire, successful connect and release, but not
   connect failure, cancellation or deadline mid-exchange, a peer closing an Idle connection, bytes
   past the response, or owner shutdown with leases out (F4). Two poisoned states pass `pending()`
   as specified (F2), bytes past the response pass it by construction (F3), and reuse rests on the
   caller's word (F3). No leak path found: every lease ends in release, and a release that is not
   reusable retires; the open risk is destruction order against the loop (F4).
2. Limit 2: the ledger's bound does not hold before headers-complete. Up to 65,536 head bytes plus
   128 fields' storage plus the 16 KiB read buffer per in-flight exchange are outside it, held as
   long as the caller's deadline lets a slow header stream run; the only cap meanwhile is
   `ResponseParser` Limits times the in-flight exchanges, which the design does not bound (F6).
3. One driver for blocking callers: no deadlock in Detent's callers, which run on their own threads
   (`mirror_service.cc:431-432,549`; the relay and authority CLIs' main). task's per-scope
   trampoline (task `docs/mechanisms/transfers.md`, every `running_on` carries a
   `fresh_trampoline`) makes a nested private loop correct even on a reactor thread, but it stalls
   that reactor up to the deadline and deadlocks until the deadline when the peer is served by the
   same reactor. The pool's executor check is dropped from the API (F5); the rule for blocking
   callers is unstated (F7).
4. TLS move: the server constructs the stream from an accepted, open socket, so its behavior and
   bytes are unchanged and Xapiand only rebuilds (msg-911 conditions 3 and 4 hold, provided F1's fix
   leaves the server constructor as is). The client cannot use the stream as the design writes it
   (F1). One shape: Detent's three `asio::ssl::stream` users are all deleted, so Detent and http
   share one stream; consensus keeps `asio::ssl::stream` for peer transport (F8).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | The client cannot hold a `reactor::tls::Stream` before TCP connect, so `connect(reactor::tls::Stream&, endpoint, token)` and a Fresh lease's `stream()` do not work with the stream "unchanged except for the name and `pending()`": its constructor calls `socket_.non_blocking(true)`, which throws on an unopened socket. The API sent to the Xapiand lead does not match what can be built. | `http_asio_tls.h:59-60`; probe P1 | State the client's construction: `connect` opens and connects the TCP socket, then builds the stream and calls `bind_hostname` (a Fresh entry holds the socket, or an `optional<Stream>`), with the server's constructor and bytes as they are (msg-911 condition 3). Test: a client lease connects and handshakes against `tls_asio_test`'s server, and refuses a wrong name with `Failure::trust`. |
| F2 | yes | defect | `pending()` as specified (`SSL_pending`, BIO bytes, socket bytes available) misses two poisoned connections. (a) The stream sets `SSL_read_ahead`, so a whole record sent after the response (a stray second response) can sit unprocessed in OpenSSL's buffer with `SSL_pending() == 0`; `SSL_has_pending()` sees it. (b) A peer's FIN on an Idle connection leaves FIONREAD at 0, so a closed connection is leased again and the next request fails; a non-blocking `recv(MSG_PEEK)` returns 0. | `http_asio_tls.h:90`; design "TLS in reactor"; probes P2, P3 | `pending()` (or a renamed check) is `SSL_has_pending`, BIO bytes, and a non-blocking peek that reports bytes, EOF or an error. Tests: a response followed by a second record in the same flight retires at release; an Idle connection whose peer sent FIN without close_notify, and one reset, retire at acquire and the acquire answers Fresh. |
| F3 | yes | gap | Reuse rests on the caller. `Lease::reusable(true)` is the only input the pool sees, so a caller that sets it after a partial body, a non-keep-alive response or a refused head returns a poisoned connection. And `exchange` reads 16 KiB at a time but does not say what happens to bytes past the complete response: they sit in the exchange's buffer where `pending()` cannot see them. Detent refuses them today. | design "Driver", "Pool"; `namespace_session.cc:298` ("bytes after the session response"), `:309-310`, `:380-384` | `exchange` fails with `Failure::framing` on bytes past the complete response (today's behavior), and the pool takes reuse only from the exchange's verdict (complete, `keep_alive()`, nothing left over), with the caller's `reusable(true)` only able to narrow it (for example, `exchange` takes the Lease). Tests: an extra byte after a keep-alive response fails the exchange and the next acquire is Fresh; `reusable(true)` after a body cut short retires. |
| F4 | yes | gap | The lifecycle table lacks events, and the design promises a qualification list ("Its tests are the source for the qualification list below") that is not there. Missing: (1) connect fails (TCP refused, handshake failure, `Failure::trust`, deadline): the state after it, whether `connect` may be called again on that lease (it must not: the SSL object is in an error state), counters; (2) cancel or deadline mid-exchange; (3) peer closes an Idle connection (F2); (4) bytes past the response (F3); (5) owner shutdown with leases out, and pool destruction against its loop: the pool has no `close()`, and a pool whose last reference outlives its `io_context` destroys sockets of a dead loop. The "any, pool destroyed" row contradicts "Leases hold the pool". | design "Pool" table | Add those events as columns or rows, say the pool is destroyed on its executor before its loop (or give it a `close()` that retires Idle entries and marks leases retire-on-release), and add the qualification list: one test per table cell, plus the A9 list. |
| F5 | yes | defect | `Pool::acquire(const Key&)` drops today's executor check. The pool is single-executor and unlocked; an acquire from another reactor thread races its state, and one from a blocking caller's private loop puts a socket on a loop that may be blocked. | `connection_cache.cc:50-51` (throws "executor mismatch"); design "Pool" API | `acquire` takes the caller's executor (or reads `task::current()`) and throws on a mismatch, as today. Test: an acquire from a second `io_context` throws and changes no counter. |
| F6 | yes | gap | Limit 2 leaves the ledger without a bound until headers-complete. Today each header callback admits its bytes, plus 96 per field, so a refused charge stops the read at once. The design admits nothing until the head is complete: up to 65,536 head bytes, 128 fields' storage and the 16 KiB read buffer per in-flight exchange, held for as long as the caller's deadline lets a slow header stream run. In-flight exchanges are bounded only by the callers (Detent's delivery uses capacity 1 per source, so the bound is sources times about 90 KiB); "silent unless the ledger is near its bound" is the case the ledger exists for. | `namespace_session.cc:183-191`; `coordinator.cc:1003-1004`; design "Limits" 2, `ResponseParser` Limits | Choose one, keeping the ledger a bound: (a) an admission hook in `ResponseParser` called from the header callbacks (exact, today's behavior; a throw is already caught and rethrown after http-parser returns); or (b) admit the head bound from the ledger before the first read and refund the surplus at headers-complete (one admission, refuses earlier near the bound). Test: a 64 KiB head trickled one byte per read against a ledger with less room is refused before the ledger's peak passes its bound. |
| F7 | no | gap | The rule for blocking callers is unstated: on a reactor thread a blocking exchange stalls the reactor up to its deadline and deadlocks until the deadline when the peer is served by that reactor; the deadline must be built on the private loop's scheduler. | design "Driver"; task `docs/mechanisms/transfers.md` | Say that the blocking entry throws when `task::current()` is set, and that its deadline and stop request live on the private loop; one test of the throw. |
| F8 | no | nit | Consensus peer transport keeps `asio::ssl::stream`; the D7 argument in "Alternatives" applies to it too. | consensus `include/consensus/transport/admission_join.h:265`, `session.h:101` | Record it as a follow-up outside this quest. |
| F9 | no | nit | The errors table has no health-probe column (today `std::runtime_error`: "health response bound", "framing", "endpoint failed"), and `ResponseParser`'s duplicate-header policy is unstated (`Headers` is a vector; the session refuses duplicates, the relay concatenates values without a separator). Both bear on A12. | `https_client.hh:48-56`; `http_message.h:50`; `namespace_session.cc:189-191`; `http_upstream.cc:173` | Add the column and the policy; the callers' validators keep today's choices. |
| F10 | no | nit | The stream copies each received ciphertext chunk into a `new char[]` outside the caller's allocator: one allocation per 16 KiB read on a large streamed response. | `http_asio_tls.h:218-223` | Count it in A13's allocations per GiB. |
| F11 | no | nit | A TLS 1.3 server that sends a session ticket or KeyUpdate after a response makes `pending()` retire every connection, so pooling quietly stops. | design "Pool", Limit 1 | Assert `reuses` > 0 in the warm-pool cost workload. |

## Not run

No code exists to build; no Detent or library suite, sanitizer or measurement was run. The
probes test the claims on standalone asio and OpenSSL, not on the moved stream. I did not check
http-parser's strict-mode refusals, the `Request::serialize` bytes against A4 beyond reading the
three request builders (their header order matches), the CMake split against msg-911 condition 1,
or OpenSSL 4.
