# roadmap-v1-1: journal

State: ready for review
Quest: .campaign/detent/quests/roadmap-v1-1.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Merged main (D284 rows were missing from the branch), read PLAN D274-D284, the quests' Outcomes, CHANGELOG, the v1.0.0 release assets, PRODUCTION_CONTRACT.md and the site pages that link the roadmap.
- Rewrote site/src/content/docs/roadmap.md at c4c20908: Today, v1.1, v1.2, Not Scheduled (Knob Model, Reader and Bindings, Operations and Observability, Build and Release, Qualification). The Stage table, Status at a Glance, the Distribution section and the release plan are gone. `#knob-model` and `#build-and-release` stay (faq.md, reference/knobs.md, architecture/dependencies.md link them; those pages are outside my file set).

## Next

1. Jobs: site build + link check (A2). Lead reads the page (A3).

## Blocked on

Nothing blocks the quest. Out-of-set pages the lead may want touched (I did not):

1. site/src/content/docs/reference/knobs.md:23-28 says "There are no string ... knobs" and links #knob-model; short-string `get_as` is on main (unreleased, v1.1), so it is stale at v1.1.
2. site/src/content/docs/architecture/dependencies.md:70 links #build-and-release for "publishing the pinned set with each release", which the page now lists under Build and Release as not scheduled (still true).
3. Claims for the lead's A3 read: (a) legacy-i is listed as v1.1 scope but `git grep image_format|flat-v1|legacy_anchor|paged-v2` over src, include, bindings, site finds nothing on main (one test line, tests/detent_delivery/test_managed_config.cc:207-212, and historical docs), so its code is largely landed; the page says "the last names of the old formats leave the source, tests and docs". (b) v1.1's tag validation (PLAN row) says first read held 200/200 exclusive while D276/D278 record 79 of 80 and 19 of 20 runs; the page states both.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `site/src/content/docs/roadmap.md`: "## v1.1" lists D284's items (operator input doors, short strings steps 1 and 2, `detent set` latency, client performance with reader-s7-s9, the three removals) and "## v1.2" (RC-3, RC-4, detent-image); "## Not Scheduled" keeps the five public groups |
| A2 | 270101-155248-fc3801 (passed: check_docs, site build 60 pages, link check 0 broken of 5048); check site 270101-155618-77953a passed |
| A3 | [manual] the lead (2027-01-01) read the page at c4c20908 against D284 and the Milestones rows: the v1.1 and v1.2 lists match D284; the first-read figures are D276/D278's (79 of 80, 19 of 20) and the tag bar is the v1.1 row's; `detent set` and the short-string step 1 are stated as on main |

## Result

Rewrote the roadmap page (see Doing); site build and link check pass. <When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. The page cites no campaign ids (PLAN, quest names); it names the work by its outcome and links only repository files that exist (PRODUCTION_CONTRACT.md, design/short-string.md, results/first-read-repeat.md, CHANGELOG.md, issue #104).
2. Today's claims come from: release assets (gh release view v1.0.0), PRODUCTION_CONTRACT.md topology, ci/release workflows (FreeBSD builds, qualified at release), reference/cli/detent.md (`detent set`, one definition per command), benchmarks.md (set 169-175 ms), D276/D278 (first read), include/detent/reader.hh and bindings (ShortString). Unscheduled items each checked absent: no /metrics, no dry-run, no .pyi, no change-notification API, health schema not versioned (health.md), no Debian/ports/container packaging.
3. Dropped the old Distribution section and stage narrative: shipped in 1.0.0, so not roadmap.
