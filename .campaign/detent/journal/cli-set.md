# cli-set: journal

State: working: fix round 4 (correctness F4, design F1)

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

- Fix round 4. Invariant: every refused request is answered by /result, on every platform, at
  every body size: a body over request_bytes gets its 413 read, /result's out_of_order clears it
  (`refused`, naming request_bytes), and the next set publishes; never kept at exit 75.
- Sites (the class sweep table below): each body size class against the cap, the resend, the
  producer's own bound, the stand-in's lingering close, /result's branches, plain vs TLS, each
  platform CI runs.
- macOS test_release_operator "Subprocess killed" (CI 51367897979 macos-arm64, 9b16d641's
  macos-x86_64): cause found, see ruling 25.

## Next

1. Code: http_lib bump, test_set `lowered` and the lingering-close row, mutants lowered_kept,
   result_order, result_retry_kept; operator.sh's pad; producer-state.md N1, N3.
2. Commit, State ready for review, submit: test_set, the 8 cancelled mutants and the 3 new at the
   head, release goldens under /bin/bash, suite; push; State waiting on jobs.

## Blocked on

- Nothing. (The 401/403 question of fix round 2 is moot under D255.)

## Messages

- msg-1488 (file set: config.cc, producer-state.md): answered by the lead; both done in
  cli-set:079dd28b.

## Evidence

Fix round 3, at cli-set:27a82d77 (code at cli-set:f71b3772 and cli-set:f9133bcd); A2's timing
stands at 261223-062826-6383d0 (get's path unchanged).

| Criterion | Evidence |
|---|---|
| A1 | test_set 261223-091716-9d44ef (passed, 73.8 s), test_set_bound 092109-1603f5; fails-without (test_set): retry_dropped 092119-5f4ca0, state_by_path 092122-972859, name_first 092124-40c03c, any_status_consumes 092127-ef350c, bound_dropped 092130-b51cd6, conflict_cleared 092137-450c5a, unlisted_consumed 092140-4d071f, transport_cleared 092152-19c01e, framing_retried 092155-7f4884, fate_skipped 092159-56683b, fate_kept 092202-0e3854, open_cleared 092209-f2107f; (test_set_bound): bound_raised 092213-bb5921; container: rpm.yml `producer` job in CI |
| A2 | 261223-062826-6383d0 (exclusive, at fc1a861c); test_set_linkage 092217-299f07, fails-without reader_tls 092221-597ef8 |
| A3 | suite 261223-092251-99c8e8 |
| A4 | release goldens 261223-092232-4a95d0; door census 092246-62664b after baseline 092238-2d6392 at main (Detent:a92aa73c) |
| A5 | CI at the pushed head (pending) |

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
21. The 413-then-reset row is platform-pinned: macOS delivers the 413 read before the RST (cleared
    through /result); Linux drops the unread reply (exit 75, kept), as every Linux CI job showed at
    9b16d641. On Linux the row accepts either outcome; both clear nothing without a status.
22. `ask` is its own Outcome (a 4xx without a status), resolved by `publish` before any caller sees
    it; `/open` maps it to kept explicitly. `refused` now comes only from /result's out_of_order.
    A status /result answers that no row names keeps the request with both answers, as kept does.
23. test_set.py keeps its own style (no repository ruff config; `ruff format` would rewrite the
    whole file): `ruff check` clean for F and E9.
24. test_set's TIMEOUT rises from 300 to 600 s for the 30 matrix runs and five founded cases.
