# history-batch-descriptors: History batches open at most a bounded number of files at once, inside the descriptor reserve

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status history-batch-descriptors`.

## Outcome

server-composition-adoption's review F5 (D174). The descriptor reserve (32 + 4 x reactors + 4 x peers, src/detent_cli/descriptors.hh) assumes 10 history files over the fixed count, but two paths hold one open file per file in a batch with no bound: the authority writes a seal's roll-ups as one group and keeps every file open until one SyncFiles (history.cc:97-142), and the relay stages every file a new layout wants until one sync (mirror.cc:225-266). A 64-namespace seal opened 64 at once (peak 90; the relay up to 85) with no connection held. After this quest each path keeps at most a fixed number of files open at once (syncing and closing in groups of that size, or a bound the reserve counts), and a daemon at its connection limit still seals and stages any batch.

## Acceptance criteria

- A1 A test seals a 64-namespace batch (authority) and stages a 64-file layout (relay) under RLIMIT_NOFILE set to the default's limit with every allowed connection held: both complete, and the peak open descriptors (counted, not inferred) stay under the limit. It fails at main (`--fails-without`).
- A2 [artifact] `docs/mechanisms/server-composition.md`'s Descriptor budget names the bound and where each path enforces it.
- A3 The suite and CI pass.

## Contracts

None.

## Decisions

D174 (owner): split from server-composition-adoption.

## May land early

None.

## Tasks

None: one contributor.

