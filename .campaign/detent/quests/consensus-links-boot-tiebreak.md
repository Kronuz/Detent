# consensus-links-boot-tiebreak: A link held for another boot of the same node yields to a newcomer the boot check admits

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-links-boot-tiebreak`.

## Outcome

Xapiand's B29 (msg-538), at consensus:901b677. In Links, the acceptor's tie-break wins() (links.h:441-447) refuses
any hello on a lane whose slot holds an undrained link, applied at :321 after check_boot passed. It assumes the held link is
the same process, but hellos carry boots (M7): a held link of another boot is a second process, and a link admitted under one
check_boot answer outlives that answer. A hot copy of node 6 linked while A admitted any boot keeps the live original refused
every 200 ms until its 2 s window closes and it exits 'duplicate' (about 1 in 20 leader-change rounds in Xapiand). After this
quest, when a held or offered link's remote boot differs from the newcomer's, the acceptor re-runs check_boot on the held
hello and replaces the held link if the check now refuses it; equal boots keep today's tie-break.

## Acceptance criteria

- A1 Xapiand's deterministic test: Links A with check_boot admitting every boot; C (node 6, boot c) dials A and links; A's
  check then refuses c; B (node 6, boot b) dials A: B links and C's link ends (its calls end as a link end does). It fails at
  main (`--fails-without`: B refused for as long as C lives).
- A2 A table in the journal of every pairing at the tie-break (held vs newcomer: same boot, different boot with the held one
  still admitted, different boot with the held one refused; crossed dials; a replaced link's calls and frames), each row with a
  test that checks values; a mutant that skips the re-check is killed.
- A3 The suite, TSan and CI pass at the landed commit.

## Contracts

Provides consensus:links: no frame or API change; check_boot may now run again for a held hello. Xapiand takes it with its next consensus pin move: tell its lead.

## Decisions

Lead: planned on Xapiand B29 (their option a, re-check on a differing boot; not a recheck API, not a change to M7). Starts after consensus-fetch-off-group-loops frees links.h and test/transport (D173 reworks links.h).

## May land early

None.

## Tasks

None: one contributor.

