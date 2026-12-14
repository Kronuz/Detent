# consensus-peers-spki: journal

State: waiting on jobs 261213-213201-d040a0 261213-213211-e46ca4 261213-213225-d94afc 261213-213233-b853ec 261213-213241-c3d918 261213-213317-176e00
Quest: .campaign/detent/quests/consensus-peers-spki.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 at consensus:6a6f679 (resumed after the previous session's quota stop): round 1's
authentication_test aborted in `use_private_key_file` because `key_pins` configured one-renewed
with `one-renewed.key`, which the fixture never writes (the renewed certificate is one's key).
The options helper now takes the key's node apart from the certificate's; one-renewed serves
with one.key.

## Next

1. Read round 2's jobs whole (grep FAIL).
2. Correctness review (lead).

## Blocked on

Nothing. For the lead: consensus_completion_asio fails at main (probe 261213-213310-53db8c,
60 of 60), so suite 176e00 cannot be green until main's failure is fixed or ruled. `campaign
check` also warns that xapiand:cluster consumes consensus:rpc-lane, which this quest changes.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261213-213152-1ff480 (authentication_test at 6a6f679); fails-without 261213-213211-e46ca4 (voter-pin-der ea884e88), 261213-213225-d94afc (local-pin-der 4673d237), 261213-213233-b853ec (pin-subject 9a00579d) |
| A2 | 261213-213241-c3d918 (git grep over include, test, bench, docs, fuzz at 6a6f679) |
| A3 | 261213-213152-1ff480, 261213-213201-d040a0 (admission renew_ca/renew_pins at 6a6f679); fails-without 261213-213211-e46ca4 (voter-pin-der), 261213-213225-d94afc (local-pin-der), 261209-072404-88eadb (admission pin-der 7a387289; admission code unchanged since) |
| A4 | consensus docs/mechanisms/admission.md, Keys, renewal and reload (Peers paragraph: what is hashed, what renewal keeps) and Tests |
| A5 | suite 261213-213317-176e00; TSan and CI: GitHub CI on quest/detent/consensus-peers-spki at 6a6f679 |

Round 1 jobs at 4ed32ba, examined: 261209-072345-eb2fd6 (A1) and 261209-072408-43c4d7 (suite)
failed: authentication_test aborted `use_private_key_file: No such file or directory`, the
one-renewed key bug fixed in 6a6f679. The round 1 fails-without jobs 261209-072348-cde15c,
261209-072350-9f24d3, 261209-072352-02fed8 "passed" on that same abort, not on their mutants
(cde15c and 9f24d3 printed no FAIL line before it): they prove nothing and are replaced by the
round 2 mutants above. 261209-072406-9904ac (netlab node builds; no criterion).
Suite 43c4d7 also failed 112 consensus_completion_asio ("native Worker checkpoint did not
reach exact durable publication", native=0) under the -j4 suite. Its sources
(completion_asio_test.cc, consensus/worker.h, completion/*, journal/*) are untouched by this
quest, so its binary is main's. Probe 261213-213310-53db8c (fresh checkout of main 1c52e44, 60
runs, 4 at once) failed 60 of 60 the same way (native=0): pre-existing on main and deterministic
on this host, the lead's; outside this quest's file set, so not fixed here. Suite 176e00 at the
head will show it again; every other test is this quest's to answer.
261213-213152-1ff480 passed at 6a6f679 (tls_certificates and transport_authentication Passed).
Mutant commits come from `test/transport/tls_mutants.py 6a6f679 NAME` and
`test/transport/admission_mutants.py 6a6f679 pin-der`.

## Result

consensus:4ed32ba, 6a6f679. `validate_peer_identity` and `authenticated_voter` (tls.h) compare `key_pin`
(SHA-256 of the leaf's DER SubjectPublicKeyInfo) instead of the certificate digest;
`certificate_fingerprint` is removed. How it works: consensus docs/mechanisms/admission.md, Keys,
renewal and reload (Peers paragraph) and Tests.

API for authority-spki-pins (Detent): `PeerOptions::pins[node]` must be
`kronuz::consensus::transport::key_pin(X509 *)` of the voter's certificate (or
`key_pin(EVP_PKEY *)` of its key); `certificate_fingerprint` no longer exists. Detent's
docs/design/async-drivers-bench/peers_cost.cc:72 still calls it (Detent's file, not this quest's).

Leaves open: nothing in consensus.

## Rulings I made

- No local builds: machine work goes through `campaign job submit` (a `quiet light` local build
  was denied by the permission classifier; reported to the lead).
- Fixtures: tls_certificates.cmake adds `one-renewed.pem` (one.csr signed again, -days 2, so
  its DER differs) and `one-rekeyed.{pem,key}` (a new key as /CN=one, CA-signed).
- The key-pin checks run before authentication_test's mode loop and print `FAIL:` lines rather
  than assert, so a mutant's log names the check it breaks.
- Mutants live in a new test/transport/tls_mutants.py: `voter-pin-der` and `local-pin-der`
  (A1 renewal, A3), `pin-subject` (A1 refusal: a pin over the subject name takes another key
  under the voter's name).
- admission_mutants.py `pin-der` now inlines X509_digest (it named certificate_fingerprint);
  admission_nodes_test's renewal precondition compares the certificates' DER bytes.
- authentication_test's options helper takes a key node apart from the certificate's
  (`options(node, ca, key)`); one-renewed serves with one.key, as a renewal does.
- Error text: the local mismatch reads "local voter key mismatch" (no test or caller matched
  the old text).
