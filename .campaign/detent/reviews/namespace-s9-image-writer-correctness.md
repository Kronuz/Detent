# namespace-s9-image-writer review: correctness

Commit: 61e6fcf0
Verdict: CHANGES
Date: 2026-12-29

## Evidence I relied on

- 261229-205010-51b449 (suite, 271 of 271 at 61e6fcf0's code): `test_local_seeded_image` at 10K in 1 and 10 namespaces against the committed digests, A4's contents and reads, the refusals.
- 261229-214731-8688ad (5M, 1 x 5,000,000 and 10 x 500,000 at 61402f61, same code): 248 and 280 files equal across two writer runs and the test's agent build.
- CI 52666103069 at 61402f61: five legs (Linux x86_64 gcc and clang, arm64 gcc, macOS x86_64 and arm64) reproduce `tests/detent_local/seeded_image.sha256`.
- A5: 261229-205031-32e8df, 261229-205033-ae130d, 261229-205035-a8da3b, each read against its mutant diff (below).

## What I checked myself

Scripts under `.scratch/detent/review-namespace-s9-image-writer/` (`build.sh` builds the test binary in the job checkout; each probe drives its `--write-image` mode):

- P1 `determinism.sh`, job 261229-220545-fa632e, passed: every file of the image, `selected` and `change` included, and every mode are equal across writer runs that differ in directory path, cwd and umask (022, 077, 000), at 1 x 10000 (6 files), 10 x 1000 (42) and 64 x 100 (258). Files are 0644 and the directory 0755 under every umask. 64 namespaces (the fixture's cursor allows at most 64) write fine.
- P2 `stray-during-write.sh`, job 261229-220546-3a22ed, failed (it exits 1 when a failed write leaves an image): a 2M-key write with `zz-stray` created once `owner.lock` appeared. The store never noticed the name through build, publication and recovery; the writer then failed with "seeded image: a name outside the store layout: zz-stray" and left `selected`, `change`, every generation and segment file, no `.lease` and no `owner.lock`. Rerun it on a fix: it passes when no partial image is left.

Risk answers by reading:

1. Determinism. Generation ids are `derive_generation(Profile{}, cursor, zero, 0)` (`derived_ids.cc`); segment ids derive from the generation. The one host value in the build, `directory_identity` = (st_dev, st_ino) (`disk_store.cc:486`), binds plans to the store and reaches no generation or segment file: two writer runs, the agent build in another directory and five CI hosts agree. `readdir` order reaches nothing written (`seeded_image.cc:210` only checks and chowns; the test's digests are a sorted map). The digest file covers only `.image`, `.live`, `.pack`, `.owner` (44 = 4 x 1 + 4 x 10): `selected` and `change` are in no comparison at all, writer-vs-writer included (N3). `change` is host-endian by format (`change_file.hh:11`); every target is little-endian.
2. Equality with the agent. The comparison is over every generation and segment file (the `digests` map, two-sided `describe`), not a subset. The "agent" side is the test's `agent_build` (`test_seeded_image.cc:226-283`), which calls the same `PagedSnapshotPlanBuilder(snapshot, nullopt, directory_identity, ...)` and `DiskStore` as the writer; it is not the coordinator. It does vary what the writer changes (one cycle vs one per namespace, store and view limits, retirement domain), so equality proves those choices leave bytes alone, and nothing more: a bug in the shared builder or `derive_*` would pass it. The ordinal-1 mutant shows exactly that (it changes both sides) and is caught only by `check_contents`' absolute checks (`test_seeded_image.cc:313-314`: ordinal 0, derived id), which is the right guard. The coordinator's records path (`coordinator.cc:486-500`) passes the same arguments for an empty store (no `at`, so no `actual`; `repair` false for an unfollowed name).
3. No host state. Success path: correct and tested for uid == euid. The uid != euid path is never run (F1, blocking). Error paths: a failure after line 204 leaves a directory that reads as an image (F2, P2).
4. The cursor. 64 is a fixture constant. The rule is the protocol's, entries <= `to.position - from`, enforced by the encoder (`session_frames.cc:379-381`) and the decoder (`session_frames.cc:669`); the writer only reads `to` (`seeded_image.cc:180-181`) and has no bound tied to it. A body past the rule never reaches the writer. The writer's own namespace bound is `store_options.limits` 1,000,000 (`seeded_image.cc:148`), above the agent's (N4).
5. Mutants. Each fails for its named reason: ordinal-1 (`build_ordinal` returns 1 with no selection) at "build ordinal 0 for ns01" in the refusals' one-namespace case; random-generation-id (a per-process salt in `derive_generation`) passes the in-process derived-id check and fails at "two writer runs: ...image only on one side", which is what the child-process second run exists for; stray-lease (line 206 removed) fails at the writer's own guard "a name outside the store layout: ...lease" (`seeded_image.cc:212-213`), so `check_contents`' lease check (`test_seeded_image.cc:297`) is not the check that fires, but the suite fails on the named fault.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | A4's "every file owned by the requested uid" is tested only where the writer skips the chown: `uid == euid` in every case (`test_seeded_image.cc:392-395`); the other-uid branch is tested only as a refusal without root (`:436-440`). `seeded_image.cc:214-218` (lchown of each file and the directory) runs in no job. The group is also unset: files keep the writer's gid (root's when run as root), so a 0640 image grants group read to the writer's group, not the uid's (`seeded_image.cc:214`, `gid_t(-1)`). | file:line; no job runs as root | Either (a) a test that runs when `geteuid() == 0` (a CI Linux step under `sudo`) writing for uid 65534 and checking `st_uid` and the chosen gid rule on every file and the directory, with a mutant dropping the file chown; or (b) drop `uid` from S9.1 (no shipped caller yet) and let S9.3's CLI own ownership, A4's clause then reading "the caller's uid". | image ownership | |
| F2 | yes | defect | this branch | A write that fails after `owner.lock` is unlinked (`seeded_image.cc:204`) leaves `selected`, `change` and every generation and segment file with no `owner.lock`: the documented adoption trigger (`docs/mechanisms/seeded-image.md`, "The trigger"; D211). Throws past that line: a lease `remove` (`:206`), the layout guard (`:212-213`, shown by P2), an lchown (`:214-218`, as root). The header's "contents are then unspecified" does not stop a caller or S9.2 from taking it for an image (with the lchown case it has no stray name, only wrong owners). | P2 261229-220546-3a22ed (failed: partial image) | Make `owner.lock`'s unlink the commit point: lease removals, the layout check and the chowns first, `owner.lock` last (or, on any throw, empty the directory the writer created or was given empty). Test: a fault seam (as `ChangeTesting::install`) that throws after the publication, asserting `owner.lock` survives (or the directory is empty), with a fails-without at 61e6fcf0's order; P2 passing confirms. | image commit point | |
| N3 | no | gap | this branch | `selected` and `change` are in no byte comparison of the suite, not even writer vs writer, and not in the digest file; their exclusion is argued only against the agent build (cycle counts). P1 shows both are deterministic on this host (paths, cwd, umask), so nothing is wrong today; the suite just would not see a regression, nor a platform difference. | `test_seeded_image.cc:179-188`; P1 261229-220545-fa632e | Add both to the two-writer-run comparison and to `seeded_image.sha256`. | T6 coverage | |
| N4 | no | nit | this branch | The writer builds under `ViewLimits::prepared()` and 1,000,000 namespaces (`seeded_image.cc:148-149`). The managed agent's default is the same `prepared()` (`reader_capacity.cc:21`), but an agent narrowed by `--reader-*` caps refuses what the writer accepts; the image carries no record of the bounds it was built under. | `src/detent_agent/reader_capacity.cc:20-40` | S9.2 (adoption checks the agent's caps) or S9.3 (the CLI takes them). | | |
| N5 | no | nit | this branch | `lchown(directory)` (`seeded_image.cc:217`) does not follow a symlinked directory path, while `create_directory`, `is_empty` and `chmod` do: the target keeps the caller's uid. | file:line | `chown`, or refuse a symlink. | image ownership | |

## Not run

- The uid != euid path as root (F1): no job here runs as root.
- Images built on a big-endian host (`change` is host-endian).
- The coordinator's received-image full-copy path (`coordinator.cc:470-475`) against the writer.
- Session: this reviewer ran as a subagent of the lead, not a session of its own, so it carries no `detent · reviewer namespace-s9-image-writer correctness` title.
