# strata-flush-cost: strata's no-loss flushes cost a barrier on one device and nothing extra in full mode

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status strata-flush-cost`.

Release (D193): no lost data, at a cost worth shipping. D199 (owner): D196/D197 keep strata's head
behind the journal device's flushed position, but cost 6 -> 49 ms per checkpoint, 5 -> 32 ms per
checkpointing close and 0.9 -> 22 ms per head-moving release on one APFS volume
(261208-113018-144d52, `docs/mechanisms/group-close.md` "What the flushes cost"), all of it
F_FULLFSYNC.

## Outcome

1. When the journal and the index live on one device, strata orders its commit sites with a
   barrier (`order_files_and_directory`, F_BARRIERFSYNC on macOS plain) in place of
   `flush_device`: one device needs order, not a drain.
2. Full mode issues no `flush_device` at these sites: its syncs already flushed.
3. A superseded pin's release no longer moves strata's head by itself; the head moves at the next
   checkpoint or close, which already pays for it.
4. Two devices in plain mode keep one journal-device flush per head move (D197 unchanged there).

How strata learns "one device" is the contributor's call (e.g. `st_dev` of both roots, or the
host naming it), stated in the doc; when unsure, it treats them as two.

## Acceptance criteria

- A1 The no-loss evidence still holds at the head, by value: close-cut 41, checkpoint-cut 16, release-cut 256 and running-cut, each 0 FAIL, on one device and on two devices (the crash model's two-disk setup).
- A2 A mutant per new rule is killed by a fails-without job: the barrier dropped on one device; the flush dropped on two devices; a release that moves the head before a checkpoint.
- A3 A test checks by value which call each commit site issues for {one device, two devices} x {plain, full}, and fails at a mutant that swaps one cell.
- A4 [artifact] The cost, `refound_cost` before (strata-close-flush-both-devices' landed commit) and after, exclusive, per checkpoint, checkpointing close and release, on one device (and on two if this host has a second disk; else say so), with the honest magnitude, in `docs/mechanisms/group-close.md`.
- A5 [artifact] `docs/mechanisms/group-close.md` states the rule table (site x device count x mode) and D199; CHANGELOG.md names it.
- A6 The suite passes; strata crash seeds 1-41 in plain mode pass.

## Contracts

Consumes journal's flush and order calls through `IO`. Changes no format and no public API.

## Decisions

- D199, by the owner.

## May land early

None.

## Tasks

- T1 The rule table first (site x device count x mode), then the code, tests, mutants and cost (implementation, strong, high).
