# hunt-faultfs-dirty-rules: faultfs's dirty rules after a failed sync judge every staged entry

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-faultfs-dirty-rules`.

## Outcome

hunt-faultfs-plain-keep correctness review F2 (Detent:fb895d6e): on faultfs's macOS plain model, the sequence `x`, sync_data, `o`, sync_data, then a failed sync and a crash: without the fault, epoch 0's `x` can survive; after a keep or drop fault it never does. Both dirty rules test only the newest staged entry (include/faultlab/faultfs/file.h:233 `node_->staged.back().second != node_->durable`, types.h:212 `drop_unstaged`). The model gives a failed sync the same set of crash outcomes as the platform it models: an older staged epoch that could survive a crash before the fault can still survive after it.

## Acceptance criteria

- A1 A faultfs_test case runs the sequence above for keep and drop faults and checks by value the set of crash images it allows, including epoch 0's `x`; it passes at the head.
- A2 It fails without the fix (a `--fails-without` job at a mutant commit under refs/mutants/hunt-faultfs-dirty-rules/).
- A3 [manual] The journal sweeps every rule that reads only `staged.back()` (file:line each) and each is fixed or ruled sound with a reason; the lead checks the sweep against the code.
- A4 The suite check passes at the landed code.

## Contracts

faultlab:faultfs crash model (the outcomes a failed sync allows).

## Decisions

Lead: hunt.md row 128, 2026-12-27.

## May land early

None.

## Tasks

None.
