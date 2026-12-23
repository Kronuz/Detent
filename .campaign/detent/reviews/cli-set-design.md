# cli-set review: design

Commit: 7f12ad14
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This reviews D258 (with D256 and D257) as built at Detent:7f12ad14, the code at Detent:13c22f00,
as one mechanism: the body digest as the request's identity, `/result` bound to it, the authority's
receipt and apply paths, the codec and DTACMD02, the producer's `settle` step, and what a diverged
status does to the session. It replaces the review at Detent:749e7580, which predates D256-D258.

The identity is one rule at every site, and nothing reads the canonical digest. The forget works for
the diverged file itself, and the three new cases are value checks with a mutant each. One finding
blocks. The remedy that D258 makes the way out of every diverged status is a new producer name. The
authority numbers each name's sessions from generation 1, and a `/transactions` body names neither
its producer nor its session. So after the rename, every other state file of the old name addresses
the new name's session. That includes the copy the remedy message names ("another state publishes
with this credential"). Probe 261223-140202-a86488: a request kept by that copy, already applied
under the old name, is applied a second time and overwrites a later set (F1).

## Evidence I relied on

- test_set 261223-133405-0c8561 at Detent:13c22f00, passed. The job log keeps only ctest's result
  line, so I read the slot's `Testing/Temporary/LastTest.log`, the same run (13:34 to 13:36): 210
  PASS, 0 FAIL. Among them are `kept_carried`'s 3 checks, `same_bytes`' 4 and `remedy`'s 3, plus
  `outcomes`' and `answers`' forgotten rows.
- The suite 261223-133756-d79d1c at Detent:8068e547 (the same code): 267 of 267 passed.
- The fails-without jobs ended so far all killed their mutant (exit 1):
  - 133725-bd97a7: `lookup_unbound` by `diverged_receipt`.
  - 133727-45c98f: `lookup_unbound` by test_authority_state.
  - 133729-4c38a7: `apply_unbound`.
- test_authority_state 133721-6b6e58 and test_authority_service 133723-fd8953 passed.
- CI 51421021851 at Detent:7f12ad14 is green on all five Linux jobs and on macos-x86_64 and
  bindings-macos-15. macos-arm64 failed with "not acquired by Runner", a runner shortage.
- RPM 51421021152 passed its producer job. One job failed: Install (x86_64, opensuse-tumbleweed)
  got mirror 404 and 403 errors for systemd. That is infrastructure, not this code.
- Consensus at Detent's pin (consensus:7c51134), `core.h:1271`: `admit_read(PendingRead{...,
  durable_.commit_index, ...})`. The read index is the commit index at the read's admission, as
  producer-state.md says.

## What I checked myself

The scripts are in `.scratch/detent/review-cli-set-design-4/` in the home checkout. `rename.sh`
builds the four targets in Release, and `rename.py` runs four cases on test_set.py's fixture and
the founded authority. Each case's prediction was written before the run.

| Job | What | Result |
|---|---|---|
| 261223-140202-a86488 | `rename.sh` at Detent:7f12ad14 (macOS x86_64), reading keys through the authority's strong `/read` | exit 1, every case as predicted: three FAIL, one PASS (table below) |
| 261223-135356-f3a26b | the same, with keys read through `detent get` | superseded. `copy_joins` FAILed and `kept_after_rename` PASSed as in a86488. The two re-application cases stopped at a setup read: `get` still read 2 twenty seconds after revision 3 under `cli2`, past the authority's restart (Not run) |

| Case | Steps | Observed (a86488) |
|---|---|---|
| `forgotten_reopens` | A keeps sequence 2, applied under `cli` at revision 2 with its answer lost (`applied_unanswered`). B, a copy one set behind, meets identity_conflict and forgets its session (D258). The producer is renamed `cli2`. B opens `cli2`'s generation 1 and sets `svc:a` to 3 (revision 3). Then A's file is put back and sets `svc:c`. | stderr `detent: the request left in flight (sequence 2): applied revision=4`, then stdout `applied revision=5`. `/read` gives `svc:a` = 2 at revision 4: A's request applied twice, and B's later 3 is lost |
| `lost_reopens` | The same, with B a removed state file (session_fenced), the design's own remedy for a lost file | identical: revision 4, `svc:a` = 2 at revision 4 |
| `copy_joins` | A never diverged (sequence 2, nothing kept). After the rename, B publishes twice in `cli2`. | A's next set prints `applied revision=5`: sequence 3 in B's session. B's next set is identity_conflict, and B forgets again |
| `kept_after_rename` | A's kept request after the rename, before any `cli2` session | unknown_session. The same run opens `cli2` and prints `applied revision=3`, exit 0, `{"generation":1,"sequence":1}`. `svc:a` stays 2 at revision 2 (PASS) |

I read the following at Detent:7f12ad14:

- `producer.cc` whole.
- `state.cc:236-433`.
- `state_application.cc:150-230` and `:380-420`.
- `state_codec.cc:72-160`, `:280-300` and `:432-470`.
- `service.cc:300-372` and `service_runtime.cc:1185-1191`.
- `prepared.cc:55-98` and `node.cc:355-380`.
- producer-state.md whole and the site's `authority.md:40-160`.
- From test_set.py: `outcomes`, `answers`, `applied_unanswered`, `grant`, `kept_carried`,
  `same_bytes` and `remedy`.
- The three new mutants' patches.
- `git apply --check` of all 27 mutant patches at the head: every one applies.

## Answers

1. **One identity rule, applied at every site; nothing reads the canonical digest.**
   - Every receipt is made with `c.request` (`state.cc:388`, `state_application.cc:406`) and read
     against it (`state.cc:298`, `:425`; `state_application.cc:218`).
   - `c.request` has one source, the SHA-256 of the exact body (`service.cc:331`).
   - DTACMD02 carries the digest in both encoders and in the prefix that both decoders share
     (`state_codec.cc:114-121`, `:142-153`, `:292-299`, `:439`).
   - The image keeps it (`state_image.cc:93`, `:307`).
   - `/result` requires the digest and passes it to `lookup` (`service.cc:367-372`,
     `service_runtime.cc:1189-1190`). The producer sends the digest of the bytes it saved
     (`producer.cc:513`).
   - DTACMD02 is the only command tag in the tree.
   - `canonical_digest()` (`state.hh:175`) and `digest(const Command&)` (`state_codec.cc:181`) are
     read only by `test_state.cc:495`, `:520`, `:550` and `:564`. `Phase::Hash`
     (`state_codec.cc:467`, `:511`) still computes the digest for no reader; that is
     canonical-digest-removal's.
   - `node.cc:368`'s `proposal.digest_` is a different digest: the SHA-256 of a whole proposal
     batch (`prepared.cc:79`). It identifies a waiter, not a request.
2. **The forget works for the diverged file and strands nothing, but it lets a set apply twice.**
   - `remedy` checks the whole sequence by value:
     - identity_conflict leaves `{"generation":0,"sequence":0}`;
     - the next set's open is session_fenced, and the file stays the same;
     - after the rename, the set prints `applied revision=3` and saves
       `{"generation":1,"sequence":1}`.
   - In flight, `outcomes` and `kept_carried` show that the open follows in the same run (session_fenced).
     `kept_after_rename` shows the half after the rename (N3).
   - Nothing is stranded:
     - `settle` clears the request and the session in one save (`producer.cc:526-531`).
     - A request is saved only once a session exists (`:548-572`), so no file holds a request at
       generation 0.
     - The forgotten file's open saves its nonce before sending and replays it
       (`state.cc:254-257`).
     - While the open is fenced, a set saves nothing and exits 1.
   - The double application has three causes:
     - An open at expected generation 0 for a name the authority does not know creates generation 1
       (`state.cc:259-272`, `state_application.cc:161-169`).
     - A body names only (generation, sequence) (`producer.cc:473-486`).
     - The producer is taken from the credential (`service.cc:312`), which the remedy renames.
   - So the new name's sessions answer the old name's bodies. That is F1.
3. **kept_carried, same_bytes and remedy are value checks, each with a mutant it kills.**

   | Case | What it checks by value | Mutant | Job |
   |---|---|---|---|
   | `kept_carried` | `/result` for the kept body's digest is `(409, "identity_conflict")`. Granted and narrowed: the stderr prefix and the open's session_fenced line, no "applied", `NO_SESSION` | `lookup_unbound`: the narrowed resend and the direct `/result` take the other request's receipt | 133748-a6177c |
   | `same_bytes` | `(0, "applied revision=2\n", "")` and `behind \| {"sequence": 2}`; the key reads 3; the next set in other bytes is identity_conflict with `NO_SESSION`; the state that was never behind gets revision 4 | `apply_unbound`: the other-bytes set takes sequence 3's receipt | 133750-c2a222 |
   | `remedy` | the three steps of answer 2 | `diverged_kept`: `{generation 1, sequence 1}` after identity_conflict | 133745-12a5c9 |

   The three mutant jobs are queued. `diverged_kept` mutates the one `settle`, so `outcomes`' and
   `kept_carried`'s `NO_SESSION` checks would fail on it too. `result_order` has no job at this head
   (N4).
4. **producer-state.md is exact, except for two nits.**
   - The identity sentence (`:88-92`) matches `state.cc:298` and `:425-428`. Its "exactly once
     rests on the sequence" holds within one producer name only (F1), as does `authority.md:135`.
   - The out_of_order paragraph (`:97-102`) matches consensus `core.h:1271` and `producer.cc:515-518`.
   - The Answers and Lifecycle tables' diverged column matches `settle` and the open path row for
     row.
   - N1 and N2 are the two nits. N7 of the review at Detent:749e7580 still stands (`:61-62`).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | A set applies twice after the remedy. The remedy renames the credential's producer. The authority numbers the new name's sessions from generation 1 (`state.cc:272`, `state_application.cc:169`), and a body names neither producer nor session (`producer.cc:473-486`; the producer is the credential's, `service.cc:312`). So any other state file of the old name addresses the new name's session. A request it keeps (applied under the old name, its answer lost) is resent into that session and applied a second time, over a later set. The kept-request resend and the remedy are `detent set`'s; the per-name numbering is main's. Without D258 the same happens from a removed file (`lost_reopens`, the design's remedy). With D258's forget it happens from a live copy (`forgotten_reopens`), which is the case the remedy message names. And a copy that never diverged publishes into the new session (`copy_joins`), so the rename does not separate two states. | Probe 261223-140202-a86488: `forgotten_reopens` and `lost_reopens` print `the request left in flight (sequence 2): applied revision=4`, and `/read` gives `svc:a` 2 at revision 4 where it was 3 at revision 3. `copy_joins` publishes at revision 5 in B's session | The lead's ruling. Option 1: a new producer's first session gets a generation no other producer of the cluster holds, for example one above every generation in the state, or the open's log index. Then a body names exactly one session. There is no wire member and no producer change; the first-open replay check (`state.cc:255`, `state_application.cc:156`) compares the nonce and the expected generation it opened at. Option 2: a transaction carries its session's open nonce (`Command::nonce` exists and is zero for transactions, `state_codec.cc:90`), and the authority fences a mismatch. That adds a wire member, so it is the owner's call. Option 3: keep the numbering, and make the remedy text (`producer.cc:440-446`) and producer-state.md require every other copy and backup of the state file to be destroyed before the rename. That leaves the double application one missed copy away. I recommend option 1. Test: test_set `renamed`, with `forgotten_reopens` and `copy_joins` by value. After the remedy, the other copy's kept request gets a diverged status, nothing is applied, `svc:a` reads 3 at revision 3, and the copy's next set does not publish in the new session. It fails at Detent:7f12ad14 (a86488); its mutant reverts the fix | exactly once across a producer rename: a body applies only in the session it was made for | "" (`lost_reopens`: present since the remedy text; D258 extends it to live copies) |
| N1 | no | nit | this branch | producer-state.md:107-108 says the open at 0 is "session_fenced while the producer's session lives". The fence holds while the authority knows the producer name, a closed session included: `state.cc:259` compares generations, not `active`. No producer is ever removed: `producers_` is only ever `.set`, at `state.cc:275`, `:290`, `:393`, `state_application.cc:417` and `state_image.cc:322`. | Read | "while the authority knows the producer name" | doc exactness | |
| N2 | no | nit | this branch | producer-state.md:101-102: "the next set then meets `identity_conflict`". That holds only in other bytes; the same bytes get the receipt (`same_bytes`). | Read | "the next set in other bytes" | doc exactness | |
| N3 | no | gap | this branch | Ruling 32 says that after the remedy "the new session publishes the set without a second run". No test_set case covers it: an in-flight diverged answer followed by a successful open and publish in one run. It holds at this head. | a86488 `kept_after_rename`: unknown_session, `applied revision=3`, exit 0, `svc:a` 2 at revision 2 | Optional: a test_set row | the remedy works from every state | |
| N4 | no | gap | this branch | `result_order`'s patch was regenerated in 13c22f00 (ruling 34). Its only job, d65318, ran the old patch at Detent:749e7580, and no job of this round runs the new one. The class table names it for `/result`'s out_of_order row, which is the line D258 now draws between refused (session kept) and diverged (forgotten). The value check passes in 0c8561 ("then /result's out_of_order: exit 1, the request cleared"). | `campaign job list`; journal ruling 34 | Resubmit `TEST_SET_CASES=answers` with the patch at the head | test strength | fix round 6 (13c22f00) |
| N5 | no | nit | this branch | `tests/detent_authority/test_daemon.sh:84` asks `/result` with a foreign epoch and no digest. Since D257 a missing digest is also a 400 (`service.cc:368-372`), so the line passes whether or not the epoch fence works. | Read | Add a 64-hex `digest` | test strength | fix round 5 (D257) |
| N6 | no | nit | this branch | The remedy message names "another state publishes with this credential". But a rename moves every state of the credential (`copy_joins`), so with two live states no rename ends the divergence; one state must go. With F1's option 1 or 2, the other copy meets session_fenced instead of joining. | a86488 `copy_joins` | The message could say to remove the other state. The lead's or the owner's call | the remedy works from every state | |

Carried unchanged from the review at Detent:749e7580: N2 (the dead `case Outcome::ask:`, now at
`producer.cc:430`), N4, N6 (`/result` is asked with `saved.generation`, `producer.cc:511`; `settle`
zeroes it only after the answer), N7, N8, N9 and N10. N5 there is closed: `lookup` compares the
digest (`state.cc:425`).

## Not run

- Linux or FreeBSD runs of the probe. Every run here is macOS x86_64.
- Whether `detent get` lagging an authority restart (f3a26b: 2 read for 20 s after revision 3) is
  the managed agent's reconnect backoff or a defect. a86488 reads through `/read` instead.
- The queued fails-without jobs: 886e26, 61fe0c, 140093, 88976c, 7ee31c, 8e6ef9, 45e47f, and the
  three new mutants 12a5c9, a6177c and c2a222. Also A4's 885638 and 9e49b4.
- A multi-voter authority behind `/result`, unchanged since the last review.
- Any fix for F1. Option 1's replay-check change and its log or image effects are for the fix
  round to work out.

I am a subagent, not a session of my own, so the session-title rule does not apply.
