# crossing-dials: Crossing dials settle to one link at both ends in every order (D271)

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status crossing-dials`.

## Outcome

consensus implements D271 (docs/design/crossing-dials.md's D1, consensus:4116748): the higher node answers a lower node's crossing dial only once its own dial has its answer, refusing at its deadline, except a link that moves at once; adopt never clears `offered`. Every order in the note's table ends with one link at both ends and no abort, rows 6, 7, 10 and 13 included. No hello byte or flag changes on the wire.

## Acceptance criteria

- A1 links_test gains one deterministic case per defect row of the note (6 F1, 7 F2, 10, 13), each checking the established, failed and refused counts at both ends by value; each passes at the landed code and fails at a mutant with links.h at consensus:4116748 (fails-without jobs).
- A2 test/transport/crossing_dials_model.py (the design's exhaustive model) runs as a ctest and passes: 0 violating orders under the implemented rule; it fails at a model mutant that clears `offered` at adopt.
- A3 rotate_test stream-both and held-caller/held-server, links_test and peers_test pass 20 of 20 under TSan on this Mac at the landed code.
- A4 The suite check passes at the landed code, and branch CI is green on every leg that runs.
- A5 [artifact] `docs/mechanisms/host-connection.md`: "crossing"

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead: D271, 2026-12-27. High risk: link establishment concurrency; one correctness review before landing.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>
