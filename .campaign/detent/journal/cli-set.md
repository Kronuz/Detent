# cli-set: journal

State: waiting on jobs 261223-125344-49ddf6 261223-125346-5dcdec 261223-125349-2e002a 261223-125351-f5144b 261223-125353-37cefb 261223-125355-326b82 261223-125358-8c3067 261223-125400-823763 261223-125402-ebdd64 261223-125404-a31c3c 261223-125407-eae14b 261223-125409-5883fe 261223-125411-396de6 261223-125421-758b03 261223-125424-59e811 261223-125426-80d86c

Lead, at 7e46a1e0: correctness review CHANGES, one blocker F5 (/result answers for a sequence, not
a request; a state one set behind took another set's receipt and exited 0). D256: /result answers
for the request: the producer sends its digest, the authority answers identity_conflict when the
receipt's differs. Fifth round: table first, class sweep, a value test and mutant per bound site.

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Fix round 5: code at cli-set:1e371ebe (da951c87, 333b758a, f7fc9d64, 1e371ebe), ready for
  review at 5fefa40c, pushed (CI pending). The command encoding is DTACMD02, so release-1's
  fixtures are re-recorded (D43). Locally a full build of every target succeeds and the 15
  test_release ctests pass.

## Next

1. Read each job whole when it ends (fails-without "failed" = survived; grep every FAIL); fill
   the Evidence table. If test_relay_read_lease fails in the suite again, name the job here (N10).
2. Then the lead's re-review of F5 (correctness) at cli-set:1e371ebe.

## Blocked on

- Nothing blocks. docs/mechanisms/authority-capacity-raise.md (outside the set; msg-1502) names the
  DTACMD01 digest; a corrected paragraph sits uncommitted in the worktree, for the lead.
- Carried, for the lead: design N2, N4, N5, N6; correctness N6 (see cli-set:7e46a1e0's journal).
  ValidatedCommand's canonical digest no longer names a receipt (only tests read it): removing it
  is outside D256.

## Messages

- msg-1488 (file set: config.cc, producer-state.md): answered by the lead; both done in
  cli-set:079dd28b.
- msg-1499, msg-1500, msg-1501 (my file-set requests): the lead widened the set and accepted the
  body digest (D257, Detent:de1f58b9); the files are committed in cli-set:f7fc9d64.

## Evidence

Fix round 4's evidence stands in cli-set:7e46a1e0's journal (A1 test_set 261223-102201-7b9c12 and
its mutants, A2 4c9ca6, A4 e7195a; A3 suite 7aa720 failed only N10, test_relay_read_lease).
Fix round 5, code at cli-set:1e371ebe, jobs pending:

| Criterion | Evidence |
|---|---|
| A1 | test_set 125344-49ddf6, test_authority_state 125346-5dcdec, test_authority_service 125349-2e002a; fails-without: lookup_unbound by diverged_receipt 125351-f5144b and by test_authority_state 125353-37cefb, apply_unbound 125355-326b82, application_unbound 125358-8c3067, codec_digest_dropped 125400-823763, image_digest_zeroed 125402-ebdd64, body_digest_zero 125404-a31c3c, runtime_digest_dropped 125407-eae14b, producer_digest_wrong (refusals) 125409-5883fe, resend_reencoded (refusals) 125411-396de6 |
| A2 | round 4's stand (get's path unchanged) |
| A3 | suite 261223-125426-80d86c |
| A4 | release ctests under /bin/bash 3.2 125421-758b03; door census 125424-59e811 |
| A5 | CI at cli-set:5fefa40c (pushed; pending) |

## Class sweeps

Rounds 1-4: in git (cli-set:7e46a1e0's journal).

Fix round 5, class: a receipt reported as the request's own (F5). Invariant: every receipt read by
sequence answers only for the request it was made for. Digest: the SHA-256 of the exact
`/transactions` body (ruling 30). Sites (grep `receipts`, `lookup(` over src/):

| Site | Reads by sequence | Bound | Value test | Mutant |
|---|---|---|---|---|
| S1 `State::lookup` (state.cc), /result's answer | yes | yes: receipt.digest vs the asked digest, else identity_conflict | test_state request_identities: own digest the receipt, another identity_conflict (sequence, revision), a later sequence out_of_order | lookup_unbound |
| S2 service_runtime.cc, /result's call | passes it | yes: the Task's digest | test_service: the body's SHA-256 answers the applied body; 64 zeros 409 identity_conflict; none, 63 chars, uppercase 400 | runtime_digest_dropped |
| S3 service.cc `/transactions`: the command's digest | source | the body's SHA-256 | test_service: a respaced resend at sequence 1 409 identity_conflict | body_digest_zero |
| S4 `State::apply` resend (state.cc) | yes | yes: receipt.digest vs the command's | test_state semantics (conflict_identity) and request_identities (whole) | apply_unbound |
| S5 `CommandApplication` Duplicate (state_application.cc), the node's path | yes | yes | test_state request_identities (bounded) | application_unbound |
| S6 command codec (encode, CommandEncoder, decode, CommandDecoder) | carries it | the log keeps it | test_state request_identities: decode and incremental decode give it back; an open with one throws; test_service's restart answers the digest | codec_digest_dropped |
| S7 state_image receipts (unchanged code) | keeps it | restored receipts answer as before | test_state request_identities: restored lookups | image_digest_zeroed |
| S8 `publish` (producer.cc): /result's receipt taken as the request's | sends it | SHA-256 of the saved body | test_set diverged_receipt (413, 400, granted: identity_conflict, nothing applied); refusals narrowed (own receipt consumed) | lookup_unbound (diverged_receipt); producer_digest_wrong (refusals) |
| S9 each `/transactions` sender's retry (D257: byte for byte) | resends | producer: the saved body, verbatim. writers.py, mixed.py, test_relay_service.py `write()` and bench/idle-wakeups pair.py `write()` (seal_window.py, relay_latency.py): `json.dumps(CONTEXT \| fields)` of one unmutated dict per attempt, the same bytes each time. readiness_load: one attempt per producer. None re-encodes differently | producer: kill_retry and `lowered`'s kept resend; a harness resend with other bytes would meet 409 identity_conflict, which writers.successful raises on | producer: resend_reencoded (refusals: the kept request's resend with one byte more) |
| S10 the release transcript | asks /result | own digest, another's, none | transcript.jsonl: 200, 409 identity_conflict, 400 missing digest | |
| founding.cc `lookup` | no: the configuration lookup | n/a | | |
| test_mixed.py's stand-in receipts | a test's fake authority | n/a | | |

N11: no mutant inside the set makes `lowered` fail on Linux at the old pin; the past-the-buffers
row's Linux claim rests on http's limits_test (http:731977a, http:9ba985a), not on a Detent kill.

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
30. D256's digest: the SHA-256 of the exact `/transactions` body, which the command carries into the
    log and the receipt keeps in place of the canonical digest (one digest per receipt). The
    canonical one is out of the producer's reach: it covers the producer's name (producer.json has a
    token, not the name), the authority's binary knob codec, and a 413 body may have no encoding
    under request_bytes. So a resend must be byte for byte, which the producer's always is; the
    authority API docs say so. Open and close carry a zero digest (validated, like the nonce).
31. `/result`'s `digest` is 64 lowercase hex characters and required; anything else is a 400.
