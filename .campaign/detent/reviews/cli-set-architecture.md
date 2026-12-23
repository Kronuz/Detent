# cli-set review: architecture

Commit: 9b16d641
Verdict: Do not land D254. No HTTP code clears or keeps a request: after a 4xx without a `status` the producer asks the authority's existing `POST /result` for the request's (generation, sequence) and acts on that answer, and `/open` keeps its nonce; cli-set lands with that one rule, and D254 leaves cli-set.
Date: 2026-12-23

The loop is one table with two rows, `refused` (cleared) and `kept`, and four rounds that moved
HTTP codes between them. Each row is wrong for one history of the request. Cleared is wrong when an
earlier attempt applied. Kept is wrong when none did and the refusal is permanent. A status code
says why this attempt was refused, never what happened to the sequence, so whichever row a code
sits in, one probe fails. D254 moves one more code: it closes D1 and reopens the first review's F4
with 403 in place of 413 (job 8d714e below). The fact the table guesses is one the authority already
serves: `POST /result` answers for (generation, sequence) from the state machine, on main, in the
public API. The producer never calls it.

Read: the quest file and its converge ruling; both correctness rounds (Detent:76544b19,
Detent:4a520eaa) and the design round (Detent:3780fe72); the journal at Detent:9b16d641 with its 20
rulings (it has no history file; earlier states are in git); PLAN D241 and D250-D254;
`producer.cc`, `producer-state.md` and `test_set.py` at Detent:9b16d641, and `producer.cc` at
Detent:4191a094 and Detent:fc1a861c; the authority's `service.cc`, `service_runtime.cc:296-326` and
`:1183-1191`, `state.cc:240-430`; the relay's `mirror_service.cc`; `AUTHORITY_ARCHITECTURE.md:88-103`
and the site's `reference/http-api/authority.md:107-173`; quickstart-zero-config.md's `detent set`
contract (`:551-556`); quest http-early-reply-drain and its branch at http:a398a3d.

Probe, kept in `.scratch/detent/cli-set-architecture/` (`run.sh`, `probe.py`, `d254.patch`,
`result.patch`), on test_set's fixture and the founded authority, macOS x86_64:

| Job | What | Result |
|---|---|---|
| 261223-085736-8d714e | Six properties in four builds of Detent:9b16d641: as is; with `d254.patch` (`service.cc:309` answers `403 scope_forbidden`); with `result.patch` (the rule of section 3, 20 lines added and 4 changed in `producer.cc`); with both. The job passes when every property reads as predicted. | pass, 311 s: every property as predicted |

| Property | 9b16d641 | + D254 | + the rule | + both |
|---|---|---|---|---|
| identity: `/result` answers `applied revision=2` for the applied sequence whose answer was lost and `out_of_order` for the next one, the same with the grants narrowed; 401 with the token rotated | holds | | holds | |
| refusal (D1): applied, answer lost, resent with the grants narrowed. Never reported refused; the next set publishes | broken | holds | holds | holds |
| unauthorized: the same with the token rotated | holds | | holds | |
| wedge: a credential granted `svc`. A set in `other` is refused; the next sets in `svc` publish | holds | broken | holds | holds |
| endpoint: the applied request's resend reaches another HTTPS service of the same CA, which answers 404. Never reported refused; the next set publishes | broken | broken | holds | |
| open: an open the authority applied, answer lost, resent with `producer.json`'s `epoch` wrong (400). With the epoch back, the next set publishes | broken | broken | holds | |

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| correctness, Detent:4191a094 | 0 | 0 | 3: F1, F2, F4 (a 413 is kept and sent first forever) | 1: F3 | 0 |
| correctness, Detent:fc1a861c | 0 | 1: F4 (a 413 lost to a reset is kept at exit 75 forever) | 0 | 0 | 0 |
| design, Detent:9b16d641 | 0 | 1: D1 (a 400 for the grants clears a request that applied) | 0 | 0 | 0 |
| this review's probe, Detent:9b16d641 | 1: endpoint (404 is cleared since fix round 2; it was kept at Detent:fc1a861c) | 1: open (`producer.cc:518-526`, cleared on a 400 since Detent:5dcee0be) | 0 | 0 | 0 |
| the same probe with D254 | 1: wedge (the first review's F4, at 403) | 0: endpoint and open stay broken | 0 | 0 | 0 |

F1, F2 and F3 closed in one round each and never came back. Every later blocking row is the one
class, at a new site or made by the fix before it. The second F4 also carries a proof gap: fix round
1's 413 test ran against a stand-in that reads the whole body before answering (journal ruling 16),
so it passed where the real server resets.

## 2. The invariant the current shape cannot hold

A request is cleared only on the state machine's word about its sequence, and kept only while the
operator's credential or endpoint is what it waits on.

`producer.cc:302-309` decides from the HTTP code alone. The code's history in the two rows:

| The answer | Detent:4191a094 | Detent:fc1a861c | Detent:9b16d641 | With D254 |
|---|---|---|---|---|
| 400, the bytes | cleared | cleared | cleared | cleared |
| 413 | kept: F4 | cleared | cleared | cleared |
| 404 | kept | kept | cleared: endpoint | cleared: endpoint |
| the grants (`service.cc:309`) | cleared | cleared | cleared: D1 | 403, kept: wedge |
| 401, 403 | kept | kept | kept (D253 as first written: cleared) | kept |
| 400 on `/open` | cleared | cleared | cleared: open | cleared: open |

No assignment of codes to rows holds both halves:

1. **Cleared is wrong when an earlier attempt applied.** The request applied, its answer was lost,
   and the resend is refused for a reason that is not the bytes: the grants (75fc84, 8d714e
   `refusal`), another service on that port (8d714e `endpoint`), the credential's `epoch` (8d714e
   `open`). The producer prints "refused", gives the sequence to the next body and meets
   `identity_conflict` or `session_fenced`, then a forced new producer name.
2. **Kept is wrong when no attempt applied and the refusal is permanent.** With D254, a set in a
   namespace the credential lacks is kept, and every later set in a granted namespace sends it first
   and exits 1 (8d714e `wedge`: two later sets, each "the request left in flight (sequence 2):
   HTTP 403"). The way out is a grant for the mistyped namespace or deleting the state file, which
   loses the session. That is the first review's F4 (791c63), word for word.
3. **The code cannot tell the two apart.** A refusal answers this attempt. `403 scope_forbidden`
   refuses the pair of the request's namespace and the credential, so "it refuses the credential,
   not the bytes" (D254, producer-state.md) is false for it. An error name is no better: no name
   says whether sequence 2 was consumed.

The design never named a third answer. quickstart-zero-config.md:551-556 and the publisher API
(`authority.md:121-124`) know a terminal outcome and an unknown one, resent until terminal. Journal
ruling 3 added "refused without a status" and sorted it by code; every round since has re-sorted
it.

## 3. The design that ends it

The request already carries the identity: the credential's producer, the generation and the
sequence. The authority already answers for it: `POST /result` (`service.cc:342-346`,
`service_runtime.cc:1188-1191`, `state.cc:408-429`), "limited to that producer's session", behind
the quorum barrier, with no grants check and no request bytes. 8d714e `identity` shows the three
answers the producer needs, at Detent:9b16d641 with no authority change.

The rule, in place of `without_status`'s 4xx branches:

| The answer to `/transactions` | The producer | The request | Exit |
|---|---|---|---|
| a `status` | as today (`kStatuses`) | as today | as today |
| no status: 409, 429, 5xx; connect, write, read, the attempt's deadline | retries, as today | kept at the deadline | 75 |
| no status: any 4xx | asks `/result` for (generation, sequence) | | |
| then a receipt (`applied`, `no_change`, `conflict`, `capacity`, `exhausted`) | consumed: prints the receipt | cleared, `sequence` the request's | 0 or 1 |
| then `out_of_order` | the sequence is open: prints the refusal | cleared, `sequence` unchanged | 1 |
| then `result_unavailable`, `session_fenced`, `unknown_session` | diverged, as today | cleared | 1 |
| then no status | prints both answers | kept | 1, or 75 when `/result`'s own answer retries |
| TLS trust, no HTTP response, any other code | as today | kept | 1 |

`/open` has its own identity, the saved nonce, which the state machine replays
(`state.cc:254-258`). A reply to it without a status keeps `open`.

Why it holds without an audit of codes:

1. A request is cleared only by a `status`, from its own resend or from `/result`.
2. A request is kept only when `/result` gave no status. `/result`'s body is the credential's
   `cluster`, `group` and `epoch` and two integers, so nothing in the kept request can make it
   refuse. What is left is the token, the endpoint or availability, which the operator changes.
3. `out_of_order` is read at the leader behind the barrier. A proposal of these bytes still in the
   log needs one authority process that accepted them and then refused them with a 4xx; grants and
   tokens are read at start, and a restart settles its log before it serves a read. Read, not run.

What it deletes:

1. The 401 and 403 branch of `without_status` and the premise "every other 4xx refuses the bytes"
   (`producer.cc:302-309`); the `refused` and `kept` rows of producer-state.md's Answers table and
   its paragraph on 401 and 403.
2. D254 from cli-set: `service.cc` and `test_service.cc` leave its file set. With the rule every
   property holds at the unpatched authority, and with D254 as well.
3. The dependence on what any server on that port means by a code: http's, the authority's, a
   relay's, a later version's.
4. Mutants `refusal_kept`, `credential_cleared` and `413_kept`, replaced below.

What it costs: 20 lines added and 4 changed in `producer.cc` (`result.patch`, a prototype: its
messages and names are the contributor's to finish), and one more HTTPS exchange on a refusal,
never on a success. No authority change, no state-file change, no new wire.

The tests that prove it, in test_set against the founded authority:

1. `probe.py`'s five cases as they stand: refusal, unauthorized, wedge, endpoint, open. Three fail
   at Detent:9b16d641 (8d714e, first build).
2. `Endpoint` answers by path, so each 4xx row runs with each of `/result`'s answers: a receipt,
   `out_of_order`, a diverged status, a 4xx, a 503.
3. Fails-without: `fate_skipped` (a 4xx clears without asking) fails refusal and endpoint;
   `fate_kept` (a 4xx keeps without asking) fails wedge; `open_cleared` fails open.
4. producer-state.md's Lifecycle table gains `/result`'s answers as events in the two states that
   send a transaction. Nothing is saved between the refusal and `/result`'s answer, so a kill there
   repeats the same exchange.

Not run: test_set with `result.patch` (its rows pin today's table, and `Endpoint` answers every path
alike); Linux; a quarantined or multi-voter authority. `/result`'s lookup compares no digest
(`state.cc:422-426`); the rule gives a sequence to a second body only after `out_of_order`, so one
state file never needs it.

## 4. What lands now and what splits

Nothing lands at Detent:9b16d641 unchanged: D1 is open, and endpoint and open are the same harm.

cli-set, one more fix round, then the design-lens review its converge item waits for:

1. The rule in `producer.cc`, the two tables in producer-state.md, and the tests of section 3.
2. Unchanged: D252; D253 (1) and (2), so the bound and the reset-mode test stay; the retry row;
   `kStatuses`; landing after http-early-reply-drain with the `http_lib` pin bumped. A 413 the
   drain delivers enters the same rule. http-early-reply-drain's CI is red at http:a398a3d and is
   its own quest's to settle.
3. Its file set gives back `src/detent_authority/service.cc` and
   `tests/detent_authority/test_service.cc`.

Splits:

1. **D254** becomes its own quest or nothing. It changes the answer of `/read` and both `/history`
   routes, which agents and relays see, for a consistency argument cli-set no longer needs. The
   owner's call. Options: keep 400 `invalid_request`; answer `403 scope_forbidden` at the four
   sites.
2. **The bound** (`kRequestBytes`, design N3). Once the drain lands the authority's own 413 is the
   one bound, and the producer's copy refuses bodies a larger founding accepts. The owner's call.
   Options: keep it; delete it with `test_set_bound` and its two mutants.
3. Hunt rows, none blocking: design N4 (a restart's `invalid authority limits` names no field);
   `/result`'s lookup carries no digest.

## 5. Process causes

| Cause | Where | The change that stops it |
|---|---|---|
| A contributor ruling added protocol behavior the design does not name | Journal ruling 3: "400 clears, other 4xx kept", with no row in quickstart-zero-config.md | A ruling that defines an answer the design lacks goes to the lead as a design question before the first review |
| Each finding's Fix column prescribed the instance, and the ruling copied it | F4: "Treat 413 like 400". D1: "answers its grants check as 403". D253 (3) is a list of codes; D254 moves one | A converge ruling names the invariant and the source of truth for the fact it turns on, never a list of values. A class finding's options include the mechanism on main that already holds it |
| The class was named by one of its two failures | "A kept request that can never get a terminal answer" led D253 to "every received 4xx clears", the other failure | A class is stated as an invariant with both directions it can break |
| The ruling was reviewed after its code | D253 ruled 07:34; Detent:7585748d and 21 jobs, 14 of them mutants, followed; the design review came at 08:45. Its first text was wrong and the contributor, not a review, caught it | The design-lens review of a converge ruling runs on the ruling's text and one probe before the fix round starts |
| A stand-in stood for the real server | Ruling 16's `Endpoint` reads the whole body, so the 413 fix passed where the server resets; it still answers every path alike | A row whose claim is the real server's behavior has one founded-authority test |
| The fix crossed a component boundary inside the quest | D254 put the authority's `service.cc` in a CLI quest's file set to change statuses three other clients see | A ruling that adds another component's public surface to a quest's set is a split |

I am a subagent, not a session of my own, so the session-title rule does not apply.
