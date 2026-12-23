# cli-set: journal

State: waiting on jobs 261223-091716-9d44ef 261223-092109-1603f5 261223-092119-5f4ca0 261223-092122-972859 261223-092124-40c03c 261223-092127-ef350c 261223-092130-b51cd6 261223-092137-450c5a 261223-092140-4d071f 261223-092152-19c01e 261223-092155-7f4884 261223-092159-56683b 261223-092202-0e3854 261223-092209-f2107f 261223-092213-bb5921 261223-092217-299f07 261223-092221-597ef8 261223-092232-4a95d0 261223-092238-2d6392 261223-092246-62664b 261223-092251-99c8e8

Lead, at 9b16d641: architecture review (Detent:4f8ebf8c), D255: no HTTP code clears or keeps a
request; after a 4xx without a status the producer asks POST /result for (generation, sequence) and
acts on its status; kept only when /result gives none; /open keeps its nonce. D252, D253 (1)-(2)
stand. service.cc, test_service.cc left the set (D254 not landed). The http_lib bump and the
lowered-request_bytes test wait on http-early-reply-drain's commit, from the lead.

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Rounds 1-2, fix rounds 1-2: `detent set` in detent-agent (D252), F1-F4, N1-N8, the bound (D253)
  (cli-set:5dcee0be through cli-set:9b16d641; their tables in git at cli-set:9b16d641's journal).
- Fix round 3 (cli-set:f71b3772, cli-set:f9133bcd), D255:
  - producer.cc: `without_status` answers `ask` for every 4xx but 409 and 429; `publish` (both
    transaction sites) asks `/result` for (generation, sequence) after `ask`: a receipt or a
    diverged status is the answer, `out_of_order` refuses (cleared, sequence unchanged), no status
    or an unlisted one keeps with both answers printed (retry when /result's answer retries).
    `/open`'s `ask` is kept (its nonce). The 401/403 branch and "every other 4xx refuses the
    bytes" are gone.
  - producer-state.md: the Answers table to the rule, the 401/403 paragraph replaced by /result's
    and /open's; the Lifecycle table's refused column is /result's out_of_order.
  - test_set: Endpoint answers by path and records the paths asked; every 4xx row x /result's five
    answers (receipt, out_of_order, session_fenced, 404, 503); rows that never ask check /result is
    not asked; `refusals()` on the founded authority: narrowed grants (D1) with /result's receipt
    and out_of_order, rotated token (401, /result 401), ungranted namespace, another service of the
    CA (404), the applied open resent with the epoch wrong.
  - Mutants: refusal_kept, credential_cleared, 413_kept deleted; fate_skipped, fate_kept,
    open_cleared added; conflict_cleared, retry_dropped, unlisted_consumed regenerated (context).
  - CI at 9b16d641 failed test_set's 413-then-reset row on every Linux job (exit 75: Linux drops
    the unread reply on the reset); fixed in cli-set:f9133bcd (ruling 21). macOS CI's
    test_release_operator was "Subprocess killed" at 322 s (TIMEOUT 600), after its get cases and
    before set's: cause unknown, reported to the lead; this round's CI is the check.

## Next

1. Read each evidence job whole when it ends (fails-without "failed" = survived; grep every FAIL);
   paste `campaign brief`'s Evidence table; CI at the pushed head (A5), the macOS
   test_release_operator kill in particular.
2. When the lead names http-early-reply-drain's commit: bump http_lib in cmake/dependencies.json and
   add the lowered-request_bytes test (413 delivered, then /result).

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

Fix rounds 1-2 (F1-F4) closed or superseded; their tables stand in git (cli-set:9b16d641's journal).

Fix round 3, class: a request cleared or kept from an HTTP code. Invariant, both directions: a
request is cleared only on a `status` for its sequence (its resend's or /result's), and kept only
while /result gives no status (or the transport, trust or framing has no answer at all).

| Site | Value test | Mutant |
|---|---|---|
| a new transaction's 4xx without a status | answers: each 4xx x /result's five answers (exit, state, both answers printed, /result asked once); refusals: ungranted namespace cleared, later sets publish | fate_skipped, fate_kept |
| the in-flight resend's 4xx | refusals: narrowed grants (receipt consumes, the next refused), rotated token (kept, then applied), another service's 404 (kept, then applied) | fate_skipped |
| `/open`'s 4xx | refusals: the applied open, epoch wrong: kept with its nonce, replayed after | open_cleared |
| /result's own answers | answers: receipt (stdout), out_of_order (refused, 413 names request_bytes), session_fenced, 404, 503 (exit 75) | any_status_consumes, unlisted_consumed |
| 409, 429, 5xx, transport: never ask | answers rows: "/result is not asked" with /result answering a receipt | conflict_cleared, transport_cleared |
| trust, no HTTP, 1xx-3xx | answers rows: kept, exit 1 | framing_retried |
| a 413 then a reset | answers: macOS cleared through /result; Linux either that or exit 75 kept | |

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
3. Answers: a reply with a `status` is terminal and consumes the sequence; 400 (body refused
   before proposal, deterministic) clears the request, sequence unchanged; 5xx, 429 without a
   status and transport errors are unknown, resent byte for byte until the 30 s deadline (exit
   75, kept); TLS trust failure and other 4xx end the run with exit 1, the request kept.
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
18. D253's table: 409 without a status (session_busy, D253's "conflict") retries; framing and limit
    failures and 1xx-3xx without a status are kept with exit 1 (no publisher API answer: fix the
    endpoint), as trust is; a status no row names is kept. 401/403: see Blocked on.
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
