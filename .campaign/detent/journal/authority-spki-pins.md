# authority-spki-pins: journal

State: waiting on jobs 261214-144346-4305cd (spki_pins at the fixture fix) and CI run 49411756489 at a26d095d (FreeBSD leg)
Quest: .campaign/detent/quests/authority-spki-pins.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Files

Edits to vrf's five files (node.cc, node.hh, service.cc, service.hh, service_runtime.cc): none.

- src/detent_authority/service_options.cc (parses `spki_sha256`; `certificate_sha256` is an unknown field)
- tests/detent_authority/tls_certificates.cmake (`<name>.spki` pin files; `one-renewed` on one's key; `three-other` CA-signed, three's subject, another key)
- tests/detent_authority/CMakeLists.txt (test_authority_spki_pins), new tests/detent_authority/test_spki_pins.py
- tests/detent_authority/: test_multivoter.py, test_multi_voter_idle.py, test_lost_quorum.py, test_dns_voters.py, test_daemon_alone.py, test_voter_hosts.cc (also the one rejection check of the old key), test_private_config.cc, test_history_large_base.cc
- tests/detent_system/: authority.py, test_dual_stack.py, test_relay_sigterm.py; tests/detent_relay/test_relay_service.py
- site/src/content/docs/operations/authority.md, operations/security.md, guides/durable-authority.md
- docs/dev/docs-site-audit.md, docs/SHARED_LIBRARY_DECISIONS.md
- cmake/dependencies.json and cmake/DependencyPins.cmake: the lead's `campaign pin --push` of consensus-peers-spki; not mine

## Doing

Round 2 code at Detent:a26d095d. Root cause of the spki_pins failure (job 814710's log): node 1 exited with "authority TLS key: cannot open private configuration": the fixture made `one-renewed.pem` on one's key but no `one-renewed.key` (not a consensus fault; node 1 never ran). Fixed in tls_certificates.cmake (copy of one.key). Job 4305cd reruns the test; CI 49411756489 runs the FreeBSD leg at the head. The journal commit after a26d095d is not pushed, to keep that CI run alive.

## Next

1. Read 4305cd whole (grep -a FAIL).
2. Read the freebsd-x86_64 leg of CI 49411756489 whole for test_restart_wake (F3c) and the private_config tests (F3a).
3. Commit State ready for review, `campaign job submit --for A1` and `campaign verify authority-spki-pins --for A3`.

## Blocked on

Nothing. The lead widened the file set to tests/detent_relay/test_relay_service.py (required: it wrote `certificate_sha256`, now an unknown field); the change stays.

Waiting: d509a6 (queued) and CI at f8ced69a (queued). When they report, read the freebsd-x86_64 leg whole for test_restart_wake and the private_config tests, then State ready for review and A1/A3 evidence.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | pending the consensus pin bump: `test_authority_spki_pins` (tests/detent_authority/test_spki_pins.py: a renewed certificate on the same key is admitted, all three ready; a CA-signed certificate with three's subject on another key is refused, nodes 1 and 2 ready and node 3 never ready for 6 s), plus the config-key check in test_voter_hosts.cc. Not run: at the old pin `Peers` compares certificate digests. |
| A2 | 261209-072219-f3e9d4 (grep job at b722b956: no `certificate_sha256` in src, include, docs, site or tests but the one rejection check in test_voter_hosts.cc) |
| A3 | pending the pin bump |

Examined, no criterion: 261209-071952-5750e3, a build and ctest of voter_hosts, private_config and history_large_base at 1871e721 (queued).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

### Messages

- msg-1: done. test_history_transport.cc, test_transport_peers.cc and docs/design/async-drivers-bench/peers_cost.cc call `key_pin` (Detent:136c47f2's parent).
- msg-2 (a) F3a: done. test_private_config.hh acl() uses `setfacl -bn` on FreeBSD.
- msg-2 (b) F3c: cause found by reading: `in_history(fd)` in test_restart_wake.cc resolved a descriptor's path on macOS (F_GETPATH) and Linux (/proc/self/fd) only; on FreeBSD the path stayed empty, so no sync was classed as history's and `history_before_ms` was 0 (the wait for history's 250 ms sync also ran out its 10 s). Fix: FreeBSD branch via fcntl F_KINFO (kinfo_file.kf_path). The check is unchanged. Proof is CI's freebsd-x86_64 leg on the pushed branch (not available locally).

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
