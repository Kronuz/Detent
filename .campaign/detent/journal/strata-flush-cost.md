# strata-flush-cost: journal

State: waiting on jobs 261209-020910-79d186 261209-012900-01d5d1 261209-012901-99aff3 261209-012902-0ba4f4 261209-012903-c79bb4 261209-012908-976e52 261209-012910-98dc52 261209-012911-48d2a1 261209-012912-90fd3b 261209-012913-cc9e67 261209-012915-2e60e1 261209-012916-f419e5 261209-012925-a48a39
Quest: .campaign/detent/quests/strata-flush-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code done at strata:1ec987cd (settle by layout, release gate, rule-table, mutants, bench, D198 pins); probe 261209-010523-dcbe6a green (rule-table, held-cut 2, release-cut 2, running-cut 2, whole build). Round 1 jobs at strata:1ec987cd:
- A1 cuts: 261209-012900-01d5d1 (close-cut 41: 656 cases, checkpoint-cut 16: 128, rule-table: every cell; 0 FAIL, read whole), 261209-012901-99aff3 (release-cut 256, running-cut 32), 261209-012902-0ba4f4 (quarantine-kill-cut 4 400, refound-kill-cut 1, held-cut 8); each case runs one disk and two.
- A6: 261209-012903-c79bb4 (crash seed=1-41 plain); suite 261209-012916-f419e5 (campaign verify).
- A2 fails-without: release-moves-head 261209-012908-976e52, held-moves-head 261209-012910-98dc52, two-devices-unflushed 261209-012911-48d2a1, one-device-unbarriered 261209-012912-90fd3b, full-flushed 261209-012915-2e60e1.
- A3 fails-without: one-device-flushed 261209-012913-cc9e67 (the one-cell swap; rule-table by value).
- A4: 261209-012925-a48a39 (exclusive, before strata:98620271 vs head one-device and two-device naming, plain, checkpoint full).
Local `quiet light` build was denied by the permission classifier: every build and run goes through `campaign job submit`.

## Fix round 1 (docs only, strata:4d2f0bc1)

Review findings (verdict CHANGES at strata:1ec987cd):
- F1 (blocking, gap) fixed in docs/mechanisms/group-close.md. Class: texts that predate D199 (the removals table's rows 1-3 and 12, the D197 test notes, the install table's line numbers). Rows 1-3 and 12 now say `settle_journal` with the ordering point per layout (two devices plain: flush; one device plain: barrier; full: none, durable on return); row 1's Full column says the publication is a turn's write and data sync, durable on return; the `release-cut` and `held-cut` notes say a release waits and moves nothing; every group.hh line number follows the head. Confirmation: the review's grep returns only line 135 (the cost paragraph, labeled before D199). Job: 261209-020910-79d186 (`FAIL <what>` on any stale line).
- N1 cited above (probe 261209-013743-582043 under A1).
- N2 stated in the doc: the crash model cannot tell the barrier from none on one device (probe 261209-013744-7d88c7); `rule-table` proves it by value (A3).
- N3 stated in the doc: the barrier's limits (internal Apple SSDs on macOS plain; "one device" is one drive, so two APFS volumes in one container count as one; FreeBSD UFS gives no guarantee; a host that cannot be sure names two devices).
- N4: Xapiand's shard groups name no layout on `loop::durability`, so D199's win does not reach the product until they do; the lead has told Xapiand's lead.
- N5 not fixed here: `rule-table` measures flushes against the full two-device run, so that cell's count is 0 by construction (a nit in test code; this round is docs only; a mutant adding flushes there is still caught through the plain two-device cell).
- N6 not fixed here: `loop::durability` is a plain member read at every site from chore threads and nothing enforces setting it before the groups open (a nit in code; this round is docs only; the rule table says the host names it on the loop).
- N7 not fixed here: pre-existing hunt row "strata catalog's commit hook" (catalog_transitions.hh: the hook can move the head with no journal settle); outside this quest.

## Next

1. Read each job whole (grep FAIL); write A4's cost table into group-close.md from 261209-012925-a48a39.
2. Follow-up outside the file set: Detent names `loop.durability` (one_device, full) to get the win; the default stays two devices plain.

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
| A1 | 261209-012900-01d5d1 261209-012901-99aff3 261209-012902-0ba4f4 261209-012916-f419e5; full-mode cuts, every family, 0 FAIL: 261209-013743-582043 (review probe, N1) |
| A2 | at strata:4fdfaa23: 261209-023057-fc635d (release-moves-head), 261209-023058-9d3d9e (held-moves-head), 261209-023058-ffc793 (two-devices-unflushed), 261209-023059-c9b260 (one-device-unbarriered), 261209-023100-42c29f (full-flushed); killed at 1ec987cd: 976e52 98dc52 48d2a1 90fd3b 2e60e1 |
| A3 | 261209-023059-eff5b6 (one-device-flushed, at strata:4fdfaa23; cc9e67 at 1ec987cd); `rule-table` in 261209-012900-01d5d1 |
| A4 | `docs/mechanisms/group-close.md`: "What D199 costs, per layout" (from 261209-012925-a48a39, exclusive, before strata:98620271, after strata:1ec987cd) |
| A5 | strata docs/mechanisms/group-close.md "The rule table" and CHANGELOG.md 2026-12-09; fix round 1 at strata:4d2f0bc1 (F1, N2, N3); F1=261209-023001-93121b (at strata:4fdfaa23; 79d186 at 4d2f0bc1) |
| A6 | 261209-012903-c79bb4 261209-012916-f419e5 |

Round 1 (strata:1ec987cd): A1 261209-012900-01d5d1 261209-012901-99aff3 261209-012902-0ba4f4 261209-012916-f419e5; A2 261209-012908-976e52 261209-012910-98dc52 261209-012911-48d2a1 261209-012912-90fd3b 261209-012915-2e60e1; A3 261209-012913-cc9e67 and rule-table in 261209-012900-01d5d1; A4 261209-012925-a48a39 (table pending); A5 docs/mechanisms/group-close.md "The rule table" and CHANGELOG.md 2026-12-09; A6 261209-012903-c79bb4 261209-012916-f419e5.

Review probes (correctness review, CHANGES at strata:1ec987cd; scripts under `.scratch/detent/review-strata-flush-cost-correctness/`): 261209-013743-582043 (every plain cut family in full mode, one disk and two: every reopen sound, 0 FAIL besides the plain cases' device-flush counts, which are 0 in full mode by design; N1, cited under A1), 261209-013744-7d88c7 (`settle` issues nothing on one device: 0 FAIL in 2,016 cases; N2, so the crash model cannot tell the barrier from none there), 261209-013745-1ce664 (the loop names `one_device` on two disks: 213 refused reopens, so the model tells a barrier from a flush and misnaming is refused), 261209-014041-ced09d (release-cut waiting cases cut before the next checkpoint: 1,152 cases, 0 FAIL).

Probes (no criterion): 261209-005059-6614bf (strata:330339dc: rule-table ok, every cell as the table; checkpoint-cut 2 ok; release-cut 2 and held-cut 2 FAIL: the publication's own journal orders counted as the release's, and the learner diverged after a plain cut took the lone voter's unflushed tail, which the old release's flush had made durable just before the cut; held-cut's coin end "journal holds no group" is journal's recycled-segment class, fixed at journal 6aa7ec3, not in strata's pin 804b671). 261209-005459-09d045 (strata:f78fa8c3: release-cut 2 ok, 24 releases waited; held-cut 2 FAIL only "both by the coin", one and two disks: "the journal holds no group under P_H = 7", the head unmoved, 7 = 7). 261209-005638-d4be56 (attribution: held-cut 2 at strata:f78fa8c3 with journal 6aa7ec3 by --ref: the same 4 coin FAILs; the reclaim fix alone does not close it). 261209-010134-a7840a (attribution: held-cut 2, release-cut 2 at strata:f78fa8c3 with the whole D198 set by --ref: journal 811d0ce, completion 9289796, faultlab 1704d84; record-order.md: "ordering each turn ... and ordering both leaves none"): held-cut 2 0 FAIL, release-cut 2 0 FAIL. 261209-010523-dcbe6a (strata:1ec987cd, the D198 pins: build all, rule-table, held-cut 2, release-cut 2, running-cut 2 with turn-log losses now failed).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- R1 Layout source: the host names it on the loop (`strata::group::loop::durability {one_device, full}`), default two devices plain (today's behaviour). strata cannot learn the mode through `IO` (no accessor), and `st_dev` via `inspect_entry` reports 1 for every faultfs disk, so auto-detection would call the two-disk crash model one device. Rule table: strata `docs/mechanisms/group-close.md` "The rule table" (strata:94541ec1).
- R2 The re-found's marker flushes (write_marker, refound_finish; refound.md D3) stay in every layout: the commit point of an identity change, rare, its answer a promise. Its close's checkpoints follow the checkpoint rows.
- R3 A release that would move the head waits; it runs in the next checkpoint's chore item right after the commit, at that head (excluding the new pin). At a close, a pin left stays in strata's manifest for the next open (`held_pins`).
- R4 strata pins the D198 set (journal 811d0ce, completion 9289796, faultlab 1704d84, all on origin/main). D199 drops the release's journal flush that masked the turn log's unordered plain turns before a cut; held-cut's coin end lost the group at the old pins (journal 6aa7ec3 alone: still lost, 261209-005638-d4be56) and keeps it with the set (261209-010134-a7840a). running-cut's "counted until journal-running-cut lands" tolerance becomes a failure (stricter, D152).
