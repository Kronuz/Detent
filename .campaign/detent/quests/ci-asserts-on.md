# ci-asserts-on: Detent's CI test jobs build with assertions on and fail on zero tests

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status ci-asserts-on`.

## Outcome

D224 in Detent's own workflows: every ctest in `ci.yml` and `tls-fixture-diagnostics.yml` takes
`--no-tests=error` (a `-R` that matches nothing fails); every gate build there is RelWithDebInfo with
`-O2 -g` C and C++ flags, so NDEBUG is off (the bindings job moves from Release). The shared matrix
(`ci.yml:17`, cpp-libraries' cmake.yml) is xapiand's change. Release artifact builds
(release-platforms, release-services) stay Release: they ship binaries, not gates.

## Acceptance criteria

- A1 The `workflows` check passes at the head and fails at main.
- A2 [ci] CI green at the landed commit.

## Contracts

None.

## Decisions

- D224 (owner, relayed): asserts on, `--no-tests=error`.

## May land early

None.

## Tasks

- T1 The edit (lead).
