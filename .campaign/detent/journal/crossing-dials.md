# crossing-dials: journal

State: ready to land at consensus:94355b8: every job done as required (f319f8, 72d523, 75fd68, a2075f, 6413a2 exit 0; fails-without 64732f exit 8, 1cd019 and 2fe69f exit 1); CI run 52161630902 pending (linux-x86_64-clang rotate_held-caller p99 ratio 3314 us vs 2x1465 us, rerun by the lead)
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

- Round 2 (R1, R2) at consensus:22f5a79: links.h `since.rotation >= rotations_` at both sites
  (wins, await_superseded): a link counts unless its rotation is lower than the owner's, as
  HostTransport reads it. links_test `crossed_split_links` (node 2 as two Links, the reload at the
  accepting one only, both rows by value: established, refused, failed at both ends); model
  gains RA (the reload at the accepting loop ahead of the owner's), per-link rotation, row 15 and
  the `equal-counts` mutant (aborts in every pass); host-connection.md rule 3 names the offer's
  guard (R2) and the moved-link rule. Mutant: refs/mutants/crossing-dials/links-498a047
  (a stale head; the head's is refs/mutants/crossing-dials/counts-equal, consensus:0863f51, `counts_here` with `==`).
- R1 class: a link's rotation read against a Links' or host's rotation counter must agree with
  HostTransport's `link.rotation < counter` (moved), so counts is `>=`. Sweep (grep of rotation
  and rotations_ against comparison operators in links.h, host_transport.h, host_transport_links.h):
  links.h:549 (wins) and :608 (await_superseded) were `==`, now one `counts_here(since)`
  (`since.rotation >= rotations_`, consensus:94355b8) used at both; host_transport_links.h:70
  (`link.rotation < loops_[k].links->rotation()`, setup moved), :83 and :86 (rotate_links, `<`)
  are HostTransport's rule itself; links.h:159 (`rotations_ += rotate`) and :177 are the counter;
  links.h:201, :305, :579 only copy the counter into Since or Link::rotation; host_transport.h
  has no comparison. Per-site probes at 22f5a79 (not evidence): only :608 reverted, 261227-132517-bcac93,
  fails `crossed_split_links`; only :549 reverted, 261227-132516-185752, passes: `wins` reaches
  the rule only when the wait leaves with the own dial still out (its deadline, after a
  check_boot overrun), which no test reaches, so one helper replaces the two copies and
  `crossed_split_links` plus the model's row 15 test the helper.

## Next

1. Jobs at consensus:94355b8 (round 2, below), then CI run 52161630902 (pushed; the run at
   22f5a79, 52159359484, is superseded): `gh run view 52161630902 -R Kronuz/consensus`.
2. Re-review of R1 and R2 (lead).

## Blocked on

Nothing.

## Evidence

Round 2, head consensus:94355b8 (round 1's jobs ran other code):

| Criterion | Evidence |
|---|---|
| A1 | 261227-134328-f319f8 (the crossing ctests incl. `crossed_split_links`, boot_crossed); fails without: 261227-134331-64732f (counts-equal, `counts_here` with `==`: the confirming job for R1), round 1's 261227-122831-6d455c (no-offer-guard, still applies: the guard is unchanged) |
| A2 | 261227-134334-72d523; fails without: 261227-134336-1cd019 (equal-counts), 261227-134427-2fe69f (clears-offered) |
| A3 | 261227-134339-75fd68, 261227-134341-a2075f |
| A4 | suite 261227-134343-6413a2; CI run 52161630902 (running) |
| A5 | `docs/mechanisms/host-connection.md` rule 3 (R2: the guard's abort and the moved-link rule) |

- R1: fails-without 261227-132408-5374f3 at the stale mutant (both `==` sites): crossed_split_links'
  skew row asserts `*o1.value && !*o2.value` and fails ("rotation at A only: node 1's dial linked,
  node 2's linked; established 2 and 2, refused 0 and 0": node 2 answered at once); passed at
  22f5a79: 261227-132405-0cad1c. The reviewer's probe: 261227-131345-e4523e (fail), 261227-131456-1fc378 (pass).
- Model at 22f5a79 (superseded by the head's jobs): 0 of 1244123, 12408914, 1364614, 64441888
  orders violate; equal-counts: 32304, 254934, 18619, 1743200 abort; row 15 BAD abort under it.
- Round 1's jobs (other code, not counted): 261227-122824-4459ce, -122828-70b77c, -122834-12e433,
  -122903-24929b, -122905-78662d, -122908-8222df.

## Result

D1 is built in include/consensus/transport/links.h (+27/-20): the higher node holds its answer
to a lower node's counting crossing dial until its own dial has its answer (refuses at the
deadline), answers a link that moves at once at once, and adopt never clears `offered`; the
offer wakes `changed` when it ends, a rotating reload wakes every slot, and the offer refuses an
accepting reply read while a link counts here (the boot-row guard, a ruling below). No wire byte
changes. links_test gains crossed_after_adopt, crossed_lower_moved, crossed_lost_dial and
replaced_crossing (rows 6, 7, 10, 13; failed 0 and 0 at both ends now, 1 at node 1 before), a
counts row in crossed_rotation that checks node 2's answer waits, and a boot_crossed row for the
guard, each its own ctest. test/transport/crossing_dials_model.py runs as a ctest: 0 violating
orders of 1,330,216 across its four passes. host-connection.md rule 3 and its test table state
the rule; docs/design/crossing-dials.md names the tests and the guard. Cost: in a crossing the
lower node's dial completes about half a round trip later (not measured); links_test whole runs
5.0 s. Open: CI 52152608508; rpc-lane.md's Failure row reference (outside the file set).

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
