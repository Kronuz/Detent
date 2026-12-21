# rc5-freeze: Freeze release 1: fixtures, transcript, ABI asserts, the relay rule, refusal text, upgrade and rollback

Risk: critical. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-freeze`.

## Outcome

Compatible upgrade and rollback (D5, D9): the fixtures and transcript of release 1's formats and
surfaces, the reader ABI asserts, the relay layout rule, the authority's refusal text, the
configuration and CLI rules (strict configuration, rollback restores the previous configuration, the
previous release's CLI flags a subset of HEAD's, D210) and D9's cross-version job. Every before-tag
quest lands first: this quest records the bytes they settle (D1's before-tag table; Detent's journal
and consensus pin bump included). Design: D1 row 4, D3, D5 and D9 of docs/design/release-
candidate.md (rc5-release-candidate branch, Detent:91ab11c0).

## Acceptance criteria

Revised by the lead after the design review (reviews/rc5-freeze-design.md, CHANGES, F1-F11). PREV
below is the previous release's commit; before 1.0 exists it is the head, so every comparison also
has a fails-without that shows it can fail.

- A1 Every D3 row is listed in the journal with the ctest or D9 case that proves it (the transcript,
  the knob JSON corpus, the agent store with its `change` word and `.lease` files, the relay
  directory, the voter directory, the reader ABI, the relay rule, the authority refusal, and a golden
  of the peer profile fingerprint's input bytes for the fixture's configuration); they pass through
  `campaign verify rc5-freeze` at a head whose consensus pin includes consensus-compat's landing.
  The ctests read committed archives only; `make_fixtures.sh` writes outside
  `tests/release/fixtures/` unless told to record. R2's agent-store refusal tests are cited, not
  rebuilt.
- A2 D9's cross-version job passes at that head, and:
  - it takes PREV's fixtures, transcript, volatile-field list and comparator from PREV's checkout
    (`$JOB_REF_PREV`), never HEAD's tree, and checks the committed copy against a set PREV's
    `make_fixtures.sh` regenerates; its command names `cmake/dependencies.json`, so a pin bump voids
    its run;
  - the peer case is the mechanism that lands: two HEAD voters and one PREV voter commit the same
    entries; a `DTHL0002` hello and a 121-byte hello sent to the peer listener are refused by name;
  - a round trip per component in D5's order: PREV writes a workload, HEAD opens the same
    directories and writes more, PREV reopens them and reads every acknowledged value (the agent and
    relay may instead refuse once and rebuild); a lost acknowledged entry fails the job;
  - backward with equal storage stamps requires the same state; a refusal passes only when HEAD's
    stamp is newer and the text is the stamp's; the job prints which outcome it took;
  - a consumer (`tests/release/install/consumer.c` and the bindings' tests) built at PREV runs
    against HEAD's reader library on PREV's fixture store, comparing values;
  - fails-without: with PREV at a mutant that changes a frozen byte and re-records the fixtures, the
    forward and backward cases each fail, naming their comparison.
- A3 One killed mutant per frozen family (--fails-without): an authority encoder's field order, an
  agent-store field, the relay layout, `DTDIST01`'s field order, an offset in
  `detent_open_options`, and a raised default limit (the peer fingerprint); and revert jobs that
  fail the relay's refuse-once-and-rebuild test and the authority refusal text's test. The operator
  families (a renamed configuration key, a dropped flag, a dropped environment variable) are A8.
- A8 One killed mutant per operator family (--fails-without), each killed through an effective-value
  check: a renamed configuration key, a dropped or ignored flag, a dropped or ignored environment
  variable (D235: split to rc5-operator-values).
- A4 (D235: split to rc5-operator-values) Operator surfaces by value: HEAD loads PREV's configuration corpus with the same effective
  value for every PREV key, defaults included; PREV's loader refuses a key only HEAD has, naming it;
  the corpus covers every key the loaders' key tables accept; PREV's CLI flags and each binary's
  environment variables are subsets of HEAD's (`DETENT_AUTHORITY_STOP_AT` and
  `DETENT_AUTHORITY_STOP_SIGNAL` excluded by name as test hooks); the configuration file locations
  and precedence (flags over environment over file); `detent get`'s output and exit codes; a
  `--status` golden.
- A5 [manual] D227: a dry run proves HOMEBREW_TAP_TOKEN can push to Kronuz/homebrew-tap, through
  the same push command the publish step runs (a shared script or a dry-run input), by
  workflow_dispatch, with the token kept out of URLs and logs; the journal row names the run and the
  token's expiry date, and the dry run is repeated at D10's candidate step.
- A6 The reader library's install name is asserted by `test_reader_abi` or `clean_install.sh`, as
  the owner decides (D228): `SOVERSION 1` (and the macOS compatibility version) or the unversioned
  name frozen.
- A7 [decision] D228: the group feature level (review F2) and the reader library's install name
  (F7).

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-16, round 3): detent_cli's process loader (src/detent_cli/config.cc) refuses through
  include/detent/json_fields_internal.hh like the role loaders, so every loader frozen in release 1
  names a field one way (`[prefix: ]unknown field "x"`); config_strict.sh asserts it there too.

- Lead (2026-12-16, round 2's blockers): the three daemons' main.cc join the set, so each schema and
  its defaults live in one shared function the binary and the dumper both call. tests/ctest_mutant.sh
  joins too: like mutant.sh, a test that did not run (ctest "Not Run", a setup-only failure) is no
  verdict, never a kill.

- Lead (2026-12-16, the contributor's blockers 2-3): A4's "naming it" comes from json-field-errors,
  pulled before the tag and an `after` of this quest (its one helper names the field in all four
  loaders). A4's "same effective value" uses a test-only dumper in tests/release/compat/ that links
  each loader and prints its parsed configuration; no binary gains a `--print-config` (a new public
  surface would itself need freezing). PREV's dumper output comes from PREV's checkout.

- Lead (2026-12-16): criteria revised for the design review's F1-F11; F2 (feature level) and F7
  (install name) are the owner's (D228). Until D228 lands, build everything else; recommendation:
  release 1 has no group feature level (F2 option b), and the reader library takes `SOVERSION 1`.
  consensus-compat stays an `after`; the lead bumps Detent's consensus pin once it lands, before
  this quest's last round, and A1/A2 run again after that merge.

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

Lead, 2026-12-16 (converge): extended by 2 rounds: D229.

Lead, 2026-12-17 (converge): extended by 1 rounds: D232.

## May land early

None.

## Tasks
