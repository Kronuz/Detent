# journal-clean-close: journal

State: waiting on jobs 261201-144857-b98fe5 261201-144901-064539 261201-144905-56cdaa 261201-144950-b66f9f 261201-144950-c79dde 261201-144951-84807b 261201-144951-507301 261201-144952-c50f14 261201-144952-72bfad 261201-144953-500c7c 261201-144953-7e3f51 261201-144954-264792 261201-144954-cef08e 261201-144955-b399f3 261201-144956-614c44
Quest: .campaign/detent/quests/journal-clean-close.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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
| <A1> | <from `campaign brief`> |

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
5. Loss cannot reach a staged group (bounds are set only at the host's open; a bounded group's recover loses
   it), so `Host::lose` withdraws nothing; the doc's table says so.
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
