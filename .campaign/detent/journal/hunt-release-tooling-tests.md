# hunt-release-tooling-tests: journal

State: waiting on jobs 261231-204938-19592a 261231-204942-76f054 261231-204948-efb691 261231-204953-6f8a1f 261231-204958-af3678 261231-205002-1c55a1 (done) and the RPM workflow run at the head
Quest: .campaign/detent/quests/hunt-release-tooling-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code done at b621b7cc: attach_test.sh stub logs title/draft, makes the tag without --verify-tag; wiring check now reads bottles.yml (the bottle action no longer attaches: the old check failed at main); rpm.yml job attach-test + path; package-e2e.sh reads caveats. Mutant branches mutant/hunt-release-tooling-tests/{no-verify-tag,no-title,draft}: delete once evidence is in.
- A2/A3 CI part: the RPM workflow run at the head.

## Next

1. When RPM run 53078171881 ends: confirm package-e2e and test pass; read its log for the first-run PASS lines. Then delete mutant branches mutant/hunt-release-tooling-tests/* and write Result.

## Blocked on

Nothing. Note: release-services.yml (outside my set) also has the build-bottle path; the test runs in rpm.yml's attach-test job.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261231-204938-19592a; fails without: 261231-204942-76f054, 261231-204948-efb691, 261231-204953-6f8a1f |
| A2 | 261231-204958-af3678; CI: RPM run 53078171881 (b621b7cc), job "attach.sh dry run" passed |
| A3 | 261231-205002-1c55a1; CI: RPM run 53078171881 (b621b7cc), "Package e2e (rocky-8, user and system mode)" passed |
| A4 | CI green at 5ed3d18a9624 |

## Result

attach_test.sh's stand-in gh refuses an absent tag only under --verify-tag and logs each create's
title and draft flag, so the no-verify-tag, no-title and draft mutants of attach.sh now fail it
(261231-204942-76f054, -204948-efb691, -204953-6f8a1f); its wiring check reads bottles.yml, where
the attach now lives (it failed at main). rpm.yml runs it as the attach-test job, gates release on
it, and lists .github/actions/build-bottle/** in its push paths. package-e2e.sh reads the first
run's commands from the formula's caveats and no longer copies packaging/. RPM run 53078171881: the
x86_64 opensuse-tumbleweed leg failed on an unreachable mirror (zypper exit 106 after an install,
fixed on main by Detent:fc5862c9) and passed on rerun. Open: first-run-e2e.sh's command count (row
88, N2) is in tests/release/**.

## Rulings I made

Wiring check read action.yml for the bottle attach, which moved to bottles.yml: the test failed at main on it; it now checks bottles.yml's attach step.
