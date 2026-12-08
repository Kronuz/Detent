# http-client-adoption review: security

Commit: Detent:23dd8a92bced61c4de932e23065664a593abeaa6 (quest/detent/http-client-adoption), pinning http:c483bc0, reactor:9e966bd, consensus:8b10980, journal:804b671, completion:9ca83cc, faultlab:86f9ce0
Verdict: APPROVE
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This is a delta review of `git diff 0006f413e7c8 23dd8a92bced -- . ':!.campaign'`. The earlier
approval of Detent:0006f413e7c8 (http:fb99151, reactor:9e966bd) stands for the code this delta
leaves unchanged. Detent:23dd8a9 differs from b8f66405 only in the quest journal, and b8f66405
differs from 49a1ca3, where the evidence ran, only in `docs/perf/http-client-adoption.md`.

Attacker model, as before: a network peer between a Detent client and a server; a hostile server
holding a trusted certificate; and, for the history lane, an authenticated voter peer asking for
names. The new code adds no unauthenticated input path.

## Evidence I relied on

All jobs ran at Detent:49a1ca3. I read each log whole (`campaign job log -n 100000`): no FAIL line in
any of them.
- 261208-125123-6369b2 (native check): 242 of 242 tests pass (test_local_trusted_paths skipped, as
  before), including test_authority_history_transport, test_authority_history_large_base,
  test_authority_history_names, test_relay_pages and test_http_upstream. Tests build with
  `-UNDEBUG` (tests/CMakeLists.txt:2), so their asserts are live in Release.
- 261208-125137-26a48d: 46 of 46 pass (client paths, relay, authority HTTPS, managed system).
- 261208-125134-27554c: 8 of 8 pass (wire bytes and error classes).
- 261208-125139-935a5d (profiles): the server-only build fetches exactly the old pin's twelve
  `_deps`, and a non-vacuity check passes.
- 261208-125124-a6d4c1 (pins) and 261208-125131-ec4726 (build and grep).
- Detent CI 48158690510 at 17198600 (code-equal to 49a1ca3): linux-asan-ubsan, linux-tsan and
  pin-check pass. macos-x86_64 was still running when I read it.
- Library CI at the new pins: http 48134838872 at c483bc0 passed. consensus 48134596059 at 8b10980
  passed (a second run, 48157869846, was still in progress).

## Pin ranges read

- http fb99151..c483bc0 (3 commits). `exchange` now reads into a 1 KiB frame buffer and switches to
  one 16 KiB heap buffer once a read fills it (`http_client.h:79-96`). Both buffers live in the
  coroutine frame until it returns, and every read completes before the frame resumes, so lifetimes
  are unchanged. The parser copies what it keeps. No change to TLS, verification, the pool,
  limits or deadlines. `client_tls_test.cc`'s server moved to `test/client_tls_server.h` byte for
  byte, and its 41 checks are unchanged. `client_alloc_test` and the bench are new.
- reactor: unchanged at 9e966bd.
- consensus 00207af..8b10980 (129 commits). There is no change to TLS verification or pinning on
  the peer paths (I grepped for SSL_, X509, verify and pin in the include diff).
  - FetchReader returns `FetchFile {size, read}`. Peers::answer refuses a file whose size is above
    fetch_bytes before reading it, and fails a read whose size differs (`peers.h:455-461`).
  - HostTransport charges its serving pool before reading. Detent does not use HostTransport:
    `AuthorityPeers = transport::Peers<Node>` (peers.hh:9).
  - HostTransport budgets are now sized in wire frames, with a send bound and a hello deadline at
    accept. They are tighter.
  - The codec's AppendRequest and AppendResponse carry read-lease fields: +32 bytes, and
    `control_frame_bound` moves from 76 to 108 to match. Decoding uses bounds-checked `get64`.
  - `admission_join` now saves identity files through a journal IO and refuses a secret file whose
    mode is wider than 077. Detent never calls it (grep of src).
- journal e860d7b..804b671 (63 commits), completion 834bbbd..9ca83cc (4) and faultlab
  0b7a0b0..86f9ce0 (4). These are durability ordering, a flush_device primitive (syncfs) and the
  fault filesystem's model of it. The manifest decode keeps its bounds: size is checked against
  maximum_manifest_size, the closed hard state is at most 64 bytes, the dependency count is
  checked, and every integer read is bounds-checked (`codec.h:57`). Their own durability reviews
  own the rest.

## What I checked myself

Scripts are in `.scratch/detent/review-http-client-adoption-security/` in the home checkout.

1. **Job 261208-141045-f252f2 (passed): `run.sh probes` at http:c483bc0.** It ran
   `parser_probe`, `tls_probe` and the new `exchange_probe` (the log shows reactor at 9e966bd). It
   passed with 211 ok lines and no FAIL line.
   - Every verification, downgrade, truncation, close_notify, cancellation and pool-partition check
     of the first round still holds, and so does every framing and bounds check.
   - `exchange_probe`, bodies: Content-Length bodies of 40 B to 40 KB come back by value across the
     1 KiB and 17 KiB boundaries, and each connection is reused with the next answer its own.
     Chunked bodies with 1-, 700-, 1024- and 5000-byte chunks come back by value.
   - `exchange_probe`, bytes past a response, in the same record or the next, at every boundary:
     either the exchange fails with `framing`, or it returns the first response. In both cases the
     connection is never reused and the next request gets its own answer.
   - `exchange_probe`, bounds: body_bytes holds for Content-Length, chunked and EOF bodies, and
     wire_bytes holds too.
2. **Job 261208-141056-39b9ba (cancelled while queued): `detent_run.sh`, a direct probe of
   `history_reader`.** It covers refused names, the bound before the read, and FetchFile by value
   against Peers' gate. I cancelled it to finish the review. The reader is `history::serve`, which
   is unchanged, followed by `in_memory`. serve's name refusal and its bound before the read are
   proven by test_history_names, and the reader through the lane by test_history_large_base and
   test_history_transport (all passing in 6369b2).
3. **Reading.**
   - `peer_history.cc:8-14`: a refused or missing name gives nullopt. A file above `bytes`
     (`fetch_bytes`, service_runtime.cc:971-972) throws length_error before it is read, and Peers
     answers Failed. The read bytes are bounded as before.
   - `namespace_relay.cc:611-612`: the broadened wait applies only to a base that matches the
     window's incarnation and that the window holds (`:603`). Every build lands: a failed one
     clears `building` and sets `failed` (`:538-543`). So a waiting delta waits for two builds at
     most. `delta_waits_for_older_build` checks that bound by value. A client cursor cannot start
     builds that a head move would not.

## Answers

1. **Source changes.** Neither file opens an input, bounds, lifetime or authentication gap. The
   history reader keeps its name filter and bound. The relay's wait is bounded, and its base is
   validated first.
2. **Pin moves.** None of them touches TLS verification, certificate or SPKI pinning, or timeouts
   on Detent's paths. Size limits are unchanged or tighter. The single behavior shift is S6, which
   keeps the property the first review relied on: no reuse and no desynchronization.
3. **Tests.** The changed tests still check by value, and none of their checks gets weaker.
   - `test_relay_pages`' new case asserts frame kinds, `after` and `to` cursors, and exact stats.
   - `test_http_upstream` only prefixes its error with FAIL.
   - The two history tests keep their rot and error checks.
   - `client_adoption_checks.sh profiles` is stronger: it compares the whole fetch set and adds a
     non-vacuity check, which resolves S4.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| S6 | no | nit | At http:c483bc0, a response that exactly fills the 1 KiB first read, followed by bytes in the same TLS record, now returns the first response instead of `framing`. The connection retires at release (`pending()`), is never reused, and the next request gets its own answer. Bytes in a following record already behaved this way at fb99151. `docs/design/client.md` still says that bytes past the response fail it with `framing`. | job 261208-141045-f252f2 ("the same record past a 1024-byte response: ok"); http:c483bc0 `http_client.h:89-95`, `http_client_tls.h:183` | Optional: correct the doc, or have `Lease::exchange` treat `pending()` after completion as `framing`. |
| S7 | no | nit | `history_reader` reads the file whole before offering it, and `in_memory`'s `read()` returns a copy. A served file therefore costs up to twice fetch_bytes for the duration of one `answer()`, where it used to cost once. The comment "its size is known only once read" is inaccurate, because serve checks `file->size()` before reading. This is harmless on Peers, which serves one reply at a time. It would forgo HostTransport's charge-before-read if Detent moved to that transport. | `src/detent_authority/peer_history.cc:8-14`; `src/detent_authority/history.cc:212-221`; consensus:8b10980 `fetch.h` `in_memory` | Optional: a lazy FetchFile that keeps the open file and reads on `read()`. |
| S5 | no | nit | Carried over unchanged: http's `AGENTS.md` and `docs/TRANSPORT.md` still name `detail::TlsStream`. c483bc0 does not touch them. | http:c483bc0 | As before. |

S1-S3 from the first round are unchanged by this delta. S4 is resolved (job 261208-125139-935a5d).

## Not run

- The direct `history_reader` probe (job 261208-141056-39b9ba, cancelled while queued). It is rerunnable
  as `campaign job submit --quest http-client-adoption --fresh -- bash <dir>/detent_run.sh`.
- I did not review consensus's read-lease, lazy-noop and journal ordering changes for correctness
  or durability, which their own quests' reviews own. I read them only for TLS, limits, timeouts
  and input decoding.
- I did not run a mixed-version voter cluster across the codec's wire change. Detent has no deployed
  users (greenfield).
- macos-x86_64 in Detent CI 48158690510 was still running when I read it.
- This review ran as a subagent of the lead, not as a session titled `detent · reviewer
  http-client-adoption security`.
