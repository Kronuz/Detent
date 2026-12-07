> Status: CURRENT (2026-11-25) how a relay's mirror waits for its upstream to change, read from `src/detent_relay/mirror_service.cc`, `src/detent_relay/http_upstream.cc` and `src/detent_authority/service_runtime.cc`.

# Relay mirror wait

A relay's mirror (`MirrorService`) syncs only when its upstream may hold something new. Between
syncs it holds one W5 next parked at the upstream, which answers on a change or idle at its
deadline. An idle relay makes one parked request per half `timeout_ms` (5 s by default) and one
sync per `maximum_wait_ms` (30 s), instead of a sync every `interval_ms`.

## The wait

After each good sync the mirror thread hands the watcher thread one position per mirrored name:
the ring's head, or no cursor for a name the upstream does not hold. The watcher calls
`Upstream::wait(positions, seal, limit, stop)` with the seal its last good sync read and
`maximum_wait_ms` as the limit; on a change or a failure the mirror thread
syncs: layouts, the files it lacks, and the entries after each head, as before.

`HttpUpstream::wait` sends W5's next with `wait_ms`, the protocol's own parked read, and the
seal its last sync read (`seal`, below). The authority re-plans a parked next at every applied entry (a write, a seal, a
creation or a drop) and answers it when an answer has frames, or 204 at the deadline. A name it
does not hold yet gets no frame until it is created. A relay upstream parks the next until its
own sync moves past the cursor. The wait parks for `maximum_wait_ms`, bounded by the session's
`wait_ms` from its open and by half of `timeout_ms`, and the request's deadline is `timeout_ms`: a
source that answers nothing within the timeout hangs, and the relay reads past it.

A voter that knows no live leader (`serving()` false, as its `/v1/health` `ready`) answers its
nexts, parked or new, 503 `not_ready`, as it answers the history routes: a follower cut off from
the quorum releases a relay's wait once it notices, within `election_max`. An agent reads
`not_ready` as `Unavailable` and moves to its next source, as a relay does.

A parked next costs the authority no turns. Its owner loop marks a next it has looked at for the
current applied index as parked, not as work in flight, and sleeps until its health turn or the
next's deadlines; a publish wakes the owner, which re-plans every parked next at the new index
(`service_runtime.cc`, `frames_busy` and `frames_until`). A next it has not looked at, or one waiting for
history to be ready, keeps the 1 ms turn.

The wait runs on its own W5 session at the source the last sync read, so it never makes the
mirror's session busy, and the mirror thread keeps serving downstream reads and fetching files
while it is parked. Only the watcher touches that session, and the counters are atomic. A stop
(`MirrorService::close`) requests the wait's `std::stop_token`, whose callback closes the parked
connection, so a relay stops at once rather than at the deadline.

## What wakes a sync

| The wait returns on | The mirror then |
|---|---|
| A change: an answer with frames, or a 204 whose seal is above the stamp | syncs and waits again from the new heads |
| Idle: any other 204 | waits again from the same heads; past `maximum_wait_ms` since the last good sync, syncs |
| A failure: no answer within the timeout, a refusal (503, 403), a restart | reads past that source (`skip`) and syncs; a failed sync backs off and arms no wait |

What the voter holding the wait does, and when the relay moves on:

| The voter | The relay's parked next | The relay |
|---|---|---|
| Serving, nothing changes | 204 at half the timeout at most | waits again at the same voter |
| Serving, a publish | 200 at once | syncs from that voter |
| Hung (stopped, wedged) | no answer | at the request's deadline, `timeout_ms`, reads past it |
| Cut off from its leader | 503 `not_ready` once it knows no live leader | reads past it at once |
| Restarting or gone | reset or refused at once | reads past it; failed syncs back off |
| Leader change, still in the quorum | stays parked; the new leader's entries answer it | stays |

A seal that moves no head (a write's seal, after its entries reached the relay) has no frame, so
a reader learns of it only from the seal an answer carries: the seal stamp below. The relay syncs
on a 204 whose seal is above its stamp and fetches the sealed files, as polling did within one
interval. It never reads a seal from an answer's timing.

## The seal stamp

The seal goes both ways (D163, D165). Every next carries `seal`, the reader's stamp, and every
answer to it, 204 or 200, carries the upstream's seal in `X-Detent-Seal`. With nothing new, an
upstream answers a next 204 at once while its own seal is above the stamp, whether the next just
arrived or was parked; otherwise it parks to its deadline. The authority's seal is
`sealed()->applied_index()`, read once per owner turn, the seal its layouts carry; a relay's is its
mirror table's seal, which only its own sync moves, and the end of each of its turns (`revisit`)
is the one place it answers a stamp. The answer depends on the request alone: the upstream keeps no
seal state. A relay's watch sends the seal its last good sync read, and only a sync changes it; it
reads a 200 as a change, and a 204 as a change exactly when its seal is above that stamp. A 204
with no seal is a failure. An agent follows no seal: it sends 2^64-1 (D164), which no seal is
above, so a seal never wakes it, and it ignores the answer's seal.

Relay B reads upstream U; B's last sync read seal s, and U's seal moves from s to s + 1:

| B when U applies the seal | U answers | B |
|---|---|---|
| Between its sync's layouts read and its next reaching U | that next 204 at once, seal s + 1 | syncs |
| Parked at U | 204 at once, seal s + 1 | syncs |
| Parked, and U's 204 reaches B past the park (U took the next late: setup, U's queue, a sync ahead of it on a relay's mirror thread) | 204, seal s + 1 | syncs: the seal, not the time, decides |
| U grants no park (its session's `wait_ms` is 0) | every next 204 at once, with its seal | syncs on the first answer with seal s + 1; at rest each answer carries s, and B waits again once an interval |
| Answered already (idle with seal s, or a change) | nothing new | idle: waits again with s, answered at once with s + 1: syncs; a change: syncs, and waits again from the seal it read |
| Syncing, before its layouts read | nothing | reads s + 1; its next parks |
| Opening or reopening its watch session | the open carries no stamp | as the rows above: the open costs no sync |
| Reading a source behind the watch's (after a move) | each wait 204 at once, above s | syncs at most once an interval until its source catches up |
| Idle at the deadline, no seal | 204 at the park, seal s | waits again; past `maximum_wait_ms` since its last sync, syncs |
| Any (a broken source) | 204 with the seal missing or unreadable | a failed wait: drops its watch session, reads past the source and syncs |

A sync comes no sooner than `interval_ms` after the previous one, and a wait is asked no sooner
than `interval_ms` after the previous one, so a stream of changes or a short `timeout_ms` costs at
most one sync and one wait an interval, as polling did. A failed sync waits `interval_ms` doubled per
failure, up to `reconnect_maximum_ms`, and the next good sync arms the wait again.

An `Upstream` that cannot wait keeps the default `wait`, which returns at once: its mirror syncs
every `interval_ms`. The in-process upstreams in the tests do that. A relay that mirrors a name
its upstream refuses (403 on the next) degrades the same way.

## Tests

`tests/detent_relay/test_http_upstream.cc` (`idle`): relay B mirrors relay A over HTTPS with a
10 ms interval and a 4 s deadline. At rest B makes no sync in 1.5 s, where polling made 37
(job 261124-033951-a94472). A's change reaches B within 1.5 s, and B's next sync with nothing
changed comes at the deadline. A hook in B's upstream (`Hooked`) runs before a wait, so the steps
order A's seal against B's next without timing: a seal before B's watch session opens, a seal while
B's next is parked, and a seal after B's sync and before its next each reach B within 1.5 s. With A
stopped, B's syncs fail with the backoff, and B syncs again once A returns on its port. `tests/detent_relay/test_relay_hung.py`: three voters; when the voter
holding a relay's wait is stopped, the relay serves the quorum's publish within its 1 s timeout and
one sync (`hung`), and a follower whose two peers stop answers its parked next 503 (`cut-off`).
`test_http_upstream` also checks that a failed wait moves the mirror past its source before the
sync it wakes (`failed_wait`), and that a 400 ms timeout with a 1 s interval asks A at most once a
second and syncs once in all: its watch session opens with no sync (`paced`). `tests/detent_delivery/test_client_reset.cc` maps 503 `not_ready` to
`Unavailable`. `tests/detent_relay/test_relay_service.py` checks that relays reading a
three-voter authority, and a relay reading them, make no sync in 2 s at rest.
`tests/detent_relay/test_relay_idle.py`: with one voter and a relay at rest, the authority keeps to
its health turns (at most 60 a second) and the relay makes no sync over 2 s; a publish still wakes
the relay within 2 s. `tests/detent_relay/test_relay_seal_stamp.py` checks each row at the authority and at a relay,
and that every answer carries the upstream's seal: a next stamped with the seal parks, one stamped below it answers 204 at once and so does the same
stamp again, a second next on a session answers 409, a parked next answers when the seal lands, an
agent's stamp parks through a seal and answers a change, and a closed session answers 410 while a
next on a new one stamped with the seal parks. `test_http_upstream`'s hooks also seal A after an
idle answer and before B waits again, and `late_park` holds A's mirror thread 800 ms so that A's
seal answer reaches B past its park (review R4-1): B syncs the seal within 1.5 s, not at its 10 s
deadline. `no_park` has A grant no park: B syncs nothing at rest and A's seal reaches it within
1.5 s. `test_relay_seal_shortwait` (bench/idle-wakeups/seal_window.py) does the same against an
authority whose `subscription_limits.wait_ms` is 0 (review R5-2): 6 seals, each within 1.5 s.
`tests/detent_relay/test_relay_seal_missing.py` puts a TLS proxy between a relay and the authority
that drops the seal from each 204, or makes it garbage, 2^64, negative or trailed by junk (review
R6-2): each such 204 is a failed wait, so the relay syncs at rest, and a seal reaches it within
1.5 s. The process tests that stamp the current seal and expect no seal to land start once the
authority owes none: its layouts seal has reached its applied index and the relay serves it
(`Pair.settle` in bench/idle-wakeups/pair.py).
