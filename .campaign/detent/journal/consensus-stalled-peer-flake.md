# consensus-stalled-peer-flake: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-stalled-peer-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix at consensus:d726a50; TEMPORARY loops reverted (consensus:f654c53, CMakeLists.txt is main's),
main merged (consensus:0e740d0, the head, pushed; CI run 46895584975).

Cause (A1). Host 1's bulk loop to node 2 held in the kernel's send (macOS x86 sosend's M_WAIT
cluster allocation, host-transport.md, Bulk loops; 3.5-5.2 s seen on CI, run 45453078372) for
5 s or more after host 2 resumes reading: host 2 receives nothing for its 5 s dead_after and ends
the Bulk link dead, so the four held calls end connection_aborted (outcome 4). Shown locally with
the SendStall hook (host 1's first 16 KB record after host 2 wakes held in SSL_write):
- held 5,200 ms: CI's exact line ("echo ... before host 2 resumed; the stopped calls NOT ok;
  pools freed: yes FAILED", outgoing 262304 as CI printed) in 9.77 s against CI's 10.12 s;
  diagnostics: host 2 woke at 4,010 ms, the held calls ended 9,220 ms after the stall, host 2
  dead 1, host 1 failed 2.
- held 4,000 ms: passes (8.3 s). Plain run: passes, 4.28 s.
The previous probe stalled-peer-worst (host 2 silent 5 s) fails with the same line but in 5.1 s:
host 1 would end the link at stalled+5 s, so CI's 10 s rules that path out; it is dropped.
Only a silence of host 1 that starts after host 2 resumes fits 10 s: 4 s stall + 5 s dead_after +
the drain. Why only beside call-full on a slow runner: that is when the cluster pool is short.

Survey and loops (before): 3% of 135 macos-x86_64 runs failed, all ~10 s; 120 looped CI runs
passed (46841767146 alone, 46854171714 beside fetch, 46862317911 in the failing sequence,
46873530363 beside 2-11 busy loops): the kernel hold is not reproducible on demand.

## Next

1. Read A1's jobs (8acb49 at the head, 3e5ba0 the control) and CI run 46895584975 at the head.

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
| A1 | 261202-050522-8acb49 (stalled-peer 3x at the head); 261202-050525-3e5ba0 (fails-without at mutant consensus:466a1a3, the default 5 s dead_after); cause in Doing |
| A2 | `ci:macos-x86_64` at the landed commit; the 30-run loop: CI run 46887534487 at consensus:d726a50 (the fix on the TEMPORARY busy-loop commit), macos-x86_64 job 143482608352: stalled-peer passed 31 of 31 (the plain entry and 30 looped beside 2-11 busy loops), 10.5-15.8 s each, every run with host 1's send held 6 s; 227 of 227 tests passed |
| A3 | 261202-050530-cbe6bb (suite at the head); CI run 46895584975 at the head |

Examined: CI run 46887534487's linux-tsan failed one case, bulk-loops' stop-mid-send ("host 1's
fetch, asked again with no one to answer, ends connection_aborted: FAILED ... the fetch ended
bytes", job 143482536099). Not attributed to this quest: the diff reaches bulk-loops only by
moving SendStall's unchanged text above stalled-peer, and each case runs in its own process. Not
seen in the TSan logs of the 37 failed runs of the last 150; for the lead (a pre-existing flake
needs a job at main to prove; CI 46895584975 at the head samples it again).
Reviewer probes seen: 261202-051418-31bdc7, 261202-051421-d37888 (both exit 0).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Test race, not a transport defect: the dead rule ended a link whose peer sent nothing for
  dead_after, as designed and as fetch-dead already accepts for a held bulk loop
  (host-transport.md, Bulk loops). Making the receiver read liveness from Control would change
  that contract; not proposed.
- The fix sets the case's dead_after to 15 s (the checks unchanged, D152) and folds the hold in:
  host 1's first 16 KB record after host 2 resumes sleeps 6 s in SSL_write every run (1 s past
  dead_after's default, so the control fails on a slow runner too), and the case fails unless
  that hold fired on node 2's bulk loop. Cost: the case takes ~10.3 s instead of ~4.3 s.
- Mutant stalled-peer-default-dead (consensus:466a1a3, ref refs/mutants/stalled-peer-default-dead,
  the 15 s line removed) is a hand-made commit: test/transport/mutant_commit.py is outside the
  file set.
- Probes dropped: stalled-peer-worst (its 5.1 s failure is not CI's 10 s) and the HOLD_MS probe
  (folded into the case).
- Outside the file set, for the lead: rpc-lane.md's `stalled-peer` row (line 213) should add
  "once host 2 resumes, host 1's send held 6 s against a 15 s dead_after; control
  stalled-peer-default-dead".

<Decisions inside the quest's scope, so the reviewer can check them.>
