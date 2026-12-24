# consensus-peers-spki review: correctness

Commit: consensus:6a6f6791d7b102aa3365b5a2616aba3851e77f0e
Verdict: APPROVE
Date: 2026-12-13

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261213-213152-1ff480 (authentication_test at 6a6f679, passed): one-renewed authenticates as
  voter 1 and validates as the local voter; one-rekeyed (CA-signed, /CN=one, another key)
  completes the handshake and is refused both ways; key_pin equals the SHA-256 of the cert's SPKI.
- Fails-without at 6a6f679, read whole: 261213-213211-e46ca4 (voter-pin-der) fails exactly
  "a renewed certificate for voter 1's key authenticates as voter 1"; 261213-213225-d94afc
  (local-pin-der) fails "a renewed certificate for the local voter's key is its own";
  261213-213233-b853ec (pin-subject) fails the SPKI check and both refusals. Each mutant is
  killed by its named check, not by an abort (unlike round 1's cde15c, 9f24d3, 02fed8). The
  three mutant anchors each occur once in tls.h at the head.
- 261213-213201-d040a0 (admission renew tests, passed) and 261209-072404-88eadb (NodePins pin-der
  mutant; node_pins.h is unchanged since) for A3.
- 261213-213241-c3d918 (A2 grep, passed), confirmed by my own `git grep` at 6a6f679:
  `certificate_fingerprint` survives only in the CHANGELOG's removal entry.
- 261213-213317-176e00 (suite at 6a6f679) fails only `consensus_completion_asio`;
  261213-213310-53db8c fails that test in 60 of 60 runs at main 1c52e44, and the quest touches
  none of its sources. It predates this quest (N3).

## What I checked myself

- Read every authentication path at 6a6f679. Peers' dial and accept both go through `run`
  (peers.h:681-691), then `Session::authenticate` (session.h:113-138), then
  `validate_peer_identity` and `authenticated_voter` before the hello. A dial passes only
  {local, expected}. Peers has no reload path. NodePins/HostTransport (node_pins.h:149,187),
  join (admission_join.h:577,698,842) and seeds already used `key_pin`. No path falls back to CA
  alone: `authenticated_voter` needs both a verified chain and a pin match (tls.h:84-101).
- Pins are compared with CRYPTO_memcmp (tls.h:70,93); a pin is a public hash, so constant time
  is not load-bearing. A shared pin is refused at validation (`duplicate`), and again at
  authentication (`ambiguous`). An all-zero pin matches no SHA-256 output. A missing local pin is
  caught by the size and membership check.
- Probe 261213-220646-1bb9d3 (`.scratch/detent/review-consensus-peers-spki-correctness/key_pin_probe.sh`
  and `key_pin_probe.cc`; rerun as is) builds against the head's tls.h and checks:
  1. RSA, EC P-256 (both point forms) and Ed25519: key_pin(cert) equals the SHA-256 of the cert's
     own SPKI bytes, and key_pin(private key) equals key_pin(cert).
  2. A null X509, a null EVP_PKEY, an empty EVP_PKEY, a certificate with no key, a context with no
     certificate and `authenticated_voter(nullptr)` each throw `std::invalid_argument`, with no
     crash.
  3. Two voters sharing one pin are refused.
  4. An RSA SPKI without NULL parameters gets a pin that is not the hash of its own bytes (N1).
  5. One EC key's compressed and uncompressed SPKIs get different pins (N1).
  Earlier tries 261213-214015-9dabf2 and 261213-220609-4b6338 failed on bugs in my own probe (an
  OpenSSL 4.1 const name, then link-command parsing), not on the code under review.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | nit | `key_pin` hashes OpenSSL's re-encoding of the decoded key (`i2d_PUBKEY(X509_get0_pubkey)`), not the certificate's SPKI bytes. Canonical certificates match. A non-canonical RSA SPKI with absent NULL parameters canonicalizes, so its pin differs from the hash of its bytes (an external pin over raw SPKI would differ). One EC key encoded compressed and uncompressed gets two pins, so a renewal that changes point format would be refused. Different keys never collide. The behavior predates this quest (NodePins shares `key_pin`). | tls.h:38-48; probe 1bb9d3 | Optional: say "the SPKI as OpenSSL encodes the key" in admission.md, or hash `i2d_X509_PUBKEY(X509_get_X509_PUBKEY(c))` for certificates. Either is the owner's call. |
| N2 | no | gap | The journal's handoff to authority-spki-pins names only Detent docs/design/async-drivers-bench/peers_cost.cc:72. Detent main and quest/detent/authority-spki-pins also call `certificate_fingerprint` at tests/detent_authority/test_history_transport.cc:34 and tests/detent_authority/test_transport_peers.cc:26. Both break when Detent bumps its consensus pin, and Detent's configured pins (src/detent_authority/service_options.cc:286) must become key pins. | `git grep` on Detent main and the quest branch | Relay to authority-spki-pins (lead). |
| N3 | no | gap | A5 is unmet at 6a6f679: suite 176e00 fails `consensus_completion_asio`. The failure predates this quest (53db8c: 60 of 60 at main 1c52e44; no quest file in its sources). | 176e00, 53db8c | Lead: fix it on main, or land with a recorded waiver. CI is still pending. |
| N4 | no | nit | admission.md:190-196 covers rotation in one sentence ("A new key is a new pin in every voter's configuration"). It does not say that Peers has no reload, so a renewal needs a restart, or that voters not yet updated refuse a rotated voter during a rolling change. | docs/mechanisms/admission.md:190-196 | Optional: one sentence for each. |

## Not run

- TSan and CI. CI at 6a6f679 is pending and is the record for A5.
- A live Peers cluster (peers_test) across a renewal. The BIO-pair handshake in
  authentication_test and Session's code path stand for it.
- Detent's build against this commit (authority-spki-pins' scope).
