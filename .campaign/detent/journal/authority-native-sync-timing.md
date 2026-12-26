# authority-native-sync-timing: journal

State: waiting on jobs 261226-131959-ffc7f2 (A2 x24), 261226-140652-60574f (A1 fails-without at mutant f000b86f on head, pin c4d6fab), 261226-132008-9aa037 (A4 suite); CI is A1's Linux proof. 261226-132004-b1901b is invalid (built the mutant on the downgraded pin): replaced. Read 60574f's log for restart_wake's own FAIL line before citing it.
Quest: .campaign/detent/quests/authority-native-sync-timing.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 0a2929f5: slot_timer<Slot,Queue> replaces slot_fsync/fcntl/fdatasync (service_runtime.cc); run==call on the owner's thread = owner sync, else job_sync(Queue); it chains to the default seam's timer (the test's probe, as default_seam() calls chain to the test's calls). completion pinned at main head 9289796 (contains c81a601). AUTHORITY_READINESS.md: one rule. restart_wake: probe_timer counts queued start/end; the default pass must see >0 and equal counts when io_uring/aio ran.
- Mutant (drops time_syncs): 5dd0a563 on branch mutant/authority-native-sync-timing-drop.

## Next

1. Read the probe; then State "ready for review", submit A2 (x24 light), A1 fails-without at 5dd0a563, verify --for A4; push; CI is A1's Linux proof.
2. Pin-check (tools/check_pins.py) FAILS: journal, consensus, faultlab at their pins declare completion c4d6fab. See Blocked on.

## Blocked on

Resolved (lead): pin stays c4d6fab; pin-check passes. Was: pin-check (CI job) fails with completion at 9289796: the manifest's journal (9e507b4), consensus and faultlab declare completion c4d6fab, and the check never loosens (D152). Those libraries need a revision declaring a completion at or after c81a601, then manifest bumps (outside my files). Options: (a) lead bumps those three libraries' completion pins in their repos and I move their manifest pins here; (b) land after a pin-wave quest. Recommend (a). Note: completion main does not contain c4d6fab (diverged line), so the move is not a fast-forward of the old pin.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
