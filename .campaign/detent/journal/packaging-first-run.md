# packaging-first-run: journal

State: waiting on CI at c025b21b: RPM 51510384204 (package-e2e on Rocky 8), Bottles 51510384159, Release services 51510384161, Release install 51510430888, CI 51510384719

Round 3 (msg-1, D264): the Quick-start page on Rocky 8's tools and F6, Detent:2f6142b0.

Round 2 (after cli-set landed, Detent:f752f0a6): main merged (Detent:4fad1bd8; rpm.yml and configuration.md conflicts resolved as unions). Fixes F1, F2, F3, F4, F7 of .campaign/detent/reviews/packaging-first-run-correctness.md and the package-e2e failure's reporting; sweeps every packaged first run.

Quest: .campaign/detent/quests/packaging-first-run.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 code committed and pushed: units (no --config, RestartPreventExitStatus=78), launchd/rc.d templates, prepare-runtime dirs, RPM without detent-agent.json (smoke-test updated), formula service+caveats, File Permissions rows, run_e2e.py --installed PREFIX, packaging/rpm/package-e2e.sh, rpm.yml `package-e2e` job, bottles.yml step.
- CI runs on the pushed head: RPM (A1), Bottles (A1), CI, Docs, Release services (watch for breakage from the unit change: tests/release/services/lifecycle.sh installs these units).
- Round 1 CI (RPM 51274881628): package-e2e's user mode failed 19 of 25 blocks, unprinted (package-e2e.sh tailed 3 lines), and its last line ran `pkill`, absent in rockylinux:8. Release services' launchd failures were "Artifact not found: binaries-macos-*" (their Build legs were cancelled, no runner): infrastructure.
- Round 2 code f83992d7. Findings and their tests:
  - F1 (caveats run `detent set`; class "caveats name only accepted inputs"): `detent set` exists since cli-set. Test: packaging/first-run-e2e.sh runs the caveats' three commands as `brew info` prints them (bottles.yml step), and the same three as login user bob against the installed RPM (package-e2e.sh); values: each exit 0, last prints 25, S/founded/managed.json and producer.json present.
  - F2 (prepare-runtime dirs untested; class "each created directory has a check"): lifecycle.sh prepare_runtime_leg checks /var/run/detent 755, /var/db/detent 700, /var/db/detent-agent 755 `_detent` from nothing, after kickstart, and over root-owned 0777; launchd install_templates no longer pre-creates STATE/AGENT_STATE, so every launchd leg depends on the plist. Local: tests/release/services/prepare_runtime_dirs.sh (plist command unprivileged under a scratch root); fails at main's plist (mutant .scratch/detent/packaging-first-run/mutants/f2-prepare-runtime-main.patch).
  - F3: unit comments say what RestartPreventExitStatus=78 does; agent's notes its exit-1 restart waits out founding. F4: package-e2e runs the page with --port 8317. F7: caveats say "On macOS". F5 (main, hunt candidate) and F6 (docs/SERVICES.md, outside the set): the lead's.
  - 396416ba: the merge (Detent:4fad1bd8) had dropped cli-set's `producer` job from rpm.yml while `release` named it; GitHub refused the workflow (run 51490218102). Restored. Jobs 261223-201809-2aa622, -201811-aaed69, -201813-7d62d7, -201818-b106ae (at 578327b6) cancelled as superseded.
  - Sweep (every packaged first run checks values): RPM user (page + three commands) and system (package-e2e.sh); Homebrew bottle (docs + caveats steps); systemd, launchd, rc.d system founding (lifecycle.sh founding_phase at the end of each agent leg: both services started at once, founded S/founded 700 and its files 600, the account's `detent set --system` 25 then 26 after a restart, root's and nobody's `detent get --system`, the founded managed.json unchanged by the restart, C entry for entry unchanged); prepare-runtime (above).
- Round 3 (msg-1, D264) at 2f6142b0:
  - openssl error 20, cause: OpenSSL before 3.0 adds each `req -addext` extension beside the config's `x509_extensions` (Rocky 8's `v3_ca`: basicConstraints, subjectKeyIdentifier, authorityKeyIdentifier) instead of replacing it; the CA carried basicConstraints and SKID twice, 1.1.1 marks a duplicate-extension cert invalid as an issuer, so verify finds no issuer at depth 0. Reproduced here with macOS LibreSSL 3.3.6 (1.1 lineage) under a Rocky-8-like openssl.cnf: `X509v3 Basic Constraints: critical` twice, `error 20 at 0 depth lookup`; OpenSSL 3.6.5 and 4.1.0 override and pass. Fix: the CA takes its extensions from `certs/ca.cnf` alone (`req -x509 -config certs/ca.cnf -extensions ca`); the page's six cert commands then verify OK on LibreSSL 3.3.6, OpenSSL 3.6.5 and 4.1.0, each under the Rocky-like config and under the default one, and `verify -x509_strict` passes on 4.1.0 (scratch .scratch/detent/packaging-first-run/ossl/).
  - curl: `api` writes the reply to reply.json with `-o` and `-w '%{http_code}'`, prints it, fails on status >= 400 (curl 7.x flags only). Checked in bash and zsh: a 501 prints its body, returns 1; a refused connection returns curl's 7.
  - Sweep (class: the page's commands use only flags Rocky 8's curl 7.61.1, OpenSSL 1.1.1, coreutils 8.30 and python3.12 have), sites checked, quickstart.md: `mkdir -p`, `printf` (two), `openssl req -x509 -config -extensions -newkey -nodes -sha256 -days -subj -keyout -out`, `openssl req -new` (same flags), `openssl x509 -req -sha256 -days -CA -CAkey -CAcreateserial -extfile`, `openssl verify -CAfile` (hook), `openssl rand -hex` (four), `chmod 600`, heredocs, `curl -sS -o -w --cacert -H --data`, `test`, `type`, `basename`, `sleep 1`, `grep -q`, `export`; the blocks the session continues into (settings-and-flags, rollouts, group-overrides: `publish`, `sleep`, `detent get`; next.md: `kill "$(cat ...)"`, `rm -rf`). No python3 in the page; run_e2e.py runs under python3.12 (package-e2e.sh installs it). Build-from-source blocks (cmake) are excepted from e2e. Same-class sites outside the set, for the lead: QUICKSTART.md:69 (`--fail-with-body`), tests/detent_authority/tls_certificates.cmake:14-15,45 and docs/design/async-drivers-bench/run.sh:50 (`-addext` beside a config; the tests set OPENSSL_CONF=tls_ambient.cnf).
  - F6 (class "docs match units"): docs/SERVICES.md:13 now says the templates name no configuration file and a start with none founds, and :19 that the agent exits `no source configured` only with neither `detent-agent.json` nor a founded `managed.json` (D3). Same stale sentence outside the set: site/src/content/docs/operations/services.md:24 ("The units pass explicit configuration files, so create them first"), for the lead.
  - check_docs.py passes locally (28 gaps, 28 listed). No job at an older head was running, so none cancelled.
  - Release install 51490219813 (at 578327b6, not read last round) failed on all four legs with one diff line each: `+share/detent/first-run-e2e.sh`. src/CMakeLists.txt:119 installs packaging/ but rpm/ into share/detent, so the test script shipped. 9022efe6 moves it to tests/release/services/first-run-e2e.sh and repoints package-e2e.sh, rpm.yml, bottles.yml. Class "nothing under packaging/ but rpm/ is a test": the other packaging/ files are the units, plists, rc.d scripts and formula, each installed on purpose. Jobs 261223-223204-ca1170 and -223209-4a04e1 (at 5980262f) cancelled as superseded.

## Next

1. Read RPM 51510384204 (Package e2e: the page on Rocky 8, 0 failed expected), Bottles 51510384159 (macOS page and caveats), Release services 51510384161 (launchd and prepare-runtime legs), Release install 51510430888 (dispatched: its paths omit packaging/, so a push here does not run it), CI 51510384719, whole. A macOS leg cancelled with 0 steps or "Artifact not found: binaries-macos-*": `gh run rerun ID --failed`, at most twice.
2. Paste the rows into Evidence; State "ready for review" when all are green.

## Blocked on

- Nothing. For the lead (outside the set): .github/workflows/release-install.yml's paths omit packaging/, which src/CMakeLists.txt:119 installs (Release install missed this branch's change until dispatched). Same classes: QUICKSTART.md:69 `--fail-with-body`; site/src/content/docs/operations/services.md:24 stale "units pass explicit configuration files".

## Messages

- msg-1 (D264): done at 2f6142b0: quickstart.md's CA commands use certs/ca.cnf (cause above), `api` drops `--fail-with-body`, sweep listed under Round 3; F6 fixed in docs/SERVICES.md; configuration.md untouched; suite resubmitted at the new head with `campaign verify --for A2`; CI read below.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | Round 3 (page fix) pending: RPM 51510384204, Bottles 51510384159 at c025b21b; Docs 51509950270 at acc1a64e: e2e (ubuntu, OpenSSL 3) 25 blocks, 0 failed. Round 2: Bottles 51490399274 at 161770b1: Bottle (macos-26) job 159124545730 and (macos-15) 159124545956: docs 25 blocks, 0 failed; caveats' three commands PASS, prints 25, founded S/founded. RPM 51490399277 attempt 2, Package e2e job 159148963131: layout, bob's three commands (25, founded ~/.local/state/detent/founded) and system mode all PASS; the page FAILs on Rocky 8 tools (msg-1514). Release services 51490219797 (at 578327b6, same lifecycle code): systemd agent 159163877898 and rc.d 159123939474 founding phase PASS (25, 26 after restart, root and nobody read it, C unchanged); launchd legs (macos-15 Build queued, macos-26) pending |
| A2 | 261223-223528-756c38 (check_docs at 2a81b575, exit 0); suite 261223-223531-78696c (at 2a81b575, exit 0, 1206 s); F2: 261223-201928-cdaa0e (branch plist, exit 0), fails-without 261223-201925-afcda7 (main's plist: 6 FAIL lines, exit 1) |
| A3 | CI at the landed commit (pending) |

Other jobs examined: round 3: 261223-223204-ca1170, -223209-4a04e1 (at 5980262f) cancelled, superseded by 9022efe6; RPM 51509950343 and Bottles 51509950215 (at acc1a64e) cancelled by the next push. Round 2: suite 261223-201930-db32af (at 86962680) hit the 30-min job deadline (exit 124); in it test_authority_readiness_pressure failed and test_agent_store_crash timed out at 900 s. This branch changes no C++ code; probe 261223-213039-6a4edd ran both at main (a9668bc9): both pass there (31.9 s, 198.4 s), so they are load-sensitive, not this branch's (its diff touches no C++, no ctest test). The suite needs a rerun with room: it does not fit the 30-min job cap under load (the lead's). RPM run 51490399277's first attempt failed in Build RPM (aarch64): Rocky 8 appstream's rpm-build-4.14.3-36 needs an rpm not yet in its baseos (mirror skew); rerun. Rocky 8's curl is 7.61.1 (same log).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Package e2e script lives in packaging/rpm/ (in my file set). System mode publishes with the founded producer.json over the API because `detent set` is cli-set's and not landed; swap when it lands.
- Units' sandbox (ProtectSystem=strict, no ReadWritePaths) is checked by unit text; a container has no systemd.
- prepare-runtime plist runs `/bin/sh -c install ...` to make three directories.
- Round 2: system mode publishes with the account's `detent set --system` (founded credential in S/founded), never with producer_path from a system file (D260).
- Round 2: the founding phase rides the existing agent legs (release-services.yml, outside the set, keeps its matrix); RestartPreventExitStatus=78 stays on both units (design table, System founding row "Unit change").
- Round 3: the page's CA gets its extensions from its own config file, not `-addext`: pre-3.0 OpenSSL duplicates `-addext` extensions with the system config's, and the reader's openssl.cnf varies by platform. The leaf already did the same with `-extfile`.
- Round 3: `api` keeps failing on HTTP errors with the body printed (reply.json, status from `-w`) rather than `-f`, which hides the body.
- Round 2: F1's fails-without is CI-only: the caveats' commands bind 127.0.0.1:8317, the founded files name no port, and this host's 8317 is held by another process (cliproxyapi). Its test fails against any `detent` without `set` (round 1's binaries: `unknown command: set`).
