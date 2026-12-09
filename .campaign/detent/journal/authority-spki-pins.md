# authority-spki-pins: journal

State: ready for review (round 1: the parts independent of consensus-peers-spki; A1's test waits on the pin bump)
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

Round 1 done at Detent:1871e721 (main merged first). Every Detent test and doc names `spki_sha256`; the fixtures write the pins.

## Next

1. The lead bumps the consensus pin once consensus-peers-spki lands and tells me.
2. Then: merge main, run `test_authority_spki_pins` and the multi-voter tests (they all fail at the old pin: its `Peers` compares certificate digests), submit A1 with `--fails-without` at the old pin, `campaign verify authority-spki-pins --for A3`.

## Blocked on

Lead: the consensus pin bump (consensus-peers-spki). Until then every multi-voter test fails at the pin, so A1 and A3 cannot run.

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

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
