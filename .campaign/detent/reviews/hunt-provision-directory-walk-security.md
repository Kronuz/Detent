# hunt-provision-directory-walk review: security

Commit: aca9382308833dda752e3477e12293989ab8f468
Verdict: APPROVE
Date: 2026-12-30

Attacker: another local user. The code is the same at 115db65b, which only changes the journal. I
found no path through `provision_directory` that follows an attacker's link or enters a directory
the attacker owns or can write. Two findings are the owner's call (F1, F2). The walk narrows layouts
that work on main, and D280's reason for accepting that is wrong in one place. F3 is a second copy of
the publisher walk, which is a hunt candidate. Nothing blocks.

## Evidence I relied on

- 261230-155015-6f7440 (A1/A2 at aca93823): 13 cases ok, and the foreign-owner case is skipped
  because it needs root. 261230-150025-534b1c (fails-without at mutant a53321c1): every refusal case
  FAILs. I read both logs.
- 261230-154441-b38a6b: suite 272/272 at 32f82990. The diff from there to aca93823 is the journal
  only.
- The callers' leaf checks, read in the code: `provision_state_dir` runs `not_own` on the returned
  descriptor (src/detent_cli/config.cc:172). The managed store refuses a leaf that is not the euid's
  or that has 0022 (src/detent_local/agent_store.cc:251), and managed_host compares identities
  (src/detent_agent/managed_host.cc:369).

## What I checked myself

The scripts are in `.scratch/detent/review-hunt-provision-directory-walk/`:
`run_walk.sh`+`probe_walk.cc`, `run_found.sh`+`found_link.py` and `run_upg.sh`+`found_upg.py`.

- 261230-163233-0f47a5 (walk probes at 115db65b, all as expected):
  - Q3: an ancestor owned by another user with mode 0755 (`/var/at`, uid 1) is refused by the owner
    rule alone: "/private/var/at is owned by uid 1, not the caller (uid 501) or root".
  - Q2: a directory another user planted in sticky `/Users/Shared` (`adi`, uid 265, 0777) is refused
    by its owner, and nothing is created.
  - Q1: these are all refused, by value: `..` into a 0777 directory (entered physically through
    `openat("..")`, then checked), `open/./b` and `open/.`, a caller link to `..`, a dangling middle
    link (its target is not created), and a file at a middle component.
  - Q1, continued: the root alias `/tmp` is followed, and `/tmp` as the leaf is refused.
  - Noted: a relative path from a working directory inside a 0777 directory provisions (F4). An
    existing 0777 leaf is handed back, as it is the caller's to refuse.
- 261230-160958-9ffcd5 (main, merge-base f7c20e7b): founding with HOME a caller-owned link succeeds
  ("founded authority ..."). 261230-160956-66378a (head) refuses it, naming the link (F1).
- 261230-161100-c96cc3 (main): founding below a caller-owned 0775 ancestor (`HOME/Library`) succeeds.
  261230-161059-61a8c8 (head) refuses "is group- or other-writable (mode 0775)" (F2).
- 261230-160955-f79765 failed because of my runner, not the product: it read `flags.make`, but the
  build directory is ninja. 0f47a5 is its corrected rerun.
- Read for each question:
  - Q1, a component the walk created and then swapped: replacing it needs write on the parent. The
    parent was checked as caller- or root-owned with no 0022 unless sticky, and a sticky parent
    forbids renaming the caller's entry. Every open is `O_NOFOLLOW` from the held descriptor, and a
    created entry that fails to open errors out (directory.cc:151).
  - Q1, mkdir races: EEXIST is followed by open, then the owner check; a link is ELOOP, then lstat;
    ENOENT errors out.
  - Q1, aliases: a symlink's uid is its creator's, so a non-root user cannot make one that passes
    `entry.st_uid == 0 && parent uid == 0` (directory.cc:160). Even a root alias only redirects the
    walk: each target component is checked under the same rule, with at most 40 links and 256
    components.
  - Q1, the root caller (`--system`, 0755): "caller or root" collapses to root, so every user-owned
    ancestor or link is refused.
  - Q5: the claim at detent_reader core.cc:397 holds. `open_publisher_directory` refuses any link
    that is not a root alias (src/detent_local/generation_file_access.hh:153). core.cc:405 maps
    that to DETENT_UNTRUSTED, so `detent get` refuses a store under a caller's own link on main.
  - Q5, continued: what does not hold is the rest of D280's reason (F1).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | gap | this branch | D280 says "founding fails later on" a caller-owned link and that option a "narrows nothing that works". On main, founding through a HOME that is the caller's own link succeeds, and head now refuses it. The old check_retargeted failed only on a retarget in mid-run. `detent-agent --status`'s unprepared reader also follows ancestor links (src/detent_local/generation.cc:218). Only reads through the reader core and the prepared reader refuse such a store. | 261230-160958-9ffcd5 (main FOUNDED), 261230-160956-66378a (head REFUSED) | Owner's call. 1. Keep option a and correct D280's text (the walk refuses what founding accepted, and readers refuse anyway). 2. Option b: follow a caller-owned link in a trusted directory, in both walks. 3. Keep as is. | honest layouts narrowed | "" |
| F2 | no | gap | this branch | A caller-owned ancestor that is group-writable is now refused. This is the user-private-group layout: Fedora/RHEL's umask 002 leaves `~/.local` and `~/.local/state` at 0775 when another tool creates them. Founding below it works on main. The reader already refuses such an ancestor (generation_file_access.hh:174), so this matches D280's reasoning but has no decision of its own. The quest's Decision says to ask when a legitimate layout is refused. | 261230-161100-c96cc3 (main FOUNDED), 261230-161059-61a8c8 (head REFUSED) | Owner's call. 1. Keep it (consistent with the reader) and record it beside D280. 2. Accept group write when the group is the caller's private, single-member group, in both walks. | honest layouts narrowed | "" |
| F3 | no | gap | this branch | The walk is a second copy of `open_publisher_directory`'s walk (generation_file_access.hh:99-187), not one rule: the alias, readlink and identity code is duplicated. The two already differ. Sticky ancestors pass here (directory.cc:49) but are refused there (:174). `..` is physical here but logical there (:131-137). A relative path starts at the working directory here but at `current_path()` from `/` there. Every difference is safe today (0f47a5), but two copies can drift. Only `acceptable_acl` is shared. | directory.cc:41-58,110-180; generation_file_access.hh:99-187 | Hunt row: one ancestor walk in one header, with a policy for create and sticky, serving both. | one ancestor walk | "" |
| F4 | no | nit | this branch | For a relative path, only the working directory and what lies below it are checked. An ancestor above it that others can write is not. This is safe for the process, which resolves against the working directory's inode, and the reader refuses such a store from `/`. The refusal is still weaker than for the absolute spelling of the same path. | 0f47a5, "note relative below other-writable: provisioned" | Optionally, check the working directory's ancestors (or resolve against `current_path()`) as the publisher walk does. | one ancestor walk | "" |

## Notes (non-blocking)

- test_directory.cc's root-only foreign-owner case cannot pass as root. As root, every link the test
  creates is root-owned and sits in a root-owned directory, so the walk follows it and the link cases
  would fail. I argued this and did not run it. The owner rule is still covered by value in CI's
  container case (test_state_door_container.sh, "owned by uid $alice"), which runs before the mode
  check, and by 0f47a5 locally.
- Owner-based trust everywhere, not only on this branch, takes FUSE's reported uid at its word. The
  risk exists only where the admin has enabled `user_allow_other`.
- This session is a subagent, so the session title does not apply.

## Not run

- Linux, FreeBSD and root runs. There is no Docker daemon or sudo on this host. The Linux owner case
  and the ACL default-entry case rely on rpm.yml's container leg. CI at aca93823 (RPM, CI, Bottles,
  Docs) was pending or queued when this review was written; the land gate waits for it.
- A concurrent attacker loop racing mkdirat in a sticky directory: argued from sticky semantics, not
  stressed.
- Leaf ACL on a pre-existing managed store leaf: agent_store.cc:251 checks the owner and 0022 only,
  not ACLs. This is outside the quest. An attacker cannot set an ACL on the victim's directory.
