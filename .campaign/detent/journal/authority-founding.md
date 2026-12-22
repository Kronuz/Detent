# authority-founding: journal

State: waiting on jobs 261222-174400-faf635 261222-174413-b802ed 261222-174416-46184c 261222-174419-5a07b8 261222-174422-61799f 261222-174424-5f26a6 261222-174427-2f46b2 261222-174430-f3d358 261222-174433-65795f 261222-174436-e5e5c6 261222-174438-3ec2fd 261222-174441-47a58f
Quest: .campaign/detent/quests/authority-founding.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 head 55dae7d2 (D249: shared names in config.hh, state-door rows, mechanism note, A3 rows).
  Local, quiet light: mutant loop plain exit 0 and all 7 killed (before the rename);
  test_state_door and test_founding pass after it; docs check clean.
- Round 1 code at 423ea0aa: founding.{hh,cc}, main.cc, config.cc's candidate, consensus pin
  7c51134, test_founding.py (142 PASS locally, macOS), test_founding_container.sh, rpm.yml's
  founding job, 7 mutants (tests/detent_authority/test_founding_mutant_*.patch). Local runs only
  under `quiet light`. test_state_door's three start rows (absent, own, acl deny) now answer
  "parsed" and the container's last row founds (D249 added those files).
- N1 (the lead's note): every verifier a founded leaf meets, below; the lifetime question is under
  "Blocked on". The leaf's lifetime is one constant, `kLeafLifetime` in founding.hh.

### Verifiers a founded leaf meets (N1)

Probe `.scratch/detent/authority-founding/curl_verifiers.sh` (macOS 15, run under `quiet light`):
a P-256 CA of ten years, leaves of ten years and one year with the founded SANs, served by
`openssl s_server`, fetched by `/usr/bin/curl --cacert ca.pem`.

| Verifier | Where | Library | Ten-year leaf |
|---|---|---|---|
| The agent's managed source (`detent get`, `detent-agent`) | `src/detent_delivery/configuration.cc:147-148`, `namespace_session.cc` | OpenSSL (asio::ssl, `reactor::tls::configure` Role::Client) | accepted (no validity cap) |
| `detent-authority --status` over HTTPS | `include/detent_transport/https_client.hh:50-51`, `main.cc:265-277` | OpenSSL | accepted |
| `detent set` (C4, `http::client_tls`) | C4's `producer.cc` | OpenSSL | accepted |
| The relay's upstream (when an operator points a relay at the founded authority) | `src/detent_relay/configuration.cc:125-128,229` | OpenSSL | accepted |
| Peer TLS (voters) | not used: a founded authority is a single voter | OpenSSL | n/a |
| macOS `/usr/bin/curl --cacert` (default backend LibreSSL 3.3.6) | an operator's curl, release 1's QUICKSTART.md:69 style | LibreSSL | accepted (probe) |
| macOS curl with `CURL_SSL_BACKEND=secure-transport` | same | Apple SecTrust | refused, `RecoverableTrustFailure` (probe); one-year leaf accepted |
| Apple `security verify-cert` / SecTrust (Safari, URLSession, Chrome on macOS) | the lead's job 261222-024224-b987a6 | Apple | refused as server and client ("exceeds maximum temporal validity period"); one-year accepted |
| Linux curl (OpenSSL or GnuTLS), Python `ssl` in the tests | Linux CI, the tests | OpenSSL / GnuTLS | accepted (no cap for a private root) |
| The quick-start page (C6) | `detent set`, `detent get` only; no curl, no browser | OpenSSL | accepted |

Every verifier Detent ships is OpenSSL. Apple's native verifier is met only by an operator's own
tool on macOS (a browser, Swift/URLSession, curl forced to SecureTransport), and it refuses any
TLS server leaf over 825 days.

## Next

1. State "ready for review", then the jobs: `campaign verify authority-founding --for A2`; A1
   plain `tests/ctest_mutant.sh - test_founding` and one `--fails-without` per mutant (7), and
   test_state_door's root_line; A3 the census (`.scratch/detent/authority-founding/census.sh`,
   main's baseline job 261222-172839-dadf55) and the release goldens; push for CI (A1's
   container half, A4).

## Blocked on

Nothing. D249 ruled N1 (the ten-year leaf, D7's) and grew the file set (msg-1475, msg-1478).

## Messages

- msg-1475, msg-1478 (file set, N1): answered by D248 and D249; every file asked for is in the
  set.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | plain test_founding 261222-174413-b802ed; fails-without door_unchecked 261222-174416-46184c, founded_nonempty 261222-174419-5a07b8, in_place 261222-174422-61799f, link_followed 261222-174424-5f26a6, lost_ignored 261222-174427-2f46b2, parse_lookup 261222-174430-f3d358, read_order 261222-174433-65795f, test_state_door root_line 261222-174436-e5e5c6; the container half: rpm.yml's founding job (CI at the head) |
| A2 | suite 261222-174400-faf635 |
| A3 | census against main's baseline 261222-172839-dadf55: 261222-174438-3ec2fd; release goldens 261222-174441-47a58f; operator-input-freeze.md's founding rows at 55dae7d2 |
| A4 | CI at the landed commit |

## Result

<When the round's jobs pass.>

## Rulings I made

1. parse keeps the no-file start's refusals that release 1 and the door have (root R1, an S that
   cannot be located or searched, a foreign S); founding (in run) takes only the rows where it may
   found, an own S or none (ENOENT). One place per row; state-door's tests keep meaning. Founding
   reads S again itself (a race since parse is refused as there), and its provisioning call
   refuses root regardless (the door's R1).
2. Founding's lock is completion's directory owner lock on S/.founding's PosixIO; the PosixIOs are
   opened by path and tied to the door's descriptor by inode (`io_at`), so a name swapped after
   the check fails the founding instead of redirecting it.
3. config.hh holds `kFoundedDir` and `kFoundedMain`, which config.cc's candidate and founding.hh
   both use; founding.hh keeps only `kStaging`.
4. Founding sets umask 077 from the provisioning call on and sets S/.founding's mode to 0700 when
   it reuses a leftover, so every founded mode is 0700 or 0600 whatever the caller's umask.
5. The founded line is `founded authority <hex> in <S>/founded`: stderr before the fork with
   --daemonize, and a log warning, as the fitted-clients warning is.
6. The expiry warning names the certificate path and whole days, `left / 86400`.
7. A start that runs from S/founded's main file (parse found it) syncs S first (`settle`).
8. The test twin gains DETENT_AUTHORITY_STOP_SIGNAL=KILL and DETENT_AUTHORITY_HOLD_AT/_FILE; its
   phases: parsed, founding-stores, founding-read, founding-staging, founding-locked,
   founding-emptied, founding-tls, founding-identity, founding-configuration, founding-renamed,
   founding-synced.
9. The release job in rpm.yml waits for the founding job, as for state-door's.
10. test_state_door_container.sh's last row ("bob's start beside his S") now founds detached
    with `--runtime-dir`, checks the founded line and the main file's owner and mode, then stops it.
