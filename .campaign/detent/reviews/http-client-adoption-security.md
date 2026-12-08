# http-client-adoption review: security

Commit: Detent:0006f413e7c8 (quest/detent/http-client-adoption), pinning http:fb99151 and reactor:9e966bd
Verdict: APPROVE
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Attacker model: a network peer on the path between a Detent client (delivery session, relay
upstream, health probe) and the authority, and a hostile or compromised server that holds a
certificate the client trusts. The first must not pass verification on any connect path or force
TLS below 1.2. The second must not desynchronize a pooled connection, carry a response across a
credential partition, or grow the client's memory beyond its bounds.

## Evidence I relied on

- http CI 48006619911 at http:fb99151, green on nine jobs (Linux gcc, clang, arm64, ASan/UBSan and
  TSan; macOS x86_64 and arm64; FreeBSD): `client_test` and `client_tls_test`, which cover F1-F5
  (wrong name, `pending()` at release and acquire, bytes past the response, the lifecycle table,
  executor check), and `tls_asio_test`, the server TLS suite.
- reactor CI 48003580738 at reactor:9e966bd, green (`reactor_tls_stream_test`).
- Detent CI 48007171248 (push of Detent:6f97671, the same code as 0006f413): `linux-asan-ubsan`
  and `linux-tsan` green. `pin-check` is red there, which is the consensus reactor-pin blocker the
  journal names (Blocked on 1). That is the lead's, not a security question.
- The contributor's mutant jobs (journal, A5) are still queued, so I take nothing from them. The
  probes below cover the security paths on their own.

## What I checked myself

Scripts are in `.scratch/detent/review-http-client-adoption-security/` (`parser_probe.cc`,
`tls_probe.cc`, `CMakeLists.txt`, `run.sh`). Rerun with `campaign job submit --quest
http-client-adoption --repo ~/code/Kronuz/http --commit fb99151 --fresh -- bash <dir>/run.sh probes`
and `... -- bash -c 'bash <dir>/run.sh fetches $JOB_REF_OLD'` with `--ref old=<http>@24d2416`.

1. **Job 261207-232624-5cf7f2 (passed): `parser_probe` and `tls_probe`.** It builds the http
   client-only build at http:fb99151 with reactor at 9e966bd, as the log confirms. 90 checks pass,
   with no FAIL lines.
   - Framing conflicts are refused, both whole and byte by byte: CL+TE in either order, two equal
     CLs, `CL: 2, 2`, TE gzip+CL, two TE headers, negative, spaced and overflowing CLs, chunk-size
     overflow, a space before the colon, obs-fold, NUL or bare CR in a value, bare LF line endings,
     101, HTTP/2.0 and HTTP/1.2, 2- and 4-digit statuses, trailers and a CL in trailers.
   - A TE list that does not end in a single `chunked` (`chunked, gzip`, `chunked, chunked`, `gzip`)
     is read to EOF as raw bytes and is never keep-alive (RFC 9112 6.3 item 4), so it is never
     pooled (S1).
   - Bytes past a response are never consumed. This covers a pipelined second response, a byte
     after a chunked response, a 204 with a CL body and a 304 with a chunked body. A complete parser
     consumes nothing more, and a failed one refuses more input with `framing`.
   - The keep-alive verdict is false for `Connection: close`, HTTP/1.0, EOF framing and
     `keep-alive, close`.
   - An empty header value does not glue the next field's name onto it, and a second TE after an
     empty value is still refused.
   - Every bound holds. A 100 KiB reason phrase and a 1 MiB chunk extension hit http-parser's 80 KiB
     header bound. 200 fields hit the field bound, a 70,000-byte value the head bound, and nine
     60 KB 1xx heads the 1xx cap. The body bound holds for CL (refused at the head), chunked (eleven
     1-byte chunks) and EOF framing, and 100,000 small chunks with extensions hit it too.
   - Verification holds on every connect path, using the production client context
     (`reactor::tls::configure`, `Role::Client`). The right name passes, and so does an IP literal
     that the certificate names. Each of these fails with `Failure::trust`: a wrong DNS name, an
     untrusted chain with the right name (direct, and through the pool with no request sent), and
     an IP literal that the certificate does not name.
   - Pool reuse never crosses a hostname, a binding (credential) or a client context: each acquire
     is Fresh.
   - There is no downgrade. TLS 1.1-only and TLS 1.0-only servers are refused with "tlsv1 alert
     protocol version" and get no request, while TLS 1.2 passes.
   - An EOF body ended by close_notify completes. One ended by a FIN without close_notify fails with
     `truncated`, so the truncation attack is refused.
   - A close_notify behind a keep-alive response stops reuse, and one that arrives while Idle
     retires the connection at acquire.
   - Cancellation is safe. A `task::cancel_source` cancel mid-body fails the exchange, the
     connection retires at release (`retirements 1, live 0, leased 0`), and the next exchange gets
     its own answer on a new connection. A deadline during the handshake leaves the entry Fresh. A
     moved lease releases once.
   - The probe server sends TLS 1.3 session tickets (it does not set `num_tickets 0`), and
     connections still go Idle and are reused. Design F11 does not show here.
2. **Job 261207-231514-e600bb (failed): the same probes, first run.** The probe's expectations were
   wrong, not the code: it expected `chunked, gzip` and `chunked, chunked` to be refused, and the
   parser reads them to EOF as RFC 9112 6.3 requires for a response. Corrected and rerun as
   261207-232624-5cf7f2, which asserts the EOF framing, the raw body and no keep-alive.
3. **Job 261207-232854-92d6f0 (passed): what a server-only build fetches and links (msg-911
   conditions 1 and 2).**
   - At http:fb99151, the server-only build (`HTTP_BUILD_CLIENT=OFF`) and the default build (server
     and client) fetch exactly the twelve `_deps` that http:24d2416's build fetches.
   - The server-only build configures and builds `kv_store` with OpenSSL disabled, and `kv_store`
     links no libssl or libcrypto.
   - With OpenSSL found, the server-only `kv_store` links none either, as at the old pin. Only the
     top-level TLS tests (`tls_asio_test`, `limits_test`, `tls_watch_test`) link OpenSSL. OpenSSL
     is only ever looked up with `find_package`, never built.
4. **Job 261207-231516-9c8176 (failed): the first run of item 3.** The probe's own grep was wrong:
   it ran `otool -L | grep ssl`, and otool's first line is the binary's own path,
   `.../new-server-nossl/kv_store`. Fixed (linked libraries only) and rerun as
   261207-232854-92d6f0.
5. **Server TLS behavior and bytes (msg-911 condition 3), by reading.**
   - `reactor::tls::Stream` is http:24d2416's `detail::TlsStream` byte for byte, apart from two
     changes: the added `pending()`, and the BIO method's name string ("reactor tls socket"), which
     is process-local and never on the wire. Unchanged: the constructor, the
     `SSL_MODE_ACCEPT_MOVING_WRITE_BUFFER | SSL_MODE_RELEASE_BUFFERS` mode, read-ahead, the 8 KiB
     write join (record sizes), the 512-byte direct-read threshold, and the error mapping
     (close_notify gives eof, a FIN without it gives `stream_truncated`).
   - The rest of `http_asio_tls.h` (`classify`, `serve_tls_connection`, the handshake cap and
     deadline) differs only in includes and the type name.
   - Neither the server nor the client sets ALPN, and the server sends no close_notify; neither has
     changed.
   - No `TlsStream` alias is left at the old path (condition 4).
6. **Detent call sites, by reading.**
   - Every client connect goes through `http::client::handshake`, which calls `bind_hostname` (SNI
     plus host or IP verification) and checks `SSL_get_verify_result`. The four call sites are
     `Lease::connect`, the delivery session's direct path, the relay's `attempt` and both health
     probes.
   - The session's and relay's contexts are `Role::Client` (verify_peer, TLS 1.2 minimum), and
     `validate_transport` requires `SSL_VERIFY_PEER`.
   - The pool key keeps the old credential partition: endpoint, context identity, hostname, and
     SHA-256 of hostname and bearer token.
   - `Request::serialize` refuses CR, LF and other controls in the target, names and values, plus
     the fields it writes itself, so request splitting through a hostname, path or token is refused
     where the old string concatenation was not.
   - Deadlines cover connect, handshake, write and read on all three paths: the session's
     `task::deadline`, and `run()` for the relay and the probe. Idle descriptors are bounded by the
     pool's capacity (1 per source in the coordinator). The relay and probe hold none.
   - The relay now bounds heads, which it did not before. The session's head admission charges the
     ledger per fragment (design F6).

## Answers to the five questions

1. **TLS client.** The chain and the name are verified on every connect path, and a reused
   connection is leased only under the same hostname, context and credential binding that verified
   it. There are no SPKI pins on Detent's client paths (none before either). The client cannot be
   downgraded below TLS 1.2. ALPN is not used on either side. close_notify gives EOF, and its
   absence on an EOF body fails as truncation. The server's TLS behavior and bytes are unchanged
   (condition 3).
2. **Response parsing.** Heads, fields, 1xx answers and bodies are bounded. Chunk extensions and
   the reason phrase fall under http-parser's 80 KiB header bound. Every framing conflict probed is
   refused or read to EOF without reuse. Bytes past a response fail the exchange whether they sit
   in the same read (`framing`), in OpenSSL's read-ahead (`SSL_has_pending`), in the BIO's input or
   on the socket (the peek). A stray response that arrives after `pending()` at acquire is an
   HTTP/1.1 limit no pool closes. The only peer able to do that is the authenticated server itself,
   and only on its own credential partition.
3. **Pool.** Reuse comes only from the exchange's verdict (complete and keep-alive), further
   narrowed by `pending()` at release and at acquire. A failed, cut-short, cancelled or vetoed
   exchange retires the connection. Cancellation completes the operation before the frame resumes
   (task's `await_asio`), so no half-read stream is pooled or freed under an operation.
   Use-after-free on shutdown: leases hold the pool, `close()` retires Idle entries and marks leased
   ones to retire, and the coordinator calls `close()` on its executor before the loop stops.
4. **Resource limits.** Deadlines cover every step, idle descriptors are bounded by capacity, and
   the body, head and wire bounds are in place.
5. **Builds.** A server-only build fetches nothing new and links no OpenSSL. A build without OpenSSL
   configures without `reactor::tls` and `http::client_tls`.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| S1 | no | nit | http-parser's comment at the TE check says a response coding after `chunked` is refused, but a single-value list (`chunked, gzip`, `chunked, chunked`) never sets `F_CHUNKED`, so the response is read to EOF instead. That is safe and RFC 9112 6.3 compliant: no chunk decoding, never keep-alive, never pooled. This is the existing http-parser pin (38950a0), unchanged by this quest. | job 261207-232624-5cf7f2; http-parser:38950a0 `http_parser.cc:1545-1557` | Optional, outside this quest: correct the comment, or refuse it in strict mode. |
| S2 | no | nit | `handshake` trusts `SSL_get_verify_result`, which reports `X509_V_OK` when the peer presents no certificate. This cannot happen with `configure`'s client contexts (no aNULL suites; TLS 1.3 always sends a certificate), but `Pool` and `connect` accept any `asio::ssl::context`. The deleted Detent code had the same check. | http:fb99151 `http_client_tls.h:60` | Optional: also require `SSL_get0_peer_certificate` to be non-null. |
| S3 | no | nit | Through the Lease and `exchange` API (without `run()`), a cancel mid-exchange surfaces as `Failure::truncated` and a deadline during the handshake as `asio::system_error`, so the caller must check its own deadline or token to tell them apart. Detent's session does (`deadline.expired()` first), and the relay and probe go through `run()`. | job 261207-232624-5cf7f2 ("a cancel mid-body fails the exchange: truncated", "a deadline during the handshake: system_error") | Optional: document it in `docs/design/client.md` errors. |
| S4 | no | nit | `client_adoption_checks.sh profiles` checks that a server-only build fetches the six named deps, not that it fetches nothing else. Condition 1 is "nothing new". | Detent:0006f413 `tests/detent_delivery/client_adoption_checks.sh:59-62`; job 261207-232854-92d6f0 shows the set is exactly the old pin's | Optional: compare the whole `_deps` list against http:24d2416's, as `run.sh fetches` does. |
| S5 | no | nit | http's `AGENTS.md:39,64` and `docs/TRANSPORT.md:8` still describe `detail::TlsStream` in `http_asio_tls.h`. | http:fb99151 | Point them to `reactor::tls::Stream`. |

## Not run

- Xapiand's http and TLS-required suites at the pin move (msg-911 condition 3 asks Xapiand to rerun
  them). I checked condition 3 by reading and through http's `tls_asio_test` in CI, not with
  Xapiand.
- I did not run anything on Linux or FreeBSD, nor under a sanitizer myself; those are CI's, named
  above.
- I did not probe Detent's coordinator teardown against a destroyed `io_context` with a lease
  outstanding. I read it, and Detent's ASan and TSan CI passed on the suites.
- I did not run OpenSSL 4 or a third-party TLS 1.3 server that sends KeyUpdate after a response
  (design F11).
- A6 and A13 (performance) are outside this lens.
- This review ran as a subagent of the lead, not as a session titled `detent · reviewer
  http-client-adoption security`.
