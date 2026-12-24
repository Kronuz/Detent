# cli-set review: architecture

Commit: 4e36cdd9
Verdict: D256 and D257 stand: the body's SHA-256 is the right identity, and no receipt made for other bytes can be reported any more. cli-set lands at this code once its round's evidence is green, with one change to the lifecycle (a diverged status forgets the session, so the remedy it names works) and the identity stated as the bytes. The canonical digest's remains and a per-issuance salt are their own quests.
Date: 2026-12-23

This replaces the review at Detent:4f8ebf8c (cli-set:9b16d641), whose rule became D255. That review
called `/result`'s missing digest a hunt row, argued from one state file; F5 showed the second. The
code now binds every receipt read to the request's bytes, at each place a receipt is made or
read, and I found no path that reports another request's receipt. Three things are still open in
the lifecycle, two with a probe below and one by `file:line`. None of them is a receipt taken from
another request's bytes.

Read: the quest file and its two converge rulings; PLAN D253 to D257; the correctness review at
Detent:863767f6 and the design review at Detent:eef55d21; the journal at cli-set:4e36cdd9 with its
class table S1 to S10 and rulings 30 and 31; `git diff 7e46a1e0..4e36cdd9` over `src/`, `docs/` and
`site/`; `producer.cc` whole; `state.cc:236-433`, `state_application.cc:196-222` and `:397-408`,
`state_codec.cc:72-190` and `:380-548`, `service.cc:36-60`, `:160-250`, `:300-440` and `:680-710`,
`service_runtime.cc:1160-1200` and `:1640-1670`; consensus at Detent's pin (consensus:7c51134),
`core.h:1265-1296` and `:2076-2087`; `producer-state.md`, `AUTHORITY_ARCHITECTURE.md:88-103`, the
site's `authority.md:105-163`; `test_set.py`'s `refusals`, `lowered` and `diverged_receipt`.

Evidence at this head. The round's 16 jobs were cancelled when the converge item opened, so no
campaign job stands at cli-set:4e36cdd9. CI 51412224976 at cli-set:5fefa40c (the same code) has
its five Linux jobs (gcc, clang, arm64, ASan and UBSan, TSan) and macos-arm64 green and macos-x86_64
still running. My probes, kept in
`.scratch/detent/cli-set-architecture-2/`, macOS x86_64, on test_set's fixture and the founded
authority:

| Job | What | Result |
|---|---|---|
| 261223-130533-bf97f2 | `run.sh`: test_set's own `diverged_receipt` and `refusals`, then `probe.py`'s `kept_carried`, `reencoded`, `same_bytes` | pass, 236 s: 15 of 15 test_set checks, and every probe property as predicted (10) |
| 261223-130656-6cc1ff | `remedy.sh`: the remedy every diverged status names, from a lost state file and from a lagging one | pass: both as predicted. The lagging one is the defect of section 2, item 1 |

## Answers

1. **The body digest is the right identity.**
   - It is the one value both sides hold for every request. The producer cannot compute the
     canonical digest (it covers the producer's name and the authority's knob codec), and a body
     refused unread (413) or unparsed (400) has no canonical form at all, while `/result` exists to
     answer for exactly those.
   - It depends on nothing but the bytes. The canonical digest was SHA-256 of the `DTACMD01`
     encoding, so a codec revision would have turned every in-flight resend into
     identity_conflict, and the capacity docs carried a proof that no raisable limit enters it.
     Both obligations are gone (`authority-capacity-raise.md`, cli-set:322ce49f).
   - What it gives up: a resend of the same JSON in other bytes is identity_conflict, where the
     canonical digest answered the receipt (bf97f2 `reencoded`: spaced and key-reordered bodies,
     on `/transactions` and on `/result`). The sender then cannot tell "mine applied" from
     "another took my sequence". No sender in the tree is exposed: `detent set` saves the body
     before it sends and resends the saved string (`producer.cc:507`, `:564-567`; mutant
     `resend_reencoded`), and the harnesses dump one dict with one encoder (class table S9). The
     server applies no content decoding to a request, and a relay never forwards a write (no
     `/transactions` under `src/detent_relay`). A future SDK must persist the bytes, which the
     publisher API already says ("retry the same generation, sequence and body",
     `authority.md:120-124`); one that rebuilds the body from fields with an unordered map would
     work under the canonical digest and fails loudly under this one. That is the right side to
     fail on: never a second application, never a wrong receipt.
   - Exactly once does not rest on the digest. A sequence at or below the mark returns before any
     mutation (`state.cc:293-303`, `state_application.cc:207-222`); the digest only picks between
     the receipt and identity_conflict. bf97f2 `reencoded`: after four resends the next sequence is
     revision 3.
2. **A receipt is the request's own on every path I could name**, with one definition to state:

   | Path | What answers | Shown by |
   |---|---|---|
   | A state restored or copied behind the mark, other bytes | identity_conflict, from `/transactions` (`state.cc:298`) and from `/result` (`state.cc:425`) | bf97f2, test_set `diverged_receipt` (413, 400, granted) |
   | A kept request carried by a copy, its sequence taken by another body | the same two sites | bf97f2 `kept_carried`, granted and with the grants narrowed. test_set has no such case |
   | A kept request carried by a copy, applied by the other copy | its own receipt: the same bytes, one application | by reading; the mechanism is `same_bytes`' |
   | A state restored behind the mark that issues the bytes its sequence already carried | that earlier receipt, exit 0 | bf97f2 `same_bytes`; open item 1 |
   | A re-founded authority | founding mints a fresh cluster, group and epoch (`founding.cc:310`); the state file is per cluster (`producer.cc:499`) and the body carries all three, so the old state is not opened. A store wiped under one identity is the rows above, or unknown_session | by reading |
   | A lagging or deposed leader | `/result` runs only at the leader (`service_runtime.cc:1651-1655`; a follower's 503 retries), behind a read confirmed by a quorum after its admission and applied to its index (consensus `core.h:1271`, `:2082-2084`) | by reading; test_multivoter's `/result` after a leader kill, not run at this head |
   | A pruned receipt | result_unavailable (`state.cc:297`, `:432`): diverged, never a receipt | by reading; test_set's Answers matrix |

3. **One mechanism for receipts, with one remain of the old shape.** Every receipt is made with
   `c.request` (`state.cc:388`, `state_application.cc:406`) and read against it (`state.cc:298`,
   `:425`, `state_application.cc:218`); the log carries it (`DTACMD02`, `state_codec.cc:121`,
   `:299`), and the producer has one rule (`producer.cc:506-522`). What is left: the canonical
   digest is still computed. `CommandDecoder` hashes every command it decodes (`Phase::Hash`,
   `state_codec.cc:511-520`, `:546`) into `ValidatedCommand::digest_` (`state.hh:164-185`), and
   `digest()` (`state_codec.cc:181`, `state.hh:484`) still exists. Nothing in `src/` reads either;
   only `test_state.cc:495`, `:520`, `:550` and `:564` do. `state.hh:470-471` ("semantic digest
   ignores JSON layout") and `BOUNDED_APPLICATION.md:17` still describe it. `State::apply` keeps a
   whole `encode` whose bytes it drops (`state.cc:241`), where `digest()` used to validate.
4. **Open, in the lifecycle:** section 2.

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| correctness, cli-set:a0efe676 (fix round 3, D255) | 0 | 1: F4 (a 413 lost to a reset on Linux) | 0 | 0 | 0 |
| correctness, cli-set:749e7580 (fix round 4) | 1: F5 (D255's `/result` answered for a sequence, not a request) | 0 | 0 | 0 | 0 |
| this review's probes, cli-set:4e36cdd9 (fix round 5, D256 and D257) | 0 | 0 | 1: the remedy (6cc1ff), there since cli-set:5dcee0be | 1: `kept_carried` has no test | 1: `same_bytes`, the publisher API's identity |

F4 closed with http's lingering close. F5 is the one row a fix introduced: D255 moved the decision
to `/result`, whose lookup compared nothing. D256 gives the lookup the rule `/transactions` always
had, so the two reads of a receipt are now one rule. Nothing reopened in this round.

## 2. The invariant the current shape cannot hold

The receipt invariant holds: every receipt read by sequence answers only for the bytes it was made
for. Three things it does not cover:

1. **A diverged state file has no way out.** producer-state.md: "The way out of every diverged
   status is the remedy it names, a new producer name." The remedy was designed for a lost state
   file (`quickstart-zero-config.md:555-557`), whose `generation` is 0. A diverged status on a
   state with a session clears the request and keeps `generation` (`producer.cc:531`, `:572`), and
   `/open` is sent only at generation 0 (`producer.cc:541`). After the rename the file names a
   generation of a producer that has no session. 6cc1ff `behind`: a state one set behind gets
   identity_conflict and the remedy line; after the rename and restart, every set is
   `unknown_session`, exit 1, with the same remedy line, and the file still reads generation 1. It
   publishes only once the file is removed by hand, which no message says. The lost file
   (`lost`) publishes right after the rename.
2. **The identity is the bytes, not the issuance.** A state restored one set behind that issues
   the bytes its next sequence already carried takes that receipt. bf97f2 `same_bytes`: `set svc:a '{"default":2}'` prints `applied revision=2`,
   exit 0, while `get svc:a` reads 3; its next set in other bytes is identity_conflict, so the
   divergence shows one set late.
   The publisher API has always meant this ("a retry with the same bytes returns the original
   outcome"); the canonical digest did the same on main. No digest of content can tell two
   issuances apart.
3. **`out_of_order` from `/result` is a read, not a fence.** It says the sequence was open at the
   read index, which is the commit index at the read's admission (consensus `core.h:1271`). The
   producer reads it as "it never will" (`producer.cc:514-517`). That holds while every 4xx without
   a status comes from the process an earlier attempt reached: there each one is decided from the
   bytes, the credential and start-time configuration before the task is queued
   (`service.cc:193-197`, `:334`, `:401`, `:704`), so the same bytes cannot be accepted and then
   refused, and an attempt still inside answers the next one 429 (`service.cc:423`), which retries.
   It does not hold when the refusal comes from elsewhere: a voter whose secrets file differs, or a
   middlebox. Then a request reported refused can still apply, and the next set meets
   identity_conflict. Read, not run.

## 3. The design that ends it

Keep D256 and D257 as built. Then, deletion first:

1. **A diverged status forgets the session.** All five statuses say this file holds no session
   the authority accepts, so the file should stop naming one: clear `generation` and `sequence`
   with the request. The diverged state then is the lost state, whose remedy is the design's and is
   tested (`test_set.py:238-242`). It removes a state (a session the authority has refused) and
   makes the Lifecycle table's diverged column end at "no session" in every row. It cannot take a
   live session: an open at expected generation 0 against a producer that has one is
   session_fenced (`state.cc:259-260`). Cost: two assignments in `producer.cc`, the Answers and
   Lifecycle tables. Test: `remedy.py`'s `behind`, which fails at cli-set:4e36cdd9. The other
   option is to keep the state and have the message also say to remove the file; it leaves two
   remedies for one outcome.
2. **State the identity where it is promised.** producer-state.md and `authority.md` say in one
   sentence that a request is its bytes at (producer, generation, sequence): the same bytes issued
   twice at one sequence are one request with one receipt, and a resend in other bytes is
   identity_conflict. producer-state.md also states item 3's assumption in one line. test_set
   gains `kept_carried` and pins `same_bytes` as defined.
3. **Delete the canonical digest** (answer 3): `Phase::Hash`, `digest_`, `canonical_digest()`,
   `digest()`, the four asserts, the two doc lines. It removes one SHA-256 pass over every decoded
   command on each voter. It is its own quest: it is not in the class, the decoder's step counts
   are pinned (`test_state.cc:491`), and cli-set's set holds four other quests.
4. **A salt, if the owner wants issuance identity.** Because the identity is the body's bytes, the
   producer can make every issuance unique by saving 16 random bytes in the body it builds
   (`producer.cc:472-486`); the authority only has to admit the member
   (`service.cc:326`). `same_bytes` then reads identity_conflict at the restored state's first
   set, not at its first set in other bytes. A copy that carries a kept request still shares its
   receipt, as it should. This adds a member to the public wire, so it is the owner's call.
   Options: keep content identity (item 2 documents it); add the salt in its own quest. I
   recommend the salt, after cli-set lands.

No new mechanism is needed for item 3 of section 2. A fence would be a write through the log for
every refusal; the digest already turns the consequence into identity_conflict at the next set.

## 4. What lands now and what splits

cli-set, at cli-set:4e36cdd9's code plus one commit:

1. Section 3, items 1 and 2, with their two test_set cases and one mutant (`diverged_kept`: the
   session survives a diverged status) that fails `behind`.
2. The round's 16 jobs resubmitted at that commit, CI green, then the correctness re-review of F5.
   It checks the class table's sites and the diff; items 2 and 3 of section 2 are ruled here and
   are not findings.

Splits:

1. `canonical-digest-removal`: section 3, item 3. `src/detent_authority/state.hh`,
   `state_codec.cc`, `tests/detent_authority/test_state.cc`, `docs/BOUNDED_APPLICATION.md`.
   Launchable when cli-set lands.
2. `set-request-salt`: section 3, item 4, on the owner's word.
3. Hunt rows, none blocking: a transaction with a zero digest is a valid command
   (`state_codec.cc:90`; open and close require zero, `:79`, `:85`); result_unavailable prints the
   session's remedy but not that the request's own outcome is unknown (`producer.cc:439-445`); the
   site's outcome table lists `invalid`, which the authority never answers (`authority.md:119`,
   `state.hh:77`); a second voter's `/result` under differing secrets files (section 2, item 3).

Recommended ruling:

> D256 and D257 stand, per the architecture review (cli-set-architecture.md at this commit): a
> request's identity is the SHA-256 of its `/transactions` body at (producer, generation,
> sequence), kept in its receipt and compared at every read of a receipt. Two issuances of the same
> bytes at one sequence are one request and share its receipt; a resend in other bytes is
> identity_conflict. `out_of_order` from `/result` refuses a request on the assumption that the 4xx
> came from the process an earlier attempt reached; producer-state.md says so. A diverged status
> clears the request and the session (`generation` and `sequence` 0), so the remedy it names, a new
> producer name, is the lost state file's and works. cli-set adds that, the two sentences in
> producer-state.md and `authority.md`, and test_set cases `kept_carried`, `same_bytes` and
> `remedy` with one mutant, then resubmits its evidence. The canonical digest's remains leave in
> quest canonical-digest-removal. A salt that makes each issuance unique is the owner's call, quest
> set-request-salt.

## 5. Process causes

| Cause | Where | The change that stops it |
|---|---|---|
| A non-blocking note rested on an argued "cannot happen" | The first architecture review: "`/result`'s lookup compares no digest ... one state file never needs it", while producer-state.md names a second state. F5 was that note | A note that rests on unreachability names the run that shows it, or it is a required probe of the fix round |
| The ruling named a value one side could not compute | D256 said "the request's digest"; the contributor found the producer cannot compute the canonical one, and D257 changed the identity and widened the set to the whole authority by three messages | A ruling that binds two components names, for each side, the bytes it holds and the function it runs, before the fix round starts |
| The class table lists code sites, not the lifecycle's states | S1 to S10 are where a receipt is read. The kept request's resend through `/result`, the shape D256's text names, has no row; the remedy every diverged row names was never run from a state with a session | For a fix in a lifecycle, the class table has a row per state and event of the mechanism's own table, and each "way out" a terminal state names has a run |
| The round's evidence was cancelled under the review | The converge item cancelled the 16 jobs of cli-set:1e371ebe, so this review had no job at its head and ran test_set's two cases itself | A converge item holds new submissions, not the jobs already queued at the head under review |

I am a subagent, not a session of my own, so the session-title rule does not apply.
