> Status: DRAFT (2026-12-29) How a seeded store image is written and what it holds. Workstream: namespace-s9 (S9.1). Design: [namespace-delivery.md](../design/namespace-delivery.md) D8, D9, T6; [post-release-compat.md](../design/post-release-compat.md) S9 (D211).

# Seeded store image

A seeded image is an agent store directory built offline from saved full-copy frames, shipped with an application (an image layer) so its agent starts from it instead of a full copy over the network. `detent::local::write_seeded_image` (`include/detent_local/seeded_image.hh`, `src/detent_local/seeded_image.cc`, library `detent::seeded_image`) writes one. No agent adopts an image yet (S9.2), and no shipped program calls the writer yet (S9.3, `detent-image`).

## The build

```text
W6 session body (saved frames)  -> SessionFramesDecoder -> one FrameInput per full-copy frame
  each frame's snapshot         -> PagedSnapshotPlanBuilder (no base)       coordinator.cc's records full copy
  every plan, one cycle         -> DiskStore (FreshEmpty) begin, publish, recover, confirm
  then                          -> every .lease unlinked, the names checked, owner.lock last
```

This is the agent's own full-copy build of the same frames on an empty store, so the generation and segment files are the agent's bytes by construction. The input is a W6 body (`session_frames.hh`), the bytes a session response carries. Every frame of a requested namespace must be a full copy, `after` 0. A frame of any other kind is refused, and so is a requested namespace that has no frame. As in the coordinator (D1), a frame that names its sender's root digest publishes only a build that reaches it. The body's directory update, when it has one, becomes the table's directory cursor.

## What an image holds

| Name | What |
|---|---|
| `selected` | the table: sequence 1, one entry per seeded namespace in name order, each at build ordinal 0 |
| `change` | the store word and one word per slot, as the agent's startup and one publication leave them |
| `generation-<id>.image`, `.live` | each namespace's root and reader metadata, and its live record |
| `segment-<id>.pack`, `.owner` | each segment's pages and its owner record |

Nothing else: no `owner.lock`, no `.lease`, no `.tmp-` name, no other file. The writer checks this before it returns. Each generation id is `derive_generation(profile, cursor, zero base, 0)`, the name an agent's first full copy of that cursor derives (D8.1).

**Owner and mode.** Every file and the directory belong to the process that wrote them; ownership for another account is S9.3's (the CLI). Files take `mode`, the agent's `artifact_mode`, one of the modes [file permissions](../../site/src/content/docs/reference/configuration.md#file-permissions) lists for managed generation artifacts. The directory gives its owner every bit, plus the read and search bits that mode grants. Nothing is group- or other-writable, and each file has one link, which is what the agent's file check requires (`generation_file_refusal`, completion's `validate_file`).

## T6: identity

Every generation and segment file (`.image`, `.live`, `.pack`, `.owner`; `.image` holds the root and the reader metadata, D8's `.read`) is byte-identical between the writer and an agent store's full-copy build of the same frames, and across two writer runs. The ids derive from the profile, cursor, base and ordinal (`derived_ids.hh`), and no file holds host state. The rule excludes:

1. `.lease` and `owner.lock`: host and process state, absent from an image.
2. Against the agent's build only, `selected` and `change`: the table's sequence and the `change` words count publication cycles, which differ between one cycle of every namespace (the writer, one session response) and an agent that published namespace by namespace. Across two writer runs they are compared, and the digest file holds them.

Byte identity holds at ordinal 0 only. A repair at an unchanged head builds at r + 1 under new names (D8.2).

## A failed write

`owner.lock` is the adoption trigger, so its removal is the commit point: the lease removals and the layout check come first, and it is the last step. A write that throws at any step leaves `owner.lock` beside `selected`, which no adoption takes for an image. The test installs `SeededImageTesting`'s hook, which throws before each step, and checks the directory after each.

## What S9.2's adoption relies on

1. **The trigger.** An image has a valid `selected` and `change` and no `owner.lock`. At layout 4 a store exists exactly when `owner.lock` does, so "no `owner.lock`" is the adoption trigger (D211). Release 1 refuses such a directory in both open modes and changes nothing (`disk_store.cc`: "managed store is missing", or "fresh storage directory contains existing entries").
2. **No leases.** A reader holds a generation's `.lease` shared while it reads it, and the agent's census requires one per entry (`agent_store.cc` `verify`). An image ships none, so a reader on a bare image answers `DETENT_UNAVAILABLE` until adoption creates one empty `.lease` per entry before its barrier. That is the first file adoption writes.
3. **Ordinal 0.** The image's names are ordinal 0, so the fallback on foreign files bootstraps at ordinal 1 and no derived name it writes equals a seeded file (D9, N10).
4. **Owners.** A seeded file is owned by the account that ran the writer. Adoption checks owners with `fstatat` before it opens a seeded file; giving an image to another account is S9.3's.
5. **Catch-up.** Each entry's cursor is its frame's target, and the table's directory cursor is the body's. Adoption asks for (R, h] from each.

## Tests

`tests/detent_local/test_seeded_image.cc` (`test_local_seeded_image`) writes 10,000 keys in 1 and in 10 namespaces from a W6 body encoded from full-copy histories. For each case it:

1. Compares the per-file SHA-256 of every generation and segment file across two writer runs and an agent's build. The agent's build is a FreshEmpty `DiskStore` under the agent's default limits, one namespace per cycle, keeping its `owner.lock` and leases.
2. Checks the image's names, owners, modes, links and table: sequence 1, ordinal 0, the derived ids, the directory cursor.
3. Opens the reader core on the bare image, which answers `DETENT_UNAVAILABLE`. With an empty `.lease` per entry, it answers every key by value (default, group override, rollout) and each namespace's revision.

It also checks the refusals: a requested namespace without a frame, a writable mode, a non-empty directory. The ctest run compares its digests with `tests/detent_local/seeded_image.sha256`, which each platform must reproduce. `--keys N` runs the same cases at N keys; `--write-digests FILE` writes the digest file.
