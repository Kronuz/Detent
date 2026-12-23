# cli-set: journal

State: waiting on jobs 261223-082638-3ccc2a 261223-082641-3614a6 261223-082644-47c378 261223-082647-73e9c2 261223-082650-eeaa7e 261223-082653-cd49d9 261223-082656-c23cf6 261223-082659-53f394 261223-082703-816ff6 261223-082706-a92666 261223-082709-3fd153 261223-082712-06b3a8 261223-082715-6ee0e6 261223-082717-5038a6 261223-082721-cf8bba 261223-082723-745a62 261223-082727-2f3edc 261223-082737-5e28b8 261223-082739-71c388 261223-075206-ac0950 261223-082745-bf6cf8

Lead, at fc1a861c: correctness CHANGES, F4 blocking (a body over request_bytes never gets its 413:
kept, exit 75, forever); converge ruling D253. Fix round 2 is the last: the producer's bound, one
classification table, the 600 KB and reset-mode tests, N7, N8. http-early-reply-drain (Kronuz/http)
delivers the early 413; when it lands the lead names its commit: bump http_lib and add the lowered
request_bytes test.

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Rounds 1-2 and fix round 1: `detent set` in detent-agent (D252), F1-F4, N1-N5 (cli-set:5dcee0be
  through cli-set:64145bd4; reviewed at fc1a861c).
- Fix round 2 (cli-set:7585748d and later), D253:
  - Bound: `set` builds its transaction at the widest generation and sequence before `S` is touched
    and refuses one over `kRequestBytes` (262144, producer.hh) naming request_bytes, nothing saved or
    sent; test_set_bound pins it to `detent::authority::Limits{}.request_bytes`.
  - One table in producer.cc (`Outcome`: consumed, diverged, refused, retry, kept; `kStatuses`,
    `without_status`, `transport`); producer-state.md's Answers table is its documentation.
  - test_set: `answers()` runs every row against the Endpoint (and its reset mode); `bound()`;
    `outcomes()` keeps the founded authority's own diverged answers.

## Next

1. Read each evidence job whole when it ends (fails-without "failed" = survived); paste `campaign
   brief`'s Evidence table; CI at the pushed head. Probes at cli-set:03318c36 passed:
   261223-075218-1a245d (test_set_bound, test_set), 261223-075206-ac0950 (release goldens, 15/15).
2. When the lead names http-early-reply-drain's commit: bump http_lib in cmake/dependencies.json and
   add a lowered-request_bytes test (413 delivered and cleared).

## Blocked on

- Lead decision (does not hold the round's jobs): D253 says every received 4xx but a conflict
  clears. I kept 401 and 403 (the request kept, exit 1, as at fc1a861c) and clear every other 4xx.
  Why: 401 and 403 refuse the credential, not the bytes. A resent request whose earlier attempt's
  outcome was unknown (503 outcome_unknown, a reset after the proposal) may have applied; a token
  rotated in the secrets file before producer.json then answers 401, and clearing would hand that
  sequence to the next body: identity_conflict, and the producer needs a new name. Kept, it waits on
  the credential, which the operator fixes, and the same bytes then get their answer, so it is not
  F4's class. Options: (1) keep 401/403 kept (implemented; mutant `credential_cleared` pins it);
  (2) clear them as D253 reads (one line in `without_status`; the 401/403 rows flip to cleared).
  Recommendation: (1).

## Messages

- msg-1488 (file set: config.cc, producer-state.md): answered by the lead; both done in
  cli-set:079dd28b.

## Evidence

Fix round 2, all at cli-set:f5613459 (code at cli-set:7585748d and cli-set:03318c36); A2's timing
stands at 261223-062826-6383d0 (get's path unchanged this round).

| Criterion | Evidence |
|---|---|
| A1 | test_set 261223-082638-3ccc2a, test_set_bound 261223-082641-3614a6; fails-without (test_set): retry_dropped 082644-47c378, state_by_path 082647-73e9c2, name_first 082650-eeaa7e, 413_kept 082653-cd49d9, any_status_consumes 082656-c23cf6, bound_dropped 082659-53f394, refusal_kept 082703-816ff6, conflict_cleared 082706-a92666, credential_cleared 082709-3fd153, unlisted_consumed 082712-06b3a8, transport_cleared 082715-6ee0e6, framing_retried 082717-5038a6; (test_set_bound): bound_raised 082721-cf8bba; container: rpm.yml `producer` job in CI |
| A2 | 261223-062826-6383d0 (exclusive, at fc1a861c); test_set_linkage 261223-082723-745a62, fails-without reader_tls 082727-2f3edc |
| A3 | suite 261223-082745-bf6cf8 |
| A4 | release goldens 261223-075206-ac0950 (15/15, the oversized row); door census 261223-082739-71c388 after baseline 261223-082737-5e28b8 at main |
| A5 | CI at the pushed head (pending) |

## Class sweeps

Fix round 1's F1-F3 rows closed at fc1a861c (correctness review); their sites and tests stand in
git (cli-set:fc1a861c's journal).

F4 (fix round 2), class: a kept request that can never get a terminal answer. Invariant: every
answer is terminal (consumed, diverged or refused: cleared) or retriable (the same bytes until the
deadline, exit 75); a request is kept past its run only for an answer that the credential, its CA
or the endpoint gives until the operator changes them; and no request reaches the authority over
its default request_bytes. Sites, each with its value test (test_set unless named) and mutant:

| Site | Value test | Mutant |
|---|---|---|
| the bound, before `S` | bound: 262 KB name+definition (every platform), 600 KB definition (macOS): exit 1 naming request_bytes, HOME entry for entry, the next set publishes | bound_dropped |
| the bound's value | test_set_bound: `kRequestBytes == Limits{}.request_bytes` | bound_raised |
| applied, no_change | answers rows: exit 0, consumed (and set_then_get) | any_status_consumes (reverse: rows below) |
| conflict, capacity, exhausted | answers rows: exit 1, consumed | |
| unknown_session, session_fenced, out_of_order, result_unavailable, identity_conflict | answers rows: exit 1, cleared, sequence unchanged; outcomes: the founded authority's own | any_status_consumes |
| a status no row names | answers row: exit 1, kept | unlisted_consumed |
| 400, 404, 413, 431 without status | answers rows: exit 1, cleared; 413 names request_bytes | refusal_kept (404, 431), 413_kept |
| 401, 403 | answers rows: exit 1, kept (Blocked on: lead decision) | credential_cleared |
| 409, 429, 500, 503 without status | answers rows: exit 75, kept | conflict_cleared (409) |
| 200 without status, 302 | answers rows: exit 1, kept | |
| a reply that is no HTTP (framing) | answers row: exit 1, kept | framing_retried |
| a 413 at the head, then SO_LINGER 0 | answers row: exit 1, cleared, names request_bytes | 413_kept |
| the write-error path (asio::system_error: connect, handshake, write) and a read reset | kill_retry: the authority down, exit 75, kept, applied after; answers: a reset with no answer through detent, exit 75 (N8), then the authority applies the kept bytes | transport_cleared |
| the in-flight resend | outcomes: out_of_order resend cleared; kill_retry: resend applied once | retry_dropped |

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
