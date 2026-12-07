# journal-delete-power-atomic: Host::delete_group never tears its shard under a plain-mode power cut

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-delete-power-atomic`.

## Outcome

Found by journal-found-power-atomic's power-cut sweep: in plain mode, Host::delete_group can tear its table shard, so the deleted group's old id reads `lost` (57 of 792 outcomes per plain variant, only before the found's first flush). After this quest a delete leaves the table with the group or without it, never `lost`, under a plain-mode power cut at every cut. The contributor recommends an ordering point (`order_files_and_directory`) in `Host::commit`.

## Acceptance criteria

- A1 A plain-mode power-cut test of delete_group at every cut, checked by value (the id present whole or absent), failing at main with the `lost` outcome (journal's `delete_tear` case, WILL_FAIL at journal:68b9859, flips to passing).
- A1b strata's group_refound_test `crash plain` equal-id power cases, one and two disks, pass with journal pinned at the fix (they fail at the found's fix: journal cuts 47-50, index cut 17 and index cuts 53-67, slot 2923).
- A2 The fix; a `--fails-without` job at its parent; full mode and kill still pass.
- A3 The crash table and docs/mechanisms/ name the delete's plain-mode row; any added flush or ordering cost measured per delete (strict, before and after).
- A4 The suite, the sanitizers and CI pass.

## Contracts

journal Host table atomicity under power cuts (consumed by consensus and Xapiand's strata).

## Decisions

Lead, 2026-12-02: its own quest, after journal-found-power-atomic (shared files).

## May land early

The reproduction test, marked expected to fail.

## Tasks

One contributor: implementation, strong tier, high effort; one durability review (correctness lens too).

Lead, 2026-12-06 (found's durability re-review N8): both candidate delete fixes seen so far (jobs 261202-...-a9da74 and 261202-094932-1b6497) break strata on two disks with "the index is older than the journal"; a fix must pass strata's two-disk cases too.
