# journal-record-order: No power cut in any mode leaves a journal record naming a file that is missing or torn

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-record-order`.

## Outcome

The third round in one mechanism (V5): journal-delete-power-atomic (the delete), its review's N1
(the open after a kill, formerly journal-open-kill-power) and now strata's plain power sweep (msg-890)
all find a durable record committed before, or without an ordering point after, the files it names.
This quest fixes the class, table first. Every journal operation that commits a record naming a file
or a table shard (open and its finishing open, `mark_lost`, close and `close_into_table`, checkpoint
and its artifacts, delete, rotation, compaction, any other) orders the named files' durability ahead
of the record, in plain and full mode, through `Host::Order` (D2 of journal-delete-power-atomic).

## Acceptance criteria

- A1 [artifact] `docs/mechanisms/record-order.md`, written before any code fix: a table of every
  record journal commits, one row each, naming the files it depends on, the ordering point that
  precedes it today (`Order::none` or `ordered`, the line), and whether a cut between them can leave
  it naming a missing or torn file. Every row the table marks unsafe has a fix and a test below.
- A2 One power-cut sweep per unsafe row, plain and full, checked by value (the group reopens with
  every acknowledged record and no record names a missing or torn file): each fails without its
  fix (--fails-without). Includes strata's two cases (msg-890): a plain close then a cut loses the
  group (10 of 64 at journal:a2f10bf; 0 of 128 ordered), and a checkpoint artifact missing or torn
  under the record that names it; and the open after a kill (the delete review's N1, probes
  261207-091123-949acf and 261207-091126-cca8f6).
- A3 The strata sweep that found it passes its plain rows at this quest's head: strata's
  refound-build plain power sweep (strata:9748b770, seeds 1-41) as a job with `--ref journal=...`,
  0 failures and 0 "holds no group" refusals.
- A4 The suite, TSan and CI pass; the cost of each added ordering point is measured (plain mode,
  close and checkpoint, before and after, strict) and stated in the mechanism doc.

## Contracts

No format change. Behavior: plain mode keeps every record whose files it names, at the cost of the
ordering points A4 measures. Consumed by strata (strata-refound-build's A1 plain rows) and, through
the pin chain, by consensus and Detent.

## Decisions

- Lead, under V5: one class quest rather than a fix per finding; journal-open-kill-power folds in.
- The durability review covers the whole mechanism (A1's table and every fix), at max effort.

## May land early

None: durability.

## Tasks

None; one contributor (implementation, strong tier, high effort). A1's table first, then fixes.
