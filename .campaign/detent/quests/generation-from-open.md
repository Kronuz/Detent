# generation-from-open: Every test client sends the generation its open answered

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status generation-from-open`.

## Outcome

Under D262 a session's generation is whatever its open answered. The clients that cli-set's sweep
found outside its file set (msg-1507) keep the generation their open answered, instead of sending
1, which holds only while they open the authority's one producer:

1. bench/idle-wakeups/pair.py:291-298 keeps `self.generation`, and its callers
   tests/detent_relay/test_relay_seal_missing.py:201, test_relay_seal_stamp.py:139 and
   test_relay_idle.py:60 use it, and so do bench/idle-wakeups/seal_window.py:149 and
   relay_latency.py:92 (cli-set design N18).
2. tests/detent_relay/test_relay_follower_trailing.cc:223-229.
3. tests/detent_delivery/test_managed_process.sh:90-92, 138, 144, 183-206 (the founding check that
   greps generation 1 on a fresh authority may stay).
4. tests/detent_relay/test_relay_chain.cc:45, if it opens through the service; a state-level
   command that sets its own generation is not this class. Say which in the journal.
5. docs/SCALE_TARGETS.md:52 budgets 185 bytes per producer, not 177 (cli-set design N16).

## Acceptance criteria

- A1 Each site sends the generation its open answered: each changed test passes with the authority opened by a second producer first, so the generation is not 1. One job per changed test, plus a fails-without at the old line for site 1.
- A2 [artifact] docs/SCALE_TARGETS.md: "185"
- A3 The suite passes: the suite check.
- A4 [ci] CI green at the landed commit.

## Contracts

None.

## Decisions

D262, D263 (lead).

## May land early

None.

## Tasks

None: one contributor (maintenance, economical, medium).
