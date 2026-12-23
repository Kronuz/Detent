# cli-set: journal history

Doing entries trimmed from the journal, oldest first.

- Rounds 1-2, fix rounds 1-2: `detent set` in detent-agent (D252), F1-F4, N1-N8, the bound (D253)
  (cli-set:5dcee0be through cli-set:9b16d641; their tables in git at cli-set:9b16d641's journal).

- Fix round 4. Invariant: every refused request is answered by /result, on every platform, at
  every body size: a body over request_bytes gets its 413 read, /result's out_of_order clears it
  (`refused`, naming request_bytes), and the next set publishes; never kept at exit 75.

- Sites (the class sweep table below): each body size class against the cap, the resend, the
  producer's own bound, the stand-in's lingering close, /result's branches, plain vs TLS, each
  platform CI runs.

## Rulings 1-29 (moved from the journal at round 6)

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
32. D258's forget: one `settle` step for the in-flight resend and the new request. A diverged
    in-flight answer goes on to the open in the same run, as a lost file's first set does: before
    the remedy it meets session_fenced (an open at 0 cannot take a live session, state.cc:259), after
    it the new session publishes the set without a second run.
33. Each new case's mutant: remedy kills the new `diverged_kept`; kept_carried kills the authority's
    `lookup_unbound` (the in-flight path through /result, which diverged_receipt does not take);
    same_bytes kills `apply_unbound` (its other-bytes set would take sequence 3's receipt).
34. `resend_reencoded` and `result_order` no longer applied (their context moved with `settle`, and
    result_order's already missed round 5's digest line): regenerated against cli-set:13c22f00,
    same mutation.
