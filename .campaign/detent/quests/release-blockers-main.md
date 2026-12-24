# release-blockers-main: FreeBSD suite and pre-tag fixes from rc5's review (F5-F7, F9, F11, F12)

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status release-blockers-main`.

## Outcome

Main's defects that rc5-release-candidate's correctness review found (.campaign/detent/reviews/rc5-release-candidate-correctness.md, Detent:0ccebc87) are fixed before the tag: the FreeBSD suite passes (F5, F6, F7; F8 is rc5's, its file is in that set), a tag push attaches the RPMs without racing the bottles' release creation (F9), and the docs it names state what the code and packages do (F11, F12).

## Acceptance criteria

- A1 F5: `detent set --system`'s remedy names the platform's real service account, one rule with config.cc (`_detent` on Apple only), with a test per site that checks the printed account: the suite, `--for A1`. The fails-without is the FreeBSD pair, since macOS and Linux pick the same account under both rules: release-platforms job 159451565986 (run 51589642914, at main's constant) fails test_set, and the freebsd-suite at this quest's head passes it; the journal's A1 row names both.
- A2 F6 and F7, the tests run on every supported platform: test_agent_default_source.sh picks its stat and find forms by probing the flag, not by `uname`, and its snapshot is checked for a vacuous pass; test_init_fence.cc sets `storage_backend = "fallback"` so the injected EFBIG reaches the append on every backend. Evidence: the FreeBSD suite leg (release-platforms.yml `freebsd-suite`) green at the head, `[ci]` row naming the run, and the suite `--for A2`.
- A3 F9: on a tag push the RPM upload never runs before the release exists: it creates the release itself when absent, or waits on the job that creates it, idempotently with the bottles' step. Evidence: a dry run of the changed upload logic as a job (`--for A3`) that covers both orders (release absent, release present), and actionlint or the workflow's own syntax check.
- A4 [artifact] F11 and F12: site/src/content/docs/installation.md names only what the RPM installs (cpack.cmake:25-26,52-55); README.md:326 states that `detent get` starts the detent-agent beside it (D261, no PATH); docs/mechanisms/authority-capacity-raise.md:7 and docs/ONLINE_CAPACITY_ARCHITECTURE.md:13 name DTAIMG04 (D262).
- A5 [ci] CI is green at the landed commit, release-platforms.yml's FreeBSD suite included.

## Contracts

None changed. rc5-release-candidate lands after this quest and reruns D10 at the merged head.

## Decisions

D267 (the split of rc5's review findings). F8 (tests/release/compat/ctest_mutant_check.sh) and F10 (a voter fixture with an image) are rc5-release-candidate's.

## May land early

None.

## Tasks

None planned; one contributor.
