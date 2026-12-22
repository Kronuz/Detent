# authority-founding: journal

State: working
Quest: .campaign/detent/quests/authority-founding.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- N1 (the lead's note): every verifier a founded leaf meets, below; the lifetime question is under
  "Blocked on". The leaf's lifetime is one constant in founding.cc (`kLeafLifetime`).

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

1. Pin consensus to 7c51134 (consensus main: founding 7f580f5, e2f9550, 7c51134 over 514f008).
2. config.cc: the `S/founded/detent-authority.json` candidate (not for root; through the door).
3. founding.{hh,cc}: D1's table, steps 1-8; main.cc: founding in `run`, re-parse, the warning.
4. Tests: test_founding (C++ and Python), mutants, the container script, rpm.yml's founding job.
5. A3: census and goldens, once the file set holds their files.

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
2. The lead: the file set (msg to the lead, below). Needed: `src/detent_cli/config.hh` (one
   shared name for `founded`, so config.cc's candidate and founding.cc name it once);
   `docs/mechanisms/authority-founding.md` (new, the how-it-works note); A3's
   `docs/mechanisms/operator-input-freeze.md` and `tests/release/**` (state-door needed the same).
   Code inside the set goes on meanwhile.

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

<Decisions inside the quest's scope, so the reviewer can check them.>
