# hunt-provision-directory-walk: journal

State: waiting on jobs 261230-150018-6b46af 261230-150025-534b1c 261230-150031-16d1ab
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

1. Read the A1/A2 jobs whole. Suite 261230-150031-16d1ab failed as predicted: 270/272, test_state_door
   (acl A, Blocked on 1) and test_founding (retargeted, Blocked on 3); test_local_directory_provisioning
   passed in it.
2. A3 draft is in .scratch/hunt-provision-directory-walk/directory-provisioning.md (untracked); the test expectations and A3 once the lead extends the file set (Blocked on).

## Blocked on

Lead, the file set. The rule moves two existing door tests' refusals from the leaf (R2) to an
ancestor (the quest's own A1 case), so their expected values change; both files are outside my set:
1. tests/detent_cli/test_state_door.cc, macOS "acl A": S's parent carries an inheritable `everyone allow`
   write entry; expected `state directory S is not the caller's own: an access control list grants
   beyond its mode` after S is created. Now refused at the parent, S not created: `state directory S:
   managed directory component P has an access control list that grants beyond its mode`.
2. tests/detent_cli/test_state_door_container.sh:131-140: bob provisions S below
   /srv/states/alice-parent, alice's and mode 0777; expected "own". Now refused: alice-parent is owned
   by alice (and other-writable), the A1 case. Recommendation: expect the refusal (an ancestor any user
   can write is attacker-controlled, within the Decision), and keep the mask check on a bob-owned parent.
3. tests/detent_authority/test_founding.py check_retargeted (review F3): HOME is a caller-made link
   (home -> home-a) retargeted after provisioning; expected EX_CONFIG naming S/.founding after its
   tries. Now refused at provisioning naming `.../retargeted/home is a symbolic link`, nothing written.
   This is the one honest-layout question (Decision: "stop and ask"): a caller's own link on S's path
   (a symlinked HOME or ~/.local) is refused. Options: (a) as the quest reads, refuse every link but the
   system's root-owned aliases; this is already the reader's rule for the store (open_publisher_directory,
   detent_reader core.cc:397), so a store under a caller link is unreadable today; (b) also follow a link
   owned by the caller in a directory the walk already trusts (no attacker can plant one there: their
   link fails the owner check), keeping symlinked homes, but A1's link cases then need root to chown -h.
   Recommendation: (a), and change check_retargeted to expect the earlier refusal naming the link.
4. A3: docs/mechanisms/directory-provisioning.md (new), docs/mechanisms/agent-store.md (a sentence under
   its provisioning table naming `--initialize-managed`), tests/docs/rule_exceptions.txt (check_docs.py
   refuses mode and ACL wording outside the permissions table unless listed).
Recommendation: rule on 3, and add these six paths to the file set (operator-input-doors holds src/detent_cli/**,
not tests/detent_cli/**).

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
