# hunt-relay-drop: Does an agent behind a relay learn of a namespace drop?

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-relay-drop`.

## Outcome

A verdict, by a probe, on hunt.md's last row: an agent behind a relay may never learn of a
namespace drop (src/detent_relay/namespace_relay.cc:389, rc4-restore-design round 5 note). If it
does not learn, the quest adds the failing test and stops (the fix becomes its own quest); if it
does, the row is closed with the probe.

## Acceptance criteria

- A1 A probe job on main: an authority, a relay and an agent behind it; a namespace is dropped at
  the authority; the probe prints what the agent serves for it after the relay's next sync, by
  value: a job.
- A2 [artifact] The journal's Result names the verdict and, if the drop is missed, the test that
  fails at main (committed, marked expected-failure only if the suite would otherwise go red: the
  lead decides).

## Contracts

Tests and probes only.

## Decisions

Lead, 2027-01-01: exploration; low risk, the lead reads the result.

## May land early

None.
