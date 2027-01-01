# hunt-sim-membership-oracle: journal

State: waiting on jobs 261229-231341-0eb1d8 (A1/A2 head) 261229-231344-7c7c64 261229-231347-3701e8 (A2 mutants) 261229-231349-1a688d (suite) 261229-231351-63a614 (A3 strict head, pairs with base 261229-223838-9be1bd real 31.66 s)
Quest: .campaign/detent/quests/hunt-sim-membership-oracle.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- consensus:f9f3a19 (test/simulation_test.cc; round 1, review CHANGES): check_committed_memberships also compares a node at its base with the group's configuration (newest memberships_ entry at or below the base, else founding). Mutant refs/mutants/hunt-sim-membership-oracle/install-keeps-base = consensus:478313f (core_log.h, head + the fault).

## Next

1. Jobs queued behind 45 (A1/A3 261229-190506-37749c, A2 fails-without 261229-190512-5833f5, suite 261229-190518-c06349; baseline 261229-190449-1884ac passed: 2000x10000 sim, run 76 s). Read each log whole when ended; A3 needs head run time <= 1.2x 76 s and seed counts; paste `campaign brief` table; write Result.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

## Round 2 (review F1-F5)

- Code consensus:040c896: check_committed_memberships runs at the end of every quiet_round (heal's forced installs) and at heal's end, with check_memberships; the base's configuration (core membership_at(base), limits resolved by carry-forward as the Core inherits them) is compared with the group's at every check (F3, F4), not only when no config lies above. Journal F5 corrected above.
- Mutants: install-keeps-base consensus:b30fa5b (core stale, durable right: killed by the core-against-durable check, once it runs in heal); keep-durable consensus:e648b75 (core and durable both stale: killed by the group check). Refs refs/mutants/hunt-sim-membership-oracle/{install-keeps-base,keep-durable}.
- Class: committed membership checked at every state a node reaches. Sites: heal rounds, heal end, base under newer config, limits.

## Rulings I made (round 2)

- Lead msg: a failing limits compare is never loosened (D152). Attribute it from the whole log first: a node whose resolved limits differ from the group's is a real defect (stop, Blocked on); a carry-forward in group_membership_at that differs from Core's limits_at is fixed to match Core's rule, with a case showing both agree.

## Next (round 2, after lead msg)

1. A2 met (185260, f02691), cc49e7 and 51eee2 passed; cc49e7 took 96.4 s vs 76 s light (1.27x). Strict pair queued: base 2f17ac, head a14bf1. Compare run times (read logs whole).
2. If head > 1.2x base: compute group_membership_at once per commit index (cache keyed by index, invalidated when memberships_ grows) without checking less; rerun the pair.
3. Paste `campaign brief` Evidence table, write Result, commit State ready to land.

## A3 correction

The 33.8/39.5 s above came from job began/ended stamps and the lead found they include the build; not A3's number. Pair resubmitted with `/usr/bin/time -p`: base 261229-223838-9be1bd, head 261229-223848-3bff54; read `real` in each log. If head > 1.2x base, cache group_membership_at per commit index (without checking less) and rerun. Fill the A3 row from those logs. Evidence rows: A1 cc49e7; A2 185260 + f02691 (fail without) + 3599db (head passes); A4 51eee2 + CI.

## Round 2b (A3 over 1.2x)

Strict pair with /usr/bin/time -p at 040c896: base 9be1bd real 31.66 s, head 3bff54 real 38.33 s = 1.21x (over). Fix consensus:bd4820c: group_membership_at caches per index until a configuration is recorded (same checks). Mutants recut on it: install-keeps-base consensus:0e5a0fc, keep-durable consensus:adf3775. Round 2 jobs at 040c896 are superseded; the base run 9be1bd still counts for the pair.
