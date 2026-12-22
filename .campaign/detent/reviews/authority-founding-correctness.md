# authority-founding review: correctness

Commit: d691c669f76227b07acc71116814fdc68c7d84b0
Verdict: CHANGES
Date: 2026-12-22

Code reviewed at Detent:55dae7d2 (d691c669 adds only the journal). Lens: correctness, carrying the
quest's durability and security questions.

## Evidence I relied on

None yet. Every round job was queued or running when I reviewed, so I judged the code and the tests
by reading them: suite 261222-174400-faf635 (running); plain test_founding 261222-174413-b802ed;
fails-without door_unchecked 261222-174416-46184c, founded_nonempty 261222-174419-5a07b8, in_place
261222-174422-61799f, link_followed 261222-174424-5f26a6, lost_ignored 261222-174427-2f46b2,
parse_lookup 261222-174430-f3d358, read_order 261222-174433-65795f, test_state_door root_line
261222-174436-e5e5c6; census 261222-174438-3ec2fd; release goldens 261222-174441-47a58f (all queued);
CI at d691c669 (CI, Docs, RPM queued). Census baseline 261222-172839-dadf55 is done.

## What I checked myself

1. Durability, the lifecycle in `founding.cc:342-433` against the design's steps 1-8 and its
   crash table. Every write goes through the door's descriptor or a `PosixIO` tied to it by inode.
   That covers `mkdirat`, `renameat`, `unlinkat`, `fchmod`, both `publish`es, and the sync of S
   with `F_FULLFSYNC`. The rename is the only publication, and its target is checked to be absent
   or empty, under the lock, just before it. A kill at any hook leaves either a leftover
   `S/.founding`, which the next start empties, or a whole `S/founded`, which the next start syncs
   (`settle`) and runs from. One path is wrong: a failure releases the lock before it removes
   `S/.founding` (F1).
2. Concurrent starts. The flock, then the inode recheck, then the table again under the lock is
   right for the success and refusal paths: step 4 removes `S/.founding` with the lock held. The
   failure path does not (F1). The two-starts test does not force each interleaving (both starts
   are released at once), and no mutant drops the flock or the recheck (note F10).
3. Security. `PosixIO` opens its directory by path but uses `O_NOFOLLOW` and an owner check (completion:c4d6fabd
   `posix.h:94-115`), and `io_at` and step 3 compare its inode with the name relative to the door's
   descriptor. So a swapped name can fail the founding but never redirect a write. A retargeted
   ancestor turns step 3 into an unbounded spin, though (F3). Modes: `umask(077)`, 0700
   directories, 0600 files whatever the caller's umask. `test_founding.py:183-199` checks this by
   stat under umask 0022 and 0277, and `test_founding_container.sh:71-76` checks it for the
   account. Root: `parse` refuses R1 before founding (`main.cc:144`, and `root_line` still
   targets it), `provision_state_dir` refuses uid 0 (`config.cc:160`), and `founded_main` reads
   nothing for root (`config.cc:200`). C is checked byte for byte, read-only C included
   (`test_founding.py:364-394`). The planted S is checked in-process as an own 0777 S and in the
   container as bob's S.
4. Behavior. `read_table` reads in N17's order: stores, hook, lookup, then `S/founded` by
   `fstatat(AT_SYMLINK_NOFOLLOW)`. The lookup is `parse` made again, and both orders have a mutant.
   `--status` skips founding (`main.cc:358`), and the status case checks that HOME stays empty.
   Each refusal names its entry and is checked by text, with S byte-identical. The expiry check
   compares seconds with seconds (reactor:f3775667 `reactor_tls.h:345,380`), and the test checks
   "expires in 6 or 7 days". The leaf's `until` is the CA's notAfter, and the test compares the
   two `-enddate` values. The consensus pin consensus:7c51134 is consensus-founding's
   consensus:e2f9550 plus hunt-publish-empty-list's publish fix. Those three commits are all of
   consensus:514f0086..7c51134, and Detent main still pins consensus:514f0086.
5. The state-door rows. The three in-process rows (`test_state_door.cc:148-159,338`) now assert
   that parse leaves the start to founding and still check that nothing was created. The 64 they
   used to assert is the behavior C3b replaces, so they were not loosened (D152). test_founding
   covers the absent and own starts end to end. The acl-deny start is no longer covered end to end
   (note F11). The container row now checks the founded line, the main file's owner and its mode:
   stronger than before.
6. A3. `operator-input-freeze.md` gains founding's row, the expiry row and five census rows. The
   twin's `_HOLD_AT` and `_HOLD_FILE` are excluded by name in `operator.sh:4` and `inputs.txt:384`.
   The census and golden jobs are pending.
7. Probe 261222-175616-7bf879 (`.scratch/detent/review-authority-founding-correctness/probe.py`).
   It runs the worktree's binaries, built at 17:41 from the tree committed as 55dae7d2.
   `failed-cleanup`: a first start fails at founding-tls (its `tls` made 0777) with 60,000
   entries to remove. A second start held at founding-locked must not reach that point while the
   first is cleaning up, and must found whole afterwards. `planted-link` and `planted-file`: a
   planted `S/.founding` exits 78 naming it, its target untouched. The probe is queued behind the
   round's jobs in the quest's slot.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | On any failure after `S/.founding` exists, the catch does `lock.reset(); io.reset();` before `remove_staging`. A start waiting on that inode's lock (100 ms retry) can take the lock and pass the inode recheck while the failed start empties and unlinks the directory under it. The waiting start then exits 78 on a clean host, because it runs `mkdirat tls` in an unlinked directory. Worse, if the failed start is preempted mid-removal, it can delete files the waiting start has already published (it reopens `tls` by name) before that start's rename, which publishes a partial `S/founded` that the next start runs from. The design's step 8 orders removal before the lock's release, as step 4 already does. | `founding.cc:424-431`; probe 261222-175616-7bf879 (pending) | Remove `S/.founding` and sync S while the lock is held, then release it. | S/.founding is changed only under its lock | |
| F2 | no | gap | this branch | A planted `S/.founding` (a link or a file) has no test. By the code it refuses 78 naming `S/.founding`: `PosixIO` fails with ELOOP or ENOTDIR (`founding.cc:379-382`), and the catch's removal fails without following the link (`:105-109`). | probe 261222-175616-7bf879 (pending) | Add both rows to `check_refusals`. | refusals name their entry | |
| F3 | no | defect | this branch | Step 3's loop has no bound and no sleep on the ENOENT and inode-mismatch paths. If S's path stops resolving to the door's descriptor after provisioning (an ancestor link retargeted, which R2 leaves out), `PosixIO` opens elsewhere and the start spins at full CPU forever instead of refusing. Nothing is written elsewhere. | `founding.cc:375-398` | Sleep `kLockRetry` per retry and refuse naming `S/.founding` after a bound, or open the staging IO relative to the descriptor. | no path re-resolution | |
| F4 | no | gap | this branch | `docs/mechanisms/state-door.md:33-34,41` still says that a start with an absent or own S gets release 1's 64. It now founds in user mode, or exits 78 naming S under `--system`. The two mechanism docs disagree. state-door.md is outside the file set (D249): the lead's call. | `state-door.md:31-42` vs `authority-founding.md` | Update the last column, or name founding's doc there. | one place per rule | |
| F5 | no | gap | this branch | `--system` with S absent now exits 78 naming S (`provision_state_dir`, `config.cc:163-169`) where release 1 gave 64. D1 says this, but no test checks it. | `test_founding_container.sh` has no such row | Add a container row: the account's `--system` start with `/var/lib/detent` absent exits 78 naming it and creates nothing. | refusals name their entry | |
| F6 | no | nit | this branch | A `config_error` thrown inside the try is rethrown without removing `S/.founding`. An example is the lookup's `parse` finding S foreign under the lock. The next start empties it, but this refused start leaves an entry. | `founding.cc:422-423` | Clean up on that path too, under the lock. | | |
| F7 | no | nit | this branch | `settle` compares `main` with `absolute(path / founded / main)`, while the lookup returns `state.path() / ...` unchanged. Under a relative `HOME` or `XDG_STATE_HOME` the sync of S is skipped. | `founding.cc:338`, `config.cc:205-208` | Compare both sides after `absolute`. | | |
| F8 | no | nit | this branch | An `S/founded` whose `detent-authority.json` is a link or another non-regular file is refused naming the first sorted entry, `authority-secrets.json: an entry with no detent-authority.json beside it`, not the culprit. | `founding.cc:173-175`, `config.cc:206-208` | Name the main file's own reason when it is present but not regular. | refusals name their entry | |
| F9 | no | nit | this branch | Two tests check less than they could. The explicit-absent `--config` check accepts any nonzero exit. The expiry case never checks that a fresh founding does not warn. | `test_founding.py:277-279,526-545` | Assert the exit value, and check that the fresh case's log has no warning. | values, not counts | |
| F10 | no | gap | this branch | No fails-without covers the flock, the inode recheck, the leftover emptying or the sync of S. The design's model ablates all four, but A1 requires mutants only for the rename, the descriptor check and the refusal rows. | `tests/detent_authority/test_founding_mutant_*.patch` | Optional: mutants for the flock and for emptying a leftover. | | |
| F11 | no | gap | this branch | test_state_door's acl-deny row now checks only that parse passes. A full start in that S (founding or 78) is not tested anywhere. | `test_state_door.cc:338` | A test_founding row on macOS with the same deny entry. | | |

## Not run

- Every job of the round (named above), CI at d691c669 included, and my probe
  261222-175616-7bf879. Whether each fails-without job is killed for its own reason is unread. Its
  log is at `/Users/kronuz/.scratch/campaign/jobs/<id>/a1/log`; read it whole once it ends. The
  rpm.yml founding job (system founding as the account, the bob-planted S) has not run.
- Linux behavior. test_founding runs on Linux only through CI's ctest matrix and the container. I
  ran nothing on Linux.
- Power loss: the design's model covers it, and I did not rerun the model.
