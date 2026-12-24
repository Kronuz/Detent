# release-blockers-main: journal

State: waiting on jobs 261224-075645-97e32f 261224-075647-4b88ca, CI 51599457017 (freebsd-suite)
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

1. Read suite 261224-075645-97e32f (A1, A2) and A3's 261224-075647-4b88ca whole.
2. Read release-platforms run 51599457017 (freebsd-suite, dispatched at bf489bfa) whole: 269 tests,
   test_ctest_mutant (F8, rc5's) the only allowed failure. CI on the push: 51599458033 (CI),
   51599457357 (RPM), 51599457325 (Bottles), 51599457429 (Release install), 51599457362 (Docs).

## Blocked on

Nothing yet.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | suite 261224-075645-97e32f (pending); FreeBSD test_set in run 51599457017 (pending) |
| A2 | suite 261224-075645-97e32f (pending); [ci] release-platforms 51599457017 freebsd-suite (pending) |
| A3 | 261224-075647-4b88ca: attach_test.sh, actionlint 1.7.12 on rpm.yml and bottles.yml, action.yml parse (pending) |
| A4 | [artifact] site/src/content/docs/installation.md:30-32, README.md:326, docs/mechanisms/authority-capacity-raise.md:7, docs/ONLINE_CAPACITY_ARCHITECTURE.md:13 at Detent:4efabe34 |
| A5 | [ci] CI 51599458033, RPM 51599457357, Bottles 51599457325 at bf489bfa (pending) |

## Result

<pending the round's jobs>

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
