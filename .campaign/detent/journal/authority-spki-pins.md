# authority-spki-pins: journal

State: blocked on lead: the pinned consensus `Peers` still authenticates by certificate_fingerprint (library change first)
Quest: .campaign/detent/quests/authority-spki-pins.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Files

Edits to vrf's five files (node.cc, node.hh, service.cc, service.hh, service_runtime.cc): none.

- src/detent_authority/service_options.cc (parse `spki_sha256`; `certificate_sha256` becomes an unknown field)
- tests/detent_authority/tls_certificates.cmake (per-node SPKI pin file, a renewed certificate on the same key, a CA-signed certificate on another key)
- tests/detent_authority/CMakeLists.txt (the new A1 tests)
- tests/detent_authority/: test_multivoter.py, test_multi_voter_idle.py, test_lost_quorum.py, test_dns_voters.py, test_daemon_alone.py, test_voter_hosts.cc, test_private_config.cc, test_history_large_base.cc, plus a new test_spki_pins.py
- tests/detent_system/: authority.py, test_dual_stack.py, test_relay_sigterm.py
- tests/detent_relay/test_relay_service.py
- site/src/content/docs/operations/authority.md, site/src/content/docs/guides/durable-authority.md
- docs/dev/docs-site-audit.md (two mentions)
- cmake/dependencies.json and cmake/DependencyPins.cmake (the consensus pin bump, once the library change exists)

## Doing

Read the code. Nothing edited yet: the work cannot be proved at the current consensus pin (see Blocked on).

## Next

1. Lead's answer on the library change below.
2. Then: the Detent edits above, the A1 test (renewed certificate on the same key accepted; different key refused; fails without the fix), the A2 grep job, merge main, `campaign verify`.

## Blocked on

Lead: voters authenticate through consensus `transport::Peers`, not `NodePins`. Detent's authority is on `Peers` (service_runtime.cc:963, peers.hh; `PeerOptions::pins`), and the pinned consensus (1c52e445) compares the peer's whole certificate digest there: `validate_peer_identity` (tls.h:64-78) and `authenticated_voter` (tls.h:91-108) call `certificate_fingerprint`, not `key_pin`. Only `NodePins` (HostTransport, node_pins.h) uses `key_pin`. So renaming the config key to `spki_sha256` in Detent would still need a certificate hash to authenticate: a renewed certificate on the same key would be refused. msg-274 deferred "SPKI for Peers" to worker-pump-removal, which is blocked after release (D193), while D208 puts spki before the tag. The library change is outside my file set (a consensus repo).

Options:
1. A small consensus quest first: `Peers` pins by `key_pin` (`validate_peer_identity` and `authenticated_voter` use `key_pin`; `certificate_fingerprint` and its uses in peers_test.cc, peers_wake_test.cc, admission_nodes_test.cc, bench/netlab/node.cc go; docs/mechanisms/admission.md). Then Detent bumps its consensus pin and I do the Detent side. Recommended: about two functions plus test pins, one pin bump, and the same one pin kind in both transports.
2. Pull worker-pump-removal's authority-on-NodePins part before the tag. Much larger, and detent-on-drivers is also blocked after release.
3. Detent-only: not possible without a certificate hash in `Peers`.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
