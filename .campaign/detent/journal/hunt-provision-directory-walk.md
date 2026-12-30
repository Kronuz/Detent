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
  (superseded by 3f1d90fc). Round 1 jobs at 3f1d90fc: A1+A2 test 261230-150018-6b46af, fails-without at
  a53321c1 261230-150025-534b1c, suite 261230-150031-16d1ab (--for A4).

## Next

1. After the lead's ruling: update test_state_door.cc (acl A), test_state_door_container.sh (alice-parent),
   test_founding.py (retargeted) to the new refusals; write A3 from the .scratch draft
   (.scratch/hunt-provision-directory-walk/directory-provisioning.md); rerun the suite (A4); push for CI.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261230-150018-6b46af passed at 3f1d90fc (every case `ok`; foreign-owner case skipped, not root: the 0777 and 0770 ancestor cases stand in); fails-without 261230-150025-534b1c at mutant a53321c1: every refusal case prints FAIL (links first/middle/last/trailing slash, other- and group-writable ancestor, both swaps), the compliant tree, sticky ancestor and system temp cases `ok` |
| A2 | the same two jobs: "swap between walks" and "swap during the walk" `ok` at head, FAIL at the mutant |
| A3 | blocked: docs outside the file set |
| A4 | suite 261230-150031-16d1ab at a31b81da failed, 270/272: test_state_door (macOS acl A) and test_founding (retargeted), Blocked on 1 and 3; CI not run |

Other jobs: probe 261230-145555-297758 cancelled (superseded).

- msg-1 (lead: file set extended to the three tests, the two docs and rule_exceptions.txt; door tests
  as recommended; caller links option a, D280): taken. test_state_door acl A and the container's
  alice-parent case expect the ancestor refusal, test_founding check_retargeted expects the refusal
  naming the link, A3 written; then the suite again.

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
