# cli-set review: design

Commit: a0efe676
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This reviews converge ruling D255 as built at Detent:a0efe676 (code in Detent:f71b3772 and
Detent:f9133bcd), against section 3 of the architecture review (Detent:4f8ebf8c). It replaces the
design review at Detent:9b16d641, whose D1 the rule closes. The rule itself ends the class. The one
blocking finding is in a test row, not the rule: f9133bcd lets test_set's 413-then-reset row accept
either outcome on Linux, where the evidence and producer-state.md both name exactly one.

## Evidence I relied on

- 261223-091716-9d44ef (test_set at Detent:f9133bcd, passed, 74 s, macOS x86_64). It holds the
  five founded-authority cases (narrowed grants, rotated token, ungranted namespace, another service
  of the CA, open with the epoch wrong) and the path-answering stand-in's 6 x 5 grid of a 4xx with
  each of `/result`'s answers (a receipt, `out_of_order`, a diverged status, a 4xx, a 503).
- 261223-085736-8d714e (the architect's probe): the six properties hold with the rule at the
  unpatched authority.
- CI at Detent:9b16d641 (run 51356113574), read with `--log-failed`. The five Linux jobs
  (x86_64-gcc, x86_64-clang, arm64-gcc, asan-ubsan, tsan) each fail only the 413-then-reset row, with
  exit 75, the request kept at sequence 2, and `http response truncated: Connection reset by peer`.
  macos-x86_64 passes test_set; its one failure is test_release_operator ("Subprocess killed").
- Not relied on: the round's 14 mutants, test_set_linkage, the A4 goldens and the suite at
  Detent:27a82d77 are queued or running. They are the correctness lens's and the lead's to read;
  this verdict does not wait on them.

## What I checked myself

Scripts are in `.scratch/detent/review-cli-set-design-2/` in the home checkout. `run.sh [ROUNDS]`
builds Release in the job's checkout and runs `probe.py` on test_set's fixture with the founded
authority. `MINMS` and `MAXMS` set the kill window, 0-40 ms by default.

- Crash window, 261223-093348-355a25 (0-40 ms, 24 rounds, passed). Each round plants sequence
  s+1 in flight, with the twin killed at `persisted`. A twin resends it, and the authority is
  SIGKILLed 0-40 ms in. The authority restarts with the grants narrowed to `other`, so the resend
  meets `400 unauthorized namespace` and the producer asks `/result`. Then the grants return. All 24
  rounds read `refused` (`out_of_order`). `/result` still answers `out_of_order` after the restart,
  and the next set takes s+1 and applies. In every round the kill landed before the authority took
  the request.
- Crash window, wider, 261223-094358-8e5806 (40-400 ms, 30 rounds; exit 1 from a probe bug). The
  kill now lands inside the exchange. 7 rounds had nothing in flight at the kill. 4 were consumed:
  the resend got 400, `/result` gave `applied`, and the state took the sequence. 12 were refused:
  `out_of_order`, which still held after the grants returned, and the next set applied at that
  sequence. The 7 marked BROKEN are the probe's classifier, not the producer. Each is the twin's own
  s+2 in flight at the kill, resent and consumed through `/result`'s `no_change` receipt: the log
  shows "the request left in flight (sequence 11): no_change revision=10", the state at sequence 11,
  and `/result` `(200, 'no_change')`. The probe matched only `applied revision=`. So in all 23
  rounds with a request in flight, the producer cleared it only on `/result`'s status, and
  `out_of_order` never turned into an applied sequence. 261223-094924-b9b585 is the same run with
  the classifier fixed (40 rounds); it was still queued when I wrote this. 261223-094010-e9dd74 was
  an earlier run that expected s+1 when s+2 was in flight, and stopped at its setup check. It is not
  evidence.
- Read, at Detent:a0efe676:
  1. `producer.cc` `publish` (`:492-507`), `without_status` (`:304-307`), the `/open` branch
     (`:535-536`) and `refusal` (`:410-440`), against section 3's table.
  2. `state.cc:408-429` `lookup`: `out_of_order` iff `sequence > high_water`, a receipt by
     sequence, `result_unavailable` for an evicted one, and never `identity_conflict`.
  3. `service.cc:145-174` and `:274-400`. Every 4xx a process gives identical bytes comes from
     these checks, and each depends only on the bytes and the credential. The credentials are fixed
     at start (`service.cc:59`, no reload or signal path in `src/detent_authority`). http's only
     4xx is the body cap's 413 (http `connection.h:264-266`). A second command for a producer while
     one is in flight meets `429 producer_busy` (`service.cc:397`), which retries.
  4. `service_runtime.cc:1651-1655`: `/result` is answered only at the leader, and a follower
     answers 503 (retried). `:1188-1191`: the lookup runs at the read's completion, behind
     `node.read`.
  5. The 9b16d641 CI log (above) and `test_set.py:566-584` after f9133bcd.

## Answers

1. **Does the built rule end the class?** Yes. A request is cleared only on a `status`, from its own
   resend or from `/result`. It is kept only when `/result` gives none, and then the only things
   left are the token, the endpoint or availability, which the operator changes.
   - D1 (the grants narrowed after an applied request): `/result`'s receipt consumes it, and the
     next set publishes the next sequence. 9d44ef `narrowed`; 8d714e `refusal`.
   - The ungranted-namespace wedge: `400`, then `out_of_order`, so it is cleared with `sequence`
     unchanged and later sets in `svc` publish (9d44ef `ungranted`). No 403 is needed (D254 is
     gone).
   - A 404 from another service of the same CA: `/result` gets the same 404, so the request is kept
     at exit 1 with both answers printed. At the authority it is the receipt, then the next set
     (9d44ef `elsewhere`).
   - A 400 on `/open`: the open and its nonce are kept, and the open replays once the epoch is back
     (9d44ef `open`). Every 4xx `/open` can get (401, `publish_forbidden`, `foreign request
     authority`, 404) depends on the credential or the endpoint. Its body holds only the credential's
     fields, `expected_generation` 0 and the nonce, so nothing an operator typed can wedge it.
   - `/result` failing: a 4xx keeps the request at exit 1; a 503 or a transport failure retries
     until the shared deadline, then exit 75, kept. The next set resends `/transactions` first, so a
     kill or a deadline between the two exchanges repeats both (the 6 x 5 grid in 9d44ef). A 4xx at
     the deadline's edge leaves `/result` no time; `send` then returns `retry`, and the request is
     kept at 75, never cleared.
2. **Is `/result`'s answer authoritative?** Yes, for every history I could construct or run.
   - The window that matters is an earlier attempt still in the log when a 4xx arrives.
     Inside one process it does not open: the 4xx checks depend only on the bytes and on
     credentials fixed at start, and a concurrent second command meets `429 producer_busy`.
   - Across a crash, the restarted authority answers `/result` from a settled log. 355a25 and 8e5806 show this
     over 47 kills with a request in flight: 4 consumed by a receipt, 7 by `no_change`, and 36 left
     `out_of_order`, none of which applied later.
   - A lagging or deposed leader: results are answered only by the leader, through `node.read`
     (the consensus library's ReadIndex quorum probe, or its lease under `lease_drift`), and a
     follower answers 503. I relied on consensus's own read tests and did not probe a multi-voter
     authority.
   - A re-founding is a new `cluster`, `group` and `epoch`. Both exchanges then get `400 foreign
     request authority`, so the request is kept at exit 1, and the new credential names a new state
     file. It is never `out_of_order`.
   - An authority restored from an older backup answers `out_of_order` for a sequence it has
     forgotten. That is the restored state's truth, so the producer's mark agrees with it (N4).
3. **The 413-then-reset row on Linux.** It should pin each platform's outcome (F1). On macOS:
   exit 1, the request cleared through `/result`'s `out_of_order`, and the message names
   `request_bytes`, as now. On Linux: exit 75, the request kept at sequence + 1 byte for byte, "the
   outcome is unknown at the deadline", the reset named, and `/result` never asked. All five Linux CI
   jobs at 9b16d641 gave exactly that, under every build flavor's timing, each over several resends
   within its 400 ms deadline. producer-state.md (f9133bcd) states the Linux outcome as a fact. The
   disjunction lets the row pass with the outcome no Linux run has produced, so a change in the
   kernel's or http's behavior, or a false sentence in the doc, would never surface. D152 forbids
   that. Pinning loses no producer coverage: the delivered-413 path is pinned on Linux by the grid's
   unreset 413 rows. A platform with no run yet (FreeBSD's job is skipped) gets its pin from its
   first run, not from either branch.
4. **Is producer-state.md exact, with one mechanism?** Yes, but for two nits. The Answers table is the
   rule: no code clears or keeps a request, and the 401 and 403 paragraph, the `refused` row and the
   premise that a 4xx "refuses the bytes" are gone from the code and the docs. `without_status` keeps
   only retry (409, 429, 5xx) or ask (any other 4xx), which is section 3's row. The nits:
   - N1: from `/result`, the code clears `identity_conflict` as diverged, but the table's "a status
     no row names" keeps it. `lookup` never returns it, so this is unreachable.
   - N2: `Outcome::ask` reaches `refusal` from nowhere.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | test_set's 413-then-reset row accepts either outcome on Linux (`test_set.py:569-584`): the 413 read and cleared, or the reply lost and kept at 75. Linux gives one, and producer-state.md says which. A disjunction wider than its evidence is a loosened check (D152): it passes if Linux ever starts delivering, and the doc's claim would go unchecked. | CI run 51356113574 at 9b16d641: 5 of 5 Linux jobs exit 75, kept, `Connection reset by peer`; f9133bcd's producer-state.md line "Linux drops the unread reply on the reset: exit 75, kept" | Pin each platform. `APPLE`: as now, plus `endpoint.asked[:2] == ["/transactions", "/result"]`. `sys.platform == "linux"`: `after(..., 75, "kept")`, "reset" in stderr, `/result` not in `endpoint.asked`. Elsewhere: a printed SKIP naming the row until a run pins it. Confirmed by Linux CI green at the fixed head. | test strength (D152) | fix round 3 (f9133bcd) |
| N1 | no | nit | this branch | `publish` clears any diverged `/result` status, `identity_conflict` included (`producer.cc:503`), but producer-state.md's "then" rows name only `unknown_session`, `session_fenced` and `result_unavailable`, and send "a status no row names" to kept. `lookup` cannot return it (`state.cc:408-429`). | Read | Name `identity_conflict` in the diverged "then" row, or clear only the three named statuses. | doc exactness | |
| N2 | no | nit | this branch | `Outcome::ask` never reaches `refusal`: `publish` maps it to refused, consumed, diverged, retry or kept, and `/open` maps it to kept, so `case Outcome::ask:` (`producer.cc:416`) is dead. | Read | Optional: let `without_status` return a flag for ask, or keep it. | one mechanism | |
| N3 | no | nit | this branch | producer-state.md's bound paragraph says the authority "may close before its 413 arrives; the producer would then see a write error". Once http-early-reply-drain lands (cli-set lands after it), the drain delivers the 413. | producer-state.md "The bound" | Reword when the pin is bumped. The bound's own fate is the owner's (architecture review, split 2). | doc exactness | |
| N4 | no | nit | main | An authority restored from an older backup answers `out_of_order` for a sequence the lost state applied, and the producer reuses it. The producer agrees with the authority it talks to, so nothing applies twice. | `state.cc:420-421` | None. One sentence in producer-state.md if the owner wants restores named. | terminal-outcome classification | |
| N5 | no | nit | main | `/result`'s lookup compares no digest, so with two state files on one credential a 4xx'd resend can print another body's receipt. Already a hunt row from the architecture review. | `state.cc:422-426` | Hunt row. | terminal-outcome classification | |
| N6 | no | nit | this branch | `publish` asks `/result` with `saved.generation`, not the request's own. They are equal because `/open` runs only after the in-flight request settles, but `State::Request` does not record it. | `producer.cc:496` | Optional: carry the generation in `State::Request`. | one mechanism | |

## Not run

- Linux: no Linux host here. F1's Linux outcome is CI's at 9b16d641, and the pin's proof is CI at
  the fixed head.
- A multi-voter authority, a leader change between attempt 1 and the 4xx, and a lease read under
  clock drift. Q2 relies on consensus's ReadIndex and lease tests for these.
- The round's mutants (fate_skipped, fate_kept, open_cleared and the rest), the suite, and A4 at
  Detent:27a82d77: they were queued when I wrote this.
- 261223-094924-b9b585, the crash-window rerun with the classifier fixed, was queued. Its result
  confirms 8e5806's reading and changes nothing above. If it shows a BROKEN round, that round is a
  new finding.
- A quarantined authority's `/result`.

I am a subagent, not a session of my own, so the session-title rule does not apply.
