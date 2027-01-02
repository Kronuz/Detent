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
- msg-3 (lead: option 1 of msg-1814, test_lazy_page_access.cc added to the set): b399c506, its
  non-root branch expects the store opened through the caller's link, by identity; root's self-loop
  stays refused.

- Security fix round 1 (review CHANGES at b399c506): 739eba9a. F1: one queue, WalkComponents
  (directory.hh), for both walks: every component taken (links' targets, `.`, `..`) counts against 256,
  links against 40; a retried component counts again. F2: page reworded (no octal spellings outside the
  table); check_docs.py exits 0 locally. F3: provisioning names `.`/`..` as the reader
  (walked / walked.parent_path()). F4 (lead: keep) stated in "The reader's walk", with a test. Tests:
  302 components through the caller's link (both exact messages), agreement at every link depth 1..100
  across the limit, the link climbing with `..` into 0777 named normalized, `L/.`. Mutants rebuilt on
  739eba9a (mutants.py); new queued-count = 293e943c (provisioning's own queue, queued-only count).

## Next

1. Lead: accept the security review (confirming jobs per finding under Evidence) once CI and RPM
   at the pushed head are green (Docs 53218735770 green at 5bd8654d, the same docs).

## Blocked on

1. answered: msg-2 (file set extended: generation_file_access.hh, test_trusted_paths.cc,
   directory_internal.hh; sticky ancestors accepted by both walks).
2. answered: msg-3 (msg-1814, option 1: test_lazy_page_access.cc in the file set; b399c506 expects
   the open as non-root, the self-loop refused as root).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 270101-174905-9aa551 (32 ok at 739eba9a, both walks by value, foreign-owned chown case skipped as non-root; F1's 302-components and one-limit sweep 44 accepted/56 refused, F3's climbing link, F4's `L/.`); fails without: 270101-162002-747d5f (caller-link), 270101-162012-aa0fa4 (foreign-link), 270101-162020-d23bd2 (writable), 270101-162030-1639e5 (sticky), 270101-162039-1935a8 (relative), 270101-162049-2de969 (reader-relative), 270101-174913-3d3e09 (queued-count, F1: 302 and the sweep FAIL, 56 depths disagree), 270101-181452-914b5e (reader-main rebuilt on 739eba9a: every reader case FAILs), each read whole |
| A2 | 270101-174905-9aa551; fails without: 270101-162106-ae93d9 (follow: components opened by name; both swaps FAIL) |
| A3 | docs/mechanisms/directory-provisioning.md (the rule, which components, owner rule, why openat, one component limit, "The reader's walk": the same rule, sticky ancestors accepted by both, the leaf's rule, a path spelled through the caller's leaf link); docs/mechanisms/agent-store.md (its provisioning section states the walk and links the page) |
| A4 | 270101-174933-9bfad4 (suite 272/272 at 5bd8654d, test_local_trusted_paths skipped: needs root; it runs as root in CI and RPM, pending at 5bd8654d) |

Security review confirmations: F1 = 270101-174905-9aa551 (head) with 270101-174913-3d3e09 (queued-count
mutant, fails); F2 = 270101-174821-ade730 (check_docs.py exit 0 at bea0d667, same docs as the head), CI
Docs at 5bd8654d pending; F3 = 270101-174905-9aa551 ("caller's link climbing into an other-writable
directory", normalized name); F4 stated in the page's "The reader's walk", its case in the same job.
Suite for `campaign accept`: 270101-174933-9bfad4.

Other jobs: 270101-162057-9824e3 (reader-main at a9b6e8b0, superseded by 914b5e: the reader's file
changed); 270101-161952-189410 (A1/A2 at e613457f, passed; replaced by its rerun 82d024 after the lazy-page commit); probe 261230-145555-297758 cancelled (superseded); round 1-2 jobs 261230-150018-6b46af, 261230-150025-534b1c, 261230-155015-6f7440, 261230-154441-b38a6b, 261230-150031-16d1ab (pre-D282 code); probe 270101-161156-535abd (D282 reader, lazy-page failure that msg-3 rules on).

- msg-1 (lead: file set extended to the three tests, the two docs and rule_exceptions.txt; door tests
  as recommended; caller links option a, D280): taken. test_state_door acl A and the container's
  alice-parent case expect the ancestor refusal, test_founding check_retargeted expects the refusal
  naming the link, A3 written; then the suite again.

## Result

D282 (OpenSSH StrictModes) in both walks, one rule in src/detent_local/directory.hh
(directory_refusal, link_refusal). provision_directory (src/detent_local/directory.cc) walks from `/`
one component at a time (openat, O_NOFOLLOW|O_DIRECTORY, relative paths below current_path()) and
refuses, naming the component: an ancestor owned by neither the caller nor root, group- or
other-writable unless sticky, or with an ACL grant; a link another user owns; a link as the leaf.
The reader's open_publisher_directory (src/detent_local/generation_file_access.hh) applies the same
checks with the publisher as owner, so the caller's links, sticky ancestors (Linux /tmp) and relative
paths open as they provision; both take components from one queue under one limit
(WalkComponents, directory.hh: 256 components taken, 40 links); its leaf stays the publisher's with no 0022, sticky or not; refusals name
the component. DirectoryProvisioning::run takes the walking uid (directory_internal.hh), so a
non-root test walks as another user. Docs: docs/mechanisms/directory-provisioning.md ("The rule",
"The reader's walk"), docs/mechanisms/agent-store.md.

## Rulings I made

- Security fix round 1: the shared queue counts a component the reader takes again (replaced while
  opened) a second time, so a replacement loop stays bounded; provisioning refuses that race instead,
  so the reader accepts no path provisioning refuses. Empty components (a trailing slash) count in
  neither walk (the reader counted them before).
- F1's mutant is provisioning's own queue with the queued-only count (directory.cc), the reader
  unchanged, which is the asymmetry the review found; a mutant of the shared class would change both.

- D282 round: the rule lives in src/detent_local/directory.hh (directory_refusal, link_refusal; the
  listed file did not exist), which the reader walk is to include. A link before the leaf is followed
  when the caller or root owns it (its directory already passed the rule, so only they made it
  there); a link as the leaf stays refused (main refused it too, O_NOFOLLOW). A relative path is
  walked from `/` below current_path(), as the reader resolves it (review F4), so the same rule sees
  the working directory's ancestors. check_retargeted back to main's (a retarget mid-run, refused at
  S/.founding within its tries); test_founding gains linked-home and group-writable.

- Reader leaf: a link naming the store is followed by the same rule (the reader hands back a
  descriptor, not a name; root aliases as the store's name opened on main), where provisioning
  refuses one (its caller reopens the name O_NOFOLLOW). So the reader accepts a superset at the leaf
  only; msg-3 took this (test_lazy_page_access expects the open).
- Sticky mutant also fails the /tmp foreign-link cases (the walk stops at /private/tmp first): still
  a kill by value of the sticky rule.
- One rule, the existing ones': owner caller-or-root and ACL `acceptable_acl(DenialsAllowed)` as R2 and
  the publisher walk (generation_file_access.hh) apply; group/other write refused as R2 and the publisher
  walk do, except in a sticky ancestor (never the leaf): Linux's /tmp is 1777 and the CLI's runtime
  fallback and every Linux test HOME live there; others cannot rename or remove what they do not own
  in it, and anything they plant there is refused by the owner rule.
- Links (D280, superseded by D282): the round 1-2 alias-only rule is replaced by link_refusal.
- The anchor (/ or the working directory) is checked by the same rule.
- The publisher walk takes the same rule since msg-2 (sticky ancestors accepted there too).
- Foreign-owner case runs only as root (chown); as non-root the writable cases (0777, 0770) stand in,
  as A1 allows. The jobs here run as the user, so the foreign case is printed as skipped.
