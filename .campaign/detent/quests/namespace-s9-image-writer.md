# namespace-s9-image-writer: A library call writes a seeded store image from saved full-copy frames, byte-identical to the agent's own build (S9.1, T6)

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status namespace-s9-image-writer`.

## Outcome

A library call builds a seeded store directory from saved full-copy frames for one or more namespaces, with no network. The directory holds the generation and segment files at build ordinal 0, `selected` at sequence 1 and `change`, and no `owner.lock` or `.lease`. Its `.image`, `.read`, `.pack` and `.owner` files are byte-identical to the agent's own full-copy build of the same copy and across two runs (T6). Agent, reader, CLI and on-disk layout are unchanged. The step adds a writer of the release's existing layout, built on the same `PagedSnapshotPlanBuilder` path that the coordinator (`src/detent_delivery/coordinator.cc:486-500`) and `libdetent_testing` already use.

## Acceptance criteria

- A1 [artifact] `docs/mechanisms/seeded-image.md` states what an image holds: which names, ordinal 0, no `owner.lock` or `.lease`, owner and mode rules. It also states the T6 identity rule with its exclusions, and what S9.2's adoption relies on (the trigger is "no `owner.lock`", D211).
- A2 T6 on one host: the per-file SHA-256 of every generation and segment file is equal between the writer and an agent store's full-copy build from the same frames, and across two writer runs, at 10K in 1 and 10 namespaces. Evidence: a test in the suite, tagged `--for A2`. Plus one light job at 5M tagged `--for A2`, since T6 asks for each scale.
- A3 T6 across platforms: a committed digest file (`tests/detent_local/seeded_image.sha256`) that the macOS and Linux CI legs both reproduce: [ci].
- A4 The image holds no host or process state: no `owner.lock`, no `.lease`, no name outside the store layout, and every file owned by the writing process (the call takes no uid: writing for another owner is S9.3's CLI, with its own root-only test) with no group or other write. A write that fails at any step leaves no image a store would adopt: no `selected` without `owner.lock` (D211), shown by a fault hook at each step and a fails-without job. The reader core reads a generation only through its `.lease` (prepared_reader.cc:81-84), so: opened on the bare image with no agent running it answers DETENT_UNAVAILABLE, and opened on the image plus one empty `.lease` per entry (the file S9.2's adoption creates first) it answers every key of the frames by value. Evidence: the suite check.
- A5 Three `--fails-without` jobs at `refs/mutants/namespace-s9-image-writer/`: build ordinal 1, a random generation id, and a stray `.lease` written.
- A6 The suite check passes and CI is green.

## Contracts

None.

## Decisions

Lead, 2026-12-29: S9.1, the first of three S9 steps (S9.2 adoption, high; S9.3 the detent-image CLI waits on operator-input-doors). Agent, reader, CLI and on-disk layout are unchanged: the writer writes the release's existing layout. Owner decisions for later steps are flagged in the split plan, not decided here.

Owner decisions this step flags, not decided here:
1. `detent-image` is a new shipped program with a public CLI (S9.3). Its name and flags come from the reviewed design but have not been ruled on as a user-visible surface.
2. `seed_owner_mismatch` is a new user-visible health reason (S9.2). It is additive.
3. Whether an image is a compatibility surface across releases is a storage-format question. For example, can release K+1 adopt an image built by release K? D211 covers rollback but not image age.
4. S10's per-group producer sessions (W4) are a wire change. So is the rule that a namespace moves only after every producer runs S10's release.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>
