# hunt-workflow-paths: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-workflow-paths.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Confirmed the gap on main: src/CMakeLists.txt:119 `install(DIRECTORY packaging/ ... PATTERN rpm EXCLUDE)` and :121 `install(FILES docs/SERVICES.md)` put share/detent/{systemd,launchd,rc.d,homebrew}/* and SERVICES.md in the prefix, which tests/release/install/expected/{full,agent,sdk}.txt list by value; release-install.yml's `paths` named neither. Its headers (include/detent/reader.hh, include/detent_testing/*) and every src/*/CMakeLists.txt were missing too.
- Swept all 9 workflows (table below); edited bottles, release-install, release-services, rpm. Pushed for CI.

## Next

1. Watch CI on the pushed branch (`gh run watch -i 120`): release-install, release-services, rpm and bottles all start because their own file changed (the paths test itself). Then the lead lands.

## Blocked on

Decision for the lead (not changed): ci.yml `paths-ignore` skips docs/**, site/**, `**/*.md`, but ctest's `test_unprefixed_api` (tests/CMakeLists.txt:49-53, tests/docs/check_unprefixed.py) scans every tracked file but .campaign/, and docs.yml does not run it. A docs-only push naming a `/v1` route prefix runs neither. `paths-ignore` cannot carve exceptions, and the scan covers all files, so adding paths is impossible. Options: (a) docs.yml `check-docs` job also runs `python3 -I tests/docs/check_unprefixed.py .` (it scans the pages docs.yml triggers on, not docs/design/**); (b) accept: the skip is deliberate (120-minute sanitizer matrix) and the test runs on the next code push. Recommend (a) if docs/** other than the listed globs is rarely edited, else (b).
Lead, 2026-12-27: neither; a third shape. `.github/workflows/unprefixed.yml` runs `check_unprefixed.py .` on exactly the paths ci.yml's paths-ignore skips (docs/**, site/**, diagrams/**, **/*.md), so every push runs the scan once and docs.yml's site and e2e jobs do not widen. Local dry run at the branch: 0 matches, 12 of 12 fixtures refused.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `.campaign/detent/journal/hunt-workflow-paths.md`: "packaging/**" |
| A2 | [manual] the lead, 2026-12-27: no sound cheap check (the packaging gap is read through a CMake install(DIRECTORY) rule no workflow-YAML check sees, see Rulings); accepted, the sweep stands alone |

## Result

Sweep of every workflow with a filter (read = what its jobs execute, scan or install; `+` = added):

| Workflow | Filter | Missing, now added |
|---|---|---|
| release-install.yml | push paths | + `packaging/**`, `docs/SERVICES.md` (install rules); `include/detent/reader.hh`, `include/detent_testing/**` (installed headers); `src/**/CMakeLists.txt` (every configured subdirectory), `src/detent_testing/exports.list` |
| release-services.yml | push paths | + `packaging/homebrew/**`, `packaging/rpm/**`, `.github/workflows/bottles.yml`, `rpm.yml`, `.github/actions/build-bottle/**`: tests/release/services/check_routes.sh scans them (git ls-files line 8) and checks_test.sh runs packaging/rpm/smoke-test.sh |
| rpm.yml | push paths | + `packaging/{homebrew,launchd,rc.d}/**`, `docs/SERVICES.md` (installed into the package by the same install rules); `CMakeLists.txt`, `cmake/**`, `src/CMakeLists.txt`, `src/**/CMakeLists.txt` (build.sh's configure and CPack); `tests/CMakeLists.txt`, `tests/detent_authority/CMakeLists.txt`, `tests/detent_agent/CMakeLists.txt` (define test_state_door's siblings, detent-authority-stop-hooked and test_set, built by the founding and producer jobs); `tests/detent_agent/test_set_container.sh` (run by the producer job) |
| bottles.yml | push paths | + `CMakeLists.txt` (version sed in the action and publish job), `cmake/**`, `src/CMakeLists.txt`, `src/**/CMakeLists.txt` (the formula builds and installs), `packaging/{launchd,systemd,rc.d}/**` (the formula's pkgshare templates), `docs/SERVICES.md` |
| docs.yml | push and pull_request paths | nothing: check_docs.py, check_links.py, run_e2e.py read site/, tests/docs/, src/, include/, README/QUICKSTART/CHANGELOG, docs/*.md, docs/mechanisms/*.md, all listed. `docs/dev/docs-e2e.md` is in push only, but no job reads it (named in a docstring) |
| pages.yml | push paths | nothing: site/** is all the build reads (no symlinks, astro.config imports only site/) |
| release-platforms.yml | push paths | nothing: tests/release/platform/** and config_trust_internal.hh cover the legs' scripts and the ACL rule; the build is a vehicle (see Rulings) |
| ci.yml | push paths-ignore | one read under an ignored path, not fixable by adding paths: see Blocked on |
| tls-fixture-diagnostics.yml | none (dispatch only) | n/a |

Not done in the sweep: no path was removed. YAML of all 9 files parses (ruby). Evidence of the edits: the pushed branch starts release-install, release-services, rpm and bottles (each lists its own file), CI runs at 39cba3ab (queued, not yet read): CI 52065174183, Release install 52065173800, Release services 52065173773, RPM 52065173794, Bottles 52065173886. A3 waits on them; a fresh agent reads them with `gh run view ID` (`gh run watch -i 120`), and Bottles/RPM are publish=false on a branch push.

## Rulings I made

- Boundary: a packaging workflow (release-install, rpm, bottles) builds and installs the tree, so the CMake chain and what the install rules copy are read inputs and are listed. The compile closure (src/**, include/**) is not: it would start a 120-minute matrix on every code push, and ci.yml builds and tests it. A test workflow (release-services, release-platforms) lists the scripts, units and files it scans; its build is a vehicle.
- A2: no sound cheap check. The motivating gap is read through a CMake `install(DIRECTORY)` rule, which no script that reads workflow YAML sees; a check on literal paths in `run:` lines and the scripts they call would catch rpm.yml's missing test_set_container.sh but not release-install's packaging/**, so it cannot hold a `--fails-without` at release-install.yml's old filter. A check sound enough for that would parse CMake install rules and the check scripts' own file lists (check_routes.sh's `git ls-files`), which is not cheap. Stopped at the sweep.
- Added globs beside existing narrower ones (release-install keeps `src/detent_testing/CMakeLists.txt` beside `src/**/CMakeLists.txt`) instead of removing them.
- `src/**/CMakeLists.txt` relies on GitHub's `**` matching one or more directories; src/CMakeLists.txt stays listed beside it.
