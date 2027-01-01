# hunt-open-replaced-name: journal

State: waiting on jobs 261231-225103-69f923 261231-225107-6e71ed 261231-225110-0423f8 261231-225114-0d599c 261231-225118-5f5d26
Quest: .campaign/detent/quests/hunt-open-replaced-name.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-31: completion:76c4a77 the reopen loop in `PosixIO::open_file` (bound `detail::moved_name_reopens` = 16, then `system_error(ENOENT)`), `validate_file(const struct stat&)`, seam `replace_opened`; test/open_replaced_test.cc (race, bound, refusals). completion:7505bac docs/mechanisms/open-existing.md + CHANGELOG. Iteration job 261231-224305-7eab28 at 76c4a77 passed: `race: 49728 opens (3020 reopens) beside 5001 renames: 0 refused, 0 wrong`, bound and refusals ok.
- Mutants (local branches `mutant/hunt-open-replaced-name/a1..a3`): a1 completion:7911977 drops the reopen (`moved = false`), a2 completion:e431d27 drops the bound (`if (false)`), a3 completion:f7cd544 accepts `st_nlink > 1` (`!= 1` -> `== 0`).

## Next

1. Read jobs: head 261231-225103-69f923 (A1-A3), fails-without a1 261231-225107-6e71ed, a2 261231-225110-0423f8, a3 261231-225114-0d599c, suite 261231-225118-5f5d26; CI on the pushed branch (A5).

## Blocked on

Nothing

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- R1 Retry on `st_nlink == 0` whatever the other fields say: the dropped descriptor is never used, and the reopened one faces the full check, so the accepted set is unchanged.
- R2 Bound 16 reopens (17 opens): Xapiand's rate was 6.4% per open; a normal open pays nothing.
- R3 The A2 stand-in is a public test seam `PosixIO::replace_opened(call, context)`, beside `replace_flock`; it runs after each `openat`, before the checks. The quest allows an injected hook.
- R4 Another uid without root: `/etc/passwd` (canonical path) through a `PosixIO` with `allow_shared_directory`; as root, `chown` to 12345. Preconditions checked by `stat`, else the case prints a skip.
- R5 One `fstat` per open instead of two (validate_file took the fd and the device check stat'ed again).
