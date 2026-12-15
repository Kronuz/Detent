# authority-spki-pins: journal

State: ready for review (lead, 2026-12-14: main merged at b5f60f4f; evidence reruns at the head: A1, A2 and a full local suite 261214-184328-389c2f for A3)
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

Review F1 (A2 failed on stale docs) fixed: README.md:307, docs/AUTHORITY_TRANSPORT.md:13 and :47, docs/design/post-release-compat.md:179 describe the SPKI key pin; N4 (LIBRARY_ADOPTION_ARCHITECTURE.md:45) reworded, SHARED_LIBRARY_DECISIONS.md section 1 restated in the present (it said the whole-certificate form stays); N3 CHANGELOG entry added. N1 and N2 stay as they are (lead's ruling). A2's grep now covers README.md and the four phrasings.

## Next

1. Read the A2 job and CI at the head whole; fix what fails.

## Blocked on

Nothing. FreeBSD ruling (lead): none of A1-A3 needs a FreeBSD run; nothing is wired here.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261214-184343-ba579e (rerun at the merged head b6342fa8, 7 of 7); 261214-163737-f073d2 (test_authority_spki_pins: a renewed certificate on the same key is admitted, all three ready; a CA-signed certificate with three's subject on another key is refused, node 3 never ready; plus voter_hosts, multivoter, transport_peers, history_transport at cb6cb681). Earlier pass of spki_pins 2 of 2: 261214-144346-4305cd at a26d095d |
| A2 | 261214-184343-2ed278 (rerun at the merged head b6342fa8); 261214-170839-f8ff38 (grep at the fixed head: certificate_sha256, "leaf-certificate pin", "leaf certificate's DER", "certificate pin", certificate_fingerprint over src, include, docs, site, tests, README.md; 261214-163759-fc3768 failed at cb6cb681 on the stale docs, F1) |
| A3 | 261214-190959-9944c5 (suite at da0065fb less the 2 named pre-existing failures: 243 of 243); 261214-184328-389c2f (full suite at the merged head b5f60f4f: 243 of 245; the 2 failures, test_authority_restart_wake and test_authority_daemon_stop, fail on main at 888b28be too, CI 49429048841 6 of 6 legs, and move to authority-stop-tests) |

Examined, no criterion: 261214-132321-d509a6 and 261214-134047-814710 (failed: the fixture's missing one-renewed.key, fixed at a26d095d; the rest passed), 261214-163627-fbf6f3 (cancelled, replaced by the evidence jobs), 261209-071952-5750e3, a build and ctest of voter_hosts, private_config and history_large_base at 1871e721 (queued).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

### Messages

- Review F1 fixed (above); N3 and N4 done; N1 and N2 kept as they are by the lead.

- msg-1: done. test_history_transport.cc, test_transport_peers.cc and docs/design/async-drivers-bench/peers_cost.cc call `key_pin` (Detent:136c47f2's parent).
- msg-2 (a) F3a: done. test_private_config.hh acl() uses `setfacl -bn` on FreeBSD.
- msg-2: answered: fixed, proof deferred to rc5-platforms' FreeBSD run by the lead's ruling (it reruns once this quest lands; a failure there is fixed forward by rc5-platforms).
- msg-2 (b) F3c: cause found by reading: `in_history(fd)` in test_restart_wake.cc resolved a descriptor's path on macOS (F_GETPATH) and Linux (/proc/self/fd) only; on FreeBSD the path stayed empty, so no sync was classed as history's and `history_before_ms` was 0 (the wait for history's 250 ms sync also ran out its 10 s). Fix: FreeBSD branch via fcntl F_KINFO (kinfo_file.kf_path). The check is unchanged. Proof is CI's freebsd-x86_64 leg on the pushed branch (not available locally).

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
