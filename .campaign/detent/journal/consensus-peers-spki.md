# consensus-peers-spki: journal

State: ready for review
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

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261209-072345-eb2fd6 (authentication_test at 4ed32ba); fails-without 261209-072348-cde15c (voter-pin-der 4e553e5b), 261209-072350-9f24d3 (local-pin-der c1d9aab9), 261209-072352-02fed8 (pin-subject 9c01450e) |
| A2 | 261209-072402-7f1566 (git grep over include, test, bench, docs, fuzz) |
| A3 | fails-without 261209-072348-cde15c (voter-pin-der), 261209-072350-9f24d3 (local-pin-der), 261209-072404-88eadb (admission pin-der 7a387289, renew_*) |
| A4 | consensus docs/mechanisms/admission.md, Keys, renewal and reload (Peers paragraph: what is hashed, what renewal keeps) and Tests |
| A5 | suite 261209-072408-43c4d7; TSan and CI: GitHub CI on quest/detent/consensus-peers-spki at 4ed32ba |

Other jobs: 261209-072406-9904ac (consensus_netlab_node builds with key_pin; no criterion).
Mutant commits come from `test/transport/tls_mutants.py 4ed32ba NAME` and
`test/transport/admission_mutants.py 4ed32ba pin-der`.

## Result

consensus:4ed32ba. `validate_peer_identity` and `authenticated_voter` (tls.h) compare `key_pin`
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
- Error text: the local mismatch reads "local voter key mismatch" (no test or caller matched
  the old text).
