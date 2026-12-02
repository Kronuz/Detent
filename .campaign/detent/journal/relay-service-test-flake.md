# relay-service-test-flake: journal

State: waiting on jobs 261201-220222-c866c1 261201-220224-f2d5e1 261201-220226-7496ef 261201-220228-258d94 261201-220243-a4912c
Quest: .campaign/detent/quests/relay-service-test-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code is done (e039c65c test, 450fa2ed relay, mutants d52af87f, f15578bd); jobs below prove it.

:784 (`relay C failed a sync ... sync_failures 1`), cause confirmed by repro job 261201-204127-cab26f (28 of 32
runs passed at dd59515d; run 5 of worker 1 failed): relay-c.log "mirror sync failed: /v2/history/file answered
404 {not_found}", all three voters at term 1, committed 17 = applied 17 (no election). The voter sealed between
C's layouts read and its file read; its current layout no longer names the file, and the 404 was an
UpstreamUnavailable. Fix 450fa2ed (HttpUpstream::fetch throws UpstreamMoved on 404, the sync re-reads the
layouts, up to its 3 attempts; the relay's contract, namespace-s8.md:76). Test: test_http_upstream `moved`.

:818 (`the layouts reach only {block, section}`): the first hypothesis (ddd033cf, wait for positions before the
first write) was backwards. Local probes at ddd033cf (build at .scratch/build, test run alone, machine at load ~9):
- With `positioned()`: 7 of 7 runs fail :818 (no pause, and a 1.4 s sleep after one churn write at 6 points);
  the dump shows seals exactly every 3 transactions (committed 42 = noop + enable + open + 39 writes; layout
  files only block and section, no base).
- Without it (`positioned()` skipped): 4 of 4 pass.
So the test needs a base file in the layouts, and with alpha 8 (L = 2 live, cost cut at younger >= 8 live) no
cut fires in 39 writes: the only bases in a passing run are the enabling entry's first bases (seal 0, "every
namespace present", namespace-delivery.md D6 "Every input is replicated" 5), which exist for the namespaces
written before the enabling entry applies. A voter enables positions once its history is ready, so the first
write races it: writes before it give first bases (pass); enabling first gives none (fail :818). Under suite
load the race goes the other way more often.
Fix (e039c65c): alpha 1 (alpha_num 1, alpha_den 1) so a cost cut makes a base within the run; the
`positioned()` wait stays so every run takes the same path. Local runs at alpha 1 with the wait: pause none and
1.4 s pauses at churn steps 0:4, 0:7, 1:3, 1:14, 1:20: 6 of 6 pass (an idle seal, seal_after 1 s, adds a seal
and still reaches all three kinds); alpha 2: pass; alpha 1/2: 'base','block' (no section); alpha 4 and alpha 8 with
cap 1: fail (no base). Mutant f15578bd restores alpha 8: fails every run with the wait.

## Next

0. Waiting on the jobs in State; when they pass, fill Result.
1. Submitted: A1 test_http_upstream plain + fails-without (d52af87f) and
   test_relay_service fails-without (f15578bd); A2 the 50-run loop; A3 the suite via `campaign verify`.
2. When they pass: Result and Evidence, answer the lead; CI on the push.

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
| A1 | :784 relay defect: test_http_upstream 261201-220222-c866c1; fails-without at mutant d52af87f 261201-220224-f2d5e1. :818 test-policy cause (alpha 8 gives no base once enabling precedes the first write): fails-without at mutant f15578bd 261201-220226-7496ef (fails with "the layouts reach only"); the fixed test passes in A2. Causes: repro job 261201-204127-cab26f (:784, relay-c.log 404) and the local probes under Doing |
| A2 | 261201-220228-258d94 (5 parallel loops x 10 = 50 runs) |
| A3 | suite 261201-220243-a4912c; CI on the pushed branch |

Other jobs: 261201-204127-cab26f failed on :784 (the 404, fixed by 450fa2ed), 28 of 32 runs passed; 261201-204748-2d6ee8 cancelled (superseded by c866c1).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The two mutant patches and test_http_upstream.cc are outside the file set (tests/detent_relay/test_relay_service.py,
  src/detent_relay/**): the relay fix needs its test, and a fails-without needs the mutant beside it.
- Alpha 1, not a looser check: the `kinds` check stays exact (D152); the layout policy that decides whether a
  base exists is the test's own input. alpha_num 1 / alpha_den 1 is the design's stated starting alpha (T9).
- Kept `positioned()` (ddd033cf): it removes the enable-versus-first-write race, so every run takes one path.
