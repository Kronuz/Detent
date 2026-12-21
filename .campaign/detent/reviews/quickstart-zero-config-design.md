# quickstart-zero-config review: design

Commit: 01a7587eeffc01c7b177d93172ab084862277c60
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Reviewed against the owner's answers: D238, D239, D240 (Q1 is (b): founding also runs under
`--system`), D241 (Q2 `detent set`; Q3 (a), the founded producer grants `*`), and the freeze rules
(rc5 D3 and D5 in `docs/design/release-candidate.md` at Detent:91ab11c0, D209, D236). The shape is
right: founding by directory state, the read-started agent release 1 already has, `detent set` as a
producer, and the founding code moved into consensus. What blocks is what a design about to freeze
must state and does not: the founding's lifecycle (B1, B2), system founding (B3), the certificate's
lifetime (B4), a default that changes accepted release 1 invocations (B5), and the packaging the
first run needs (B6). One text round settles them; each names the test its implementation quest adds.

## Evidence I relied on

No contributor job: the round ran none (journal, "No jobs examined or run this round"). I re-read
each cited line at Detent 01a7587e (code at fc5fb2bd), Xapiand master 0bb3ca326 (and
quest/xapiand/cert-renewal at 7b442816a for M8's lifecycle), consensus 514f0086, pki 4fc07ef,
reactor f3775667 and task 477a7d3f (Detent's pins). These citations hold: `src/detent_authority/main.cc:128`,
`src/detent_agent/main.cc:67-68,168,303,323,425-426`, `src/detent_local/disk_store.cc:489-490`,
`src/detent_authority/service_options.cc:319-320`, `src/detent_delivery/configuration.cc:119-142`,
`site/src/content/docs/operations/services.md:29`, consensus `admission_join.h:426-430,742-743,784-806`,
reactor `reactor_tls.h:315-320`, Xapiand `src/cluster/identity.cc:232-262,264-273,357-389`, pki
`include/pki/pki.h:12`. `*` is a valid grant (`include/detent_distribution/grants.hh:9`), and the
publisher's TLS verifies no client certificate (`reactor_tls.h:329-331`, Role::Server is
`verify_none`), so the agent and `detent set` need none.

## What I checked myself

Probe job 261221-174422-69d1d2, `.scratch/detent/review-quickstart-zero-config-design/probe_get.sh`
(built by `build.sh` there; rerun both on a fix): release 1's `detent get` auto-start on the paths
C5's default reaches, in an empty sandbox HOME, with a managed file for an authority that is not
there (127.0.0.1 port 1).

| Case | Invocation | Result |
|---|---|---|
| A | `detent get app:x` | exit 1 at once, "no source configured"; no agent |
| B | `detent get app:x --generation-dir G --default 7` (no managed file named) | exit 0 in 0 s, `7`; no agent started |
| C | the same read with `--managed M` (what C5's default supplies once `C/managed.json` exists) | exit 0 after 180 s, `7`, and the spawned agent's `detent: daemon startup timed out` on stderr; the agent ran and retried `Connection refused` |
| D | two first reads of C at once, one without `--default` | one agent ran (the other lost the pid lock, exited 0 as ready); both readers polled one directory and ended at 180 s: exit 0 `7` with an empty stderr, and exit 1 with `daemon startup timed out`, `managed agent startup: detent-agent startup failed`, `ERR unavailable` |
| E | `detent-agent --status` without and with a managed file named | `not running` (exit 1), and `not running` plus `local generation unavailable: the store has no selected generation` (exit 1) |

The job ran every case to its end (exit 0, 371 s with the build).

Read for the named risks: the founding point against the locks (`src/detent_authority/main.cc`,
task `process.hh`), the configuration lookup (`src/detent_cli/config.cc`), readiness
(`src/detent_agent/managed_host.cc`), the private-file reader (`include/detent/config_trust_internal.hh`),
the packaging templates and the RPM file list (`packaging/`), File Permissions, the release 1 goldens
(`tests/release/fixtures/release-1/cli/*.exits`, `operator/detent-get.txt`), the docs e2e job, and on
the Xapiand side the local socket, founding, joining and M8 renewal.

## Answers to the named risks

1. **`detent get` starting the agent.** It is release 1's user-mode rule (`src/detent_agent/main.cc:297-334`,
   usage at `:356-358`), frozen by D3 and D236, so the design adds no second mechanism; C5's default
   widens its reach. Concurrent first reads are safe: the agent takes its pid lock before it opens the
   store (`main.cc:176-178`), the loser returns 0, which `run_daemon` reports as ready, and both
   readers poll one directory (case D). A read with no authority waits
   `managed_startup_timeout`, 180 s (`src/detent_agent/config.hh:9`, passed to `run_daemon` at
   `main.cc:186`), then fails or prints its default (case C). `--system` reads never start anything
   (`main.cc:323`), so production under a service manager is untouched. Where a user service already
   runs an agent with another layout (the Homebrew formula's), the spawned agent loses the user's pid
   lock, exits 0 as ready, and the read polls its own empty store until the timeout (B6). The one
   obvious way is the read-started agent for the user-mode first run: an explicit
   `detent-agent --daemonize` adds a fourth command that production never runs; production's
   explicit shape is the service manager (D240), which "Running it for real" should show.
2. **Founding's safety.** No lock (B1) and no crash model (B2); system mode is unsettled (B3). The
   user-mode modes meet File Permissions (main file `0600` owned by the account, secrets, managed file
   and TLS key `0600`, state `0700`), and release 1 refuses group or other access on the secrets,
   managed file and publisher key (`include/detent/config_trust_internal.hh:73-74,154-158`);
   nothing reads `ca.key` until C3 (B4). A present configuration over an empty state directory runs
   release 1's path: a new authority with the configuration's cluster, group and epoch over the empty
   directory, unchanged by this design. The defaults suit one host: loopback 127.0.0.1:8317, TLS
   (which managed agents require anyway: `ca` is mandatory, `configuration.cc:144-148`), a
   `publish: false` agent token, and `*` for the operator's producer (D241). The one-year leaf
   renewed only at start does not (B4).
3. **One mechanism with Xapiand.** Same code: `Issuer` (`admission_join.h:670-765`), `Joined::save`
   and `joined_files` (`:784-806`), the crash-whole publish (`:405-440`), `ca.pem` read as a bundle.
   Not the same: renewal (B4), and the SPIFFE prefix each caller formats (N3). Consensus is the right
   owner for C1: pki is offline by design ("the serving process never runs issuance code",
   pki `ARCHITECTURE.md`, "Layers") and signs nothing at 4fc07ef (`docs/ROADMAP.md`, step 1), while
   `Issuer`, `Joined` and the publish already live in consensus. D239's words say pki, so the design
   should state the deviation (N3). C2 can be behavior-free if the SANs default to none and the CA's
   common name is a parameter; it needs a check (N3).
4. **Additive under D209 and D236.** Every cited refusal is at its line: `src/detent_authority/main.cc:128`
   (`EX_USAGE`; not in `cli/detent-authority.exits`), `src/detent_agent/main.cc:168` and `:303` (the
   second's message is frozen by `operator/detent-get.txt`'s "no source" row, under an empty HOME),
   `src/detent_local/disk_store.cc:489-490`, and `src/detent_agent/main.cc:425-426` (the `detent`
   binary is this file under `DETENT_READER`, `src/CMakeLists.txt:113-118`). The default
   `managed.json` is not additive as written (B5). The packaged units' explicit `--config` is refused
   before line 128 is reached (`src/detent_cli/config.cc:126-138`), so D240's founding never runs
   under them (B3).
5. **The split.** Order C1, C5, C3, C4, C6, with a packaging quest after C3 and C5 (B6) and C2 before
   the tag; C3 grows to L with B1-B4. Missing: packaging and a package e2e (B6), pin bumps, the
   operator-values rows, and documents beyond the site (N2).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B1 | yes | gap | this branch | Founding takes no lock. D1 and D2 found before `load_service_options`, which runs before the fork; the only lock is the per-port pid file, taken after the fork. Two first starts (a double start, a service and a shell start, two ports) both found. Consensus's publish of one name by two writers removes the other's staged file first, so the two sets mix; the loser prints "already running" and exits 0, leaving files that are not the running authority's (its tokens and CA refuse every client), and the next start runs one founding's configuration over the other's directory. | `src/detent_authority/main.cc:324,339,357-358`; consensus `admission_join.h:411-412`; design lines 20-38 | A founding lifecycle table (states: nothing, identity only, secrets only, committed; events: start, a second start, a kill at each write, a service restart, `--status`); founding under an exclusive lock held across the check and every write, the loser re-reading and running from the winner's files. C3 test: two starts forced to interleave at a hook between the check and the first write: one founding, every client token accepted. | founding lifecycle | |
| B2 | yes | gap | this branch | No crash model: the design orders only the identity files (certificate last), names no commit point across C and S, and D1 refuses any non-empty state directory. A kill between the first write in S and the configuration's rename leaves "configuration absent, state non-empty", which every later start refuses until a person empties it, and which a service restarts forever under D240 (launchd `KeepAlive` every 5 s, rc.d `daemon -r`). Xapiand has the same hole between `node.key` and `node.pem` (refused `token`). "State directory" is also ambiguous: S holds `S/agent` and `S/producer`, so a user agent at the default `S/agent` would block founding. | design lines 20-31, 74, 129-130; Xapiand `src/cluster/identity.cc:380-383,499-501`; `packaging/launchd/org.detent.detent-authority.plist:7-8,24-25`; `packaging/rc.d/detent_authority:22` | In B1's table: each file crash-whole and owner-only through consensus's publish, the main configuration last as the commit point; D1's refusal keyed on the authority's `directory` holding data; a founding that never committed founds again over its leftovers. C3 test: a kill at each write (a stop hook per step, as `DETENT_AUTHORITY_STOP_AT`), then a restart: each ends founded and running, never refused; `S/agent` alone does not block founding. | founding lifecycle | |
| B3 | yes | gap | this branch | D240 is unsettled: D1 still says `--system` refuses, and nothing says who creates and owns the system configuration directory. As shipped, every unit passes an explicit `--config` naming the absent file, refused (exit 1) before founding's branch; the systemd unit runs under `ProtectSystem=strict`, so `/etc/detent` is read-only to it; the RPM owns `/etc/detent` as root `0755`; the launchd and rc.d templates name configuration directories that nothing creates for the service account. Files the service account writes are its own, and the private reader admits only root or the effective user, so `sudo detent set` and `sudo detent-authority --status` cannot read them; `detent set --system` is undefined. macOS and FreeBSD have no package that creates the service account. A half-founded service restart-loops (B2). | design line 31; `packaging/systemd/detent-authority.service:9,21`; `packaging/rpm/cpack.cmake:52`; `packaging/launchd/org.detent.detent-authority.plist:13-16,26-27`; `packaging/rc.d/detent_authority:22`; `src/detent_cli/config.cc:126-138`; `include/detent/config_trust_internal.hh:154-156`; `site/src/content/docs/operations/services.md:23` | A system-mode section: per platform, who creates C and S (the package or the first start), their owners and modes, and the files' owners against File Permissions; the units' changes (drop `--config` or found at the named path; a writable configuration directory under `ProtectSystem=strict`); how the operator runs `detent set --system` and `--status`; the platforms where it is hands-free. Options to weigh, with their security delta: the package makes `/etc/detent` writable by the service account (which can then replace every file there, `detent-agent.json` included), a root `ExecStartPre=+` step that founds and hands the files to the account, or founding at install. C3 test: system founding as an unprivileged account in an RPM container, every owner and mode checked. | system founding | |
| B4 | yes | gap | this branch | The founded leaf lives one year and renews only "at start past 2/3", so an authority up across its notAfter (no restart between days 243 and 365) loses every agent and `detent set` at expiry, with only reactor's 14-day warning. "When consensus gains the renewal call, C3 calls it instead" names no carrier: Xapiand's M8 renews on a timer at notBefore + 2/3 L − j and reloads, in its own `src/cluster/cert_renewal.*` (quest cert-renewal, blocked), not consensus. The "`pki check`" row names a tool Detent does not ship (no pki dependency; pki's roadmap adopts Detent last). Security step 3 moves `ca.key` off the host, which ends renewal with nothing in its place. | design lines 108, 127, 164, 179, 194-198; consensus `admission_join.h:681`; reactor `reactor_tls.h:345`; Xapiand quest/xapiand/cert-renewal `docs/design/cluster-membership.md:281`; `cmake/dependencies.json`; pki `docs/ROADMAP.md` | Renew while running at 2/3 and rebuild the publisher's TLS context (or give the founder's own leaf the CA's ten years, stated); one rule for the renewal point and the 5/6 warning, shared with Xapiand's M8 (a consensus helper beside C1); `ca.key` read through the secret-file reader; what renews once `ca.key` leaves the host. C3 test: a test-only lifetime of seconds, every agent reading and `detent set` applying past three lifetimes without a restart. | certificate lifetime | |
| B5 | yes | defect | this branch | C5's default ("when nothing names a managed file", D3) is not additive: the shared load then sets `managed`, and `managed` alone turns a release 1 read into a spawn. `detent get NAME --generation-dir P` (or `DETENT_GENERATION_DIR`, or `generation_dir` in the file), which release 1 answers from P without starting anything, would on any host with `C/managed.json` start an agent forwarding `--generation-dir P`, which with D4 creates a store at P: 0 s (case B) becomes 180 s (case C). The Homebrew formula's own test is this read. `detent-agent --status` gains generation lines (case E). Unstated: whether the default applies to an absent file (the frozen "no source" row holds only if not) and whether it falls back to the system directory as `detent-agent.json` does. | probe 261221-174422-69d1d2 cases B, C, E; `src/detent_agent/main.cc:57-70,198,255-262,323`; `src/detent_cli/config.cc:99-102`; `tests/release/fixtures/release-1/operator/detent-get.txt`; `packaging/homebrew/detent.rb:79-81`; design lines 40-47, 110 | The default applies only when no managed file and no generation directory is named by flag, environment or file, and only when `C/managed.json` exists in the user directory (under `--system`, the system one; no user-to-system fallback). C5 tests: `detent get NAME --generation-dir P` with `C/managed.json` present starts nothing and answers at once; `detent get NAME` with neither named starts the agent; the "no source" golden row unchanged; `--status` with and without the file. | default managed path additive | |
| B6 | yes | gap | this branch | The split has no packaging quest and no package e2e, though the first run and D240 change both. The formula's service runs the agent from `etc/detent/detent-agent.json` (store `var/detent-agent`) and its caveats prescribe `--initialize-managed`: a second layout beside the founded C and S, and one `service do` per formula supervises one of the two daemons. Unsupervised, the first run is not the production single host the design says: after a reboot or an agent crash, `detent get` answers from the last durable generation with exit 0 and never restarts the agent (release 1's rule), so later `detent set` values never arrive. C6's "e2e blocks pass on the package" has no runner: `run_e2e.py --fresh-build` builds the checkout. | `packaging/homebrew/detent.rb:52-77`; `src/detent_agent/main.cc:321-323`; `.github/workflows/docs.yml:67-76`; `tests/docs/run_e2e.py:4-9`; design lines 111, 121, 232-233; probe case D | A packaging quest before the tag: the formula's service and caveats on the founded layout, which daemon brew supervises and how the other is, and B3's unit, plist, rc.d and RPM changes; a package e2e (the page against the installed RPM in a container and the bottle on macOS); the page saying an unsupervised agent serves its last generation. Keeping that release 1 rule is the default; making `detent get` restart a stopped agent changes user-visible behavior and is the owner's call. Test: the package e2e job. | packaging one layout | |
| N1 | no | gap | this branch | Put Q1's answers in First run and on the page: concurrent first reads (case D), a read with no authority waiting 180 s and then failing or printing its default, with the spawned agent's error on stderr even under `--default` (case C), `--system` reads never starting anything. A shorter first-start wait for a read-started agent is an option; 180 s is release 1's. | probe cases C, D; `src/detent_agent/config.hh:9`; `main.cc:176-178,186,323-333` | text | read-started agent | |
| N2 | no | gap | this branch | Order and completeness: C4 and C5 both edit `src/detent_agent/main.cc` (C5's default lives in the shared load at `:57-70`, where `producer_path` and `DETENT_PRODUCER_CONFIG` go too), and "beside `managed.json`" is C5's rule, so C4 follows C5. Missing rows: the consensus pin bumps after C1 (Detent's `cmake/dependencies.json:189-191`; Xapiand's for C2); rc5-operator-values' by-value table and goldens for the new inputs and `detent set`'s exits, re-recorded at the candidate; root `QUICKSTART.md` and `README.md`, `docs/SERVICES.md` (installed, `src/CMakeLists.txt:111`), `reference/cli.md`, `docs/PRODUCTION_CONTRACT.md`; C2 before the tag (D239). | design lines 104-121 | rows in Changes | split complete | |
| N3 | no | gap | this branch | D239's mapping: Xapiand's one-shot commands on `control.sock` (`0600` in `0700`, peer uid checked) have no row, and D241 settled `detent set` as a producer over the publisher API, so add one saying so; the design should state that C1 puts in consensus what D239's words put in pki, and why; one builder for the SPIFFE prefix (C1's, or pki's `identity()`), not one per caller; C2's "no behavior change" needs a check (Xapiand's founding tests unchanged, the CA's and leaf's fields compared before and after). | Xapiand `docs/mechanisms/cluster-membership.md:202-219`, `src/cluster/identity.h:59` (`node_prefix`); pki `ARCHITECTURE.md`, `docs/ROADMAP.md` | text | one mechanism with Xapiand | |
| N4 | no | gap | this branch | `detent set` cannot recover a lost producer state file: an open whose `expected_generation` is behind answers `fenced_session` without the current generation, so the `cli` producer stays fenced until a new credential is added and the authority restarts. C4 should name the exit and the remedy. | `src/detent_authority/state_application.cc:154-163` | C4 test: remove `S/producer`, check the exit and message | producer session recovery | |
| N5 | no | nit | this branch | Founding must not live in `detent::authority::process::parse`, which the release configuration dumper links (`main.cc:8-9,27-133`); `--status` never founds (`cli/detent-authority.exits` freezes `--status 1` under an empty HOME); an explicit `--config` naming an absent file is decided with B3. | as cited | text and C3 tests | founding lifecycle | |
| N6 | no | nit | this branch | `agent-<hostname>` exceeds release 1's 128-byte principal on a long hostname, so founding would write a secrets file the next load refuses. | design line 88; `src/detent_authority/service_options.cc:342` | a fixed or bounded principal; C3 test with a long hostname | founded credentials valid | |
| N7 | no | nit | this branch | Both tokens live in `~/.config/detent`, which dotfile repositories often track; the page should say the directory holds secrets. | design lines 68-93 | page text | secrets placement | |
| N8 | no | defect | main | Hunt candidate: on an RPM host, a user-mode `detent get NAME` reads `/etc/detent/detent-agent.json` (no user file), inherits its `managed_path` with `system=false`, and starts a private agent that cannot open the service's `0600` managed file; the read fails with a startup error instead of pointing at `--system`. | `src/detent_cli/config.cc:99-102`; `src/detent_agent/main.cc:65-68,323`; `packaging/rpm/config/detent-agent.json` | hunt row | system configuration fallback | |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

## Not run

- Nothing of the founding itself: it is not built. B1, B2 and B4 are the code's order and the
  design's text; their C3 tests are the proof.
- The agents' behavior when a kept configuration restarts the same identity at revision 0 over an
  emptied authority directory (release 1's path, unchanged here).
- systemd, launchd and rc.d at runtime (this host is macOS); B3 rests on the unit files and the RPM
  file list.
- `campaign status` reports CI failed at 01a7587e; a design-only diff, not examined.
- `detent get`'s wall time with `http::client_tls` linked (C4 measures it).
- Session title: this is a subagent run, not a `claude -n` session.
