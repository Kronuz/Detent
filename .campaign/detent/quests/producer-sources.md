# producer-sources: detent set reads producer_path from its three sources; detent get finds its agent like set

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status producer-sources`.

## Outcome

Two owner decisions land after cli-set:

- D260: `detent set` reads `producer_path` only from `--config`, `--system`'s file or the user
  file. A user with no detent-agent.json of their own uses their own founded/producer.json, never
  the system file's 0600 credential (cli-set correctness N6, probe 261223-051946-5ad7b2).
- D261: `detent get` starts the detent-agent beside its own executable, exactly as `detent set`
  does (D252), with no argv[0] or PATH fallback. One lookup serves both commands, in one place.

## Acceptance criteria

- A1 A login user with no user config, beside a system detent-agent.json that names a 0600 producer_path, runs `detent set`, which uses their own founded/producer.json and publishes; with `--system` it uses the system file's: a test_set case checking the file used and the result, with a mutant restoring the fallback that the test kills (`--fails-without`).
- A2 `detent get` and `detent set` share one agent lookup: with a different detent-agent first on PATH and none beside the binary, both refuse and name the expected sibling path; with one beside the binary, both start it. A test checks the path started, with a mutant restoring get's PATH fallback that the test kills.
- A3 [artifact] producer-state.md and the configuration reference state both rules in present tense.
- A4 The suite passes: the suite check.
- A5 [ci] CI green at the landed commit.

## Contracts

None changes on the wire. User-visible: get no longer falls back to PATH (D261); set no longer reads the system file without --system (D260).

## Decisions

D252, D260, D261 (owner).

Lead, 2026-12-23 (converge): extended by 2 rounds: D265.

## May land early

None.

## Tasks

None: one contributor (implementation, economical, medium).
