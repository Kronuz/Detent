# relay-service-test-flake: journal

State: ready for review; waiting on jobs 261202-005351-c75692 261202-005355-e8a152 261202-005359-f84ad0 261202-005403-2615ac 261202-005406-e6a687 261202-005433-7c2cbd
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

Round 2 (05b3e2da, test only): A2's 5x5 job 261201-235000-e8d123 failed worker 1 run 5 at :784 again,
sync_failures 2, another cause. Its log (slot .scratch/loop-a-1-5.log): "before C" shows terms 2 and 3,
role 1 (candidate) on two voters, ready False on all three, 28 s in, with no voter stopped by the test:
an unprovoked election under load (election_min 1 s). Relay A's sync failed at the same moment (503 from
a voter). C's two sources, `gated` (closed, 503 `{"error":"not_ready"}`) and `lagging` (a proxy of the
term-1 leader), both refused: C's syncs at 40.920 (voter's 503 with its authority hint) and 41.123
(gated's body, after lagging refused first) fail; its third sync at 43.657 is ready.
- The relay is to contract: a 503 moves to the next source (RELAY.md `upstreams`; relay-mirror-wait.md
  "a refusal (503, 403): reads past that source ... a failed sync backs off"; namespace_relay.hh
  UpstreamBehind). When every source refuses, the sync fails and counts; A5's `failing("d", 2)` relies on
  that count. Not counting it would hide a relay that has no live source.
- The test's "a source that refused" is `gated` alone; its precondition is a voter that answers behind
  it. The test assumed it from "A is ready", which says nothing of the voters' state at C's start.
- Tally of 100 runs' before/after-C diagnoses in the slot: 85 term 1, 14 term 3 (startup split votes,
  settled), 1 in an election (this failure); no term changed between before and after C.
Fix (test race): `start_c()` waits until every voter is ready at one term (`settled()`), makes both
proxies of the current leader, starts C. `lagging` counts the voter's own 503 `not_ready` answers
(`refused`); an attempt in which the voter refused is void (it tests nothing of C), and C restarts from
an empty mirror, up to 3 attempts. The check `sync_failures == 0` stays exact (D152) on the attempt
whose voter answered; a sync failure with the voter answering still fails it.
Probe: RELAY_SERVICE_ELECTION_BEFORE_C=1 stops the leader 2.5 s (past election_max) after `settled()`
and resumes it as C starts; the returned voter refuses (absence rule) through C's first syncs. Local, on
the slot's build at 98e640a8 (src unchanged since): at the fix, attempt 1 void (refused 4,
sync_failures 4), attempt 2 passes, the whole test passes; at mutant
tests/detent_relay/test_relay_service_mutant_void_fails.patch (never void) it fails at :784 with
sync_failures 4.

## Next

0. Round 2 evidence at 05b3e2da: A2 two 5x5 loops; A1 the probe at the fix and at the void mutant;
   A3 `campaign verify`. Re-review of the round-2 test change.
1. When they pass: Result and Evidence; CI on the push.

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
| A1 | Round 2 (:784 second cause, election as C starts): probe at the fix 261202-005359-f84ad0; test_http_upstream rerun 261202-005433-7c2cbd; fails-without at the never-void mutant 261202-005403-2615ac. Round 1: :784 relay defect: test_http_upstream 261201-220222-c866c1; fails-without at mutant d52af87f 261201-220224-f2d5e1. :818 test-policy cause (alpha 8 gives no base once enabling precedes the first write): fails-without at mutant f15578bd 261201-220226-7496ef (fails with "the layouts reach only"); the fixed test passes in A2. Causes: repro job 261201-204127-cab26f (:784, relay-c.log 404) and the local probes under Doing |
| A2 | 261202-005351-c75692, 261202-005355-e8a152 (two 5 parallel loops x 5 = 50 runs, at 05b3e2da's code) |
| A3 | suite 261202-005406-e6a687; CI on the pushed branch |

Other jobs: 261201-235000-e8d123 failed 1 of 25 at :784 (an election as C started; fixed by 05b3e2da), 261201-235003-a55a33 passed 25 of 25, both at 98e640a8; 261201-220228-258d94 timed out (46 of 46 completed passed); 261201-220243-a4912c failed only test_authority_restart_wake (outside this diff, review G2). 261201-204127-cab26f failed on :784 (the 404, fixed by 450fa2ed), 28 of 32 runs passed; 261201-204748-2d6ee8 cancelled (superseded by c866c1).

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
- Round 2: the relay counts a sync failed when every source refuses (contract, and A5 checks it), so
  :784's second cause is the test's. An attempt of C is void on a witness (the voter's own 503 through
  `lagging`), not on its outcome, so a failure with the voter answering is never retried away. Three
  attempts bound it; one run in 100 met an election there.
- The probe knob lives in the test (env RELAY_SERVICE_ELECTION_BEFORE_C, off by default): the
  fails-without needs a voter that refuses as C starts, which no plain run makes on demand.
