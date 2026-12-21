# relay-write-retry: Relay test harness: churn writes never repeat a value, so `applied` is always expected

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status relay-write-retry`.

## Outcome

The relay test harness's `Run.churn()` (tests/detent_relay/test_relay_service.py) writes a value no earlier write of the run gave that key, so its strict `status == applied` check holds whatever salts callers pass. Today the value is `step*7+salt` on key `k{(step+salt)%5}`: test_relay_read_lease's `behind()` writes salts 200+w with w unbounded, and `stopped()` starts at salt 301, so when `behind()` reaches 101 writes (CI macOS arm64 logged "under 101 writes" at rc5-freeze's d8191bd5 and faf14718) `stopped()`'s first write repeats key k1's value 301 and the authority answers `no_change` by design (src/detent_authority/state.cc:383-385). A resend never answers `no_change` (state.cc:293-303 returns the retained receipt), so `write()`'s resend is not the cause (contributor's finding, Detent:68ea48ae).

## Acceptance criteria

- A1 A churn run whose salt ranges overlap (the read-lease shape: 101+ writes at salts 200+w, then salt 301) gets `applied` for every write: a new test (tests/detent_relay/test_relay_write_retry* or a case in an existing relay test) with a fails-without job at the code before the fix that fails with `no_change`.
- A2 The class: every `churn()` caller and every other harness writer that derives values from a caller's salt is listed in the journal with file:line; each writes run-unique values through the one fixed path, and no caller's check is loosened (D152).
- A3 A mutant restoring `step*7+salt` is killed by A1's test (--fails-without).
- A4 The suite passes at the landed code (a job tagged --for A4).
- A5 [ci] CI is green at the landed commit, macOS arm64 included.

## Contracts

None: test harness only.

## Decisions

- Lead (2026-12-17): pulled into the Release milestone ahead of D193's hold (D234) because rc5-freeze's CI is red on this harness defect.
- Lead (2026-12-17, the contributor's finding): the cause is a value collision in `churn()`, not `write()`'s resend; option A (run-unique values, e.g. from `self.sequence`) replaces the read-back design. Any golden or expectation that depends on churn's values moves with it, cited in the journal.

## May land early

None.

## Tasks

One contributor: implementation, sonnet, medium.
