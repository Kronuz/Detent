# consensus-replica-delete: journal

State: waiting on jobs 261201-055400-32574a 261201-055402-e4ab85 261201-055404-6b088c 261201-055405-2ce252 261201-055407-cd153a 261201-055410-2d614e 261201-055414-1576d0 (F1, F2 fixed at consensus:901b677; CI pushed)
Quest: .campaign/detent/quests/consensus-replica-delete.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3, durability review CHANGES (reviews/consensus-replica-delete-durability.md at
consensus:026a972). F1 + F2, one mechanism: `remove`'s error mapping. Class: every way
`Host::delete_group` can throw after `remove` called it, each classified by the host's state after
the throw (`Driver::removal_error`): (a) refusal before IO (EWOULDBLOCK hold/staged, EIO in doubt or
failed loop, logic_error) -> unchanged (busy, in_doubt, A1); (b) first commit fails, any errno ->
entry in_doubt -> close_in_doubt (`in_doubt` EIO, `in_doubt_nospace` ENOSPC); (c) after the first
commit (unlink, its directory sync, second commit's sync and rename) -> status none -> the
`std::system_error` passes through, repeated leave completes (`past_commit`: remove#2,
sync_directory#2, sync#2, replace#2; each value-checked, reopen keeps nothing).
- consensus:37e4fc2 test only (on 026a972's code): `past_commit`, `in_doubt_nospace` (and ctest
  entries). Fails-without: F1 261201-055147-e27f03 (past_commit), F2 261201-055149-67cb2d.
  Both failed as they must: F1 only on "fails the leave with the IO error" at all 4 points
  (status none, repeated leave and reopen checks passed); F2 only on the first leave's
  close_in_doubt.
- consensus:901b677 fixes F1 (and F2): `Driver::removal_error`; DRIVER.md "Refusals and
  failures" table; CHANGELOG. Jobs: build 261201-055400-32574a; A1 261201-055402-e4ab85 (all
  eight non-crash cases); A2 261201-055404-6b088c (crash, crash_released); past_commit
  261201-055405-2ce252; mutation points 261201-055407-cd153a; A3 leave-skips-delete
  261201-055410-2d614e; leave-no-retry 261201-055414-1576d0. Pushed 901b677 for CI. (The first
  submission, 261201-055256-b922d7..261201-055315-9da267, exited 127: a zsh quoting slip in my
  submit put the options in the command; not evidence.)

Round 2 at consensus:83dd3ec (msg-1, option 1): journal pin e860d7b -> cf2bebb; leave deletes a
released group; EWOULDBLOCK with records staged waits for their turn; EIO is close_in_doubt.
close and leave now share one call body (`closing`), which also fixes round 1's CI failure:
`consensus_mutants_apply_driver` failed on linux-tsan, linux-asan-ubsan and linux-x86_64-gcc
(CI run 46635811499) because leave copied close's shutdown line, so the
`close-after-stop-links` mutation point matched twice (introduced by round 1, not pre-existing).
At 83dd3ec: build 261201-051040-6b5c92 passed; A1 261201-051052-b70ce9 failed in `busy` only
(the test staged a record of an evicted group, which TurnLog refuses, failing the loop's turn
driver: the delete then said EIO; the wait before it had passed); A2 261201-051055-97c4bf passed
(crash: 21 ops, 21 cuts, 12 old (6 closed), 9 deleted; crash_released: 15 ops, 15 cuts, 6 old, 9
deleted); mutation points 261201-051113-608db1 passed; A3 261201-051100-b1d12f and retry mutant
261201-051106-5d184f cancelled (superseded). CI pushed at 83dd3ec (doomed by `busy`).
Round 2b at consensus:026a972 (test only: `busy` indexes the group again with `live()` before
staging). Jobs: build 261201-051630-737b5b; A1 261201-051633-83e402; A2 261201-051636-910a0f;
A3 261201-051639-3d0641 (leave-skips-delete, --fails-without on `log`) with plain `log`
261201-052208-56278e; retry mutant 261201-051643-43ea99 (leave-no-retry, --fails-without on
`busy`). All passed; pushed 026a972, CI run 46654970160 (83dd3ec's run 46654457941 cancelled by
the push).

## Next

1. When the jobs and CI at 901b677 pass: Evidence rows at 901b677, State ready for review
   (durability re-review of F1, F2).
2. Follow-ups (non-blocking, not done here): F3 a shutdown while leave waits leaves a Worker-less
   row on the stopped Driver (`loop()` returns at `if (!in_flight_) co_return;` before the next
   pump; fix: pump once more, or erase Worker-less closing rows in `shutdown`; reviewer's
   `waiting shutdown` probe is its test; check `close` too). F4 run `crash` also under
   `name_pick::all` and `name_pick::durable` (A2 takes one crash draw per cut).

## Blocked on

Nothing. Files outside the set, named to the lead: `CMakeLists.txt` (the journal pin move the
lead asked for, the leave test's target and its ctest cases; round 1 already touched it).

## Messages

- msg-1 (lead: option 1, keep leave's signature, add the released case, no checkpoint-before-delete
  workaround): done at consensus:83dd3ec after journal:cf2bebb landed. leave keeps
  `task::task<void> leave(GroupId)`; `not_at_rest` is removed; the released case is
  `driver_leave_test released` (A1) and `crash_released` (A2); leave takes no checkpoint.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261201-051633-83e402; fails without: 261201-051643-43ea99 |
| A2 | 261201-051636-910a0f |
| A3 | 261201-052208-56278e; fails without: 261201-032222-73f27f, 261201-051639-3d0641 |
| A4 | [artifact] consensus `docs/DRIVER.md` "Leave and rejoin" (consensus:026a972) |
| A5 | CI run 46654970160 at consensus:026a972 (running) |

Other jobs examined: 261201-051630-737b5b (build, passed); 261201-051113-608db1 (every driver
mutation point applies once, at 83dd3ec, passed); at 83dd3ec 261201-051052-b70ce9 (A1, failed in
`busy`, test bug fixed in 026a972), 261201-051055-97c4bf (A2, passed), 261201-051040-6b5c92
(build, passed); cancelled as superseded 261201-051100-b1d12f, 261201-051106-5d184f.
`in_doubt` found the group gone after the restart at this disk model (the whole branch is
checked, not reached).

Round 1 jobs at consensus:5106335 (superseded): build 261201-032212-b7a81b, A1
261201-032218-873280, A2 261201-032220-01f1d4, A3 261201-032222-73f27f, all passed; CI run
46635811499 failed (above).

## Result

consensus:83dd3ec + 026a972 on top of round 1 (5106335):
- journal pin e860d7b -> cf2bebb (CMakeLists.txt).
- `Driver::leave(GroupId)` unchanged in signature; deletes a closed or released group; `not_at_rest`
  removed. EWOULDBLOCK with the group's records staged: waits for their turn, then deletes. EIO:
  `close_in_doubt`. Contract: consensus docs/DRIVER.md "Leave and rejoin" (Refusals table).
- close and leave share `closing(id, leaving)`; a leave of an id not open gets a Worker-less row.
- Crash sweep: closed leave 21 disk ops, 21 cuts: 12 old replica (6 closed), 9 deleted; released
  leave 15 ops, 15 cuts: 6 old replica (released, recovered by value), 9 deleted; no other outcome.
- Open: the durability review.

## Rulings I made

- leave is the host's assertion that this incarnation is out of the group's committed
  membership; the Driver does not check its own view: a removed replica stops hearing appends
  once its removal commits (Core::peers), so it may never see the removal itself.
- The delete runs on the loop right after the Worker closed or released the Store, and the
  group's row stays until it ends, so nothing can reopen the id between the close and the delete.
- EWOULDBLOCK retries only while `TurnDriver::staged(id)`: the row watches
  `TurnDriver::durable(id, sequence + 1)` (the Driver's existing turn watch) and deletes again when
  it fires. EWOULDBLOCK from a hold (a Store outside this Driver; the Driver's own Store is gone
  by then) is no turn, so leave fails with it rather than poll.
- EIO maps to the existing `close_in_doubt` (create/recover already use it for the same host
  state): no new error type. A failure after the delete's first commit passes through; a repeated
  leave completes, as the group is then `none`.
- (F1, F2) A failed delete is classified by the host's state after the throw, never the errno:
  entry `in_doubt` (failed first commit, any errno) -> close_in_doubt; status `none` (deleted) ->
  the error as thrown; otherwise EIO (failed loop) -> close_in_doubt, any other error as thrown.
  If reading the host's state throws, the errno rule decides. Public contract change for
  `Driver::leave`: a first-commit failure with ENOSPC (or any errno) now says close_in_doubt the
  first time, not the raw system_error; a post-commit failure says the system_error (it said
  close_in_doubt at 026a972).
- A leave of an id not open gets a Worker-less row (`closing`, `row`), so the open and not-open
  paths share the delete and its retry; `state` and `witness_bound` answer nothing for that row.
