# cli-set: journal

State: waiting on jobs 0c8561 6b6e58 fd8953 bd97a7 45c98f 4c38a7 886e26 61fe0c 140093 88976c 7ee31c 8e6ef9 45e47f 12a5c9 a6177c c2a222 885638 9e49b4 d79d1c

Lead, at 4e36cdd9: converge ruled D258 (architecture review Detent:1de66c48). D256 and D257 stand;
a diverged status forgets the session too, so the remedy works; producer-state.md states the bytes
identity and that /result's out_of_order is a read; test_set adds kept_carried, same_bytes and
remedy, a mutant each; the 16 cancelled jobs of round 5 are resubmitted at the new head.

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Fix round 6 (D258), code at cli-set:13c22f00: producer.cc's `settle` clears the request on every
  settled answer, takes its sequence on consumed and zeroes `generation` and `sequence` on diverged,
  for the in-flight resend and the new request alike. After a diverged in-flight answer the same
  run opens a session (the lost state's path): session_fenced while the old session lives, a new
  session after the remedy.

## Next

1. Read each job whole when it ends (fails-without "failed" = survived; grep every FAIL); fill the
   Evidence table. If test_relay_read_lease fails in the suite again, name the job (N10).
2. Then the lead's design-lens review of D258 and the correctness re-review of F5.

## Blocked on

- Nothing blocks.
- Carried, for the lead: design N2, N4, N5, N6; correctness N6 (see cli-set:7e46a1e0's journal).
  The canonical digest's removal is quest canonical-digest-removal; the salt is the owner's.

## Messages

- msg-1488, msg-1499, msg-1500, msg-1501, msg-1502: answered (see cli-set:4e36cdd9's journal).

## Evidence

Rounds 4 and 5: cli-set:7e46a1e0's and cli-set:4e36cdd9's journals (round 5's jobs were cancelled).
Fix round 6, code at cli-set:13c22f00 (ready at 8068e547). All ids 261223-:

| Criterion | Evidence |
|---|---|
| A1 | test_set 133405-0c8561 (passed: 210 PASS, 0 FAIL, kept_carried, same_bytes, remedy included), test_authority_state 133721-6b6e58, test_authority_service 133723-fd8953; fails-without: lookup_unbound by diverged_receipt 133725-bd97a7 and by test_authority_state 133727-45c98f, apply_unbound 133729-4c38a7, application_unbound 133731-886e26, codec_digest_dropped 133733-61fe0c, image_digest_zeroed 133735-140093, body_digest_zero 133737-88976c, runtime_digest_dropped 133739-7ee31c, producer_digest_wrong (refusals) 133741-8e6ef9, resend_reencoded (refusals) 133743-45e47f; new: diverged_kept (remedy) 133745-12a5c9, lookup_unbound (kept_carried) 133748-a6177c, apply_unbound (same_bytes) 133750-c2a222 |
| A2 | round 4's stand (get's path unchanged) |
| A3 | suite 133756-d79d1c |
| A4 | release ctests under /bin/bash 3.2 133752-885638; door census 133754-9e49b4 |
| A5 | CI at round 6's head (pushed at the waiting State) |

## Class sweeps

Rounds 1-5: in git (cli-set:7e46a1e0's and cli-set:4e36cdd9's journals; round 5's S1-S10 stand).

Fix round 6, class: a terminal status whose named way out does not work from every state.
Invariant: after a diverged status the state file names no session, so its next set opens one,
which publishes once the producer has a new name. Sites, the Lifecycle table's diverged column:

| State x diverged | Before | Now | Value test | Mutant |
|---|---|---|---|---|
| no session / `open` in flight (`/open`: session_fenced) | `open` cleared, generation 0 | unchanged | kill_retry's removed S/producer; remedy's second set | |
| session, idle (`/transactions` or `/result`: any of the five) | request cleared, generation kept | generation, sequence 0 | outcomes (unknown_session, out_of_order, identity_conflict, session_fenced: NO_SESSION); answers (the five rows and /result's session_fenced: forgotten); diverged_receipt; same_bytes; remedy (published after the rename) | diverged_kept (remedy) |
| `request` in flight (its resend diverged) | request cleared, generation kept, the new one sent in the old session | generation, sequence 0, then the open | outcomes (in-flight out_of_order, then the open's session_fenced); kept_carried (granted and narrowed) | diverged_kept (one `settle` for both sites); kept_carried's lookup_unbound |
| `/result`'s out_of_order (refused, not diverged) | session kept | unchanged | answers' out_of_order rows: cleared, session kept | result_order |

Identity (D257, D258): same_bytes pins the restored state's identical bytes to the earlier receipt
and its next other-bytes set to identity_conflict (mutant apply_unbound).

## Result

<pending>

## Rulings I made

Rulings 1-29: journal/cli-set-history.md (moved at round 6, unchanged).

30. D256's digest: the SHA-256 of the exact `/transactions` body, which the command carries into the
    log and the receipt keeps in place of the canonical digest (one digest per receipt). The
    canonical one is out of the producer's reach: it covers the producer's name (producer.json has a
    token, not the name), the authority's binary knob codec, and a 413 body may have no encoding
    under request_bytes. So a resend must be byte for byte, which the producer's always is; the
    authority API docs say so. Open and close carry a zero digest (validated, like the nonce).
31. `/result`'s `digest` is 64 lowercase hex characters and required; anything else is a 400.
32. D258's forget: one `settle` step for the in-flight resend and the new request. A diverged
    in-flight answer goes on to the open in the same run, as a lost file's first set does: before
    the remedy it meets session_fenced (an open at 0 cannot take a live session, state.cc:259), after
    it the new session publishes the set without a second run.
33. Each new case's mutant: remedy kills the new `diverged_kept`; kept_carried kills the authority's
    `lookup_unbound` (the in-flight path through /result, which diverged_receipt does not take);
    same_bytes kills `apply_unbound` (its other-bytes set would take sequence 3's receipt).
34. `resend_reencoded` and `result_order` no longer applied (their context moved with `settle`, and
    result_order's already missed round 5's digest line): regenerated against cli-set:13c22f00,
    same mutation.
