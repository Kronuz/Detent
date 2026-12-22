# authority-founding: journal

State: working
Quest: .campaign/detent/quests/authority-founding.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 code at 423ea0aa: founding.{hh,cc}, main.cc, config.cc's candidate, consensus pin
  7c51134, test_founding.py (142 PASS locally, macOS), test_founding_container.sh, rpm.yml's
  founding job, 7 mutants (tests/detent_authority/test_founding_mutant_*.patch). Local runs only
  under `quiet light`; no job submitted yet: test_state_door fails 3 rows that founding changes
  (Blocked on 2), so the suite cannot pass until the file set grows.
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

1. When the file set grows (Blocked on 2): test_state_door.cc's 3 rows (absent, own, acl deny:
   start now "parsed": founding takes them), test_state_door_container.sh's last row ("bob's
   start beside his S" now founds), the root_line mutant regenerated (parse's block moved), the
   config.hh shared name, docs/mechanisms/authority-founding.md, operator-input-freeze.md's rows.
2. Then State "ready for review" and the jobs: `campaign verify authority-founding --for A2`;
   A1 plain `tests/ctest_mutant.sh - test_founding` and one `--fails-without` per mutant; A3 the
   census against a fresh main baseline and the release goldens; push for CI (A1's container
   half, A4).

## Blocked on

1. The lead: the founded leaf's lifetime (N1). Options:
   1. Ten years, the CA's notAfter (D7 as landed). Every Detent verifier accepts it; Apple's
      native verifier refuses it, so an operator's browser or URLSession on macOS cannot talk to
      a founded authority even with the CA trusted.
   2. 825 days or less, e.g. one year (Xapiand founds a one-year leaf, consensus founding.md's
      Callers). Every verifier accepts it; with no renewal while running (D7), the leaf expires
      long before the CA, so the expiry warning fires at a year less 14 days and the operator
      must re-found or issue a leaf by hand: a first-run deployment that stops serving after a year.
   3. 825 days exactly (Apple's cap), the longest every verifier accepts; same expiry problem as 2,
      later.
   Recommendation: 1, as D7 rules: no Detent client is Apple's, the quick start uses none, and a
   leaf that outlives its renewal machinery would make every founded host stop at a year. Coded
   as `kLeafLifetime` in founding.cc meanwhile at D7's value; the ruling is a one-line change.
2. The lead: the file set (msg-1475, and the second message). Needed:
   1. `tests/detent_cli/test_state_door.cc`, `tests/detent_cli/test_state_door_container.sh`,
      `tests/detent_cli/test_state_door_mutant_root_line.patch`: founding turns three of
      test_state_door's start rows (S absent, S own, S own with a deny-only ACL) from release 1's
      64 into a start that founds (parse answers "parsed"), and the container's "bob's start
      beside his S" now founds; the root_line mutant's context moved. Without them A2 fails.
   2. `src/detent_cli/config.hh`: one shared name for `founded` (config.cc and founding.hh each
      spell it today, ruling 3).
   3. `docs/mechanisms/authority-founding.md` (new): the how-it-works note.
   4. A3: `docs/mechanisms/operator-input-freeze.md` and `tests/release/**`, as state-door had.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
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
3. Until config.hh joins the set, config.cc spells `founded` and `detent-authority.json` itself
   beside founding.hh's kFounded and kMain.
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
