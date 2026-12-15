# reader-shared-chain-flake: test_reader_core shared_chain: a collected delta's segment stays offered

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status reader-shared-chain-flake`.

## Outcome

`test_reader_core`'s shared_chain passes on linux-x86_64-gcc as reliably as elsewhere, and the cause
of "publish N holds 492028 mapped bytes, more than the tenth delta's 487692: a collected delta's
segment is still offered" is named: a test oracle reading a mapping total before collection is
due (a test race), or a reader that keeps offering a collected delta's segment (a product bug).
Seen twice, both on linux-x86_64-gcc CI with the same byte counts: rc5-platforms run 49514603132
(publish 21, Detent:ea59731f) and main run 49573331060 (publish 15, Detent:a6f8211a). Not
reader-segment-release-race's class (its review C4). Hunt row: .campaign/detent/hunt.md.

## Acceptance criteria

- A1 [manual] The cause, with evidence in the journal: a reproduction (repeats under load, or a
  hook that forces the ordering) failing at main, and the mechanism with file:line.
- A2 The fix's test fails at main and passes at the fix (a job each), and shared_chain passes 50 of
  50 at the fix under the Linux gcc build (a job, or the CI leg rerun at the head).
- A3 The suite, and CI green at the head.

## Contracts

None: the reader's offered segments keep their documented bound (reader.md).

## Decisions

- Lead (2026-12-15): main's CI is red on this flake; release quests land after it is fixed or
  named. A check is never loosened (D152).

## May land early

None.

## Tasks

None yet.
