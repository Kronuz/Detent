# consensus-read-lease review: design

Commit: consensus:618109c (618109c5b5223873e916ae487848d17bf6e1c2f8)
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Scope: does consensus:618109c implement the accepted Lease design (Detent
docs/design/voter-read-freshness.md "Lease" at Detent:ca82c984, D189, D191, D192, rounds 1-2 of
reviews/voter-read-freshness-design-lease.md) exactly: the three lifecycle tables, the bounds, R1-R3,
the wire cost and the clock per platform. Read: `git diff main...618109c` (core.h, types.h,
codec.h, peers.h, driver.h, worker.h), docs/mechanisms/read-lease.md, CHANGELOG, the tests and
the mutant list. Correctness findings (probes) are in consensus-read-lease-correctness.md.

## Evidence I relied on

- Probe 261207-165410-67691e at consensus:4628fac (read whole): every read_lease_test case but
  abort ok (abort's two failures were the case's clock, fixed in the test at 618109c, see the
  correctness review), codec ok, simulation 20 x 3000 with 40 lease seeds (324,173 leased
  node-steps checked, 12 transfers, 729 reopens, 791 LeaderGone) ok, liveness ok.
- Not yet run when written (queued): A3 261207-174837-17695b, A2 261207-174840-36ddb0, the 19
  mutant jobs, the suite 261207-175002-2541ba. CI run 47965865740 on the pushed branch:
  freebsd-x86_64 failed ("ssh exited with code 8"; log not available while the run is in
  progress), the rest running. Landing waits for these whatever this review says.

## What I checked myself

By reading, against the design:

| Design rule | Code | Verdict |
| --- | --- | --- |
| `l_L` = floor((E - d)(1 - rho)/(1 + rho)) = 978 ms, on the leader's clock | `lease_length()` core.h:1239-1242: 998 x 990,000 / 1,010,000 = 978 | matches |
| `l_F` = `l_L` - d = 976; follower caps `remaining` at its own `l_L`, needs `remaining > d` | `take_grant` core.h:1290-1309 (ruling 4) | matches; stricter than `remaining > 0` |
| Leader records only while `reads_at_commit()` (L1); `s_q` over the membership in force, itself only while a voter (L2) | `recording()`, `leader_lease()` core.h:1245-1263, `Flight::recorded` | matches |
| R1: a lone voter leased only once `reads_at_commit()` | `leader_lease()` has no lone-voter exception | matches |
| R2: Void records only while `reads_at_commit()`; abort before a TimeoutNow returns to Unconfirmed or Lapsed | `recording()` is independent of `transfer_`; `leader_lease()` recomputes after `transfer_.reset()` | matches |
| R3: TimeoutNow leaves once the leader's clock passes `s_g + E - d` | `grant()` raises `timeout_after_` to `anchor + E - d`; `timeout_now()` gates on it; `next_deadline()` wakes for it | matches |
| L3: an abort after a TimeoutNow left steps down | `Transfer::left`, `drive()` core.h:1733-1736 | matches |
| L4: Gone and LeaderGone keep the guard; rpc identity `(start, token)` | `leader_lost`, `AppendResponse::start`, ring keyed `(start, rpc)` | matches |
| L6: drop only dominated entries; sorted staircase, binary search | `take_grant`, `lease_until` | matches |
| Vote guard: while leading and `election_min` after a leader's frame, Start (reopen too), leaving leadership | `heard_from_leader()` with `held_`, stamps at `follower()`, `handle(Start)` | matches the table, but see C1 in the correctness review (X5 self-election skips it) |
| Wire: 32 bytes per append, 8 per answer, no message added | codec.h: `start`, `echo`, `remaining`, `index` on AppendRequest; `start` on AppendResponse; bound 76 to 108 | matches; paid with `lease_drift` 0 too (N3) |
| Clock per platform | read-lease.md "Clock" table; Driver's clock driver.h:226, 832 | D1, D2 |

The leader table is derived, not stored (Unconfirmed is `!reads_at_commit()`, Void is
`transfer_`, Held/Lapsed is `U_L` against `now`): one computation answers every row, which is the
right shape and leaves no state to go stale.

FreeBSD's `CLOCK_BOOTTIME`: fetched `sys/sys/_clock_id.h` at freebsd-src `releng/13.2`
(`#define CLOCK_BOOTTIME CLOCK_UPTIME`) and `main` (`#define CLOCK_BOOTTIME CLOCK_MONOTONIC`).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| D1 | yes | defect | `Driver::lease_until` (beyond the quest's contracts, which name `Core::lease_until` and `Receive::at`) serves leases on the Driver's own clock: `Tick::now` and `Receive::at` are `scheduler_.now()` (driver.h:226, 832), task's schedulers' clock is `std::chrono::steady_clock` or a cycle counter calibrated against it (task scheduler.hh:63-71, drivers.hh:207, task_asio.hh:123-130): `CLOCK_MONOTONIC` on Linux and `CLOCK_UPTIME_RAW` under libc++ on macOS, both stopping in suspend. read-lease.md's own "Clock" says such a clock breaks the lease ("a leader suspended 2 s would wake leased") and that "Consensus reads no clock", which the Driver contradicts. A Driver host that sets `lease_drift` gets linearizable-looking leader reads that are not, silently. | file:line above | One of: (a) the Driver rejects `lease_drift` (group open throws, a test asserts it) until it takes a suspend-counting clock; Detent, the consumer, hosts Workers itself and does not need it; (b) the Driver takes a host-supplied lease clock for `Tick::now` and `Receive::at`, with a test that its Ticks and stamps read it. (a) is the smaller change and keeps one clock rule in one place. |
| D2 | yes | defect | read-lease.md's FreeBSD row names `CLOCK_BOOTTIME` "(an alias of `CLOCK_MONOTONIC`)", ruling 9. That holds on FreeBSD main; on 13.x `CLOCK_BOOTTIME` is `CLOCK_UPTIME`, which stops in suspend, the clock the row says not to use. A4 is the artifact that states the clock per platform, and Detent will implement from it. | freebsd-src releng/13.2 and main `sys/sys/_clock_id.h` | Name `CLOCK_MONOTONIC` on FreeBSD (it counts suspend on every supported release, per `clock_gettime(2)`), and say why not `CLOCK_BOOTTIME`. |
| N1 | no | nit | The follower table empties the lease on Gone, LeaderGone, fence and Start; the code empties it lazily on a term or leader mismatch (`follower_lease()`), so a lease of the same leader and term that speaks again after a LeaderGone comes back with its old ring and entries. Safe (each entry's end is bounded by its own anchor), but not the table. | core.h:1281-1287 | Clear in `leader_lost`, or say in read-lease.md that entries survive until the term or leader changes. |
| N2 | no | nit | The start guard reads `now_` at Start, the last Tick's. A host that steps Start before any Tick stamps the contact at 0, so the guard is open at its first Tick. The Driver ticks first (driver.h:1008) and Detent's Node does; nothing says a host must. | core.h:811-813 | One line in read-lease.md: Tick before Start. |
| N3 | no | nit | The 32 and 8 bytes ride every frame with `lease_drift` 0 too, and the control frame bound grows 76 to 108 for every consumer; the Outcome says "with `lease_drift` 0 nothing changes". `wire_version` stays 1 (ruling 7, greenfield), so an older peer's frame fails to decode rather than being refused by version; `campaign status` already warns that xapiand:cluster consumes the rpc lane. | codec.h | Say in read-lease.md "Wire cost" that the fields are always present, and tell xapiand:cluster's lead (the status warning). |
| N4 | no | nit | The quest's contract says every input steps at `max(now, its time)`; with `lease_drift` 0 a Tick earlier than the clock is still dropped (ruling 6) while `Receive::at` still moves the clock. See C3 in the correctness review. | core.h:836, 1360 | C3. |

## Not run

- No probe of the clocks under suspend: D1 and D2 are shown from source, not by a run.
- The queued A2, A3, mutant and suite jobs and CI were not complete when this was written; this
  review does not stand in for them.
- No measurement of the grant's cost.
- Session titling: I ran as a subagent of the lead, not a session of my own.
