# consensus-transport-budgets: HostTransport's window and data queue count wire bytes, and the defaults hold the frames they name

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-transport-budgets`.

## Outcome

msg-190 (xapiand track-c-gates): with the 25-byte frame header, HostTransportOptions' 4 MiB window holds one 2 MiB (rpc_bytes) data frame, not two (two exceed it by 50 bytes), and the 8 MiB data_queue holds three, not four (by 100 bytes). flow_bench gap's 0-2 "leader dropped" on 2 MiB rows are that data_queue overflow (host_transport.h:694-695) from top_up's over-posting. Ruling (lead): one rule, budgets count what goes on the wire, headers included; the defaults are sized as N x (rpc_bytes + header), so the window holds two full data frames and the data queue four; top_up posts no more than the queue admits, so a full queue backs off instead of dropping a leader.

## Acceptance criteria

- A1 With default options, two rpc_bytes data frames fit the window and four fit the data queue, checked by value in a test: jobs
- A2 flow_bench gap's 2 MiB rows report no "leader dropped" over its runs (before and after at named commits): jobs
- A3 A mutant that counts payload only fails A1: a --fails-without job
- A4 A group loop's queue of Bulk frames posted to its bulk loop is bounded (fetch-off review F1): a test stalls the bulk loop and checks by value that a group's sender stops at the bound and resumes after; a mutant without the bound fails it: jobs
- A5 The fetch-off reviewer's stress test (remove/admit churn, calls, fetches and numbered frames on both lanes, then stop(); .scratch/detent/review-consensus-fetch-off-group-loops-correctness/stress.cc) joins test/transport, release and TSan, checking every call and fetch ends exactly once and frames arrive in order (review F4): jobs
- A6 CI passes
- A7 A served fetch reply's bytes count in the serving budget before the file is read (transport-security F2, the review's option (a), lead's ruling): a reply that does not fit answers `overloaded`, and a file larger than `fetch_bytes` is refused before it is read; a test where a peer that never reads keeps 256 large fetch Calls in flight checks by value that the host holds at most the budget, and an honest caller's fetches still complete; a mutant that charges only the queued frames fails it: jobs
- A8 The rpc fuzzer has an op that skips draining `next()`, modelling a peer that does not read (transport-security F4); a 20-minute run reaches the refusal close, an outgoing wait holding room (`reserved_`) and rpc.h's per-lane bound (`++slots_`, security F1) at least once each, by the fuzzer's coverage counters: jobs

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead (2026-12-08): F2's fix is the review's option (a), count the reply in the serving budget and answer `overloaded`; honest callers (4 fetches each) stay inside it. F3 and F6 are not taken (F3 documented in host-transport.md if touched; F6 is a nit).

Lead: takes consensus-fetch-off-group-loops' review F1 (bound the group-to-bulk post queue), F2 (fetch-stall's comment calls its 256 MiB upload total a window) and F4 (adopt the stress probe).

<Decisions made, and by whom; open questions, naming the owner or the lead.>

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

- From consensus-transport-security.md (Detent:627e8ac8), non-blocking findings folded here by the lead: F2 fetch replies are held whole outside every budget (up to serving x fetch_bytes, 16 GiB per peer): count them in the bulk budget; F3 the receive bound is per group only; F4 the fuzzer models a peer that never reads; F6 `~Lane` asserts `!depth_`. Criteria for F2 and F4 are added when this quest starts.
