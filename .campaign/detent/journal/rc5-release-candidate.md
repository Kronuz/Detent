# rc5-release-candidate: journal

State: ready for review at d232bf65; waiting on CI runs 51589638918 51589642914 51589647423 51589651721 51589655701 51589659615
Quest: .campaign/detent/quests/rc5-release-candidate.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3 (D266). Candidate: Detent:d232bf65e3de46b8e6e4bb58ff8ec525024379b5 (main merged at
Detent:f24bb566 as Detent:285377aa, then the comparator commit). D10 attempt 2 submitted there.

D266 change (Detent:d232bf65): `compare_fixtures.py` `learn_digest` maps each recorded /transactions
body's SHA-256 to the replayed body's, so a /result `digest` is compared as derived (the same
substitution the ids get). Nothing else loosens: every other comparison and VOLATILE are as before.
`comparators_check.sh` (test_release_comparators) gains two `sets` cases built from the committed set
under fresh identities: each digest of the run's own body passes; result 1 keeping the committed
run's digest FAILs `authority result 1 POST /result: request`. Mutant
`tests/release/compat/mutants/result_digest_literal.patch` drops the `learn_digest` call: both new
cases fail (checked locally: 2 FAIL lines; at the fix all 11 cases PASS). README "What a comparison
masks" says it.

## Next

1. The six local jobs passed (Evidence). Wait on the six dispatches. Each passed: State stays "ready for review at
   d232bf65" and the lead launches the correctness review. A failure: fix, new candidate, restart D10.
2. A macOS leg cancelled with 0 steps is runner starvation: `gh run rerun --failed` at most twice.
3. Not done here (the lead's or the owner's): the bottles tap dry run (`tap_dry_run=true`) and the tag.

## Blocked on

Nothing.

## Messages

- msg-1 (lead, split written; this quest waits on rc5-freeze and rc5-docs; HOMEBREW_TAP_TOKEN an
  owner action): read; superseded by msg-2 (everything landed, the secret is on Kronuz/Detent).
- msg-2 (lead, this round): main merged (Detent:afa7878a), docs fixes at Detent:7fa7d913, the
  candidate step submitted and dispatched there.
- msg-1527 (mine to the lead): answered by D266; the fix is Detent:d232bf65 (above).

## Evidence

D10 attempt 2 at Detent:d232bf65 (attempt 1 at Detent:7fa7d913: superseded by D266; its D9
261224-063118-70e40f failed only case 0's three /result digests). Dispatches: ci.yml 51589638918
(push run 51589602015 kept beside it, Ruling 13), release-platforms.yml 51589642914,
release-install.yml 51589647423, release-services.yml 51589651721, bottles.yml publish=false
tag=v1.0.0 ref=d232bf65 51589655701, rpm.yml publish=false tag=v1.0.0 51589659615 (all pending).

| Criterion | Evidence |
|---|---|
| A1 | Landed: rc5-platforms (Detent:978513c7; run 49514602202, job 261215-020509-65ca3e; fails-without 261215-012408-347f2c, 261215-012410-6c69c2). Candidate: suite 261224-065850-a44b2f (passed, 269/269 incl. test_release_comparators; rc5-freeze's gate command, this quest has no gate check), `ci:freebsd-acl-zfs`, `ci:freebsd-acl-ufs`, `ci:linux-nfs4`, `ci:freebsd-suite`, `ci:linux-asan-ubsan`, `ci:linux-tsan` |
| A2 | Candidate: clean_install 261224-065900-6b0115 (passed), pins 261224-065903-8ea836 (passed), fails-without 261224-065906-33d53e (failed as it must: FAIL full, agent, sdk prefixes) at mutant/rc5-release-candidate-F5 (Detent:9a55f4a5, the candidate without `detent_install_no_dependency()`, as mutant/rc5-install-F5), `ci:install-linux-x86_64`, `ci:install-linux-arm64`, `ci:install-macos-arm64`, `ci:install-freebsd` |
| A3 | Landed: rc5-services (Detent:0d9e1b24), packaging-first-run, cli-set. Candidate: `ci:Build (ubuntu-24.04)`, `ci:Build (macos-15)`, `ci:Build (macos-26)`, `ci:rc.d (FreeBSD 14)`, `ci:systemd` (release-services), `ci:Bottle (` (bottles, three legs), `ci:Pins`, `ci:Build RPM`, `ci:State door`, `ci:Founding`, `ci:Package e2e`, `ci:Producer command`, `ci:Agent default source`, `ci:Install (` (rpm) |
| A4 | Candidate: D9 `cross_version.sh` PREV=HEAD=d232bf65, --inputs cmake/dependencies.json, 261224-065852-db8415 (passed, 0 FAIL lines; case 0's /result exchanges PASS, so D10 steps 2 and 3 pass); D266 fails-without 261224-065908-f1ee73 (MUTANT KILLED: both new `sets` cases fail at result_digest_literal.patch). Landed: rc5-freeze (Detent:4fb67e1f; D9 261217-065835-70bc52), rc5-operator-values (Detent:39ef3502) |
| A5 | [artifact] `docs/PRODUCTION_CONTRACT.md` (rc5-docs, Detent:60dcabfb; Detent:8c119ae9) |
| A6 | [decision] the lead's Decisions row in `.campaign/detent/PLAN.md` (D1 lead row): not written yet; no keep-local row for `docs/EXTRACTION_CHECKLIST.md` items 1-3 found in PLAN.md |
| A7 | [artifact] `docs/USAGE.md`: "take the founded credential as their source" (line 112, Detent:7fa7d913) and `site/src/content/docs/reference/limits.md` (rc5-docs, Detent:60dcabfb); `docs/dev/docs-e2e.md` (Detent:7fa7d913) |
| A8 | [decision] the owner's `v1.0.0` tag, recorded by the lead after D10 passes; never tagged here |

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
14. D266's mapping is learned per /transactions exchange (recorded hash to replayed hash), not
    looked up by generation and sequence: "result 1, another request's digest" carries transaction
    6's digest at sequence 1, which a lookup by sequence would misread.
15. The A2 mutant at the candidate is a local branch (mutant/rc5-release-candidate-F5), not pushed:
    a mutant/** push starts release-platforms and release-install on scarce macOS runners.
