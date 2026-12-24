# release-blockers-main: journal

State: waiting on jobs CI 51599457017 (freebsd-suite), 51599458033, 51599457357, 51599457325, 51599457429, 51599457362
Quest: .campaign/detent/quests/release-blockers-main.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 code at Detent:4efabe34: F5 (main.cc kSystemAccount `_detent` on Apple only; test_set.py
  reads the expected account from the packaged detent-agent service), F6 (stat form probed; snapshot
  through find -exec stat; a snapshot with no line for its own directory fails the test), F7
  (test_init_fence.cc `storage_backend = "fallback"`), F9 (.github/actions/build-bottle/attach.sh,
  used by rpm.yml's release job and the bottle action; attach_test.sh dry run), F11/F12 docs.

## Next

1. Read release-platforms run 51599457017 (freebsd-suite, dispatched at bf489bfa; queued at 08:13Z
   in runner starvation) whole: 269 tests, test_ctest_mutant (F8, rc5's) the only allowed failure.
   Its log: `gh api repos/Kronuz/Detent/actions/jobs/<id>/logs --allow-escape-sequences`.
2. Read CI 51599458033, RPM 51599457357, Bottles 51599457325, Release install 51599457429, Docs
   51599457362 at bf489bfa; a macOS leg cancelled with 0 steps is starvation: rerun failed jobs at
   most twice.

## Blocked on

Lead, on A1's `--fails-without` at the old constant (not stopping other work). The old rule
(`_detent` on every host but Linux) and the new one (`_detent` on Apple only) give the same account on
macOS and Linux, so a local mutant run passes and cannot prove anything; only FreeBSD tells them apart.
Options: (a) accept the FreeBSD pair: job 159451565986 (run 51589642914, rc5's d232bf65, main's old
constant) fails test_set ("--system as a login user names the command for the service account",
`freebsd-suite.clean.txt:1540`), and 51599457017 at bf489bfa runs it; (b) dispatch freebsd-suite on a
mutant branch reverting main.cc's rule (another ~2 h of a scarce runner). Recommendation: (a).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261224-075645-97e32f (suite at bf489bfa: 269/269, test_set passed); FreeBSD test_set: run 51599457017 (pending); fails-without: see Blocked on |
| A2 | 261224-075645-97e32f (test_agent_default_source, test_authority_init_fence passed on macOS); [ci] release-platforms 51599457017 freebsd-suite (pending) |
| A3 | 261224-075647-4b88ca: attach_test.sh 11 PASS (absent, present, both orders, lost race, rerun, no tag, wiring), actionlint 1.7.12 clean on rpm.yml and bottles.yml, action.yml parses |
| A4 | [artifact] site/src/content/docs/installation.md:30-32, README.md:326, docs/mechanisms/authority-capacity-raise.md:7, docs/ONLINE_CAPACITY_ARCHITECTURE.md:13 at Detent:4efabe34 |
| A5 | [ci] at bf489bfa: CI 51599458033, RPM 51599457357, Bottles 51599457325, Release install 51599457429, Docs 51599457362, Release platforms 51599457017 (all queued or running) |

## Result

Pending the FreeBSD leg. Other runs examined: main's CI 51584001004 failed at macos-x86_64 on a DNS
failure fetching micromamba ("Could not resolve host: micro.mamba.pm"), and its Bottles 51584000494
cells were cancelled with 0 steps (starvation): neither is this quest's code.

## Rulings I made

- R1 (F5) One rule, not one constant: config.cc (the system publisher) is outside the file set, so
  main.cc repeats its `#ifdef __APPLE__` rule beside a comment naming it. A shared constant needs
  config.hh; the lead may widen the set for it.
- R2 (F5) test_set.py's expected account is the packaged service's account (launchd UserName,
  rc.d `detent_agent_user`, systemd `User=`), not a third copy of the rule.
- R3 (F9) Both publishers attach through one script, attach.sh (`gh release view || gh release
  create --verify-tag || gh release view`, then `upload --clobber`); softprops/action-gh-release is
  gone. It lives under .github/actions/build-bottle/ because that is the set's directory; rpm.yml's
  release job checks it out sparsely. `build-*/` in .gitignore matches that directory: the scripts are
  force-added, as action.yml was.
- R4 (F6) Each stat form is picked by running it on `/`; neither form accepted is a setup error.
