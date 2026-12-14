# journal-append-one-barrier: An append is durable on one barrier

Risk: high (durability; the append's bytes on disk). The lead writes this quest; contributors read
it and never edit it. Its machine state is in `state.json`: `campaign status journal-append-one-barrier`.

## Outcome

Xapiand's cluster found waits on one journal put per found (msg-913): 0.53 ms on APFS in plain mode
(`write_until` and `append_batch`, job 261207-143746-fbaa2b). An owned journal's append writes the
batch, syncs it, then writes and syncs the manifest naming it: two barriers. After this quest an
append is durable on one barrier, in plain and full mode, and recovery accepts a batch only when
it is whole (its header and checksum verify), so the manifest stops naming each batch.

## Acceptance criteria

- A1 [artifact] `docs/mechanisms/append.md`: the append's barriers before and after, the recovery
  rule that replaces the manifest write per batch, and the record-order table's rows it changes
  (journal-record-order's `docs/mechanisms/record-order.md`), written before the code.
- A2 A power-cut sweep of the append at every cut, plain and full, checked by value: recovery
  returns every acknowledged batch and no torn or unacknowledged one past the frontier; fails
  without the fix (--fails-without), and a mutant that accepts an unverified tail is killed.
- A3 The barrier count is one per append, checked by value on faultfs's sync counter; the one
  exception is D216's first append after a recovery that kept a batch, which also takes the
  last kept batch's rewrite barrier (two in all, once per session), checked by value too.
- A4 The put's cost before and after, plain and full, on this host (exclusive, at most 10 minutes
  per job), stated in A1's doc; Xapiand's job 261207-143746-fbaa2b is the reference.
- A5 The suite, TSan and CI pass.

## Contracts

Changes the journal's on-disk append path (greenfield, D43: no old-format reading). Consumed by
Xapiand cluster (msg-913), and through the pin chain by consensus and Detent.

## Decisions

- Lead: its own quest after journal-record-order, which adds ordering points to the same files and
  whose A4 sets the cost baseline. A shared journal's turn driver keeps its group commit; this quest
  changes the owned append, and the turn record only if A1 shows the same second barrier there.

## May land early

None: durability.

## Tasks

None; one contributor (implementation, strong tier, high effort).
