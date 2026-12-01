# consensus-fetch-off-group-loops: journal

State: blocked on lead: design check of the lifecycle table (consensus:e8dec2c docs/mechanisms/host-transport.md, Bulk loops); waiting on jobs 261201-065253-375dba 261201-065257-15584f
Quest: .campaign/detent/quests/consensus-fetch-off-group-loops.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 at main (901b677) on this host. Natural runs do not reproduce: 261201-064415-252fc3 (10 runs
beside 6 burners, strict): 10 of 10 pass, gaps 103-120 ms, link loops' longest turn 3-11 ms,
fetch 200-2,806 ms beside 29-268 MiB (timed out at 10 min after its 10th run; the fetch case
takes ~60 s). The prior quest found the same here (0 of 100: this host's 16 KB cluster pool
stands at ~10,900 clusters, CI's runner at 357 when it slept).

Cause on CI (consensus-macos-x86-loop-kernel-wait's spindump, CI 46464958589): a loop asleep in
`__sendto < BIO_write < SSL_write < Connection::flush`, XNU sosend allocating 16 KB clusters with
M_WAIT whatever O_NONBLOCK. CI job 142340140930 (run 46584638656) at main: host 2's link loop
8,709 ms without turning, heartbeats' gap 9,084 ms of 1,015, links 4+4 (2 dead, 2 failed), reply
built in 9 ms (not the reader). Code: serve_fetch (host_transport.h:1570) runs the reader and
writes the reply on loop_of_node(1) on host 2, the loop of both its Control and Bulk links to
node 1, which also carries groups; the heartbeat group's Control frame waits there.

Probe to show it here: ~/.scratch/detent/consensus-fetch-off-group-loops/stall.sh with
sendstall/sendstall.c (DYLD interposer of send/sendto: logs every send's thread, ports, size,
duration; SENDSTALL_MS sleeps once in the first >=16 KB send after SENDSTALL_AFTER_MB, the
M_WAIT shape) and sends.py (Bulk = the connection with most bytes; Control = host 2's small
periodic sends; per-heartbeat gaps and which bulk send held them). Jobs queued (machine at load
290, CPU speed limit 60%): 261201-065253-375dba (3,000 ms stall after 64 MiB, 4 runs),
261201-065257-15584f (no stall, 4 runs).

## Next

1. Lead: design check of host-transport.md's Bulk loops section (e8dec2c); see Blocked on.
2. Read 375dba/15584f into A1 (thread that sends Bulk = thread that sends Control heartbeats;
   per-heartbeat gaps with and without the 3 s send sleep).
3. Implement (links.h accept reads the hello on loop 0 then moves to the lane's Links;
   host_transport.h bulk loops; rpc API on bulk_loop_of_node; test harnesses give bulk loops).
4. A2: rpc_host fetch 50/50 at the fix, exclusive, plain and under sendstall 3,000 ms; fails
   without at main under the same sendstall load (thresholds unchanged). A3/A4 exclusive
   before/after; A5 docs; A6 CI.

## Blocked on

Lead (design lens): the shape of "off the group loops". Options:
1. Bulk loops, required (recommended). `HostTransport(loops, bulk, ...)`, B >= 1; a node's Bulk
   link, call table, fetch reader and reply on `bulk_loop_of_node(node)`; Control and groups stay
   on group loops. Covers the kernel wait (the CI cause) and a slow reader; snapshot transfers
   move off too. API: `call`, `fetch`, `hold`, `sendable`/`write`/... run on the bulk loop, not
   `loop_of_node` (frames and errors unchanged; Xapiand's lead to be told). Needs edits outside
   the file set: bench/flow_bench.cc, bench/transport_idle.cc, bench/netlab/node.cc (constructor).
2. Bulk loops, optional (empty keeps Bulk on the node's loop): no bench edits, but two shapes and
   the hazard stays for a host that passes none.
3. Reader only, on its own executor; Bulk stays: fixes a slow reader, not the CI cause (the reply's
   sendto still sleeps on the group loop), so it misses "written off the group loops".

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
