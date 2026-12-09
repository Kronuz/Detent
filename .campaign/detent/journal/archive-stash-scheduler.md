# archive-stash-scheduler: journal

State: ready for review
Quest: .campaign/detent/quests/archive-stash-scheduler.md (the lead's; never edit it)

## Doing

Nothing: both repositories archived, the doc updated.

## Next

1. Land (low risk: checks green, the lead reads the diff).

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | manual: the lead, 2026-12-08, on the owner's word ("Archive stash and scheduler"): `gh repo archive Kronuz/stash` and `Kronuz/scheduler`, then `gh repo view` printed `"isArchived":true` for both |
| A2 | `docs/dev/superseded-libraries.md`: "`stash` and `scheduler`, archived 2026-12-08 by the owner's decision" |

Before archiving, the doc's sweep grep over every main checkout under `~/code/Kronuz` found no
build pin on either: logger fetches Kronuz/wheel (`logger/CMakeLists.txt:10`); Xapiand, prism,
http-log and Detent's build carry no stash or scheduler entry. The one remaining fetch is Detent's
historical harness `docs/design/async-drivers-bench/CMakeLists.txt:22,41`, which keeps resolving
on an archived repository (D73). task's `scheduler.hh` is task's own header.

## Result

Kronuz/stash and Kronuz/scheduler are archived; `docs/dev/superseded-libraries.md` moves them to
"Already archived", re-sweeps at Xapiand:6d1ffbe06, logger:bb4876d, prism:5487d43,
http-log:5d440ca and Detent:04a2ce6c, and leaves cluster as the one superseded, unarchived row.

## Rulings I made

- Left the async-drivers-bench harness pinned to the archived repositories: it is a record of a
  past measurement, and its pins still resolve.
