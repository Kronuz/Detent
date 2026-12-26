# relay-service-refused-sync-flake: journal

State: ready for review
Quest: .campaign/detent/quests/relay-service-refused-sync-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Cause (A1), named from relay-service-test-flake's journal (repro job 261201-204127-cab26f, relay-c.log) and
  re-forced here: C's first sync reads the layouts, then asks for a file; the voter sealed past a roll-up in
  between, so its current layout no longer names the file and `/history/file` answers 404 (`not_found`, the
  contract of namespace-s8.md:76). Before 450fa2ed (Detent, "Retry a sync whose file fetch finds the layout
  moved on") the relay treated that 404 as an unavailable source: the sync failed and counted
  (`sync_failures` 1) on a source that did not refuse. 450fa2ed makes `HttpUpstream::fetch` throw
  `UpstreamMoved` and `NamespaceRelay::sync` re-read the layouts, 3 attempts. So main already has the fix
  this quest asks for (the relay treats the 404 as the layout moving on, not a refusal; the authority's 404
  is the contract); the quest's failures (legacy-h gate, port-reuse shards) predate it. What main lacked was
  an end-to-end pin: test_http_upstream's `moved` covers the relay's retry on a scripted voter, and nothing
  made the real voter seal between C's layouts and file.
- The pin (this round): Proxy.before_file runs once before the next file request is forwarded;
  RELAY_SERVICE_C_MOVES=1 sets it on C's `lagging` proxy to Run.move_on, which writes 3 at a time through the
  leader until the leader answers that file 404, then lets C's request through; the test stops after
  the sync_failures check (the line is unchanged, strict). Registered as ctest `test_relay_service_c_moves`
  (7 s). Local: at main it passes (`gone after 3 writes`, sync_failures 0); at the revert of 450fa2ed's
  relay line (mutants/fetch-404-not-retried.patch) it fails with the quest's signature: relay-c.log
  `mirror sync failed: relay upstream: /history/file answered 404: {...not_found}`, `sync_failures: 1`.
- Natural timing, for the record: C starts 0.94 s after the churn's last write unloaded (3.3-5.6 s with 6-10
  burners); committed is 15 at both, so no idle seal lands near C in these runs, and 24+24 runs under burners
  and 24 under parallel load never failed at main. The window is a seal (an idle seal, D136, or the counted
  one) landing between layouts and the first file, rare and now retried.
- tests/detent_relay/service_beside.sh: 5 concurrent runs beside `ctest -j8` of the rest of the suite (A3).

## Next

1. Submit the round's jobs (below); then State "waiting on jobs".

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.

| Criterion | Evidence |
|---|---|
| A1 | <jobs> |
| A2 | <jobs> |
| A3 | <jobs> |
| A4 | <jobs> |

## Result

<When the jobs pass.>

## Rulings I made

- A1 asks for a reproduction "at main that fails the check". Main has 450fa2ed's retry, so no plain run at
  main fails on this 404 any more; the reproduction is the same test at main minus that line (the mutant
  patch), forced with C_MOVES, failing with the quest's log line. A1 and A2's fails-without are that one job.
- No relay or authority change: the 404 stays the voter's answer for a file its layout dropped (the contract),
  and the relay's retry stays at 3 attempts.
