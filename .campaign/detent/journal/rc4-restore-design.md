# rc4-restore-design: journal

State: working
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

1. Revise `docs/design/restore.md` to the table below (revision 5): D8 by answer, D9 by holder
   (S1-S9, W1-W11), D6's history seal, Contracts and Q6 without the table cluster, O1-O3 as the
   owner's accepted choices, T0 on the servers, Limits, Q1-Q6 each with a recommendation.
2. Revise `docs/design/restore-model.py` to the model plan below; run it locally on one core.
3. Commit, State "ready for review", `campaign verify rc4-restore-design` (doc, model), State
   "waiting on jobs".
4. Lead: design review at max effort; post-release-compat's rc4 row (Blocked on).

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

## Model plan (restore-model.py, revision 5)

Voter half unchanged but: the session's close is `close` (was `seal`, ablation `no-close`); a
voter's `history` is how much of its log the newest durable history seal covers; a `history seal`
primitive follows the close; verification attests equal only at that seal; a relay's table lists
the names live at its upstream's history seal.

Client half, rewritten from the architect's `probe_shapes.py`
(`.scratch/detent/architecture-rc4-restore-design/`): names `ns` (restored), `dropme` (restored,
dropped after activation), `gone` (held, never created), `again` (held, created after the
restore), `late` (never held); holders seeded from D9's rows (agent store and directory, files,
relay table and stamp, producer file, handles at each release W11 lists); combinations: agent
release x relay release before the reset x topology (listed direct, listed through a relay,
listed through two relays, `all` direct) x order (reset first, late writes first); each relay
primitive (discard, stamp, sync) and each agent publish (one name at a time) is a crash point of
the one run; other combinations than the first crash in the client phase only.

Invariants: I1 fence; I6 live; I8 converge (a name's first answer resets every holder of it, and
at quiescence no holder answers the old group's state); I9 one answer; I10 last values (O1: no
handle answers the default for a name the restore wrote and the group still holds).

Ablations, clients: `cursor-refused`, `answer-today`, `answer-dropped`, `directory-continues`,
`drop-at-load` (round 4's D8), `replace-at-load` (O1 b), `store-removed`, `no-stamp`,
`stamp-first`, `mirror-kept`, `relay-release1` (O2), `layouts-ungated` (N1), `seal-uncovered`
(N2), `producer-one-file`, `keep-cluster`; the voters' and F's ablations stay. D9 check: a row's
refusal names a mechanism, its ablation belongs to that mechanism, and the ablation fails each
named invariant at the row's key.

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
| A3 | pending: revision 5's model job |
| A4 | round 4 CHANGES; round 5 review pending |
| A5 | [decision] pending owner rulings Q1-Q6; D283 accepts O1-O3 |

Probes the shape rests on (architect, at Detent:4c79c64d): 261230-014604-8f2066 (shapes model,
pass), 261230-021133-bf77b6 (P1-P5 on today's binaries, `differs=0`). Failed setups, deciding
nothing: 261230-000124-e1c58a (review r4, stopped on F32), 261230-020549-65fef8 (architect, the
probe's own status spelling).

## Result

Design only, no product code. Pending revision 5.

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
