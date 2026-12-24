# rc5-release-candidate: journal

State: ready for review (D10 candidate: the commit that sets this State)
Quest: .campaign/detent/quests/rc5-release-candidate.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 (msg-2): main merged at Detent:dd7380a5 (merge Detent:afa7878a); A7's carried docs fixes
(docs/USAGE.md:112 founded default source, docs/dev/docs-e2e.md page form, `ca` `{state}`,
`DETENT_E2E_STATE`, `run:` hook for the port, `--installed`); the design's two `/v1/`, `/v2/` literals
reworded so `test_check_unprefixed` passes once the design lands. This commit is the D10 candidate.

## Next

1. Submit D10 step 1-3 at the candidate: `campaign verify --for A1`, D9 job `--for A4`; push;
   dispatch the six workflows (publish=false) and the tap dry run; State "waiting on jobs".

## Blocked on

Nothing. A8 is the owner's tag after D10 passes.

## Messages

- msg-1 (lead, split written; this quest waits on rc5-freeze and rc5-docs; HOMEBREW_TAP_TOKEN an
  owner action): read; superseded by msg-2 (everything landed, the secret is on Kronuz/Detent).
- msg-2 (lead, this round): merged main, docs fixes done, candidate step below.

## Evidence

| Criterion | Evidence |
|---|---|
| A1-A8 | this round's rows follow once the candidate's jobs are submitted |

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
    concurrency group, so a dispatch cancels their push run; ci.yml, release-platforms and
    release-install keep both.
