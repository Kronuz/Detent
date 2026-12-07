# consensus-join-identity-sync: Join identity files are synced as durably as the journal on every platform

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-join-identity-sync`.

## Outcome

Platform audit (D177, .scratch/detent/platform-audit/consensus-journal.md item 4), verified at consensus:6f7d92d: admission_join.h:415 and :426 make the join identity file and its directory durable with raw ::fsync, outside the journal's sync kinds. On macOS fsync leaves the data in the drive's cache (only F_FULLFSYNC flushes it), so a power cut after a join can lose a node's identity file while the journal, in its full mode, kept its records: the node restarts as a stranger to its own log. After this quest both syncs go through the same sync the journal uses for that mode (completion's), on every platform.

## Acceptance criteria

- A1 A test through the sync seam (or faultlab's power model) shows the identity file and its directory synced with the journal's full-mode call on macOS (F_FULLFSYNC) and fdatasync/fsync on Linux, counted by value; it fails at main (`--fails-without`).
- A2 A sweep of consensus and journal for any other raw sync outside the sync kinds, listed in the journal with each one's verdict.
- A3 The suite, TSan and CI pass.

## Contracts

None.

## Decisions

Lead: correctness bug from the platform audit (D177); under D178 it is pinned when it lands. Starts after consensus-fetch-off-group-loops (CHANGELOG).

## May land early

None.

## Tasks

None: one contributor.

