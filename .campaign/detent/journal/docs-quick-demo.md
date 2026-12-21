# docs-quick-demo: journal

State: ready for review
Quest: .campaign/detent/quests/docs-quick-demo.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Rewrote `site/src/content/docs/quickstart.md`: "Installing and Running" (Homebrew, RPM, source build as the alternative, a `--version` check of the three programs), then certificates from plain `openssl` (CA block, leaf block with subjectAltName DNS:localhost, one day), then the unchanged identity, authority, publish, agent and read sections.
- `tests/docs/e2e_exceptions.txt`: `quickstart#1` split into #1 brew, #2 dnf, #3 clone and build. Block validation prints [].
- Docs job 261221-153955-100c76 failed (`chmod`/`077` outside the permissions table, quickstart.md:99,107): fixed by naming the key `certs/authority-key.pem` (the READS row's file name) and listing its `chmod` line in RULE_LINES; `check_docs.py` now prints 0 unlisted. The e2e job 261221-153956-d8ee26 was cancelled as superseded.
- Failed jobs (superseded, examined): docs 261221-153955-100c76; e2e 261221-154153-98dcaa. The latter failed at reference/http-api#1 and health#1: Python's strict TLS refused the leaf ('Missing Authority Key Identifier'). Fixed: CA gets subjectKeyIdentifier=hash, leaf gets authorityKeyIdentifier=keyid; a strict Python client handshake against both OpenSSL 4.1 and LibreSSL certs passes.
- openssl commands tried by hand with OpenSSL 4.1 and macOS LibreSSL 3.3.6: both sign a leaf that `openssl verify` accepts.

## Next

1. Jobs docs 261221-154815-e77784 (A3) and e2e 261221-154815-d0133d (A2) run; when green, paste the brief table below (A1 row: `site/src/content/docs/quickstart.md` "## Installing and Running") and write Result.

## Blocked on

Nothing. `tests/docs/check_docs.py` joined the file set (lead). Note: the repository's root `QUICKSTART.md` is a second copy of the old guide (clone, build, `tls_certificates.cmake`).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `site/src/content/docs/quickstart.md`: "## Installing and Running" (Homebrew, RPM, then "Building from Source" as the alternative); read by the contributor at bc0a5b1c |
| A2 | 261221-154815-d0133d (e2e, passed at bc0a5b1c: 25 blocks run, 0 failed, 44 excepted, 0 page errors; quickstart#4-#13 and the later pages PASS; log read whole) |
| A3 | 261221-154815-e77784 (docs, passed at bc0a5b1c: docs check 28 gaps 28 listed 0 unlisted 0 stale; link check 60 pages, 4991 internal links, 0 broken) |
| A4 | CI green at the pushed head (lead) |

## Result

The Quick-start (`site/src/content/docs/quickstart.md`) installs from the Homebrew or RPM package, with a source build as the alternative, checks the three programs with `--version`, makes its throwaway CA and `localhost` certificate with plain `openssl` (key `certs/authority-key.pem`), and continues unchanged: identity, tokens, authority, publish, agent, read. The later pages run as before; `next.md` and the `build/quickstart` directory are untouched. `tests/docs/e2e_exceptions.txt` lists the three package and build blocks (quickstart#1-#3); `tests/docs/check_docs.py` lists the key's `chmod` line in RULE_LINES. Evidence: e2e 261221-154815-d0133d (25 blocks, 0 failed) and docs 261221-154815-e77784. Open: the repo-root `QUICKSTART.md` is still the old guide.

## Rulings I made

1. Working directory stays `build/quickstart`: `reference/http-api.md` and `reference/http-api/health.md` assertion blocks carry `ca: build/quickstart/certs/ca.pem` and are outside the file set; next.md's `cd ../.. && rm -rf build/quickstart` stays correct. Package users create `build/quickstart` in any scratch directory.
2. The leaf certificate keeps `extendedKeyUsage=serverAuth,clientAuth` as the old fixture's leaf did.
3. A `--version` block is the runnable check of the install (asserted), so the install route needs no exception beyond the three package/build blocks.
