# authority-spki-pins review: correctness

Commit: 5903862026982db2a7aa6751d7efab4a33391038
Verdict: CHANGES
Date: 2026-12-14

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261214-163737-f073d2 (A1, at cb6cb681, the same code as 59038620 apart from the journal): 7 of 7
  passed, including test_authority_spki_pins, voter_hosts, multivoter, transport_peers and
  history_transport. I read the whole log with grep -a.
- 261214-144346-4305cd (spki_pins at a26d095d): 2 of 2 passed.
- 261214-163759-fc3768 (A2 grep, at cb6cb681): **failed**. See F1.
- CI 49430693180 at 59038620 is still `queued`, so A3 is unproven (see Not run).

## What I checked myself

The probe scripts are in `.scratch/detent/review-authority-spki-pins/` (`run.sh {config|alive|mutant}`).
All three jobs ran at 59038620:

- **261214-164544-95c971 (config), 13 of 13 ok.** These cases are accepted and the daemon keeps
  running:
  - valid pins
  - all-uppercase pins
  - mixed-case pins
  - the own pin set to one-renewed's key

  These cases are refused, with the error shown:
  - 63 or 65 hex digits: "voter key pin length"
  - a non-hex digit: "voter key pin hex"
  - `certificate_sha256`, alone or beside `spki_sha256`: "unknown or duplicate field"
  - no pin: "missing field"
  - a number as the pin: "invalid string"
  - a pin shared by two voters: "duplicate or unknown voter pin"
  - the own pin set to another key: "local voter key mismatch"

  The first run (164138-612320) failed because my probe passed a relative fixture path. I fixed the
  probe and reran it; the code was not at fault.
- **261214-164139-1a24e6 (alive), passed.** In the other-key case all three voters stay alive.
  Voter 3 serves health with `ready: False`, so the never-ready check is not vacuous.
- **261214-164141-960af4 (mutant), killed.** I built consensus efab17c with `authenticated_voter`
  mapping an unknown key to the highest voter id, via FETCHCONTENT_SOURCE_DIR_CONSENSUS. The
  renewed case passes and the other-key case fails ("voter 3 was admitted"), so the test catches a
  pin bypass.
- **No second pin path (by reading).** Detent's only pin path is service_options.cc:278-299, which
  turns hex into bytes for consensus `key_pin` (tls.h:38, the SHA-256 of `i2d_PUBKEY`). The fixtures
  and the Python harness read `<name>.spki`, which tls_certificates.cmake computes with
  `openssl pkey -pubin -outform DER | sha256`: the same DER SPKI encoding by an independent path.
  `validate_peer_identity` refusing any mismatch at startup acts as the oracle that they agree.
  Nothing else in src/ compares a certificate digest.
- **No test loosened under D152 (by reading).**
  - test_relay_service.py, authority.py, test_dual_stack.py and test_relay_sigterm.py change only
    how the pin is sourced.
  - test_mixed.py adds the `.spki` file that its mocked fixture directory now needs.
  - The test_private_config.hh (`setfacl -bn`) and test_restart_wake.cc (F_KINFO) changes are
    FreeBSD-only and leave every assertion unchanged.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | A2 fails: docs still describe the certificate pin. `certificate_sha256` remains in docs/design/post-release-compat.md:179. docs/AUTHORITY_TRANSPORT.md:13 says "SHA-256 leaf-certificate pin" and :47 says "fingerprint of its leaf certificate's DER encoding". README.md:307 says "a certificate pin". | job 261214-163759-fc3768 (FAIL line); the cited file:line | Describe the SPKI key pin in all four places, then rerun the A2 grep at the fixed head and widen it to `certificate pin\|leaf-certificate pin\|leaf certificate's DER` |
| N1 | no | nit | The refusal of `certificate_sha256` (and of a missing pin) does not name the field: the shared `fields()` helper (service_internal.hh:27) says only "unknown or duplicate field". The field is refused, not ignored. Options: name the key in the helper, which helps every config, or keep the message as is. | probe 95c971 | Owner's call |
| N2 | no | gap | No in-suite test covers the length, hex or case of `spki_sha256`; only probe 95c971 shows them. | test_voter_hosts.cc:108-113 | Optional: add these refusals to test_voter_hosts |
| N3 | no | nit | CHANGELOG.md's Unreleased section has no entry for the `voters` key change. | CHANGELOG.md | One bullet |
| N4 | no | nit | docs/LIBRARY_ADOPTION_ARCHITECTURE.md:45 still says "Certificate fingerprint parsing". | file:line | Reword |

## Not run

- A3: CI 49430693180 was still queued when I wrote this, and nothing local stands in for it.
- The FreeBSD changes (setfacl -bn, F_KINFO): FreeBSD runs are deferred to rc5-platforms by the
  lead's ruling.
- A renewal by another CA: chain verification against `peer_tls.ca` refuses it, which is consensus's
  behaviour and out of this quest's scope.
- Whether consensus checks the node id expected on an outbound connection: also consensus's
  behaviour.
- This reviewer runs as a subagent, not as its own titled session.
