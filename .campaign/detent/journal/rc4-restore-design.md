# rc4-restore-design: journal

State: ready for review
Quest: .campaign/detent/quests/rc4-restore-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 5 (D283), one holistic design on the architect's shape
(`.campaign/detent/reviews/rc4-restore-design-architecture.md`). Rounds 1-4 are in git
(Detent:4c79c64d and before); F1-F16 closed in rounds 2-3 and D1-D7 keep their text but D6's seal.
Main merged at Detent:587a05ea (pushed).

## Next

1. Done: model 270101-170610-bc8c20 at `be5f4bb7` (exit 0, 110 s; log read whole: D9 20 rows, 20
   keys, 40 removals caught; 32 combinations; 89,170 runs at `none`, 0 failures; 41 ablations each
   fail, 0 UNEXPECTED, 0 D9 CHECK; RESULT pass); doc 270101-170609-4d1dde exit 0.
2. Lead: design review of revision 5 at max effort (A4); post-release-compat's rc4 row (Blocked on).
3. Owner: Q1-Q6 after the review (A5).

Local run of the model at the round's code (one `nice -n 19` run, 4 processes, 283 s of CPU, 103 s
of wall at a load of 35): D9 20 rows, 20 keys, 40 removals each caught; 32 client combinations; 64
primitives in the first; 89,170 runs at `none`, 0 failures; each of the 41 ablations fails with the
invariants the document names, at its D9 row's key; 0 UNEXPECTED, 0 D9 CHECK; RESULT pass.

## Round 5 table: every open finding and the rule that closes it

Rules. R1 total answer: a voter, and a ready rc4 relay, answers another cluster's cursor in full
(a full copy of a name it holds live, a full copy of the empty namespace for one it lacks or holds
dropped, the directory from 0); every agent since v1.0.0 publishes it in the entry's slot and every
handle follows a slot. R2 stamp: an rc4 relay keeps the cluster its mirror came from in a file
beside the table; another cluster discards, then stamps. R3 absence is authoritative: a relay
serves layouts only once ready, and activation's checkpoint sits at a history seal at or above the
session's close, so a ready relay's table holds every restored name. R4 F, R5 fence (triple, CA,
Q5 d): unchanged. R6 restored-group formats: F and the restore producer ride the enabling entry and
the image of a restored group only. R7 by holder: D9 lists holders by process and release, the
model generates its holders from it, and each ablation fails at its row's key.

| Finding | Rule | State covered | restore.md |
| --- | --- | --- | --- |
| r3 F17 directory cursor | R1 (directory from 0, `frames_export.cc:53`) | agent cursor | D8, D9 S1 |
| r3 F18 a name the new group lacks | R1 (empty copy) | agent store, handle | D8, D9 S3, S9 |
| r3 F19, F20 | unchanged (S2's three refusals; W7 none) | agent store, wire | D9 S2, W7 |
| r3 F21, hunt row 141 (main) | R1 at the server, no agent change | agent store | D8, T0 |
| r3 F22, hunt row 142 (main) | path 1: R5 (Q5 d); path 2: R2 and R3 | relay mirror, layouts | D8, Q5, T0 |
| r3 F23 `ca` digest | the option moves to the stamp: no wire change | relay mirror | Q1 (b) 3 |
| r3 F24 F in the enabling entry | R6 | voters | D4, Contracts |
| r4 F25 reader handle | R1: nothing is dropped, every reset is a publish in a slot | handle (W10), agent store | D8, D9 W10 |
| r4 F26 (1) layouts codec | deleted with the table cluster (R2 is a file outside the codec) | relay layouts | D8, Contracts, Q6 |
| r4 F26 (2) restore producer in the image | R6 | voters | D4, Contracts |
| r4 F26 (3) replicated command, rollback | R6 and O3 | voters | Contracts, Limits; compat row: Blocked on |
| r4 F27 release-1 clients | R1 needs no client code; relays by O2 | agents, readers, relays | D8, D9 W11, Limits, gate A1 |
| r4 F28 the gap's size | O1 (a): last values, 15.2 s at 100K, 754 s at 5M | handles | D8, Limits 3 |
| r4 F29 D9 parse | R7 | model | D9, Model |
| r4 F30 citations | D8 rewritten; every citation rechecked at Detent:587a05ea | doc | D8 |
| r4 F31 I8's "stores" | I8 reads "answers"; the old producer file and leased generations named | producer, agent | D9 S4, S8 |
| r4 F32 (main; landed as a drop, Detent:aaa5f066) | outside the quest; the procedure keeps each agent's list | agent store | Limits |
| arch deletions 1-4 | R1, R2 replace the load rule, the table cluster, the discard gap, T0's agent item | all | D8, Q4, Q6, Limits, T0 |
| arch contract points (position 0, placeholder incarnation) | T0's first tests | voters, relays | D8, T0 |
| arch I1 fence, I8 converge, I9 one answer | model invariants, plus I10 last values (O1) | all holders | Model |
| arch model holders | R7: handles and agents at v1.0.0 and rc4, relays across the reset, topologies | model | Model, D9 |
| arch T0 tests 1-4 | each with a fails-without | servers | Build steps |
| arch O1, O2, O3 (accepted, D283) | stated as the owner's choices | handles, relays, voters | D8, Limits, Contracts |
| arch compat row (O2, O3) | outside the file set | post-release-compat.md | Blocked on; Contracts names the text |
| arch procedure keeps lists and grants | a narrower list drops, a narrower grant refuses | agent | Limits |
| arch splits (F32, the reader's Dropped row) | hunt rows, not this quest | agent, reader | Limits |
| N1 (this round): a relay not ready serves `/history/layouts` (`mirror_service.cc:238-249`), so a fresh downstream adopts an empty table and turns ready | R3 | relay layouts | D8 |
| N2 (this round): a layouts answer lists the names live at the voter's history seal (`layout_export.cc:41-43`) and a checkpoint captures the newest durable seal (`node.cc:122-128`), so D6's checkpoint needs a seal at the close | R3 | voters, relay | D6, D8 |
| N3 (this round): a layout the relay holds and cannot serve (`namespace_relay.cc:156-159,389`) is not a lacked name | R1's wording | relay | D8 |
| N4 (this round): an agent keeps the empty entry of a lacked name | stated cost | agent store | Limits |

## Model (restore-model.py, revision 5), as built

Voter half unchanged but: the session's close is `close` (was `seal`; ablation `no-close`), a
voter's `history` is how much of its log the newest durable history seal covers, a `history seal`
primitive follows the close, verification attests equal only at that seal, and a relay's table
lists the names live at its upstream's history seal. Client half rewritten from the architect's
`probe_shapes.py`: names `ns`, `dropme` (restored; dropped by the late writes), `gone` (held, never
created), `again` (held, created late), `late` (never held); holders seeded from D9's rows;
32 combinations (agent release x relay release before the reset x listed direct, one relay, two
relays, `all` x reset first or late writes first); each relay discard, stamp and sync and each
agent publish (one name at a time) is a crash point. The first combination runs every lag and lost
pair and crashes everywhere; the others crash in the client phase, where they differ. D9 check: a
refusal names a mechanism, the row's ablation belongs to it, and the ablation breaks each named
invariant at the row's key (F29). I9 is scoped to the old group's values: a drop in the new group
is main's Dropped row.

## Blocked on

1. Lead: `docs/design/post-release-compat.md` is outside the file set. Its rc4 row
   (`post-release-compat.md:137-168`) must follow O2 and O3: relays have a second step (rc4 at
   their reset, a release-1 mirror removed), "Replicated command. None." becomes the enabling
   entry and image of a restored group, and X1's rollback excludes a restored group. Options: (a)
   widen this quest's file set, (b) a follow-up quest. Recommend (a).
2. Owner: Q1-Q6 (A5), after the review; recommendations are in `restore.md`.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/design/restore.md`: cites RESTORE_ARCHITECTURE.md and STAGE6 component 3 and says what changed (status header) |
| A2 | [artifact] `docs/design/restore.md`, "Gate rows for rc4-restoration": A1-A4 each with procedure and job; A3 per-kind table |
| A3 | 270101-170610-bc8c20 (model, pass), 270101-170609-4d1dde (doc) at `be5f4bb7` |
| A4 | round 4 CHANGES; round 5 review pending |
| A5 | [decision] pending owner rulings Q1-Q6; D283 accepts O1-O3 |

Probes the shape rests on (architect, at Detent:4c79c64d): 261230-014604-8f2066 (shapes model,
pass), 261230-021133-bf77b6 (P1-P5 on today's binaries, `differs=0`). Failed setups, deciding
nothing: 261230-000124-e1c58a (review r4, stopped on F32), 261230-020549-65fef8 (architect, the
probe's own status spelling).

## Result

Design only, no product code. Revision 5 of `docs/design/restore.md` and its model:

1. Clients reset by the new group's answer (D8): a voter, and a ready rc4 relay, answers another
   cluster's cursor in full, the empty namespace included. No agent, reader or producer code
   changes; every handle follows a publish in its entry's slot. It is also main's fix for F21.
2. A stamp beside the relay's mirror replaces the mirror-table cluster: no wire change.
3. New this round: a relay's table must speak for absence, so a relay serves layouts only once
   ready (N1) and D6 verifies and checkpoints at a history seal that covers the close (N2).
4. D9 lists holders by process and release (S1-S9, W1-W11); O1-O3 are stated as accepted; F and the
   restore producer ride a restored group's enabling entry and image only.

## Rulings I made

- D9 keeps its S and W ids (the reviews cite them) and adds S9 (a name the new group holds
  dropped), W10 (reader handle) and W11 (a client's release).
- The session's close is called the close; "seal" is the history seal (D136) alone.
- N1-N2 are mine, found sweeping what makes a relay's table speak for absence; they add R3, on
  servers the restore already upgrades.
- Candidate for the hunt list, not verified as a defect: an agent behind a relay never learns of a
  drop, since a relay answers nothing for a name its table lacks (`namespace_relay.cc:389`) and
  `docs/RELAY.md` names no drop.
- Iterated with local `nice -n 19` one-core runs of the model; the evidence is the queued jobs.
- Session: ran as a subagent, not a session titled `detent · contributor rc4-restore-design`.
- Length: 3,827 words by `wc`, 1,367 in tables and 2,460 of prose, against the 2,500 target
  (revision 4: 2,756). D8 carries the mechanism and O1's sizes, D9 has 20 rows; I cut the
  ablation lists D9 repeats and kept the gates' pressure table, which has no other home in my set.
- The model runs its tasks in a pool of four processes (the light limit), so the `model` check
  stays inside its 10 minutes on a loaded machine.
- Ablation `no-seal` is now `no-close`; `cluster-blind`, `dropped-only`, `cursor-kept` and
  `mirror-unlabelled` went with the load rule and the table cluster they ablated.
- `ruff format` and `ruff check` are clean on the model.
