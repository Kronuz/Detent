# hunt-provision-directory-walk review: security

Commit: b399c50622f1aca3e63360dd4345617837ae72ca
Verdict: CHANGES
Date: 2027-01-01

Attacker: another local user. This round reviews the D282 code (OpenSSH StrictModes in both walks).
The later commits up to head 777c4903 change only the journal. I found no path by which another user
can redirect either walk or hand the publisher a store that someone else can write. Two findings
block. F1: the two walks count components differently, so provisioning accepts a store that the
reader refuses. This breaks D282's "a store provisioning accepts is one the reader opens". F2: the
Docs leg fails on the quest's own page, and the land gate does not list that leg. F3-F5 do not block.

## Evidence I relied on

- 270101-170428-82d024 (A1/A2 at 4a11c1d4, the same code as b399c506): 25 cases ok, and the
  foreign-owner chown case is skipped because it needs root. I read the whole log. Every
  `refused_with` compares the exact message.
- The fails-without mutants on a9b6e8b0, whose only code difference from b399c506 is
  test_lazy_page_access.cc. I read each log whole, and each fails for its own rule:
  - caller-link 747d5f fails the caller's-link cases.
  - foreign-link aa0fa4 fails only the three another-user's-link cases.
  - writable d23bd2 fails the 0777 and 0775 cases in both walks.
  - sticky 1639e5 fails the sticky cases. It also fails the /tmp link cases, because the walk stops at
    /private/tmp.
  - relative 1935a8 and reader-relative 2de969 each fail only their own walk's relative case.
  - reader-main 9824e3 fails every reader case.
  - follow ae93d9 (A2) fails the links, both swaps and the system temporary directory.
- 270101-164412-c2df05: suite 272/272 at 83731a7c. test_local_trusted_paths is skipped because it
  needs root.
- The callers' leaf checks, read at b399c506:
  - `provision_state_dir` runs `not_own` (owner, 0022, ACL) on the descriptor
    (src/detent_cli/config.cc:170, :99-111).
  - The managed store checks owner and 0022 (src/detent_local/agent_store.cc:251).
  - managed_host compares the provisioned identity with the opened store's
    (src/detent_agent/managed_host.cc:369).

## What I checked myself

The scripts are in `.scratch/detent/review-hunt-provision-d282-security/`. `run.sh probe|mutant-owner|mutant-leafmode`
compiles `probe_d282.cc` or a mutated copy of the walk files with the slot's compile flags and links
the test's libraries. `cmd.py` builds those commands.

- 270101-173349-6c4bd7 (probe r2 at b399c506) covers both walks. Cases walked as uid 4242 use
  `DirectoryProvisioning::run`'s `caller` and the reader's `owner`, so this user plays the attacker.
  - P1 fails; this is F1. The path has 200 components, then a caller link that expands to 100 more,
    then the store: 302 components entered in all. The reader refuses it with "publisher directory
    has too many components", and provisioning provisions it.
  - P2: a directory this user planted in sticky /private/tmp is refused by its owner in both walks,
    as an ancestor and, in the reader, as the leaf.
  - P3: a sticky directory another user owns is refused by its owner in both walks.
  - P4: a leaf link planted in /tmp is refused by both walks: "is a symbolic link" in provisioning
    and "is a symbolic link owned by uid 501" in the reader.
  - P5: the caller's own 01770 ancestor passes in both walks (the lead's sticky ruling).
  - P6: `l/../z` through a relative link is physical in both walks and lands on the same directory.
  - P7: a caller link that climbs into 0777 is refused by both walks. Provisioning spells the
    component unnormalized (F3).
  - P8: a store below the root alias /tmp provisions, and the reader opens the same inode.
  - P9: `../../ff/h` from a working directory two levels down agrees in both walks.
  - P10: a 0777 leaf is handed back by provisioning (the caller's check) and refused by the reader.
  - P11: `L/.` provisions through the caller's leaf link (F4).
- 270101-173050-625d09 was the first probe run. Its P1 was a NOTE that showed the same mismatch, and
  its P7 expected the normalized spelling. 6c4bd7 replaced it.
- 270101-173052-9698ce (mutant-owner: directory_refusal's uid check removed) is killed, but only by
  "another user's directory of the system" (/private/var/dextcores here). See F5.
- 270101-173054-ca7315 (mutant-leafmode: the reader's leaf 0022 check removed) is killed by "the
  reader refuses a sticky store" ("no refusal").
- 270101-173057-1ff076: `check_docs.py` at b399c506 exits 1 (F2).
- CI. Main's run 53196780377 passed test_local_trusted_paths on linux-x86_64-gcc and macos-arm64.
  It ran through `sudo -n` (test_trusted_paths.sh) on the hosted runners, not in a container; the
  log is saved as `ci-main-*.log`. At this code, CI 53211430780 (4a11c1d4) is queued. RPM 53208613818
  (e35635e9, code equal but for test_lazy_page_access.cc) is queued. Docs 53208613830 (e35635e9,
  docs equal) failed.
- Read for each risk:
  - Risk 1, races. Every component opens `O_NOFOLLOW` from the held descriptor
    (directory.cc:125). A link's `lstat`, `readlinkat` and `lstat` must agree (directory.cc:151-157,
    generation_file_access.hh:166-172). Only the caller or root can write a non-sticky ancestor. In a
    sticky ancestor, only an entry's owner can rename it, and anything another user plants there has
    that user as owner and is refused.
  - Risk 1, group write. A group-writable ancestor is refused whatever the group
    (directory.hh:23). A sticky ancestor owned by another user is refused by its owner first (P3),
    which matters because a sticky directory's owner may rename entries in it.
  - Risk 2. The reader's leaf must be the owner's, with no 0022 bits, sticky or not, and its loop
    applies the ACL check to the leaf too (generation_file_access.hh:179-203). Provisioning leaves the
    leaf to its callers, as listed above. The leaf ACL gap in the agent store predates this branch
    (notes).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | The walks apply different component limits. Provisioning checks only the pending queue when it prepends (`parts.size() + pending.size() > 256`, directory.cc:102). The reader also counts every component it enters (`++components > 256`, generation_file_access.hh:131). A path through the caller's own link that enters more than 256 components in all provisions, and the reader then refuses it. This is a case of "provisioning accepts, the reader refuses", against D282 and the lead's ruling that a build-wide rule is one rule for both walks. The page's "at most 40 links and 256 components" (directory-provisioning.md) is true only of the reader. No other user can cause it, because it needs the caller's own links. | 270101-173349-6c4bd7 P1: reader "publisher directory has too many components", provisioning "provisioned" | Count the components provisioning enters, as the reader does, ideally with one limit constant in directory.hh that both walks use. Fails-without test: P1 as a test_directory.cc case expecting "managed directory path has too many components". | one rule for both walks | round 3 (D282 link following) |
| F2 | yes | defect | this branch | The Docs leg fails at b399c506. `check_docs.py` reports '0775' (lines 29, 63, 64, 77) and '002' (line 30) in docs/mechanisms/directory-provisioning.md as "outside the file-permissions table". The land gate lists only "Unprefixed API, CI" at 777c4903, because Docs does not rerun for journal-only commits, so the failure can land unseen. | 270101-173057-1ff076; GitHub run 53208613830 (e35635e9, same docs) | Reword those lines, or add rows to tests/docs/rule_exceptions.txt. The test is `check_docs.py` passing, with Docs green at the fixed head. | quest docs pass the docs check | round 3 |
| F3 | no | nit | this branch | Provisioning's refusal names a component reached through a link's `..` unnormalized: `.../ee/in/../../open7` where the reader says `.../open7`. It is the right directory, refused, but the two walks word the same refusal differently. `named = walked / component` does not treat `..` (directory.cc:120); the reader uses `walked.parent_path()`. | 6c4bd7 P7 NOTE | Handle `..` and `.` when naming, as the reader does. | one rule for both walks | round 3 |
| F4 | no | gap | this branch | The leaf-link refusal depends only on the spelling. `L/.` follows the caller's leaf link and provisions its target, while `L` is refused "is a symbolic link". No other user gains from it: link_refusal and the rule still apply, and the callers check the leaf. It is also what the reader does for `L`. | 6c4bd7 P11 | The lead's or owner's call. 1. Keep it, since it is consistent with the reader and gives an attacker nothing, and say so in the page. 2. Treat a final `.` or `..` entered through a link as a leaf link. | one rule for both walks | round 3 |
| F5 | no | gap | this branch | Without root, the owner rule has one kill, and it depends on the host. Mutant-owner is killed only by "another user's directory of the system", which prints `skip` when `foreign_directory` finds nothing. No non-root test covers the reader's owner rule on a directory. The root cases that do cover it have not run at this code: test_local_trusted_paths (foreign, and D282's publisher link, foreign link and sticky alias) runs on CI's runners by `sudo -n`, and test_state_door_container.sh runs in RPM. Both are queued. | 270101-173052-9698ce; CI 53211430780 and RPM 53208613818 queued | Optional: a non-root case like P2, where this user's directory in /tmp is walked as uid 4242, for both walks. Land only with CI and RPM green at this code (RPM is not in the gate's list). | owner rule covered where it runs | "" |

## Notes (non-blocking)

- test_local_trusted_paths runs as root on the hosted CI runners by `sudo -n`, not in CI's container.
  It passed on main, and its D282 cases wait on CI 53211430780. test_directory.cc's root branch
  (`caller == 0`) runs nowhere. The container's door test covers its owner and link refusals by value.
- The managed store's leaf check (agent_store.cc:251) has no ACL test, and the reader's leaf does. A
  leaf with an ACL grant starts the agent, and the reader refuses it. Only the owner puts one there,
  for example through an inheritable entry on the caller's own parent. This is on main and is a hunt
  candidate (as last round).
- A hard link to another user's or root's symlink, planted in sticky /tmp, is owned by that
  symlink's owner. It can only redirect the walk to a target that is walked under the same rule, so
  the attacker gains at most a refusal, which planting anything already gives. This is argued, not
  run: Linux's `protected_hardlinks` forbids it, and macOS's root aliases sit on another volume.
- Owner-based trust takes FUSE's reported uid at its word, as before.
- This session is a subagent, so the session title does not apply.

## Not run

- Root, Linux and FreeBSD runs. There is no sudo or Docker on this host. The root and container
  cases depend on CI 53211430780 and RPM 53208613818 (F5).
- A concurrent attacker loop racing `mkdirat` in a sticky directory. This is argued from sticky
  semantics and not stressed.
- macOS inherit-only ACEs (`only_inherit`) on an ancestor: I did not check whether
  `acceptable_acl` counts them. The walk checks each component it creates, so a created ancestor
  that inherited a grant is refused. The state door checks the leaf's ACL; the agent store does not
  (notes).
