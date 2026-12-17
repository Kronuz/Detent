# relay-write-retry: journal

State: blocked on lead: the resend premise is contradicted by the server code
Quest: .campaign/detent/quests/relay-write-retry.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cited the server's no_change path before changing anything; found the quest's premise does not hold (see Blocked on). No code changed.

## Next

1. Lead rules on the options under Blocked on; then implement.

## Blocked on

Cited code (lead decides):
- `no_change` is produced only by a FRESH evaluation: src/detent_authority/state.cc:383-385 (and state_application.cc:111-113): status Applied and nothing `changed` becomes NoChange, i.e. every mutation writes the value the key already holds.
- A resent, already-applied sequence never reaches that code: state.cc:293-303 (`c.sequence <= high_water`) returns the retained receipt unchanged (`result = retained->result`, so `applied`), or `result_unavailable` (receipt evicted), or `identity_conflict` (digest differs). A resend after a lost answer therefore answers `applied`, never `no_change`. write()'s resend path cannot produce this failure; a read-back-confirmed resend would never fire.
- So the CI receipt (sequence 114, no_change) is a first evaluation whose values equal the stored ones: a test-data collision, not a lost answer. Likely site: tests/detent_relay/test_relay_service.py churn() writes value step*7+salt at key `{NAMES[step%3]}:k{(step+salt)%5}`; stopped() (test_relay_read_lease.py:260-267) calls churn(1, salt) with salt 301.. (value = salt, key k{salt%5}, name NAMES[0]), while behind() (line 184) wrote churn(1, 200+w), value 200+w at the same name for step 0. When behind's writer reaches w>=101 (a slower/faster loop than the x86 host), 200+w equals a salt stopped() uses later, and if that key's latest value is that same number the write is no_change. This also explains x86 20/20 green (fewer writes in behind's window) and CI-only reds. Not yet proven by a job.
Options:
  A. (recommended) Fix the collision in the harness: make churn values unique per sequence (e.g. value = sequence*7+salt or include self.sequence), so no first-attempt write is a no-op; keeps every `applied` check strict (D152). Test: a unit test of churn with colliding salts that fails without it.
  B. Implement the quest as written (resend confirmation): harmless but does not fix the CI failure, since the answer is not a resend.
Waiting for the lead's ruling; nothing changed.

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

<Decisions inside the quest's scope, so the reviewer can check them.>
