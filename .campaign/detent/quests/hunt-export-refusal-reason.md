# hunt-export-refusal-reason: A frames export stopped on a limit names its reason in both logs

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-export-refusal-reason`.

## Outcome

When the authority stops a frames export on a limit (`std::length_error` caught at
src/detent_authority/service_runtime.cc:1517-1519 at Detent:37ab342f, counted as
`distribution_export_limits`, answered 503 `distribution_unavailable` or an abandoned stream),
the authority's log names which limit stopped it and for which session or namespace, and the
agent's log names what the authority answered (status and error, or the cut stream) instead of
only `distribution session reset: unavailable` (src/detent_delivery/client.cc:89). Hunt row
"The agent retries a frames export the authority refuses deterministically" (agent-start-at-scale,
job 261226-144517-e4a8ab: 13 of 13 sessions): today an operator sees the agent retry forever with
no cause anywhere.

## Acceptance criteria

- A1 A test drives an export past a limit (an injected small limit, not load) and checks by value
  that the authority's log line names the limit and the session or namespace: the suite at the
  head, and a `--fails-without --commit` job at a mutant without the log line.
- A2 A test checks by value that the agent's log line for that refusal carries the authority's
  status and error (or names a cut stream), not only `unavailable`: the suite at the head, and a
  `--fails-without --commit` job at a mutant that drops it.
- A3 Nothing else changes (D152): the wire answer, the metrics counters and the agent's retry
  behavior are as before; existing frames and coordinator tests pass unchanged.
- A4 [ci] CI is green at the head.

## Contracts

No wire or storage change: the 503 body, the metrics and the retry policy stay. A fix that needs a
new error code or response field is an owner decision: stop and write it under Blocked on with a
recommendation.

## Decisions

Lead, 2027-01-01: logs first. Whether a deterministic refusal should stop the retry (a narrowing of
behavior) or carry a distinct wire error is the owner's; this quest makes the cause visible so
that decision has evidence. One correctness review, whose questions: is each log line bounded (no
per-frame flood on a retry loop); is the reason exact for each limit that throws `length_error`;
does anything on the export path change besides logging.

## May land early

None.
