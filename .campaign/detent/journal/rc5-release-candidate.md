# rc5-release-candidate: journal

State: blocked on lead: compare_fixtures.py digest comparison (msg-1527); then merge main and restart D10
Quest: .campaign/detent/quests/rc5-release-candidate.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 (msg-2). Candidate: Detent:7fa7d9133a44feb535bc2dd8f6c1ec513203949b (main merged at
Detent:dd7380a5 as Detent:afa7878a, then the docs commit). The docs commit carries A7's fixes
(docs/USAGE.md:112 founded default source; docs/dev/docs-e2e.md page form with `detent set`, `ca`
`{state}`, `DETENT_E2E_STATE`, the port through a `run` hook, `--installed`) and rewords the design's
two versioned-route literals so `test_check_unprefixed` passes once the design lands (checked
locally: 0 matches; check_docs.py clean, 28 gaps listed).

## Next

1. Lead rules msg-1527 (who fixes compare_fixtures.py). Once the fix is on main: merge main, new
   candidate = that head; suite + D9 jobs there; when both pass, dispatch the six workflows
   (publish=false) and then the bottles tap dry run (same concurrency group: after bottles ends).
2. Fixture difference rule as before: drift a decision explains is fixed and the step restarts.

## Blocked on

The lead (msg-1527): D9 261224-063118-70e40f failed only D10 step 2 (case 0, `sets`: 3 differences,
the transcript's three POST /result requests). Cause, proven on the committed transcript: each /result
digest is SHA-256 of its /transactions body (D257), which carries the cluster, group and epoch;
committed 'transaction 1' and 'transaction 6' bodies hash to 1e16131a and 252bf2f2 (the committed
digests), and the same bodies under the regenerated run's ids (400a249f, 030b4c6b, 71f3b9f6) hash to
e1a31f3d and d480a13a (the 'got' digests). The committed set is current; no frozen byte changed;
`compare_sets` maps ids textually and cannot map a hash of id-bearing bytes. Fix (outside my set,
tests/release/compat/**): derive the expected digest from the same run's /transactions body at that
sequence, with a test that a wrong digest still fails. Recommendation: that, by whoever the lead
names; or widen my set to compare_fixtures.py and its test.

## Messages

- msg-1 (lead, split written; this quest waits on rc5-freeze and rc5-docs; HOMEBREW_TAP_TOKEN an
  owner action): read; superseded by msg-2 (everything landed, the secret is on Kronuz/Detent).
- msg-2 (lead, this round): main merged (Detent:afa7878a), docs fixes at Detent:7fa7d913, the
  candidate step submitted and dispatched there (Evidence).

## Evidence

D10 candidate step, attempt 1 at Detent:7fa7d913: superseded (msg-1527). D9 261224-063118-70e40f failed
only case 0 (comparator gap above); forward, backward, round trip, consumer, configuration, CLI and
peers cases passed. Suite 261224-063115-ce5121 (informative; reruns at the next candidate). All CI
runs at 7fa7d913 cancelled as superseded (dispatches 51585589145 51585593631 51585598365 51585602759
51585607201 51585611770; push runs 51585553602 51585552884). The rows below name attempt 1's ids
until the next candidate replaces them.

| Criterion | Evidence |
|---|---|
| A1 | Landed: rc5-platforms (Detent:978513c7; FreeBSD suite, ZFS/UFS/Linux NFSv4 ACL legs, run 49514602202, job 261215-020509-65ca3e; fails-without 261215-012408-347f2c, 261215-012410-6c69c2). Candidate: suite job 261224-063115-ce5121 (pending; this quest has no gate check, so `campaign verify` has nothing to queue: the job is rc5-freeze's gate command, --for A1); ci.yml 51585589145 (dispatch; push run 51585553602 also at the candidate), release-platforms.yml 51585593631 (pending) |
| A2 | Landed: rc5-install (Detent:a6f8211a; clean_install 261215-053542-e7c8a9, pins 261215-053547-fe7d79, fails-without 261215-053545-5001f5, 261214-231452-313739; Release install 49552930165). Candidate: release-install.yml 51585598365 (pending) |
| A3 | Landed: rc5-services (Detent:0d9e1b24), packaging-first-run, cli-set. Candidate: release-services.yml 51585602759, bottles.yml publish=false 51585607201, rpm.yml publish=false tag=v1.0.0 51585611770 (pending) |
| A4 | Landed: rc5-freeze (Detent:4fb67e1f; D9 261217-065835-70bc52, mutants in its journal), rc5-operator-values (Detent:39ef3502; suite 261222-111503-5cb9dd). Candidate: D9 `cross_version.sh` PREV=HEAD=7fa7d913, --inputs cmake/dependencies.json, 261224-063118-70e40f (pending); its case 0 is D10 step 2 |
| A5 | [artifact] `docs/PRODUCTION_CONTRACT.md` (rc5-docs, Detent:60dcabfb; Detent:8c119ae9) |
| A6 | [decision] the lead's Decisions row in `.campaign/detent/PLAN.md` (D1 lead row): not written yet; no keep-local row for `docs/EXTRACTION_CHECKLIST.md` items 1-3 found in PLAN.md |
| A7 | [artifact] `docs/USAGE.md` and `site/src/content/docs/reference/limits.md` (rc5-docs, Detent:60dcabfb); the carried fixes at Detent:7fa7d913 (`docs/USAGE.md:112`, `docs/dev/docs-e2e.md`); Docs push run 51585552884 at the candidate (pending) |
| A8 | [decision] the owner's `v1.0.0` tag, recorded by the lead after D10 passes; never tagged here |

CI examined at the candidate: push runs of rpm 51585553028, bottles 51585552915 and
release-services 51585552891 were cancelled by the dispatches (shared concurrency group); push
duplicates of release-platforms 51585552903 and release-install 51585552977 cancelled by me
(Ruling 13).

Design-round probes (no `--for`): 261209-053034-0c0cb0 (knfsd NFSv4 ACL probe), 261209-054057-85300e
(overlap check); details in git history (Detent:a2bb6fbe).

## Rulings I made

1. Release legs that need root on Linux and macOS run on GitHub-hosted runners; FreeBSD legs run on
   hosted `vmactions/freebsd-vm`; local qemu only for what hosted cannot do, from a committed driver
   (D2).
2. The relay mirror follows the agent store's rule: a foreign table layout is refused once and
   rebuilt (D5). It is a cache.
3. The service templates raise the memory-lock limit for R2's residency (D7); the cap is the owner's
   (Q7).
4. The "legacy consumer" install profile is dropped: the legacy formats are removed from source.
5. Fixtures keep PREV only (D208 confirmed).
6. Session title: this contributor runs as a subagent of the lead, not its own titled session.
7. The RPM builds on `rockylinux:8` with OpenSSL 3, lz4 and zstd static from pinned sources (the EL8
   floor, as EternalTerminal's `deploy_linux_rpm.yml` at MisterTea/EternalTerminal 2a775e591);
   the cost is a Detent patch release per OpenSSL advisory. Alternative: EL9 floor (D11).
8. Packaging needs no CMake file: the RPM build passes `CMAKE_PROJECT_INCLUDE=packaging/rpm/cpack.cmake`,
   keeping `rc5-services` disjoint from `rc5-install`. `docs/SERVICES.md` moves to `rc5-docs`.
9. The commit reaches tarball builds through `.git_archival.txt` (`export-subst`), so the formula
   and any archive build name their commit (D12).
10. The library compatibility quests are named `journal-compat` and `consensus-compat`, one per
    repository as Xapiand's compat-rules contract says; `compatibility.md` is not yet written on
    `quest/xapiand/compat-rules`, so D1 cites its audit rows F2, F6, F7 for the mechanisms.
11. `agent-residency-cap` as its own quest after last-mile-reads (or a criterion of R2: lead's call).
12. D10 step 2 is D9's case 0 at release 1: `cross_version.sh` with PREV = HEAD = the candidate runs
    the candidate's `make_fixtures.sh` into a fresh set and `compare_fixtures.py sets` against the
    committed `release-1/` (transcript and state, ids mapped). One job proves steps 2 and 3; its
    case-0 lines are step 2's result. A second build of the same commit would add nothing.
13. The push of the merge starts push-triggered runs of some of the six workflows at the candidate;
    the dispatches are the cited evidence. bottles, rpm and release-services share a per-ref
    concurrency group, so a dispatch cancels their push run. The push duplicates of
    release-platforms and release-install (FreeBSD VMs, macOS runners) are cancelled to keep the
    macOS queue short; ci.yml keeps its push run beside the dispatch.
