# crossing-dials: journal

State: waiting on jobs 261227-122824-4459ce 261227-122828-70b77c 261227-122831-6d455c 261227-122834-12e433 261227-122837-cfc204 261227-122903-24929b 261227-122905-78662d 261227-122908-8222df
Quest: .campaign/detent/quests/crossing-dials.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 at consensus:498a047: D1 in links.h (wait in await_superseded, wins by rotation, adopt
  never clears `offered`, wakes at offer end and rotating reload) plus the offer's guard; links_test
  cases crossed_after_adopt (row 6), crossed_lower_moved (7), crossed_lost_dial (10),
  replaced_crossing (13), crossed_rotation's counts row, boot_crossed's guard row, each its own
  ctest; test/transport/crossing_dials_model.py as a ctest; host-connection.md rule 3; the note.
- Mutants: refs/mutants/crossing-dials/links-4116748 (consensus:a16e186, head with links.h at
  4116748) and refs/mutants/crossing-dials/no-offer-guard (consensus:dbd34ce, the guard dropped).
- Probes (not evidence): 261227-122240-f62073 at 8fc9114: the 5 crossing cases 25 of 25 pass,
  links_test whole 5.0 s, model 0 violations in 0.7 s; at links.h of 4116748 all 5 fail.
  261227-122511-d20919 at 6e8f0a3: links_test and boot_crossed x3 pass; no-offer-guard fails
  boot_crossed's new row (node 1 links c); dropping D1's wait clause fails crossed_rotation,
  crossed_after_adopt, crossed_lower_moved, replaced_crossing and simultaneous (crossed_lost_dial
  passes there: the lost dial never links).

## Next

1. Read the jobs: A1 4459ce (head), 70b77c (links-4116748, fails-without), 6d455c (no-offer-guard,
   fails-without); A2 12e433 (ctest), cfc204 (clears-offered, fails-without); A3 24929b (TSan
   links + rotate x20), 78662d (TSan peers x20); A4 suite 8222df. Branch pushed at 498a047: CI run.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <pending> |
| A2 | <pending> |
| A3 | <pending> |
| A4 | <pending> |
| A5 | `docs/mechanisms/host-connection.md` rule 3 ("A crossing: ...") |

## Result

<pending>

## Rulings I made

- The note's D1 item 4 was wrong in one row: with adopt no longer clearing `offered`, the boot
  row "offered dial, other boot, refused at the newcomer's accept" relied on the removed
  `now.offered != link` arm when the dial's own check of the peer admits it again (a stale
  answer): the dial would take the lane and leave the newcomer's link counting at the newcomer
  only. Kept a narrower guard instead (D152): the offer refuses an accepting reply read while a
  link counts here (`link->remote.refused || find(peer, lane)`). The model counts such a reply as
  an abort and still finds 0 violating orders under D1, so no non-boot order reaches it.
  boot_crossed gains the row "c refused, then admitted"; the note's D1, item 4, D3, Contracts and
  Checks say so. Class: an offered dial that lost the lane while its hello was out gives up at its
  reply. Sites: the D1 crossing (cannot occur: model), the moved link (never counts: model row 5,
  crossed_rotation moved row), the lapsed boot (boot_crossed's new row).
- wins keeps its last line verbatim behind an early `if (offered && counts) return offered ==
  lapsed;`, so mutant_commit.py's `refuse-when-offered` and `accept-when-offered` still apply
  (that file is outside the file set).
- await_superseded returns nothing new: wins tells a dial still out at the deadline (it refuses a
  counting crossing dial while `offered` is out), so the note's "return whether the dial is still
  out" is not needed; the note says so.
- replaced_crossing (row 13) moves node 1's link with `supersede` and closes it after both dials
  end: a `close()` at the rotation lets node 2's run read close_notify before its adopt resumes,
  which makes the outcome depend on the reactor's order (DL at both, or none). supersede is the
  model's state exactly (stops counting at L, not yet learned at H).
- crossed_lost_dial (row 10) loses node 1's dial by aborting its connection while node 2's check
  of it holds, and releases node 2's check 300 ms before node 1's, so that at links.h before D1
  node 2 clears its dial before node 1 accepts node 2's dial.
- The model's file is test/transport/crossing_dials_model.py (the file set's name), not the note's
  docs/design/crossing-dials-model.py; the note now names it.
- rpc-lane.md's Failure row "The peer rotates at the same moment" is outside the file set; its
  text (crossed dials settle by rule 3, no end aborts a link the other started) stays true. The
  lead may want its `links_test crossed_rotation` reference widened to `crossed_*`.
