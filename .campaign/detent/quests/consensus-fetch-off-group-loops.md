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

- A1 [artifact] The cause, named in consensus `docs/mechanisms/host-transport.md` ("Bulk loops: what a kernel wait on a
  bulk send can hold"): where a fetch reply's read and write ran and which heartbeat waited behind it, with the before
  numbers from a run at main (the journal cites job 261201-065253-375dba: gaps 3,042-3,053 ms of 1,001).
- A2 `consensus_transport_rpc_host_fetch` passes 50 of 50 at the fix (`exclusive`), its thresholds unchanged
  (D152); and a stall test (one Bulk send held 3 s in the kernel path) keeps every heartbeat gap within the
  existing bound at the fix and fails at main (`--fails-without`): this host does not reproduce CI's stall
  unaided (10 of 10 passed beside 6 burners, job 261201-064415-252fc3).
- A3 Heartbeat gap during a 16 MiB fetch beside 256 MiB of Bulk uploads, before and after at named commits
  (`exclusive`), p99 and max; after stays below half the election timeout.
- A4 Fetch throughput (MB/s for 16 MiB and 48 MiB replies) within main's A/A spread: `exclusive` before/after.
- A5 [artifact] `docs/mechanisms/` states where fetch replies run and why heartbeats never wait behind them.
- A6 [ci] CI is green at the landed commit, macos-x86_64 included.

## Contracts

Provides consensus:rpc-lane: the fetch method's frames and errors are unchanged (method 1, `fetch_bytes`,
unknown_method); only where the reply is produced changes. The API changes: `HostTransport(loops, bulk, ...)`, and `call`, `fetch`, `hold` and the Bulk lane run on `bulk_loop_of_node(node)` (D173). Xapiand's cluster consumes rpc-lane: tell its lead.

## Decisions

D170: this quest exists (owner). Lands after consensus-replica-delete (shared transport headers).
D173: Bulk on required group-free bulk loops, `HostTransport(loops, bulk, ...)` (lead, design lens).

## May land early

None.

## Tasks

None: one contributor.
