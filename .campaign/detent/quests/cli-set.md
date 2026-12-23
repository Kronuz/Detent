# cli-set: detent set: the producer command, its state file through the door

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status cli-set`.

## Outcome

`detent set` publishes a value (C4, D5, D241): its state file reached through the door's provisioning call and created relative to its descriptor, `producer_path` and `DETENT_PRODUCER_CONFIG`, exactly-once across kills, exits 0/1/75 as the Contracts section states.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The C4 checks in the design's table, each a test (set then get reads 25, kill-retry applied once, removed S/producer, HOME unset, --system as a login user and as root, the planted-S check at D5's creation): jobs tagged `--for A1`, with `--fails-without` jobs for the retry and the planted-S check.
- A2 `detent get`'s wall time before and after, `quiet exclusive`, with its spread: a job tagged `--for A2`.
- A3 The suite passes: the suite check.
- A4 Every operator input or exit this quest adds has its row in rc5-operator-values' by-value table and the candidate goldens, and the door census (D242) rerun at the landed code differs from main's only by those rows: the release golden job and the census job, tagged `--for A4`.
- A5 [ci] CI is green at the landed commit.

## Contracts

Consumes detent:state-door.

## Decisions

Design: docs/design/quickstart-zero-config.md (landed at Detent:62d011b4), Changes table and its checks; rulings D238-D243. The architecture review .campaign/detent/reviews/quickstart-zero-config-architecture.md (Detent:cd66f8f0) explains R1 and R2.

Lead, 2026-12-23 (converge): ruling: D253: the class is a kept request that can never get a terminal answer. It ends by (1) http's server delivering every early refusal (quest http-early-reply-drain), (2) the producer's own bound at the default request_bytes before saving, and (3) one classification table in producer.cc, where every received 4xx refusal clears. Sites: producer.cc's status classification and its write-error path; the 600 KB founded-authority test and a reset-mode Endpoint test pin them.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-23 (converge): ruling: D255, per the architecture review (Detent:4f8ebf8c): no HTTP code clears or keeps a request; after a 4xx without a status the producer asks POST /result for (generation, sequence) and acts on its status; a request is kept only when /result gives no status; /open keeps its nonce. D252 and D253 (1)-(2) stand. Sites: without_status's 4xx branches and producer-state.md's Answers table; the probe's five cases become test_set cases with three mutants.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-23 (converge): ruling: D258, per the architecture review (Detent:1de66c48), probes 261223-130533-bf97f2 and 261223-130656-6cc1ff: D256 and D257 stand. A request's identity is its body's bytes at (producer, generation, sequence); a resend in other bytes is identity_conflict, and exactly once rests on the sequence. A diverged status (identity_conflict, and unknown_session after a new producer name) clears the session as well as the request, so the remedy works (producer.cc:531, 541, 572). producer-state.md says both, and that /result's out_of_order is a read, not a fence (consensus core.h:1271). test_set adds kept_carried, same_bytes and remedy, with one mutant per case. The rest of the evidence is resubmitted at the new head. The unread canonical digest (state_codec.cc:511-520) is removed by its own quest; a per-request salt for identical bytes from a restored state goes to the owner.; the count resets after a design-lens APPROVE reviewed after it.

## May land early

Tests and internal code behind them; nothing user-visible before the review.

## Tasks

None planned; one contributor.
