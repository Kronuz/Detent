# http-early-reply-drain: journal

State: waiting on jobs 261223-091838-6acf46 261223-091839-6c3d44 at a0f833a (lead: limits runs RUN_SERIAL for review F1; FreeBSD readahead passed at main today, run 51363127051)
Quest: .campaign/detent/quests/http-early-reply-drain.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 code at http:9ba985a (http:731977a the linger, http:9ba985a the cap check). Local
  iteration on macOS: limits_test [L] all ok plain and TLS; suite 17/17. Mutants run locally
  (not evidence): no linger kills every [L] check (0 of 20 413s read, plain and TLS); cap x64
  in linger_bytes kills the cap check (256 MiB accepted); deadline removed kills the inactivity
  and request_timeout checks (held 3 s).
- Jobs submitted at http:9ba985a: 846656 (A1,A2 limits_test), ec7f3d (A1 fails-without, linger
  removed, own slot), 902177 (A3 suite).

- Jobs at http:9ba985a passed: 846656 (A1,A2), ec7f3d (fails-without: exit 1, [L] killed), 902177
  (suite). CI 51351158257 at http:9ba985a red: linux-asan-ubsan and linux-x86_64-clang failed the
  [L] cap check ("Success" errno: Linux returns a partial send at the reset, not -1), a test bug;
  freebsd-x86_64 failed readahead [D] "a reset with nothing pipelined cancels the request in
  flight" (no early reply, outside this change's paths; watching whether it repeats).
- http:a398a3d: the plain client finishes a cut-short send, so the failing call's errno is read.

## Next

1. When the jobs end: paste `campaign brief`'s Evidence table, write the Result.
2. Push the branch (done after this commit) and let CI run (A4, TSan included).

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

- R1 Byte cap: `linger_bytes(limits) = max(max_body, 16 MiB)` (the default max_body). Refusing a
  body never reads more than accepting one could; with Detent's 256 KiB request_bytes it is
  16 MiB, enough for A1's 1 MiB with room. Reads reuse one 64 KiB buffer, no per-byte cost.
- R2 Deadline: each discard read is bounded as a body read is, `inactivity_timeout` per read and
  the request's absolute `request_timeout` deadline, plus the session's stop token (so `stop()`
  never waits on a lingering connection). With both timeouts off, a stalled client holds the
  connection until it closes or the service stops, as during an accepted body's read.
- R3 When it lingers: after a RequestRejected (413, 503s, an application's) whose headers
  announced a body (Transfer-Encoding, or Content-Length past zero), and after a streamed
  handler's reply when the feed was abandoned with the body incomplete. A request with no body,
  or one read in full, closes at once as before (no 503 under overload holds a connection).
- R4 The discard reads the TCP socket directly (`next_layer()` for TLS): the ciphertext is never
  decrypted, and no SSL error can end the drain early. Any pending ConnectionInput read is
  cancelled and awaited first.
- R5 close_notify without touching http_asio_tls.h (outside the file set): `send_close_notify`
  calls `SSL_shutdown(stream.native_handle())` unqualified, found by ADL on `SSL*` where
  http_asio_tls.h includes OpenSSL; one retry after the socket is writable, no macros needed.
  Alternative for the lead: an `async_shutdown` on reactor::tls::Stream.
- R6 Tests in limits_test.cc section [L] (max_body is a Limits field) rather than a new binary,
  reusing its plain/TLS Client and Mode.
- Note for the lead: AGENTS.md's file map line for limits_test (outside the file set) could add
  "[L] the lingering close".
