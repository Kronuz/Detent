# authority-spki-pins: journal

State: waiting on jobs 261214-163627-fbf6f3 (test_system_runner_runtime, the CI-red test) and CI at the pushed head; FreeBSD leg blocked on the lead (see Blocked on)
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

Main merged again (pins consensus efab17c). CI 49411756489 at a26d095d was red on one test, test_system_runner_runtime: test_mixed.py's `test_shared_scope_credentials_remain_producer_specific` wrote placeholder `.pem` files while tests/detent_system/authority.py reads `<name>.spki` (not a fixture gap: that test builds its own fake directory). Fix: the test writes a `<name>.spki` pin per voter. Job fbf6f3 runs test_system_runner_runtime and test_support_ports at the fix.

## Next

1. Read fbf6f3 whole (grep -a FAIL); read CI at the head.
2. Commit State ready for review, `campaign job submit --for A1`, `campaign verify authority-spki-pins --for A3`.
3. FreeBSD proof: see Blocked on.

## Blocked on

Lead: the FreeBSD leg does not run at this branch. ci.yml sets `freebsd: false` (main and every branch), so the shared workflow's freebsd-x86_64 job is skipped. The FreeBSD runs rc5-platforms read (run 49327337465, "freebsd-suite", "freebsd-acl-*") come from `.github/workflows/release-platforms.yml`, which exists only on quest/detent/rc5-platforms (push trigger for quest/** with changes under tests/release/platform/** or the workflow; workflow_dispatch needs it on main). Options: (1) the lead lands release-platforms.yml on main, then dispatches it on this branch; (2) the lead merges this branch's head into rc5-platforms (or a throwaway branch carrying the workflow) so it runs; (3) set `freebsd: true` in ci.yml for this branch (.github is outside my set). Recommend (2). My FreeBSD fixes are in tests/detent_authority/test_private_config.hh (F3a) and test_restart_wake.cc (F3c), nothing else; F3c is unproven until a FreeBSD run reads them.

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
