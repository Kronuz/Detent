# benchmarks-5m-rows: journal

State: ready for review
Quest: .campaign/detent/quests/benchmarks-5m-rows.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- No harness change needed: run.py takes the knob count (capacity profile above 500,000). Round 1: prepare the 5M store (light job 261226-182917-2c905b, ROOT /Users/kronuz/.scratch/detent/benchmarks-5m-rows/stores), then exclusive set and read jobs (A1), then artifact + page.

- Submitted: prepare 261226-182917-2c905b (light, 30 min); exclusive set 261226-182950-b820af and read 261226-182952-b04ef4 (--after prepare, --slot, 10 min each: the tool caps exclusive at 10 min and a --long job proves no criterion, so the quest's 30-minute figure is not reachable; 100k/500k cases ran 88-115 s).
- Prepare 2c905b done (load 357.3 s, agent 14.4 s, store 135,030,981 B). Set b820af failed: `detent-authority --daemonize` bounds startup at 30 s and the 5M clone needs ~50 s. Fix (harness only): the authority and agent run in the foreground (patch saved earlier by the user-paths contributor, without its delivery-heap hunk). Read b04ef4 still running at the old code: its numbers are valid for reads (reads never start the authority); rerun at head if brief does not count it.
- Smoke of the harness change at 20,000 knobs (light), then set at 5M exclusive.
- Smoke 9db06f passed (20,000 knobs: set p50 168.5 ms, as before). Read b04ef4 finished but quiet invalidated it (CPU speed limit 76% at 18:44:56, exit 124): rerun. Set/read 5M resubmitted at the foreground harness commit.
- Jobs: set 261226-184833-b573ff, read 261226-184836-0a63f5 (exclusive, 10 min, 1 retry; A1).
- Jobs b573ff/0a63f5 passed but were submitted without --inputs, so their identity is the whole tree and the page/artifact commit made them "other code". Resubmitted with --inputs: set 261226-190023-94e198, read 261226-190025-a1ec3c (A1). First-run numbers are already in the page and artifact; after these finish, replace them with these jobs' numbers, then `campaign verify` for A4.

## Next

1. Submit set/read 5M exclusive jobs --after the prepare; wait; if a case exceeds 30 min, split it or state the limit (quest Decisions).
2. Artifact benchmarks/user-paths-2026-12-26.json gets the 5M rows (or a new dated file), then the page.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | set 261226-190023-94e198, read 261226-190025-a1ec3c (exclusive, `--inputs`, 5 repetitions, prepare 261226-182917-2c905b); earlier identical runs b573ff/0a63f5 are in the artifact's notes |
| A2 [artifact] | `benchmarks/user-paths-2026-12-26.json`: "3945ceb382b43440f68803371b86a861a0bce4b7" (host, commit, jobs 190023-94e198 and 190025-a1ec3c, prepare 182917-2c905b) |
| A3 [artifact] | `site/src/content/docs/benchmarks.md`: "5,000,000" (every table; the missing-rows paragraph is removed) |
| A4 | suite and Docs workflow: submitted after this commit |

Other jobs: set b820af failed (`--daemonize` bounds startup at 30 s; harness now runs the authority in the foreground); read b04ef4 invalidated by quiet (CPU speed limit 76%, exit 124); smoke 9db06f passed; b573ff/0a63f5 passed but without `--inputs` (identity = whole tree).

## Result

5M rows added to site/src/content/docs/benchmarks.md and benchmarks/user-paths-2026-12-26.json. `detent set` 169.1 ms p50; HTTP 15.8 tx/s (1 producer), 96.5 tx/s (64); first read cached 0.48-0.53 ms, uncached 2.8-3.3 ms (10 major faults), `detent get` 8.6 / 10.8 ms; warm hot 402-546 ns, scattered 888-1,140 ns; agent store 135 MB, authority 4.8 GB RSS after the set run, 357 s load, 14.4 s agent start, 61 s authority start.

## Rulings I made

- Harness change (the quest allows harness edits): `Sandbox.authority()` and the agent start in the foreground, because `detent-authority --daemonize` bounds startup at 30 s and the 5M clone needs about 61 s. Only the 5M cases need it; the 100k and 500k rows ran with --daemonize at 1514a971.
- The exclusive cap is 10 minutes in the tool (a --long job proves no criterion), so each 5M case ran in a 10-minute job (set 3.1 min, read 1.9 min measured).
- Used the second pair of runs on the page (they count at head); the first pair is cited in the artifact notes.
