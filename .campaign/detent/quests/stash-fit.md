# stash-fit: Find where Kronuz/stash is a genuinely good fit, or whether to leave it available

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status stash-fit`.

## Outcome

The owner holds a verdict on Kronuz/stash with numbers (D187(4)): either a concrete use where stash
beats Kronuz/wheel and the other plausible structures (a binary or 4-ary heap, a sorted run, a
radix/bucket queue) on cost and memory, with a README that narrows stash to that use; or the
measured reason no such use exists, plus a recommendation on archiving versus leaving it available
(maintenance cost, what stays usable, what an archive breaks). `docs/design/stash-niche.md` and
`docs/design/stash-scheduler-verdict.md` already settled the uniform-key timer workload and the
users; this quest searches the shapes they left unmeasured instead of repeating them.

## Acceptance criteria

- A1 [artifact] A candidate list before any measurement, in `docs/design/stash-fit.md`: each
  workload shape stash's design (many producers, one consumer draining in key order, sparse levels
  allocated on first use, no cancel or re-arm) could plausibly win, with a real or credible user for
  each (inside the Kronuz repositories or a named external pattern: TTL expiry, retry and backoff
  schedules, delayed queues, rate-limit refill, log/event reordering by timestamp, sparse
  calendar-like timelines). It covers at least the shapes `stash-niche.md` lists as not measured:
  producers overlapping the consumer, non-uniform key distributions (clustered, bursty, mostly-near
  with a long tail), N between 1,000 and 1,000,000, a consumer that waits on `next()` and a wake,
  more than 14 producers, and the sparse wide-horizon region where stash already measured ahead.
- A2 Each shortlisted shape is measured exclusive (each job at most 10 minutes) against Kronuz/wheel
  and at least one non-wheel baseline, with an A/A band, cost per key (insert and drain) and memory
  per key, reusing `docs/design/async-drivers-bench/` pieces; `stash_fit.sh --smoke` passes as the
  gate.
- A3 [artifact] `docs/design/stash-fit.md` "Verdict": per shape, win or loss with ratios against
  the band; a use counts only if stash wins it on cost at every producer count measured and its
  memory is within 1.5x of the best alternative, or the doc says plainly what trade it buys and for
  whom.
- A4 [artifact] A recommendation for the owner in the same doc: keep (with the README narrowed to
  the won use), leave available unarchived with a "superseded by wheel for timers" note, or archive;
  with the maintenance cost of each (pins, CI, issues) and what each breaks.

## Contracts

None: a study. Kronuz/stash and Kronuz/wheel are read at named commits and not changed.

## Decisions

Owner, 2026-12-07 (D187(4)): don't archive stash yet; find where it could be a really good fit, or
whether leaving it available is worth it. Kronuz/scheduler is held unarchived with it until the
owner says otherwise. Lead: shapes first (A1), then measure only the shortlist.

## May land early

A1's candidate list, as a docs-only commit.

## Tasks

None: one exploration contributor.
