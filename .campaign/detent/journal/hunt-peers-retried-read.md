# hunt-peers-retried-read: journal

State: ready for review at 69ae47a (pushed to origin; every criterion met; ci pending)
Quest: .campaign/detent/quests/hunt-peers-retried-read.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Target confirmed at consensus 97f4b87 (peers_test.cc:1245). CI logs: run 52080585622 macos-x86_64 `timed_out` after 1275 ms; run 52043680604 `timed_out` after 3975 ms; both 0 bytes, fetch_deadline 1 s. The linux-tsan leg of 52080585622 fails another line (1618, late_append), not this one.
- Idle, this x86_64 mac: the retried 2 MiB fetch takes 24 ms (job a546c8); under 8/24/48 parallel copies mean 35/47/102 ms, max 546 ms, no failure. Throughput alone does not reach 1 s.
- Knobs (job 11d805): PEERS_RETRY_LAG_MS>=1100 reproduces CI's signature exactly (error 60 timed_out, ~1115 ms, 1245); lag<=900 passes. PEERS_THAW_LAG_MS>=1100 fails differently (error 57 not_connected after 0 ms: stalled's second deadline closed the bulk lane, find() skips a closing lane); not CI's signature.
- Cause: the fetch deadline is wall time (peers.h await_reply, timer.expires_after(fetch_deadline), 97f4b87:peers.h:368-385). The macOS x86_64 CI VM stops the process for 0.3-4 s (consensus-fetch-macos journal, D98/D100/D102; the main() comment at peers_test.cc:1661). A stop that spans the retry fires the 1 s timer before the reactor reads the reply the peer sent in time: fail(timed_out). 1275 ms and 3975 ms are the stops' ends. Not a peers.h wrong answer to the retry, not the test racing its thaw: a late deadline blames a peer that delivered.
- Fix (4c3530e, peers.h only): await_reply extends a deadline that fires late by its lateness (<= fetch_deadline), once per stage; the 38f2022 rule of the dropped consensus-fetch-macos branch, for the fetch lane only. Probe d0870d at the fix: PEERS_RETRY_LAG_MS 1005/1020/1100/1500/3000 each 3 of 3 pass (1029/1049/1132/1527/3026 ms), whole binary 3 of 3.
- Test (69ae47a): scenario `fetch-retry-stop` = fetch-failures with the 1.1 s lag forced, in every default run and by name. No check changed (D152).
- Mutant commit a87aca5 (refs/mutants/no-extension, local only): the fix with peers.h at 97f4b87's; the fails-without job runs the new scenario there.

## Next

1. Read the four jobs; fill Evidence from `campaign brief`; write the Result. Lead: decide whether to land (see Rulings: scope of the extension, and D102's note that today's Peers is being replaced).

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261227-054401-3062d1 (builds consensus:97f4b87 and runs PEERS_RETRY_LAG_MS=1100 x20: aborts at peers_test.cc:1245 with CI's signature, error 60 timed_out, 0 bytes, about 1110 ms). Cause: peers.h:368-385 (await_reply's wall-clock fetch_deadline timer under a process stop), Result. Same at 97f4b87 by 261227-053441-80d019 (20 of 20; fails-without). Superseded: 261227-050748-effed6 (script exited 0), 261227-054042-6357c4 (ran at the wrong commit). |
| A2 | 261227-050742-523df6 (fix 69ae47a, `fetch-retry-stop` x20: 0 of 20 fail); fails without: 261227-050745-f2160d (the same at a87aca5, peers.h at 97f4b87's: 20 of 20 fail) |
| A3 | 261227-050754-90a06c (suite at 69ae47a: 100% of 248 tests passed) |

Other jobs: 261227-044701-fd1dbb (fetch-failures x20 at main, light load: 20 of 20 pass, so no stop, no failure), 11d805 (knob matrix), a546c8 (retry time idle and under load), d0870d (fix probe: lags 1005 to 3000 pass). ci on macos-x86_64 is the only place the real stops happen.

Lead jobs: 261227-063853-f184f7 (consensus_transport_groups_rotate-held x20 at 69ae47a: 20 of 20 pass; CI attempt 1's linux-x86_64-clang abort at groups_test_rotate.cc:122 did not recur, and attempt 2 passed it); 261227-063854-90d220 failed in setup (its script cd'd into a ref that had no build tree), so it says nothing about the base. CI run 52103928115 attempt 2 at 69ae47a: every leg green, consensus_transport_peers included on macos-x86_64 and linux-tsan; macos-arm64 never ran ("not acquired by Runner of type hosted even after multiple attempts", GitHub capacity).

## Result

Cause: not a wrong answer to the retry and not a thaw race. The retried fetch's 1 s fetch_deadline is a wall-clock timer (peers.h await_reply), and the macOS x86_64 CI VM stops the process for 0.3-4 s (the stops D98/D100/D102 and consensus-fetch-macos measured). A stop that spans the retry fires the timer before the reactor reads the reply the peer sent in time, so it fails `timed_out` with 0 bytes: CI's 1275 ms and 3975 ms. Reproduced locally by PEERS_RETRY_LAG_MS=1100 (CI's signature, 20 of 20 at 97f4b87); the retry takes 24 ms idle and at most 546 ms under 3x oversubscription, so load alone does not reach 1 s.

Fix (consensus 4c3530e, include/consensus/transport/peers.h): await_reply extends a deadline that fires late by its lateness, capped at fetch_deadline, once per stage. At the fix `fetch-retry-stop` (69ae47a, the same stop forced, in every default run) passes 20 of 20; at 97f4b87's peers.h it fails 20 of 20; the lag probe passes at 1005, 1020, 1100, 1500 and 3000 ms; the suite passes (248 of 248). No test check changed.

Open: the CI VM's own stops are not reproducible here, so macos-x86_64 CI is the confirming run (push needed). A stop straddling the deadline gets only the part after it; this is the 38f2022 design (dropped branch quest/detent/consensus-fetch-macos), ported for the fetch lane only. session.h lane deadlines, the dial race and the lookup wait have the same wall-clock blame and no reproducer here. Peers is the transport D102 says consensus-transport replaces: the lead decides whether to land into it. Docs: the comment on PeerOptions::fetch_deadline and await_reply; docs/mechanisms/peer-fetch.md says "fails at fetch_deadline" and is outside the quest's file set.

## Rulings I made

- The fix is the lateness rule for the fetch deadline only (await_reply); session.h's lane deadlines and the dial/lookup waits of 38f2022 are not touched: this hunt's abort is the fetch deadline, and those need their own reproducers.
- Open limit (as in consensus-fetch-macos): a stop that straddles the deadline extends it by the part after the deadline only. A stop that ends just past the deadline and leaves the reply less than that to arrive still fails; at 1005/1020 ms lags the reply fit (the lateness includes the handlers run before the timer's).
- The new scenario sleeps 1.1 s, so the default run grows by about 2.4 s (TSan's timeout is 50 s for a 25 s run).
