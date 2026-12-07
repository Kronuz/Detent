# consensus-close-mode: journal

State: waiting on jobs 261206-232701-4754f1 261206-232706-94d7f5 261206-232711-90974c 261206-232715-b591ca 261206-232720-2fd46a 261206-232725-cd1bc6 261206-232730-99111b 261206-232734-3ca6e7 261206-224751-4a412d 261206-224755-7e5258
Quest: .campaign/detent/quests/consensus-close-mode.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 at consensus:ba2ab65: fixes R1, R2 of the durability review (CHANGES at 138ee13). Jobs
queued. Local: every case below passes; in-place mutant trials all killed (founding-from-options
4 failures, founding-ignores-log 4, closed-configuration-unchecked 16 + lazy_noop closed_hard 5,
ballot-close-ignores-founding 3 and 6, closed-founding-ignored 3).

## Next

1. When the jobs pass: paste `campaign brief`'s Evidence table, write the Result, then
   `campaign accept consensus-close-mode durability --confirm R1=261206-232734-3ca6e7 R2=261206-232734-3ca6e7`
   (the suite job) or leave it to the lead.

## Findings (durability review, round 2)

- R1 (blocking, fixed): the close decided on `options_founding()` (founding_ null after
  Driver::recover). Now `options_founded_` is set from the bytes appended at sequence 1 and the
  bytes recovery replays there (true after a closed-record recovery). Class: every transition
  that sets the log's founding record: create (append), bootstrap after a crash before the
  founding append (append), recover replaying record 1, recover from a closed record, reopen and
  close again. Tests: `lazy_created_founding_recovered` (founded with limits: released in the
  creating process and in two recovering processes, one passing the founding again; process 4
  holds it; mutant founding-from-options), `lazy_created_killed` (no override, killed before the
  close: the recovering process closes into the table; mutant founding-ignores-log),
  `lazy_created_close`/`_reopen`/`_reopens` (closed-record recovery, reopen, close again).
- R2 (blocking, fixed): closed bytes are RFTHARD2 (40 bytes): term, vote, commit, CRC32C of
  `encode_initialization(configuration)`, CRC32C; `decode_closed_hard(bytes, configuration)`
  refuses another with "stored fixed configuration does not match". Class: every state where a
  record stands for the founding record, times every field of the fixed configuration:
  `lazy_created_configuration` checks another configuration identity, cluster, voter set {1,2}
  and local voter, each refused (by message value) closed in the table, reopened and killed
  (restaged record), and closed again, the group recovering with its own options after each
  (elects T+1, T+2, T+3); a checkpointed closed group refused by its checkpoint; a founded group
  (record in the log) refused by Recovery (`lazy_created_founding_recovered`). Unit:
  `lazy_noop_test closed_hard` (round trip, each byte damaged, five other configurations).
  Mutant closed-configuration-unchecked.
- N1 (not blocking, documented): a close joining after `close_store` keeps the Store's mode; the
  host has no per-group commit (only `commit_closes`). lazy-noop.md Close modes and the
  `Driver::close` comment say so.
- N2 (not blocking, out of scope, pre-existing at main): a founding never durable is rebuilt
  from the options. Not fixed: the Worker has no founding after recover; a separate quest.
- N3: closed by `lazy_created_founding_recovered`.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261206-232701-4754f1 (close_modes); mutants --fails-without 261206-224751-4a412d (close-drops-mode), 261206-224755-7e5258 (close-last-mode) |
| A2 | 261206-232701-4754f1 (lazy_created_close, lazy_created_reopen, lazy_created_killed, lazy_created_configuration) |
| A3 | 261206-232701-4754f1; mutants --fails-without 261206-232730-99111b (closed-founding-ignored), 261206-232720-2fd46a (ballot-close-ignores-founding, lazy_created_founding_recovered), 261206-232725-cd1bc6 (ballot-close-ignores-log), 261206-232706-94d7f5 (founding-from-options, R1), 261206-232711-90974c (founding-ignores-log, R1), 261206-232715-b591ca (closed-configuration-unchecked, R2) |
| A4 | 261206-232701-4754f1 (lazy_created_reopens) |
| A5 | [artifact] consensus docs/mechanisms/lazy-noop.md, "The close over the ballot" (RFTHARD2), "A created group closes over its founding record", "Close modes", crash table rows |
| A6 | suite 261206-232734-3ca6e7; CI on push |

Cancelled as superseded by round 2: 261206-224723-8911a3, 261206-224730-455cec, 261206-224741-b58b40
(pattern gone); by the tool: 261206-224737-e6f1cc, 261206-224746-08b3da.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. Recovery's bare closed record is handled in worker.h alone (storage.h is outside the file
   set): the Worker holds the batches the journal replays after the record (the journal calls no
   restore for a bare record, so its hard state is known only when recover returns), then
   replays the options' founding record at 1, `Recovery::supersede(S, closed)`, and the held
   batches. Merging the record after the batches was rejected: a same-term batch's entries
   would fail the Cursor's term check against hard state 0. Cost: a copy of the group's live
   records, only for this case.
2. The predicate is `Worker::options_founding()` (voter configuration, no founding override by
   encoding), shared with `initial_state()`; a joiner keeps the release. A bare closed record the
   options cannot rebuild (joiner), at S = 0, or after a replayed founding record is Corruption.
3. Joined closes: `Close::now` wins while the Store is open; the Driver sets the Worker's mode at
   each close's link, before the retirement turn. `leave` closes now.
4. A2's "parks": the group is in the table, the log holds none of its records, and
   `Host::park(0)` finds nothing of it (status stays closed).
5. `ballot-close-ignores-log` repatterned (the line moved); its killer is now
   `lazy_created_founding`, since a created group with the options' founding now closes.
6. docs/DRIVER.md is outside the file set: the mode is documented in lazy-noop.md (Close modes),
   the header comment and CHANGELOG.
7. R2's digest is 4 bytes (CRC32C), not the reviewer's example 8: CRC32C is the codebase's one
   integrity primitive; it detects every change within 32 bits and misses others at 2^-32, which
   suits a misconfigured process (no adversary forges a table record). One closed format for
   checkpointed and created groups: the digest covers the fixed configuration
   (`encode_initialization`), which for a closed created group is the dropped founding record.
8. File set: R2's format lives in include/consensus/storage.h (`encode_closed_hard`,
   `decode_closed_hard`), outside the quest's file set; the lead's brief asked for RFTHARD2, so I
   changed it there. Lead: add include/consensus/storage.h to the file set if the gate needs it.
9. The closed-record recovery replays `encode_initialization(configuration_)`, not
   `initial_record()`: a closed record exists only over that record, whatever founding the
   Worker was handed. `options_founding()` is gone; `initial_state()` keeps main's test.
