# release-blockers-main: journal

State: ready for review at 4efabe34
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

1. Submit A1/A2 suite (`campaign verify --for A1,A2`), A3 dry run + actionlint job; push; dispatch
   release-platforms.yml freebsd-suite on the branch; read its log whole.

## Blocked on

Nothing yet.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending |
| A2 | pending |
| A3 | pending |
| A4 | [artifact] site/src/content/docs/installation.md:30-32, README.md:326, docs/mechanisms/authority-capacity-raise.md:7, docs/ONLINE_CAPACITY_ARCHITECTURE.md:13 at Detent:4efabe34 |
| A5 | pending |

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
