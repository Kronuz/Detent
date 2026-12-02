# journal-clean-close: journal

State: waiting on jobs 261201-154624-3d8558 261201-154624-91966c 261201-154625-265931 261201-154625-c03064 261201-154625-e654ad 261201-154626-951a24 261201-154627-ffe149 261201-154627-6aded9 261201-154628-30d9db 261201-154628-6d2065 261201-154629-d3146f 261201-154637-b35f2c 261201-154639-776b01 261201-154642-f81970
Quest: .campaign/detent/quests/journal-clean-close.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 4: correctness review CHANGES at journal:881e0c1 (.campaign/detent/reviews/journal-clean-close-correctness.md).
Fixed at journal:0163834:
- F1: close_into_table builds every closed entry (settle_mark on a copy) before it swaps any in (noexcept), so a
  throw anywhere, stat or commit, leaves each taken entry open, in doubt. Test staged_stat_eio (EIO on the second
  group's artifact stat; both open, in doubt, unholdable; a later commit of the first group's slot writes it open;
  restart recovers both from the log). Mutant close-before-built (swap inside the build loop, the old shape).
- F2: close_group(Close::now) withdraws the staged close before its table close; lose() withdraws it once the loss
  is durable; commit_closes skips a staged entry not resident, open and settled (a failed lose leaves the entry
  lost in memory, still staged). Tests staged_then_now, staged_lose (loss and failed loss, bound set in memory via
  Steal on shards_). Mutants now-keeps-staged, lose-keeps-staged, commit-trusts-staged.
  Class (every transition that ends a staged group's open entry): reopen hold (staged_reopen,
  staged_after_reopen), park (staged_park), delete (staged_delete), close now (staged_then_now), lose and failed
  lose (staged_lose), failed table close (staged_failed, staged_stat_eio), moved log (staged_sealed). Each is a
  row of docs/mechanisms/clean-close.md's staged-window table with its test.
- N3: crc_fixture_test.cc header names journal-0000000000000001 as the byte-table file. N4: staged_crash faults
  replace occurrences 1 and 2, asserts closed > 0 and open > 0 (Debug local: 60 points, 16 closed, 104 open).
  N5: A5 row below. N1: no change. N2: ruling 11.
Local Debug (quiet light): staged_*, failed_close, close_in_doubt, park_unheld pass.
Jobs at journal:0163834 (pushed; CI runs on the push): review probe rerun 64d62a (0fc65f at the fix: must pass);
targeted Debug 59f3c1 (b66f9f rerun, includes the new staged_ cases); new mutants close-before-built bea6e4,
now-keeps-staged 77d9b1, lose-keeps-staged d1dfa9, commit-trusts-staged 903085; the 11 earlier mutants rerun
(host.h changed): 3d8558 91966c 265931 c03064 e654ad 951a24 ffe149 6aded9 30d9db 6d2065 d3146f; ASan b35f2c, TSan
776b01, verify suite f81970 (--build/--force).
Results (logs read whole): probe 64d62a passes at the fix (staged_then_now 4/4, settle_mark_eio 2/2: a open,
in doubt, its hold refused EIO); targeted 59f3c1 31/31; mutants killed on their named checks: close-before-built
bea6e4 ("each staged group is open, in doubt", "recovers from its log"), now-keeps-staged 77d9b1 ("a close made
now withdraws"), lose-keeps-staged d1dfa9 ("the lose withdraws the staged close"), commit-trusts-staged 903085
("commit_closes closes only the open group" and 2 more).
Confirm lines, once they pass: F1=261201-154642-f81970 F2=261201-154642-f81970 (the suite runs staged_stat_eio,
staged_then_now, staged_lose); probe 64d62a and mutants bea6e4 (F1), 77d9b1 d1dfa9 903085 (F2) prove each fails
without its fix.

Session 3: regenerated test/fixtures/crc32c/journal (KRNZJMC2 manifest; turn-log byte-identical, unchanged) from job
845eeb's output, header comment names the format; committed and pushed as journal:881e0c1. The fixture is test/**
so every evidence job reran: targeted b66f9f (7592bf), the 11 mutants (c79dde efb6c1, 84807b bfe78c, 507301 5e36dc,
c50f14 68d0ac, 72bfad 5ef5ef, 500c7c 1c8eae, 7e3f51 4211d7, 264792 ccca13, cef08e e73278, b399f3 442a18, 614c44
a3970e), ASan b98fe5, TSan 064539, verify suite 56cdaa. Cancelled two duplicate ASan jobs (42546c, c2d5a1) submitted
before State was set. CI runs on the push.

Session 2 (resumed after the first contributor stopped). Job 261201-125828-ae022c failed one check:
journal_artifact_test.cc:270 `append_footprint(5).peak == {361, 1}` (got 429). Cause: append_footprint used
`maximum_manifest_size`, the decoder's bound with 64 closed bytes, though only a shared record carries a closed
state; 4 of the 68 bytes are legitimate (the closed-length field every manifest has), 64 an accident. Fixed at
journal:015acdb (pushed): `maximum_owned_manifest_size` = 112 + 8 x 28 = 336 bounds append_footprint (24 + 5 +
336 = 365), owned recovery and pending-manifest reclamation; an owned manifest with a closed state is corruption
(new check in checkpoint_corruption). Mutants footprint-counts-closed, owned-accepts-closed; journal_test cases
footprint_plans and checkpoint_corruption.

Consumers of append_footprint: consensus worker.h:733-734 (validate_configuration sums it over a Tick's appends
into the continuation pack checked against `control_pool`): +4 bytes per append. No test pins that pack
(grep "cannot fund" in consensus/test, Detent tests: none on the control pack); Detent's pinned refusals
(test_node.cc:128, test_service.cc:198) are the replacement pool, which does not use it.

Jobs at journal:015acdb: targeted 261201-133238-7592bf (A1-A4); mutants close-drops-closed 261201-133248-efb6c1,
restore-refuses-superseded 261201-133252-bfe78c, recovery-takes-checkpoint 261201-133255-5e36dc,
close-keeps-carried 261201-133258-68d0ac, reopen-keeps-staged 261201-133301-5ef5ef, park-takes-staged
261201-133305-1c8eae, delete-keeps-staged 261201-133308-4211d7, commit-ignores-moved-log 261201-133311-ccca13,
commit-closes-each 261201-133315-e73278, footprint-counts-closed 261201-133318-442a18, owned-accepts-closed
261201-133321-a3970e; ASan+UBSan 261201-133332-53fea3; TSan 261201-133336-0c3dd8; verify suite 261201-133341-8d3ffb.

Results at journal:015acdb: targeted 7592bf passed (28/28); all 11 mutants killed by their named check
(logs read: each FAIL line is the intended assertion). ASan 53fea3 and verify 8d3ffb failed one test,
journal_crc_fixture ("unsupported journal manifest"): test/fixtures/crc32c/journal holds a KRNZJMF2 manifest
(greenfield D43: refused). The fixture pins CRC-32C compatibility (every CRC checked against the bitwise
reference), not the manifest format; precedent: the turn-log fixture was regenerated at journal:2e17407.
TSan 0c3dd8 cancelled (superseded: same fixture). Job 261201-143554-845eeb (msg from lead) builds
crc_fixture_test and runs `--generate ~/.scratch/journal/journal-clean-close/fixture` at 015acdb.

## Next

1. Jobs at journal:0163834 (ids in State); then `campaign accept journal-clean-close correctness --confirm` with
   the confirm lines under Evidence.

Older (done):
1. When 845eeb is done: replace test/fixtures/crc32c/journal with its output's journal/ (turn-log is unchanged:
   the test regenerates it byte for byte), fix the header comment's "byte-table CRC at journal dbf753f" claim
   for the journal part, commit, push.
2. Submit ASan, TSan and `campaign verify journal-clean-close --for A6` at the new head; CI on the push.
3. Paste `campaign brief`'s Evidence table; A5 row: docs/mechanisms/clean-close.md. State: ready for review.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A5 | [artifact] docs/mechanisms/clean-close.md (journal:0163834): the close, recovery, the staged window's table with a test per row, crash points |

Jobs at journal:881e0c1 examined: suite 56cdaa, ASan b98fe5, TSan 064539, targeted b66f9f, mutants c79dde 84807b
507301 c50f14 72bfad 500c7c 7e3f51 264792 cef08e b399f3 614c44 (all pass); review probes e5ccb1 (pass) and
0fc65f (failed: F1, F2).

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. The closed hard state is opaque bytes (bound 64): the journal cannot read the bundle's hard state, so the
   later-wins merge is the consumer's (consensus); the journal's part is that every recovery path (table,
   restaged log record, new process, kill after reopen) hands the record's closed state back in `Frontier::closed`.
2. The frontier's `base_sequence` is unchanged by a superseding close (consensus's bundle checks its storage
   sequence against it); the record says `sequence > base_sequence` with a closed state, and the table entry's
   base (the host's record sequence) moves to the last record, so the log forgets the superseded batches.
3. `Frontier::closed` travels: a reopen restages it, later checkpoints carry it (harmless under later-wins).
   A close with no closed state still needs a checkpoint covering every batch.
4. Every manifest carries the field (owned journals too: one encoding), magics KRNZJMC1/KRNZJMC2; owned
   manifests grow 4 bytes (completion_test's byte pin 52 -> 56).
5. (Superseded by review F2, lead's rule.) `Host::lose` withdraws a staged close once the loss is durable, as the
   design's rule 5 says; a Store cannot reach it, but `Host::lose` and `Host::close_group` are public.
6. commit_closes skips a staged group whose log moved past the close (staged, sealed, or sequence beyond the
   record's): a sealer left registered across the window would otherwise have an acknowledged record
   forgotten. Test staged_sealed, mutant commit-ignores-moved-log. `>` (not `!=`) so a delete's forget
   (sequence 0) is not masked: the delete's own withdraw stays testable (mutant delete-keeps-staged).
7. commit_closes is host-wide (one commit for every loop), called with no loop running on a thread owning the
   loops (adopt_loop), per the design's "the pool calls it once after finish()".
8. Pre-existing: 12 mutants in test/mutants.py no longer match their source at main (wake-ignores-claim,
   open-skips-mark, group-blind-names, reopen-from-log, damaged-keeps-absent, close-forgets-first,
   update-keeps-change, close-restores-open, recover-twice-from-table, create-with-block, split-keeps-parent,
   missing-shard-stale); outside this quest, reported to the lead, not fixed.
9. The format-only append peak (`Journal::append_footprint`) bounds an owned manifest only (336 bytes, no
   closed state): the closed hard state lives only in shared records, whose decoder bound stays 400. An owned
   manifest carrying one is refused as corruption (greenfield, D43).
10. Mutant jobs run with `--fresh`: mutants.py edits the checkout in place, which would poison the shared slot.
11. N2 (lead's ruling): a Store recovered from a superseding close, with no new batch, still needs a `closed`
   argument to close again (logic_error otherwise); the consumer always passes its hard state. Kept.
12. F1: any failure of a table close (park, close now, commit_closes), even before its commit, leaves each taken
   entry open and in doubt, not merely open: one rule for every failure, matching A3 and a failed close. The disk
   is unchanged when the failure precedes the commit, so in doubt is conservative there; it lasts until reopen.
13. F2: the withdraw in `lose` follows the durable loss (beside `opened_`'s erase), so a failed lose leaves the
   close staged with the entry lost in memory; commit_closes's residency check skips it (staged_lose, mutant
   commit-trusts-staged). close_group(now) withdraws before its table close, as delete does: the close made now
   supersedes the staged one whatever its outcome.

## Contracts

Provides journal:close (consumed by consensus-lazy-noop-close):
- `Store::close(std::string_view closed = {}, Close mode = Close::now)`; `enum class Close { now, deferred }`
  (host.h). Non-empty `closed` (<= `Journal::maximum_closed` = 64 bytes) supersedes the batches after the
  checkpoint; empty needs sequence == base_sequence.
- `Frontier::closed` (std::string): returned by `Store::recover` on every path and visible to the restore
  callback; base_sequence stays the bundle's, sequence counts the superseded batches. The consumer merges
  later-wins after recover returns (no restore call for a group with no checkpoint).
- `Host::commit_closes() -> std::size_t`, `Host::staged_close(group)`, `Host::close_group(..., Close)`.
- Manifest format KRNZJMC1/KRNZJMC2, field required.
