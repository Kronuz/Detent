# rc5-release-candidate: journal

State: ready for review
Quest: .campaign/detent/quests/rc5-release-candidate.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Design ready for review: `docs/design/release-candidate.md` (lens `design`). No product code.

## Next

1. Lead: design review, then the owner's Q1-Q7 (Q1 scope against the D193 row, Q2 routes at the
   freeze, Q3 Linux NFSv4 ACL rule, Q4 packaging, Q5 `--version`, Q6 upgrade contract, Q7 tag).
2. Lead: split per D1 into rc5-platforms, rc5-install, rc5-services (beside R2), rc5-freeze and
   rc5-docs (after last-mile-reads and voter-read-freshness), plus the A6 and A8 rows.

## Blocked on

The lead: design review and the owner's Q1-Q7 (the design's "Questions for the owner").

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1-A8 | none yet: this round is the design; criteria are proved by the split quests (D1's evidence table) |

Sources checked: main CI run 48241557516 at Detent:35c64670 (14 jobs green, FreeBSD and headers
skipped; no code change on main since); job 261208-125139-935a5d (profile configure checks).

## Result

`docs/design/release-candidate.md`: the split (D1), where legs run (D2), the freeze and its proof (D3),
the A1-A4 inventory (D4), the upgrade/rollback contract (D5), step 3 and rollback (D6), memlock in
the templates (D7), standalone release workflows (D8); inputs weighed; owner questions Q1-Q7.

## Rulings I made

1. Release legs that need root on Linux and macOS run on GitHub-hosted runners (public repository,
   no cost); FreeBSD and the ACL legs run in local qemu VMs (D2).
2. A newer agent store layout is refused once and rebuilt, as an older one is (D5); built by rc5-freeze.
3. The service templates raise the memory-lock limit for R2's residency (D7).
4. The "legacy consumer" install profile is dropped: the legacy formats are removed from source.
5. Session title: this contributor runs as a subagent of the lead, not its own titled session.
