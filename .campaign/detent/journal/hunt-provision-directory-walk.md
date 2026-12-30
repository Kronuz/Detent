# hunt-provision-directory-walk: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-provision-directory-walk.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 code at 3f1d90fc (src/detent_local/directory.cc, include/detent_local/directory.hh,
  tests/detent_local/test_directory.cc). Mutant refs/mutants/hunt-provision-directory-walk/walk-unchecked
  = a53321c1 (head with directory.cc at main; 813b7348 superseded). Probe 261230-145555-297758 cancelled
  (superseded by 3f1d90fc).

## Next

1. Probe passes: State "ready for review", submit A1/A2 (test at head, --fails-without at 813b7348),
   `campaign verify --for A4`; then State "waiting on jobs".
2. A3 once the lead extends the file set (Blocked on).

## Blocked on

- Lead: A3's docs are outside the file set. Needed: docs/mechanisms/directory-provisioning.md (new: the
  walk's rule), docs/mechanisms/agent-store.md (one sentence under the provisioning table naming
  `--initialize-managed`), and tests/docs/rule_exceptions.txt (check_docs.py refuses mode or ACL rule
  wording outside the permissions table unless listed). Recommendation: add the three to the file set.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- One rule, the existing ones': owner caller-or-root and ACL `acceptable_acl(DenialsAllowed)` as R2 and
  the publisher walk (generation_file_access.hh) apply; group/other write refused as R2 and the publisher
  walk do, except in a sticky ancestor (never the leaf): Linux's /tmp is 1777 and the CLI's runtime
  fallback and every Linux test HOME live there; others cannot rename or remove what they do not own
  in it, and anything they plant there is refused by the owner rule.
- Links: the quest says refuse a link at any position. A literal reading refuses macOS's /var and /tmp
  (TMPDIR is /var/folders/...) and FreeBSD's /home, honest layouts the lead said must not be narrowed.
  So the publisher walk's alias rule is kept: a root-owned link in a root-owned directory, never the
  last component, is resolved component by component (absolute targets restart at /, checked); every
  other link is refused. No caller-made link is followed, so the quest's tests (caller-made links) hold.
- The anchor (/ or the working directory) is checked by the same rule.
- The publisher walk is not changed (outside the file set, and it has no sticky exception).
- Foreign-owner case runs only as root (chown); as non-root the writable cases (0777, 0770) stand in,
  as A1 allows. The jobs here run as the user, so the foreign case is printed as skipped.
