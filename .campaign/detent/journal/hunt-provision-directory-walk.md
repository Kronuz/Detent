# hunt-provision-directory-walk: journal

State: waiting on jobs 270101-161952-189410 270101-162002-747d5f 270101-162012-aa0fa4 270101-162020-d23bd2 270101-162030-1639e5 270101-162039-1935a8 270101-162049-2de969 270101-162057-9824e3 270101-162106-ae93d9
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

- Round 3 (D282): merged origin/main (3ee2c756); in-set walk change at 94e0c02e, uid type fix at
  67f65cc0. Probe 270101-155616-6ac96e at 67f65cc0 (045fb0 failed to compile, 1a771f cancelled for a
  wrong path): every walk case ok but "the reader opens the store below the caller's link" (FAIL:
  "publisher directory has an untrusted alias", the reader walk unchanged, Blocked on 1); foreign-owned
  ancestor refused by value on macOS's /private/var/at; test_state_door passes; test_founding
  linked-home, group-writable, retargeted, fresh all PASS. No evidence round yet: it waits for the
  reader change, then mutants (link owner, caller link, group write, ancestor owner, leaf link, reader
  link rule) and the suite.

- Round 3 reader (msg-2): merged main (76b7fbdd). e613457f: open_publisher_directory applies
  directory_refusal/link_refusal with the publisher as owner (caller's links followed at any position,
  sticky ancestors accepted; the leaf the publisher's and no 0022, sticky or not); refusals name the
  component. DirectoryProvisioning::run takes the walking uid (seam). Tests: reader relative, sticky,
  sticky leaf, foreign link in /tmp walked as uid 4242 (both walks); test_trusted_paths user-link opens,
  foreign-link and sticky alias added. Doc: "The reader's walk" section. Probe 270101-161156-535abd:
  every directory case ok (26), 77/78 of `test_local_|reader|prepared|first_read`, the one failure
  test_lazy_page_access (Blocked on 2).
- Evidence round at e613457f (head a9b6e8b0): A1/A2 at head 270101-161952-189410. Fails-without, each
  a mutant ref refs/mutants/hunt-provision-directory-walk/<name> on a9b6e8b0 (built by
  .scratch/hunt-provision-directory-walk/mutants.py): caller-link (link_refusal root-only)
  270101-162002-747d5f, foreign-link (every link followed) 270101-162012-aa0fa4, writable (no 0022
  check) 270101-162020-d23bd2, sticky (no sticky exception) 270101-162030-1639e5, relative
  (provisioning anchored at the working directory) 270101-162039-1935a8, reader-relative (the reader
  anchored there) 270101-162049-2de969, reader-main (the reader walk as on main) 270101-162057-9824e3,
  all --for A1; follow (components opened by name, links followed) 270101-162106-ae93d9 --for A2.

## Next

1. Evidence round at e613457f: A1/A2 at head and one fails-without per rule; the suite once msg-1814
   is answered (Blocked on 2).

## Blocked on

1. answered: msg-2 (file set extended: generation_file_access.hh, test_trusted_paths.cc,
   directory_internal.hh; sticky ancestors accepted by both walks).
2. Lead (msg-1814): tests/detent_local/test_lazy_page_access.cc:48-56 is outside the file set and
   asserts a caller-owned link as the store's name is refused; D282 follows it, so it opens (probe
   270101-161156-535abd: "lazy page invariant at 56"; the other 77 reader/local tests pass). Options:
   1. extend the file set, the non-root branch expects the open (as root it stays a self-loop);
   2. the reader refuses every leaf link, narrowing a root alias as the store's name (owner's).
   Recommend 1. The suite (A4) waits for it.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261230-155015-6f7440 passed at aca93823 (rerun of 261230-150018-6b46af; every case ok, foreign-owner case skipped as non-root: the 0777 and 0770 ancestor cases stand in); fails-without 261230-150025-534b1c at mutant a53321c1: every refusal case FAIL (links first/middle/last/trailing slash, other- and group-writable ancestor, both swaps), compliant tree, sticky ancestor and system temp ok |
| A2 | the same jobs: "swap between walks" and "swap during the walk" ok at head, FAIL at the mutant |
| A3 | docs/mechanisms/directory-provisioning.md (the rule, which components, owner rule, why openat); docs/mechanisms/agent-store.md (its provisioning section, under the table naming --initialize-managed, states the walk and links the page); check_docs.py clean but the pre-existing seeded-image.md:29 finding (file unchanged here) |
| A4 | suite 261230-154441-b38a6b passed at 32f82990, 272/272 (test_local_trusted_paths skipped as before: needs root); CI at aca93823 running (pushed; this journal commit is not pushed so that run completes); round 1 suite 261230-150031-16d1ab at a31b81da failed, 270/272: test_state_door (macOS acl A) and test_founding (retargeted), Blocked on 1 and 3; CI not run |

Other jobs: probe 261230-145555-297758 cancelled (superseded).

- msg-1 (lead: file set extended to the three tests, the two docs and rule_exceptions.txt; door tests
  as recommended; caller links option a, D280): taken. test_state_door acl A and the container's
  alice-parent case expect the ancestor refusal, test_founding check_retargeted expects the refusal
  naming the link, A3 written; then the suite again.

## Result

provision_directory (src/detent_local/directory.cc) walks one component at a time, each opened
O_NOFOLLOW|O_DIRECTORY relative to the held parent, and refuses, naming the component: an ancestor
owned by neither the caller nor root, writable by others (sticky excepted) or with an ACL grant, and
any link but a root-owned alias in a root-owned directory before the leaf (D280). The leaf stays its
caller's (R2, the store's check). Door tests moved to the earlier refusals (test_state_door acl A,
container alice-parent, test_founding retargeted). Doc: docs/mechanisms/directory-provisioning.md.

## Rulings I made

- D282 round: the rule lives in src/detent_local/directory.hh (directory_refusal, link_refusal; the
  listed file did not exist), which the reader walk is to include. A link before the leaf is followed
  when the caller or root owns it (its directory already passed the rule, so only they made it
  there); a link as the leaf stays refused (main refused it too, O_NOFOLLOW). A relative path is
  walked from `/` below current_path(), as the reader resolves it (review F4), so the same rule sees
  the working directory's ancestors. check_retargeted back to main's (a retarget mid-run, refused at
  S/.founding within its tries); test_founding gains linked-home and group-writable.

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
