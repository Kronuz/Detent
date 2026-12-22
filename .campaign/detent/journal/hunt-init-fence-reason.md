# hunt-init-fence-reason: journal

State: waiting on jobs 261222-132418-2b2a5d 261222-132424-4f6b9e
Quest: .campaign/detent/quests/hunt-init-fence-reason.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix committed (51f34ab5): init loop keeps the drained actions and passes them to fence_reason (service_runtime.cc:1034). New test tests/detent_authority/test_init_fence.cc (Service under RLIMIT_FSIZE); probing which limit reaches the init-loop fence deterministically.
- Probes 261222-125237-76c07b / 261222-130530-712e98: RLIMIT_FSIZE 64 and 100 reach "initialization fenced: storage fenced outside worker"; 34/40 fail earlier (journal write), >=150 start. Test pins 64 and 100. Mutant patch tests/detent_authority/test_init_fence_mutant_discard.patch reverts the fix.
- A1 mutant 261222-130614-0f6151 exit 1 (fails without the fix: holds). Suite 261222-130617-270f3c failed only test_system_agent_build_sites (relay pages count, unrelated); probe at base 261222-132418-2b2a5d; suite rerun 261222-132424-4f6b9e.
- A2 sweep (service_runtime.cc, loops that take actions): see table under Evidence.

## Next

1. Pick the limit the probe shows reaches "initialization fenced: <reason>"; hardcode it; run the test plus a --fails-without at 3eba3f9d (base) for A1; verify A3.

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
| A2 | sweep below |

A2 sweep, loops that drain actions (file src/detent_authority/service_runtime.cc):

| Site | Drains before the fence check? | Verdict |
|---|---|---|
| :1034 init loop (take_network_actions) | yes (discarded) | the defect; fixed, covered by test_authority_init_fence |
| :1055 and :1069 replay loop and its post-check | no drain in the loop; fence_reason sees the queued Fenced | keeps the reason (freebsd-storage-policy) |
| :1140 running service loop | drains, but stores Fenced's reason in worker_fence before the check at :1231 | keeps the reason |
| :82 fence_reason | takes actions itself, then runs the worker turn | keeps the reason |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
