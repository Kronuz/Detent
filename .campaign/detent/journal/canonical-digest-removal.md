# canonical-digest-removal: journal

State: ready for review
Quest: .campaign/detent/quests/canonical-digest-removal.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 2 (repeated --for took only the last; resubmitted as --for A1,A2,A3): first suite job 261226-083453-2eead2 failed to build (benchmarks/command_work_bench.cc called digest()); lead added the file to the set; bench sample, check and column removed, baseline json left as recorded; git grep sweep of examples/bindings/benchmarks/bench/tools/include found no other caller.
- Removed digest(Command), ValidatedCommand digest/canonical_digest(), the decoder's Hash phase and sha256 include (state_codec.cc, state.hh); tests check encode() bytes instead; docs/BOUNDED_APPLICATION.md updated. Code at the commit before this journal commit.

## Next

campaign wait on the round-2 suite job (see State).

1. campaign wait 261226-083453-2eead2 (suite, A1-A3; includes test_set, test_authority_state, test_authority_service); then write Result and Evidence table.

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
| A1 | job 261226-091051-a37090 (suite at bda23e0c; grep finds no caller; test_authority_state and test_authority_service pass with encode() byte checks) |
| A2 | job 261226-091051-a37090 (test_set same_bytes, diverged_receipt) |
| A3 | job 261226-091051-a37090: 269 of 269 ctest pass |
| A4 | CI at the landed commit: the lead's (CI run 51966014578 failed at 8ec48a3d on a cancelled bindings-macos-15 job, rerun by the lead) |

First suite job 261226-083453-2eead2 failed to build (bench called digest()); fixed in round 2.

## Result

Removed the unread canonical command digest: `digest(Command)`, `ValidatedCommand`'s digest and
`canonical_digest()`, the decoder's Hash phase (sha, hash_offset, original) and the sha256 include
(state_codec.cc, state.hh); the bench's digest sample and column (command_work_bench.cc); the
canonical-hashing mentions in docs/BOUNDED_APPLICATION.md. Tests check `encode()` bytes in place of
digest equality. Diff against main: 5 files, +20 -54. The receipt digest (D257 body SHA-256) is
untouched. Suite 269 of 269 (job 261226-091051-a37090). No measurement: removal only, one fewer
pass over the command bytes per decode; the bench baseline json is left as recorded.

## Rulings I made

Left benchmarks/command-work-baseline.json as recorded (lead's ruling). Replaced digest-equality test asserts with encode() equality rather than dropping them (D152).
