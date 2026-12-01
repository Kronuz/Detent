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

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 <criterion>: <evidence>

## Contracts

Provides consensus:rpc-lane: the fetch method's frames and errors are unchanged (method 1, `fetch_bytes`,
unknown_method); only where the reply is produced changes. Xapiand's cluster consumes rpc-lane: tell its lead.

## Decisions

D170: this quest exists (owner). Lands after consensus-replica-delete (shared transport headers).

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>
