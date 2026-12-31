# hunt-authority-routes-one-place: The authority's route list lives in one place

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-authority-routes-one-place`.

## Outcome

The authority names its routes once: today the list lives in three places (create_extension's 404 list at service.cc:263, the dispatcher, and prepare), and prepare's last 404 branch (service.cc:401) is unreachable (api-unprefixed correctness review C3, Detent:bc424f98). One table serves create_extension, the dispatcher and prepare; every status a caller sees is unchanged. The relay's 404-versus-401 difference (C2) is out of scope: the relay is in operator-input-doors' file set.

## Acceptance criteria

- A1 A test sends every route the authority serves, plus one unknown path, without credentials, and checks each status and error body by value (unknown: 404 unknown_endpoint before authentication; known: today's status): the suite job, passing at the head and, unchanged, at main (behavior preserved).
- A2 The route names appear once in service.cc (one table the three users read) and the unreachable branch is gone [artifact]: `src/detent_authority/service.cc`.
- A3 The Detent suite passes, and CI on every leg.

## Contracts

None.

## Decisions

Lead, 2026-12-31: hunt row 44, verified present at main (service.cc:263-268, :401). Low risk: a behavior-preserving refactor; any status change is out of scope and goes under Blocked on.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>
