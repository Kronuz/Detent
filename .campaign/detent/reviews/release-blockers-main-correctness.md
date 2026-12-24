# release-blockers-main review: correctness

Commit: bf489bfa550f557c8daa265f88e8040f74071a82
Verdict: APPROVE
Date: 2026-12-24

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- 261224-075645-97e32f: the macOS suite at bf489bfa, 269 of 269 (test_set, test_agent_default_source
  and test_authority_init_fence among them). Not rebuilt.
- 261224-075647-4b88ca: attach_test.sh 11 PASS, actionlint clean on rpm.yml and bottles.yml,
  action.yml parses.
- Release platforms run 51599457017, job 159484336602 (freebsd-suite) at bf489bfa. Its checkout is
  bf489bfa (log line 96). 268 of 269 pass: test_set (#33), test_agent_default_source (#32) and
  test_authority_init_fence (#56) pass. The one failure is test_ctest_mutant (#18), which is F8 and
  belongs to rc5-release-candidate. The run's red conclusion comes only from F8. Together with job
  159451565986 (main's constant, test_set failing at `freebsd-suite.clean.txt:1540`), this is A1's
  FreeBSD fails-without pair, as the quest file names it. It is also A2's FreeBSD leg.
- At bf489bfa: RPM 51599457357 success, Docs 51599457362 success. Release install 51599457429:
  freebsd, linux-x86_64 and linux-arm64 pass; install-macos-arm64 was cancelled with 0 steps, which is
  runner starvation.

## What I checked myself

The probe scripts are in `.scratch/detent/review-release-blockers-main-correctness/`; rerun them on a fix.

- `attach_race.sh`, job 261224-083653-1a1d2e, PASS. It uses a stricter stand-in gh than
  attach_test's. Create is atomic (mkdir), and the loser gets "HTTP 422 ... already_exists". Each call
  takes a random 0-80 ms, which widens the view/create window. Upload refuses an existing asset
  without `--clobber`. An absent tag is refused only under `--verify-tag`; without it, the tag "is
  created at main". In each round, the three publishers (RPM job, macos-15 cell, macos-26 cell) start
  at once and then all rerun. Results: 30 rounds from "release absent" and 30 from "release present",
  every exit 0, exactly one release, every asset, and 43 lost create races recovered. With the tag
  absent: exit 1, no release, no tag created.
- `attach_mutants.sh`, job 261224-083652-a0435f. attach_test.sh kills three mutants: the old bare
  upload (6 FAIL lines), dropping the `|| gh release view` fallback (lost race fails) and dropping
  `--clobber` (rerun fails). Three mutants survive: no `--verify-tag`, no `--title`, and `--draft`
  added (N1). The job reads "failed" because its log carries the killed mutants' FAIL lines.
- `stat_forms.sh`, job 261224-090615-4dd147, PASS. It extracts the test's stat selection and
  snapshot(). macOS stat gets `-f`. GNU stat (gstat placed first on PATH as `stat`) gets `-c`. On
  both, the mode reads 750, the snapshot holds the directory's own line and the file's line, and a
  missing directory marks snapshot-failed. A stat that takes neither form gives `setup: stat takes
  neither -c nor -f`, exit 2. An earlier run of this probe, 261224-083654-78f518, failed because of a
  bug in the probe itself: the case directory deleted its own stand-in stat. The fix is above.
- Read (workflows, if: and permissions):
  1. rpm.yml:50-53 sets PUBLISH only on a tag push or a dispatch with publish=true.
  2. rpm.yml:272 runs the release job only when a tag is given. The upload step is
     `if: env.PUBLISH == 'true'` (rpm.yml:300), so a dispatch with a tag and publish=false checks the
     version and attaches nothing.
  3. bottles.yml passes `publish: env.PUBLISH` into the action, and action.yml:83 gates the attach
     step on it.
  4. Both workflows grant `contents: write`. The upload uses GH_TOKEN `github.token`, as softprops did.
  5. The sparse checkout (cone mode) brings in `.github/actions/build-bottle`. The three files are
     tracked despite `.gitignore:2 build-*/`.
- softprops parity:
  1. The release name is the tag (`--title`).
  2. The body is empty (`--notes ""`, which also keeps gh from prompting).
  3. Draft and prerelease are both false, the gh defaults.
  4. make_latest is not sent, the API default, as with softprops.
  5. Every file is uploaded, and a same-name asset is replaced (`--clobber`, as softprops'
     overwrite_files default).
  6. An existing release is left as is.

  `--verify-tag` is stricter than softprops, which would have created a missing tag at the default
  branch. A glob that matches nothing is now an error, where softprops only warned. The build step's
  `ls -la ./*.bottle.tar.gz` already fails first.
- F5: `kSystemAccount` is `_detent` under `__APPLE__` and `detent` otherwise (main.cc:172-177). That
  is config.cc:14-18's rule. main.cc:241 is its one use, and no other site in src names the account.
  test_set.py runs from the source tree (tests/detent_agent/CMakeLists.txt:41), so `parents[2]` is
  the repository. Its regexes match the packaged files:
  1. launchd: UserName `_detent` (plist:34-35).
  2. rc.d: `detent_agent_user:="detent"` (rc.d/detent_agent:12).
  3. systemd: `User=detent` (detent-agent.service:7).

  When no account is found, the test raises SystemExit, and the check runs on every platform
  (`no_credential` is in main's tuple), so it cannot pass vacuously.
- F7: `fallback` is accepted on every platform (service_options.cc:231). The macOS suite and the
  FreeBSD leg show the wanted message under it.
- F11 and F12: cpack.cmake:23-26,52-55 installs only the authority and relay samples ("the agent
  needs no file"). README.md:326 matches D261 (the sibling only). state_image.cc:36,176 write and read
  `DTAIMG04`, which both doc lines now name.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | gap | this branch | attach_test.sh's stand-in refuses an absent tag whether or not `--verify-tag` is passed. Its "the tag absent: --verify-tag refuses" check is therefore vacuous for that flag. Nothing checks the create's title or its non-draft state either. Three mutants survive. The code itself is right (attach.sh:11). | job 261224-083652-a0435f; attach_test.sh:30, :110-113 | Have the stub refuse an absent tag only under `--verify-tag`, and otherwise record "tag created" and fail. Assert the create's arguments: `--title v1.0.0`, no `--draft` or `--prerelease`. | the tag publishes every asset | |
| N2 | no | gap | this branch | attach_test.sh runs in no suite and no workflow. rpm.yml's push paths (rpm.yml:22-45) omit `.github/actions/build-bottle/**`, so a later change to attach.sh reruns neither the dry run nor rpm.yml. | grep of .github, tests and CMake: no caller | Run attach_test.sh as a step in bottles.yml (its paths include the directory), or add it to ctest. Add the directory to rpm.yml's paths. | the tag publishes every asset | |
| N3 | no | nit | this branch | The account rule exists twice: main.cc:172-177 and src/detent_agent/config.cc:14-18. The journal's R1 records this. It is one rule but not one place. | main.cc:172; config.cc:14 | Put one constant in config.hh, used by both, if the lead widens the set. | one system account per platform | |
| N4 | no | nit | this branch | With `fallback` fixed, Linux no longer runs the init fence on its automatic (native) backend, where RLIMIT_FSIZE did bind before. Coverage narrows; the test's intent (a fence during initialization reaches the error) holds. | test_init_fence.cc:26 | Optional: also run `auto` where the limit binds it (Linux). | fault injection reaches every backend | |
| N5 | no | nit | this branch | GNU `%F` prints "regular empty file" apart from "regular file", which the old `%y` did not distinguish. Before/after snapshots are stricter on Linux. Linux CI has not yet reported on it. | test_agent_default_source.sh:47 | None needed if Linux CI passes. | tests run on every supported platform | |

## Not run

- CI 51599458033's Linux and macOS legs (linux-x86_64-clang, linux-x86_64-gcc and macos-arm64 in
  progress; macos-x86_64 queued; bindings-macos-15 cancelled) and Bottles 51599457325 (queued) had not
  finished when I wrote this. They carry the GNU branch of test_agent_default_source on real Linux
  (N5) and test_init_fence's fallback on Linux. A5's CI gate covers them; I did not read them.
- Release install's install-macos-arm64 (cancelled, 0 steps).
- No tag push or publish=true dispatch: attach.sh against the real GitHub API is untested. The
  stand-in models GitHub's documented 422 and `--clobber` behavior.
- Draft releases created by hand before the tag: gh's view finds drafts, softprops did not. I did not
  probe this.
