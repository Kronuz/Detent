# cli-set: journal

State: waiting on jobs 261223-102656-aa28bd 261223-102700-98e71f 261223-102703-4311f1 261223-102706-7e6cf8 261223-102708-053558 261223-102711-c3adcc 261223-102714-1c5dba 261223-102717-9f6d6a 261223-102719-fbf604 261223-102723-3d82cf 261223-102725-d65318 261223-102728-ca06ed 261223-102731-4c9ca6 261223-102734-e7195a 261223-102737-47bdea 261223-102739-7aa720

Lead, at a0efe676: two reviews CHANGES. Correctness F4: on Linux a 413 at the headers, then a reset,
loses the reply; bump http_lib to http:a0f833aa8bf3 (http-early-reply-drain, landed) and add the
lowered-request_bytes test on the founded authority. Design F1: the 413-then-reset row accepts
either outcome on Linux (D152); one exact expectation. Fourth round: table first, class sweep.
D255, D252, D253 (1)-(2) stand.

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- macOS test_release_operator "Subprocess killed" (CI 51367897979 macos-arm64, 9b16d641's
  macos-x86_64): cause found, see ruling 25.

## Next

1. Read each job whole when it ends (fails-without "failed" = survived; grep every FAIL); paste
   `campaign brief`'s Evidence table. CI at cli-set:749e7580 (A5): the Linux jobs run `lowered`
   and the lingering-close row at the new pin; macOS test_release_operator under /bin/bash 3.2.
2. Then `campaign accept cli-set correctness --confirm F4=<suite>` and design `F1=<suite>` are the
   lead's, after a design re-review (converge).

## Blocked on

- Nothing blocks. For the lead, not done (not one-line or not mine): the Linux kill of the old pin
  (ruling 28: a mutant branch's CI if wanted); design N2 (`case Outcome::ask:` in `refusal` is
  dead; removing it needs a default for -Wswitch), N4 (restores, owner), N5 (hunt row), N6
  (generation in `State::Request`); correctness N6 (producer_path sources, owner). Folded: design
  N1, N3 (producer-state.md, the bound comment); correctness N9 (mutants result_order,
  result_retry_kept). F1-F3 of the correctness review stay closed: main.cc untouched, linkage job
  4c9ca6 queued.

## Messages

- msg-1488 (file set: config.cc, producer-state.md): answered by the lead; both done in
  cli-set:079dd28b.

## Evidence

Fix round 4, code at cli-set:2c74fbaf (head cli-set:749e7580, journal only after it). A2's timing
stands at 261223-062826-6383d0 (get's path unchanged).

| Criterion | Evidence |
|---|---|
| A1 | test_set 261223-102201-7b9c12 (passed, 70.6 s), test_set_bound 102654-63a72e (passed); fails-without (test_set): bound_dropped 102656-aa28bd, conflict_cleared 102700-98e71f, unlisted_consumed 102703-4311f1, transport_cleared 102706-7e6cf8, framing_retried 102708-053558, fate_skipped 102711-c3adcc, fate_kept 102714-1c5dba, open_cleared 102717-9f6d6a, lowered_kept by `lowered` 102719-fbf604 and by `answers` 102723-3d82cf, result_order 102725-d65318, result_retry_kept 102728-ca06ed; round 3's retry_dropped 5f4ca0, state_by_path 972859, name_first 40c03c, any_status_consumes ef350c, bound_raised bb5921 stand (their code unchanged); container: rpm.yml `producer` job in CI |
| A2 | 261223-062826-6383d0 (exclusive, at fc1a861c); test_set_linkage 102731-4c9ca6, round 3's reader_tls 597ef8 |
| A3 | suite 261223-102739-7aa720 |
| A4 | release goldens under /bin/bash 3.2 102734-e7195a; door census 102737-47bdea after baseline 092238-2d6392 at main (Detent:a92aa73c) |
| A5 | CI at cli-set:749e7580 (pushed; pending) |

## Class sweeps

Fix rounds 1-3 closed or superseded; their tables stand in git (cli-set:a0efe676's journal).

Fix round 4, class: a refused request left without /result's answer (F4, F1). Invariant: every
refused request is answered by /result, on every platform, at every body size.

| Site | Value test | Mutant |
|---|---|---|
| body over request_bytes, inside the socket buffers (5, 30 KB at 4096), founded authority | `lowered`: exit 1, `refused (larger than the authority's request_bytes): HTTP 413` (printed only from /result's out_of_order), state unchanged, the next set publishes | lowered_kept (`lowered` alone) |
| body over request_bytes, past the buffers (100, 200, 250 KB): the client still writing at the 413 | `lowered`, same; on Linux it needs the drain (http:731977a) | macOS: lowered_kept; Linux: the old pin http:2c2e688 (Linux CI only; for the lead) |
| a kept request resent over request_bytes | `lowered`: "the request left in flight (sequence N): refused (larger ...)", cleared, the new set applies | lowered_kept |
| over the producer's own bound (262144 at the widest sequence) | `bound`: exit 1, nothing saved or sent | bound_dropped; bound_raised (test_set_bound) |
| a 413 at the head, then the pin's lingering close (FIN, drain), stand-in, 200 KB body | `answers`: exit 1, /result asked after it, cleared, request_bytes named; one expectation on every platform | lowered_kept (`answers` alone) |
| a 413 after the whole body (each of /result's five answers) | `answers` grid | fate_skipped, fate_kept |
| /result's branches in `publish`: out_of_order before the diverged rows, a retry kept at 75 (N9) | `answers` grid: out_of_order rows print `refused`, the 503 rows exit 75 | result_order, result_retry_kept |
| a reset with no answer | `answers`: exit 75, kept, /result not asked, then applied | transport_cleared |
| plain HTTP | none: detent set speaks TLS only (`Publisher`); http's limits_test [L] covers its server plain and TLS | |
| platforms | macOS x86_64 (local jobs); CI: macos-x86_64, macos-arm64, linux x86_64-gcc, x86_64-clang, arm64-gcc, asan-ubsan, tsan | |

## Result

<pending>

## Rulings I made

1. State file protocol: lock-follows-rename. `S/producer/<cluster>` is opened `O_RDWR|O_CREAT|
   O_NOFOLLOW` relative to `producer`'s descriptor and flocked; a save writes `<cluster>.new`,
   flocks it, syncs it, renames it over the name, syncs `producer`, and keeps the new descriptor;
   a waiter that locked the replaced inode sees the name moved and reopens. Crash-whole for kills
   and power loss, and keeps the design's "exclusive lock on its state file".
2. `umask(077)` for the whole command instead of fchmodat (N3): what set creates is private, and
   no EACCES path exists, so no `fchmodat(AT_SYMLINK_NOFOLLOW)` on glibc 2.28.
3. Answers without a status: superseded by D255 (producer-state.md's Answers table).
4. A request left in flight is sent first; then the new one is sent as the next sequence. Its
   outcome goes to stderr (`detent: the request left in flight (sequence N): applied revision=R`).
5. Root is refused with R1's line (`kRootRemedy`) before any read, flag check aside.
6. Credential precedence: DETENT_PRODUCER_CONFIG, then producer_path, then the founded file in an
   own S (flags over environment over file, as every input). No flag names the credential.
7. producer.json fields: cluster, group, epoch, token, ca, address, port, hostname; `address` must
   be an IP (no name resolution, as the door census lists `getaddrinfo` unopened).
8. D251 (lead's message, answered here): rpm.yml's `producer` job builds the twin `test_set` static (as the founding job builds
   its twin) and runs `test_set_container.sh TWIN RPM`; tests/release/services is left alone.
9. HOME and XDG_CONFIG_HOME unset: `load_set` skips detent-agent.json (it cannot be located) unless
   `--system` or `--config` names it, so the refusal names the three credential sources.
10. operator.sh's set cases run against a founded authority on the relay port lease (operator.sh
    runs no relay); the golden masks S, identities and the transport detail of exit 75.
11. F1's shape for get too (the review's option 1): one `split_args` for both commands, get's words
    reordered name first so `launch_plan` and `cmd_get` are unchanged. Only additive: every order
    accepted before is accepted with the same result.
12. `producer_path` is keyed by its own name in the agent schema (`{"producer_path",
    {"producer_path", Path}}`) rather than a flag no command accepts; check_docs' config-key scan now
    reads entries keyed so (else the key would vanish from the check).
13. The five diverged statuses print session_fenced's remedy; the request is cleared (it never
    applied) and `sequence` stays. 413's refusal names `request_bytes`; detail lines lose a trailing
    newline.
14. detent-agent's `set` is a first-word mode (`detent-agent set ...`), before --help/--version.
    get's own agent launch (`launch_plan`, argv[0] then PATH) is unchanged: unifying it with
    `exec_set`'s own-executable lookup changes get's behavior and is the lead's call.
15. Container: alice's row keeps `--system` first (the remedy's order), root's --system row puts it
    last; root then runs the printed `sudo -u detent ...` line literally (sudo added to the dnf list).
16. test_set's 413, capacity and result_unavailable come from a stand-in endpoint (`Endpoint`, the
    founded authority's certificate, same cluster so the same state file): a founded authority's
    request_bytes and results cannot change after founding, keys only rise, and a real 413 on a body
    over 256 KiB races the client's write against the server's close. out_of_order,
    identity_conflict, session_fenced and unknown_session are the founded authority's own answers.
17. The bound is checked on the transaction built at generation and sequence 2^64-1, before the door:
    nothing is created or sent, at the cost of refusing a request up to 38 bytes under the bound.
    `kRequestBytes` lives in producer.hh (state.hh is outside detent-agent's link); test_set_bound
    links detent::authority and pins the two equal.
18. 409 without a status (session_busy) retries; framing, limit and 1xx-3xx without a status are
    kept at exit 1, as trust is; a status no row names is kept. The 4xx rows: D255.
19. The reset-mode Endpoint answers with a small body, so the client's write completes and the 413
    is read before the reset: exit 1, cleared. A body that the reset cuts mid-write is the bound's
    job (the probe at 270 KB got its 413 10 of 10; 600 KB and 1 MB, written past the buffers, reset).
    The write-error catch shares `retry` with connect, handshake and read failures; kill_retry's
    authority-down case and the no-answer reset pin it.
20. N7: producer-state.md now says result_unavailable and identity_conflict leave the file behind a
    mark at or past the request's, the remedy the only way on. N8: the no-answer reset runs through
    `detent` itself (30 s deadline), exit 75 through the exec.
21. Superseded by 26.
22. `ask` is its own Outcome (a 4xx without a status), resolved by `publish` before any caller sees
    it; `/open` maps it to kept explicitly. `refused` now comes only from /result's out_of_order.
    A status /result answers that no row names keeps the request with both answers, as kept does.
23. test_set.py keeps its own style (no repository ruff config; `ruff format` would rewrite the
    whole file): `ruff check` clean for F and E9.
24. test_set's TIMEOUT rises from 300 to 600 s for the 30 matrix runs and five founded cases.
25. The macOS test_release_operator kill (CI 51367897979 macos-arm64; 9b16d641's macos-x86_64):
    hang_watchdog (tests/detent_delivery) SIGKILLs any suite process older than 300 s. operator.sh
    was busy in /bin/bash at the `over request_bytes` case (the artifact's detent-set.txt stops after
    `no definition`; `sample` shows bash on CPU): macOS /bin/bash 3.2's `${pad// /v}` on 131040
    bytes is superlinear (4000 bytes 3.6 s, 8000 bytes 28.8 s here). Local jobs passed because
    PATH's `bash` is 5.x. Now `head -c | tr`, 0.02 s; the A4 job runs under /bin/bash to show it.
26. The stand-in's 413-then-reset row is gone: the pinned server (http:731977a) no longer resets a
    connection whose body is unread, so the row models a server that does not exist, and its Linux
    outcome (reply lost, exit 75, kept) is the no-answer reset row's. In its place, one expectation
    on every platform: a 413 at the head, its 200 KB body unread, then the lingering close (FIN, the
    rest discarded until the client closes): exit 1, /result asked after it, cleared, request_bytes
    named. The real server's half is `lowered` on the founded authority.
27. `lowered` founds, stops, removes the store and sets `application_limits` (request_bytes and
    definition_bytes 4096) before the first start that opens it (request_bytes is fixed at the
    store's creation), as the correctness probe did. Name and definition share each size, each under
    Linux's 128 KiB argv word.
28. Linux fails-without for the past-the-buffers site is the old pin (http:2c2e688), which only a
    Linux run shows; no Linux host here, so its kill is CI's (for the lead: a mutant branch's CI, if
    wanted). macOS delivers at either pin (correctness probe 9272e5).
29. `TEST_SET_CASES` selects cases, so each new mutant's job names the case that kills it.
