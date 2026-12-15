# consensus-append-answer-overlap: A follower answers appends and lease grants while a persist is outstanding

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-append-answer-overlap`.

## Outcome

A consensus follower keeps stepping appends while a persist is outstanding: it answers heartbeats
and the lease part of any append at once, takes the lease grant when it steps the append, and
acknowledges as matched only entries already durable. Today it steps and answers only between
persists, so under steady writes on a disk whose persist takes ~300 ms (this host: Detent main's
writes p50 321 ms, p99 592 ms, job 261209-074003-e500e9) the leader's lease anchor and the
follower's grant each age by a persist, and the 976 ms lease lapses (voter-read-freshness probes
261209-074012-af3e30, 261213-212658-2a6c57: answer gaps 160-644 ms, lease left at grant 51-488 ms).
Safety is unchanged: what an answer acknowledges is still only what is durable.

## Acceptance criteria

- A1 With an injected persist latency of 300-600 ms and steady writes, a follower answers every
  heartbeat within one step of receiving it and the leader's lease never lapses while a quorum is
  reachable: a deterministic test by value (lease left at each grant, answer delay), failing
  without the fix (--fails-without).
- A2 An answer never acknowledges an entry that is not yet durable: a test by value with a persist
  outstanding, and a mutant that acknowledges the stepped (not persisted) index is killed.
- A3 The crash model: a follower that crashes with a persist outstanding loses no acknowledged
  entry and never grants a lease or votes against what it granted before the crash (the
  read-lease invariants in docs/mechanisms/read-lease.md); read_lease_test and its mutants pass.
- A4 [artifact] `docs/mechanisms/append-pacing.md` (or read-lease.md) states what a follower steps
  and answers while a persist is outstanding, and why the lease no longer ages by a persist.
- A5 The suite, TSan and CI pass.

## Contracts

No API change expected; Detent consumes it through its consensus pin. voter-read-freshness's
test_relay_read_lease is the end-to-end proof after the pin bump.

## Decisions

- Lead (2026-12-14, converge per msg-1254 rule 1; review round 5 on durability): no further
  implementation round. The class is "a frame held at a node delays its sender's link or lease";
  the invariant: a sender's newest frame replaces its held one whatever the kinds, a frame is held
  only while the Worker `waits()` (persists, owed completions or maintenance, a checkpoint's
  captured phase; never a preparation or source read: read-lease.md "How long a frame stays held",
  B6, consensus:b37502b), and a lease holder's keepalives tick on `Core::lease_tick` whatever
  the Core's storage state. The one mechanism that owns it is the per-sender held slot plus
  `lease_tick`, tabled in read-lease.md "The lease step" (round 5, consensus:2a396f7, journal
  rulings 25-26). The next review is a closure review at max (lenses durability and design): it
  checks the table first (every row named, one owner per row), then each searched site's by-value
  test and the diff, not a fresh hunt. A blocking finding inside the table's class means the table
  is wrong: one table fix. A blocking finding outside it splits into a new quest. If the table
  itself fails, the lead brings the owner split or extend, with the numbers.
- Lead (2026-12-14, V5): the lease step is in its third fix round (F1-F5, then 9addf16 and
  9fb8f11). Before more code: a table in read-lease.md of every frame kind a node receives (append
  with and without entries, heartbeat with a commit to learn, answer that completes a flight, lease
  grant, resend after rpc_timeout) x role (leader, follower, witness) x persist state (idle, own batch
  persisting, commit persisting) -> when it is answered and what it holds; then a class sweep: a
  by-value test per row, one place that decides "held or stepped", no per-case patches. Then a
  whole-mechanism re-review at max effort replaces the first durability review.
- Lead (2026-12-13, D212): voter-read-freshness's Blocked on 1, option 1. Options 2 (accept
  refusals under heavy writes: user-visible, owner's) and 3 (longer election_min: moves the
  failover bounds) rejected.

## May land early

None: durability and lease safety.

## Tasks
