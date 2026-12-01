# consensus-lazy-noop-close: A leader appends its NoOp at the first write, and a read-only group closes into the table

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-lazy-noop-close`.

## Outcome

D176, Xapiand's clean close section (b) (Xapiand:fb31d5454). Today a group opened without a closed record elects itself in two journal batches (become_candidate's ballot, core.h:1594; become_leader's NoOp, core.h:1600-1602), and close_store closes into the table only when no batch follows the checkpoint (worker.h:692), so a group only read is released, never closed (driver_close_test.cc:676-725). After this quest: become_leader leads without a NoOp when this node is the lone voter and commit == last (msg-489 condition 1); reads are admitted only while no earlier-term entry sits above commit (condition 2); ChangeMembership and a host's request append the deferred NoOp first (3); close_store closes over hard-state-only batches with the closed hard state in the table record (journal:close); recovery merges the bundle's and the record's hard state, later wins. The ballot still persists before the voter leads.

## Acceptance criteria

- A1 The design's (b) test list, each a test that checks values: a lazy election persists only the ballot and serves reads with base == applied; a group opened in a new process and only read closes into the table holding the ballot's hard state; recovery takes the later hard state (a mutant taking the bundle's fails: it re-elects the ballot's term); a log mutation above the base is released; the D4/TimeoutNow sequence still appends the NoOp (a mutant dropping commit == last fails); a crash with commit < last takes the NoOp; ChangeMembership on a lazy leader appends the NoOp first; a learner's follower read on a lazy leader; a reopen of a lazy group's record in the same and a new process; a reopen from the table then a kill before the next ballot elects T+1 (a mutant merging only from the table fails).
- A2 A table in the journal of every path that can append or skip the NoOp (become_leader, TimeoutNow, ChangeMembership, host request, recovery with commit < last, a read on a lazy leader), each row naming its test.
- A3 [artifact] The lazy NoOp and the close over the ballot in consensus's `docs/mechanisms/` or `docs/DRIVER.md`.
- A4 `validate_configuration` (`worker.h`) sizes the continuation pack it checks against `control_pool` with journal's owned-manifest bound after journal-clean-close (4 bytes more per append, journal:015acdb), and a test pins the pack's exact size, failing at the old size.
- A5 The suite, TSan and CI pass, with journal pinned at journal-clean-close's landed commit.

## Contracts

Consumes journal:close. Provides consensus:close (no API change beyond the host's deferred-NoOp request; behavior: no NoOp until the first write under condition 1). Tell Xapiand's lead the commit; strata and Xapiand pin it.

## Decisions

D176 (owner yes, 2026-12-01). Conditions from the lead's analysis (msg-489): the lazy NoOp only for a lone voter with commit == last at become_leader. Starts against journal-clean-close's contract; lands after it and after consensus-fetch-off-group-loops (CHANGELOG, docs/mechanisms).

## May land early

None.

## Tasks

None: one contributor.

