# consensus-fetch-off-group-loops: Bulk fetch replies are served off the group loops, so a fetch beside bulk uploads never delays heartbeats

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-fetch-off-group-loops`.

## Outcome

D170 (owner, 2026-12-01). N4: `consensus_transport_rpc_host_fetch` fails on macos-x86_64 CI in 3 of 4 runs on main
(job 142340140930 at consensus:b18b1e5; run 46584638656): a 16 MiB fetch beside 256 MiB of group uploads on Bulk
takes ~6 s and heartbeats gap 2.6-3.9 s, because `serve_fetch` (host_transport.h:1570) builds and writes its reply on
the group loops that also carry heartbeats. After this quest a fetch reply is read and written off the group loops,
so heartbeats keep their cadence whatever fetches are in flight.

## Acceptance criteria

- A1 The cause, named from a run at main on this macOS x86_64 host: where a fetch reply's read and write run today
  and which heartbeat waits behind it, with the gap per heartbeat before the fix.
- A2 `consensus_transport_rpc_host_fetch` passes 50 of 50 at the fix (`exclusive`) and fails at least once in 50 at
  main under the same load (`--fails-without`); the test's thresholds are unchanged (D152).
- A3 Heartbeat gap during a 16 MiB fetch beside 256 MiB of Bulk uploads, before and after at named commits
  (`exclusive`), p99 and max; after stays below half the election timeout.
- A4 Fetch throughput (MB/s for 16 MiB and 48 MiB replies) within main's A/A spread: `exclusive` before/after.
- A5 [artifact] `docs/mechanisms/` states where fetch replies run and why heartbeats never wait behind them.
- A6 [ci] CI is green at the landed commit, macos-x86_64 included.

## Contracts

Provides consensus:rpc-lane: the fetch method's frames and errors are unchanged (method 1, `fetch_bytes`,
unknown_method); only where the reply is produced changes. Xapiand's cluster consumes rpc-lane: tell its lead.

## Decisions

D170: this quest exists (owner). Lands after consensus-replica-delete (shared transport headers).

## May land early

None.

## Tasks

None: one contributor.
