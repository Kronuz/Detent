# packaging-first-run review: correctness

Commit: ab605ed2
Verdict: APPROVE
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This is a re-review of 672b1b05..ab605ed2, for F1-F7 of the previous round at 672b1b05. Since then
the branch merged main (Detent:4fad1bd8), fixed F1-F4, F6 and F7 (Detent:f83992d7, 2f6142b0),
restored rpm.yml's `producer` job (Detent:396416ba), moved the first-run test out of packaging/
(Detent:9022efe6) and added only journal commits after that. The code at ab605ed2 is the code at
c025b21b.

## Evidence I relied on

1. The suite job 261223-223531-78696c (at 2a81b575, exit 0) and check_docs job 261223-223528-756c38
   (exit 0). Nothing after 2a81b575 changes code.
2. F2's fails-without job 261223-201925-afcda7. Its patch puts back main's one-directory plist
   (`install -d ... /var/run/detent` only). prepare_runtime_dirs.sh then prints 6 FAIL lines:
   /var/db/detent and /var/db/detent-agent are missing on the first run, the second run and the
   run over 0777. Exit 1. The branch's plist passes in job 261223-201928-cdaa0e.
3. CI at c025b21b, read whole where it had finished:
   - RPM 51510384204, Package e2e job 159201257631, PASS on every line. The layout and units' text
     pass. run_e2e.py `--installed /usr --port 8317` as alice runs 25 blocks with 0 failed on Rocky
     8's OpenSSL 1.1.1 and curl 7.61.1, including the CA, leaf, `openssl verify` and `api` blocks.
     bob's three commands each pass, the last prints 25, and the run founds
     /home/bob/.local/state/detent/founded. In system mode, the account's `detent set --system`
     prints `applied revision=1`, alice's `detent get --system` prints 25, S is 700 and
     /var/lib/detent-agent is 755, and /etc/detent is unchanged byte for byte. The Producer,
     Founding, State door and Agent default source jobs pass, along with 9 of the 18 Install legs.
   - Bottles 51510384159, Bottle (macos-15) job 159190243691. The docs run 25 blocks with 0
     failed. The caveats come from `brew info --json=v2`, and first-run-e2e.sh passes each of the
     three commands, prints 25, and founds `~/Library/Application Support/Detent/state/founded`.
   - Release services 51510384161. In the systemd agent leg (job 159192086556) and the rc.d agent
     leg (FreeBSD 14), founding_phase passes:
     - S and S/founded are 700, managed.json and producer.json are 600.
     - The account's `detent set --system` publishes 25, and root and nobody read 25.
     - After a restart, the agent reads 25, then 26 is published and read.
     - C is unchanged entry for entry.
     On systemd, the authority reports ready about 0.6 s after start.
     The systemd relay and authority legs pass.
   - Release install 51510430888: the linux-x86_64, linux-arm64 and freebsd legs pass. CI
     51510384719: every Linux job passes.

## What I checked myself

Scripts are under `.scratch/detent/review-packaging-first-run-correctness/`; rerun each with
`bash SCRIPT .` at the commit.

1. **F1, the caveats name only accepted inputs.**
   - bottles.yml takes the caveats from `brew info --json=v2`, which is the text `brew info` prints.
     first-run-e2e.sh (tests/release/services/first-run-e2e.sh:22-27) runs every indented line that
     begins with `detent-` or `detent ` with `bash -c`, unchanged, in order. The environment is
     `env -i` with HOME fresh, no XDG_* and the prefix's bin first. Each line must exit 0, the last
     must print 25, and S/founded must hold managed.json and producer.json.
   - Probe 261223-231120-5eb308 (`first_run_refusal.sh`, with a stub prefix and the formula's real
     caveats) passed. As printed, the run exits 0. A caveat naming a refused command (`detent sett`)
     exits 1: `FAIL detent sett ... exits 1`. A refused key (`search::max_results`, which the stub
     refuses with 64) exits 1. A command whose line lost its indentation is skipped, but the run
     still exits 1, on the value check (`prints ''`).
   - package-e2e.sh runs the same three commands as bob from a heredoc copy
     (packaging/rpm/package-e2e.sh:68-72), not from the caveats. The page does not print them yet;
     C6 adds them. The RPM run passing that copy shows the commands work on Rocky 8. A change to the
     caveats is tested by bottles.yml only (N1).
2. **F2, prepare-runtime's directories.**
   - lifecycle.sh's prepare_runtime_leg (tests/release/services/lifecycle.sh:361-380) removes
     RUNTIME, STATE and AGENT_STATE and starts the job. `check_prepared` then checks owner and mode
     for each (755, 700, 755, `_detent`). It does the same after a kickstart over nothing, and after
     a kickstart over `install -d -o root -g wheel -m 0777` of all three.
   - The 0777 case waits on STATE alone. That is sound, because the plist's string makes
     /var/db/detent last (org.detent.prepare-runtime.plist:16).
   - install_templates no longer makes STATE and AGENT_STATE (lifecycle.sh:100-101). So every
     launchd leg's founding_phase (lifecycle.sh:476-481) depends on the plist.
   - The fails-without job is above. The unprivileged test cannot reset an owner, and the root leg
     has not yet run on launchd (see Not run).
3. **The Quick-start's CA, leaf and `api`.** Probe 261223-231119-f38fc1 (`page_ca_api.sh`) passed.
   It extracts the page's blocks verbatim and runs them under LibreSSL 3.3.6 (macOS), OpenSSL 3.6.5
   and OpenSSL 4.1.0. Each runs twice: once with the default configuration, and once with
   OPENSSL_CONF set to a Rocky-8-like openssl.cnf (`x509_extensions = v3_ca` with basicConstraints
   and SKID/AKID).
   - In all six runs, ca.pem and authority.pem carry each X509v3 extension once. The CA has CA:TRUE
     and Certificate Sign, and the leaf has DNS:localhost.
   - `openssl verify` passes. `-x509_strict` passes on 3.6.5 and 4.1.0. Each CA also verifies under
     the other two openssl builds.
   - A Python 3.14 client with VERIFY_X509_STRICT completes a TLS 1.3 handshake to the leaf.
   - The page's `api` function ran against an HTTPS stub in bash 5.3, /bin/bash 3.2, zsh and
     /bin/zsh, with only 8317 swapped for the stub's port. A 200 prints its body and returns 0. A
     409 prints its body and returns 1. A closed port returns curl's 7 with its error.
   - OpenSSL 1.1.1 and curl 7.61.1 are not on this host. Rocky 8's are covered by the RPM e2e above.
   - Flags: the page's run blocks use curl `-sS -o -w '%{http_code}' --cacert -H --data`, openssl
     `req -x509 -config -extensions -newkey -nodes -sha256 -days -subj -keyout -out`, `req -new`,
     `x509 -req -CA -CAkey -CAcreateserial -extfile`, `verify -CAfile` and `rand -hex`, and
     coreutils `mkdir -p`, `chmod`, `basename`, `test` and `sleep 1`. All of these are in curl
     7.61.1, OpenSSL 1.1.1 and coreutils 8.30, and the RPM e2e ran them there.
   - No newer flag is left on the page: a search for `--fail-with-body`, `--json`, `-addext`,
     `-noenc`, `-copy_extensions` and `-x509 -CA` finds nothing in site/src/content/docs. The one
     hit is QUICKSTART.md:69 (`--fail-with-body`), outside the set; the journal routes it to the lead.
4. **System founding values** (lifecycle.sh:449-512). founding_phase empties C, S and AGENT_STATE
   and starts the agent, then the authority. It checks the values below, and `fail` exits
   (lib.sh:21), so no check is only an exit code:
   - modes 700, 700, 600 and 600 with the account as owner;
   - `detent set --system` 25, read back as 25 by root and by nobody;
   - the agent's `--status` with `durable revision>=1`;
   - managed.json's cksum unchanged by a restart;
   - 25 read after the restart, then 26 set and read;
   - `config_tree` equal before and after, with no file of the account's in C.
   CI shows this on systemd and rc.d. launchd is pending.
5. **The merge and the `producer` restore.**
   - `git diff main ab605ed2 -- .github/workflows/rpm.yml` contains only additions: three push paths,
     the `package-e2e` job, and `package-e2e` in `release.needs`. main's jobs (pins, build, test,
     state-door, founding, agent-default-source, producer, release) each appear once.
   - configuration.md differs from main in three rows only. `ca.key` joins the TLS-key row. One new
     row covers S/founded and tls/ (0700, files 0600), which matches founding.cc:320's four files and
     lifecycle's checks. The macOS row gains /var/db/detent-agent 0755, which matches the plist.
     cli-set's `detent set` producer row is present once.
   - Nothing is dropped or duplicated. The rest of the branch's diff against main is main's newer
     commits (generation-from-open), which `land --merge-main` takes.
6. **F3, F4, F6, F7.**
   - F3: both units' comments now say what `RestartPreventExitStatus=78` does, and the agent's names
     its exit-1 restart.
   - F4: package-e2e.sh:60 passes `--port 8317`.
   - F6: docs/SERVICES.md:13 and :19 match the units.
   - F7: detent.rb says "On macOS".
   - F5 is main's. I found no hunt row for it in .campaign/detent/hunt.md, so it is a hunt
     candidate for the lead.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed. The caveats name only accepted commands, and bottles.yml runs them as `brew info` prints them; a refused command or key fails the run. | probe 261223-231120-5eb308; Bottles job 159190243691; RPM job 159201257631 | | caveats name only accepted inputs | |
| F2 | no | gap | this branch | Closed in code and in the local test: a test per directory, from nothing, after a kickstart and over root-owned 0777. The launchd root leg is not yet read (see Not run). | job 261223-201925-afcda7 (fails at main's plist); lifecycle.sh:361-380 | | each created directory has a check | |
| F3 | no | nit | this branch | Closed: the comments describe the line. | packaging/systemd/detent-agent.service:22-23 | | exit codes match restart policy | |
| F4 | no | nit | this branch | Closed: `--port 8317`. | packaging/rpm/package-e2e.sh:60 | | installed run = the page | |
| F5 | no | gap | main | Unchanged, main's: an unsearchable S exits 64 and restarts. Hunt candidate; no row in hunt.md yet. | src/detent_authority/main.cc:147-149 | Refuse it with `config_error`. | exit codes match restart policy | |
| F6 | no | nit | this branch | Closed in docs/SERVICES.md. The same sentence remains at site/src/content/docs/operations/services.md:24, outside the set; the journal routes it to the lead. | docs/SERVICES.md:13,19 | | docs match units | |
| F7 | no | nit | this branch | Closed: "On macOS". | packaging/homebrew/detent.rb:74 | | caveats name only accepted inputs | |
| N1 | no | nit | this branch | package-e2e.sh runs a hand copy of the caveats' three commands (packaging/rpm/package-e2e.sh:68-72), and still copies packaging/ into the work tree (:58), which nothing reads since 9022efe6. Reading the commands from `$work/packaging/homebrew/detent.rb`'s caveats would give the RPM run the formula's text and use the copy. Without that, drop the copy. | packaging/rpm/package-e2e.sh:58,68-72 | Read the caveats from the formula, or drop `packaging` from the copy. | caveats name only accepted inputs | round 2 |
| N2 | no | nit | this branch | first-run-e2e.sh runs only indented lines that start with `detent`. A caveat line that loses its indentation, or a command in another form, is skipped without a FAIL line of its own. The value check still fails the run (probe: `unindented-set` exits 1). | tests/release/services/first-run-e2e.sh:22-28 | Optionally, take the expected count as an argument (3) and check it. | caveats name only accepted inputs | |

## Not run

- These CI runs had not finished at review time, so I did not read them:
  - Release services 51510384161: the launchd legs (prepare-runtime, and agent, authority and relay
    with founding_phase). Build (macos-26) was queued, and no launchd job had started. No launchd leg
    of this branch's lifecycle.sh has ever run: run 51490219797's launchd matrix was cancelled.
  - Bottles 51510384159: Bottle (macos-26) was queued and the Intel bottle was in progress.
  - RPM 51510384204: 9 Install legs were queued or running.
  - Release install 51510430888: install-macos-arm64 was queued.
  - CI 51510384719: macos-arm64, macos-x86_64 and bindings-macos-15 were queued or running.
- A3 (`[ci]`) holds landing until these pass. If a launchd prepare-runtime or founding_phase leg
  fails, that failure is a blocking finding until its cause is found.
- `api` on a 204 with curl 7.61.1. On curl 8.7.1 it prints an empty line and returns 0. The page
  calls no endpoint that answers 204.
- OpenSSL 1.1.1 on this host. Rocky 8's 1.1.1 is covered only by the RPM e2e's passing blocks.
