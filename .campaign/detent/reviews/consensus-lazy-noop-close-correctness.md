# consensus-lazy-noop-close review: correctness

Commit: consensus:b15d64e84d61a06dd28d3c829633a6a389b91dd8
Verdict: CHANGES
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261202-054017-17865a (A1 values): lazy_noop_test all cases, driver_close lazy_close,
  lazy_kill_after_reopen, lazy_created_close, lazy_append_noop, membership_test, consensus_test
  (40016 checks), driver_pipeline_test: 0 failures.
- Mutants, each read whole; every one fails on the value check it names, none by a crash or
  timeout: 8295b3 lazy-any-commit (D4 target "appends its NoOp in the new term", the commit <
  last row, the Tick/TimeoutNow audit); f3e099 closed-bundle-only (new process "leads in term 3,
  not 2"); 68b051 closed-bundle-only (supersede "a record's later term wins"); df968f
  closed-table-only ("recovery from the restaged record: leads in term 3, not 2"); 3a8c87
  ballot-close-ignores-log (the created group's close and its recovery); 4586d4 change-skips-noop;
  5a0b26 lazy-refuses-reads; 6dd8c1 lazy-index-ignores-noop; b5bc43 staged-counts-noop ("2
  proposals in flight at depth 1"); d0e762 pack-pre-clean-close-bound ("1191 bytes ..., not 1179").
- 261202-054027-902360 (A4): `--continuation-pack` 2 checks, 0 failures.
- 261202-054119-951a3c (A5 TSan): 8 of 8 ctest entries pass (lazy_noop, consensus, membership,
  driver_close, driver_close_crash, driver_close_bytes, worker, driver_pipeline).
- CI run 46894196653 at b15d64e: completed, success.

## What I checked myself

Code: core.h (become_leader, append_noop, take_staged, takes, proposal_refusal, reads_at_commit,
AppendNoOp, ChangeMembership, reopen, Start, follower, advance_commit), storage.h
(encode/decode_closed_hard, Recovery::supersede, log_sequence), worker.h (close_store,
closes_over_ballot, log_sequence_ tracking, retirement_turn, recover's merge, continuation_pack,
the staged permit), admission.h, driver.h, and journal dbd0dc4's close, recover_shared,
restore_checkpoint and append_footprint.

Q1 (Raft safety), answered by the code:
- No earlier-term commit: `advance_commit` requires `log_term(candidate) == hard_.term`; a lazy
  leader has commit == last, so it commits nothing until its own-term entry (take_staged's NoOp,
  append_noop) commits.
- Reads: `reads_at_commit` serves at commit only while `noop_deferred_`. That flag is set only by
  become_leader under condition (1) (lone voter, durable commit == last; `voting()` counts
  witnesses, so a voter with a witness is not lone) and by Start's resume, which `reopen` admits
  for a term-less leader only under condition (1). Every append of an own-term entry clears it
  (take_staged, append_noop); `propose_membership`'s callers require an own-term commit first.
  So commit == last holds whenever it serves, and a lone voter's committed log is the
  authoritative one.
- A2 table rows 1-10 match the code. No path that appends an entry is missing (the six
  `entries_.push_back` sites: constructor, take_staged twice, propose_membership, install suffix
  on a follower, append_noop). TimeoutNow and recovery with commit < last reach become_leader's
  non-lazy branch.

Q3 (A4): `continuation_pack` calls journal's `Journal::append_footprint`, whose peak is
`24 + n + maximum_owned_manifest_size` (112 + 8 x 28 = 336, journal.h:133 and :499). The pin
`3 x 24 + 34 + 43 + 34 + 3 x 336 = 1191` is that bound exactly, and the test checks 1190 and two
entries refused.

Probes, scripts under `.scratch/detent/review-consensus-lazy-noop-close-correctness/`
(`run.sh MODE`, `rebuild.py` builds a probe as a test target's twin):
- 261202-055340-b4cfa6 `lazy_close_crash.cc` (Q2): power cuts at every IO of four rounds of
  recover (lazy election, or reopen with the last closed state), read and close over the ballot,
  then faultlab's sector-cut crash and recovery with and without the record. 3 seeds, 174 cuts,
  264 table closes, 3606 checks, 0 failures: the group always survives, image and base intact;
  without a record the elected term is above every term led before the cut; with the record it
  resumes only when no later ballot was durable (110 resumes, 19 elections).
- 261202-055345-959390 `supersede_vote.cc` plus a mutant dropping `merged.voted_for =
  closed.voted_for` from `Recovery::supersede`: the probe passes at the head and kills the
  mutant; lazy_noop_test, driver_close lazy_* and close_crash all pass with it (F2).
- 261202-055516-3ba3b7 `batch_one.cc`: a created lone voter with `retained.batch_entries = 1`
  (`rpc_entries = 1`): after `append_noop` the first proposal places; without, it never
  completes (F1).
- 261202-055351-12621c (Q4): ASan Debug at b15d64e, consensus_test 40016 checks,
  lazy_noop_test and the four driver_close lazy cases: clean.
- 261202-055401-6e37eb: the same ASan consensus_test at consensus:18439d6, before 6a2770d:
  aborts with `heap-use-after-free ... vector<Entry>::back()`, as expected. The use-after-free was
  in the test itself (a pointer into a temporary's vector); the fixed test runs in the suite and is
  clean under ASan, so the ASan gate catches it.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | A lazy lone voter with `retained.batch_entries == 1` (valid: `validate_policy` needs only >= 1 and `rpc_entries <= batch_entries`) never accepts a write: `Core::takes` refuses because `staged_.size() + noop_deferred_ >= batch_entries` (core.h:250), so Propose answers Busy (the Worker's SubmitResult::Busy) forever. Only a host's `append_noop` or ChangeMembership unblocks it. Before the quest the election appended the NoOp alone and writes went one per batch. | job 261202-055516-3ba3b7: "plain: the first proposal places (done 0)"; with append_noop first it places | When the NoOp cannot share the first write's batch (`batch_entries < 2`, or the staged batch is full), append it alone (append_noop) and stage the proposal behind it, or apply condition (1) only when `batch_entries >= 2`. Test: batch_one's plain case (a lone voter at batch_entries 1 places its first proposal, NoOp at base + 1, the write at base + 2), with a mutant that reverts the fix. |
| F2 | yes | gap | `Recovery::supersede`'s equal-term branch (storage.h, `merged.voted_for = closed.voted_for`) has no test: a bundle with no vote in term T (a follower checkpointed after learning T from an append) and a record voting X in T must recover X, or the node can vote twice in T. Dropping the line passes every quest test, including close_crash. | job 261202-055345-959390: "quest tests kill the supersede-vote mutant: 0"; the probe kills it | Add supersede_vote's two checks to `lazy_noop_test supersede` (bundle (T, none) + record (T, X) gives X; record with no vote keeps the bundle's) and a `driver_mutants.py` entry dropping the line, run --fails-without. |
| F3 | yes | gap | A5's suite has no result: 261202-054122-c6fc53 hit its 30-minute deadline at test 96 of 202 (each mutant ctest entry took about 320 s under load 90-110), exit 124, no failure seen. | job log: "reached its 30-minute deadline and was stopped; its result is invalid" | Rerun the check suite with a longer bound (`--long`) or split it; it must pass at the fixed commit anyway. |
| N1 | no | nit | `reads_at_commit`'s `log_term(commit + 1) == hard_.term` disjunct is unreachable: `noop_deferred_` is cleared whenever an entry of the term is placed. No mutant or test reaches it. | core.h:1172 | Drop it, keeping `noop_deferred_ && commit == last_index()`. |
| N2 | no | nit | Owner's call, not a defect: `Driver::change_membership` on a lazy leader rejects NotReady once (the NoOp appended) and passes on retry, and `can_change_membership()` stays false until a write. Hosts that change membership right after an election (Detent, Xapiand join flows) see a new NotReady. | driver_test rows, docs/mechanisms/lazy-noop.md | Options: keep, documented, and tell consumers; or have the Driver's change_membership await append_noop and its commit before submitting the change. |
| N3 | no | nit | A lazy leader with learners never rests (`leader_at_rest` needs an entry of its term) until its first write: a read-only group keeps heartbeating its learners. Documented as a trade-off; it costs idle wakeups on read-only groups with learners. | core.h:626-628, lazy-noop.md | Keep, or let a lazy leader rest when commit == last and every learner has matched it. |

## Not run

- The full suite at b15d64e (F3), and any platform other than this macOS host except through CI.
- The journal's own crash model for `close_group` beyond what lazy_close_crash reaches through
  faultlab; journal:close is its own reviewed contract.
- A multi-voter follower's close over a vote batch through the Driver (covered only by the
  Recovery-level probe in F2).
- I ran no review session of my own: I am a subagent, so no `claude -n` title applies.
