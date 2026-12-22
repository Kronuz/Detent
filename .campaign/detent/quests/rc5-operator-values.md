# rc5-operator-values: Release 1's operator inputs by effective value: every flag, variable and key (split from rc5-freeze)

Risk: critical. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-operator-values`.

## Outcome

Every operator input release 1 accepts (each CLI flag of detent, detent-agent, detent-authority and detent-relay, each environment variable they read, each configuration key) is frozen by its effective value: HEAD, given PREV's input, produces the same parsed configuration PREV did, so an input that is renamed, dropped or silently ignored fails a test by value. tests/release/compat/config_dump.cc takes flags and environment beside the configuration file; a table built from the parsers (not `--help`) holds one non-default row per input, and each row changes the dump at PREV. This replaces the reverted by-value flag check (Detent rc5-freeze:25445570, re-review B1) and closes the config-effective gap probe 261221-112239-e86933 found (flag_dropped and an ignored application_limits.keys survived).

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A4 (D235: split to rc5-operator-values) Operator surfaces by value: HEAD loads PREV's configuration corpus with the same effective
  value for every PREV key, defaults included; PREV's loader refuses a key only HEAD has, naming it;
  the corpus covers every key the loaders' key tables accept; PREV's CLI flags and each binary's
  environment variables are subsets of HEAD's (`DETENT_AUTHORITY_STOP_AT` and
  `DETENT_AUTHORITY_STOP_SIGNAL` excluded by name as test hooks); the configuration file locations
  and precedence (flags over environment over file); `detent get`'s output and exit codes; a
  `--status` golden.
- A8 One killed mutant per operator family (--fails-without), each killed through an effective-value
  check: a renamed configuration key, a dropped or ignored flag, a dropped or ignored environment
  variable (D235: split to rc5-operator-values).

## Contracts

Consumes rc5-freeze's release-1 fixtures and goldens (tests/release/fixtures/release-1/) and its D9 harness; adds goldens beside them under the same `--record` guard.

## Decisions

- Lead (2026-12-21, D235): split from rc5-freeze by the architecture review at Detent:41e0a20c; starts when rc5-freeze lands (file sets overlap) and lands before the v1.0.0 tag.
- Table first: the journal's first artifact is the input table (binary, input, parser site file:line, non-default value, the dump line it changes at PREV); code follows it.
- Owner to confirm (D235): "by value" is D210's "never removes" read as "never stops honoring".

Lead, 2026-12-21 (converge): ruling: Three classes end by construction, table first. (1) Coverage: each program reads every operator input (flag, environment variable, configuration key, logger variable, location) through one registry, the same lists its parser uses; the dumper calls the program's own loader function (no hand copy of main's calls), and a structural test refuses any getenv, argv parse or loader call outside the registry files; each site gets a mutant. (2) Hermetic dump: system locations, the system publisher account and the host's own system files reach the dumper only through an injected root and account resolver, so no golden depends on the host (C-F3 class: UIDs, accounts, /etc files). (3) Every derived value is dumped: each default, location (authority and relay --system included) and the get agent launch (PATH lookup, sibling binary, forwarded flags: PATH is an honored variable under D236) is an effective value in the dump, and the carry rule freezes minimal/ keys as well as rows, so a default cannot move behind a new minimal key. No production behavior change: temp_directory keeps main's refusal of empty TMP-family values (C-F6 reverted). The contributor writes the lifecycle and site table first (every input reader by file:line, its registry, its test, its mutant), a design review approves it, then the code.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-21 (converge): ruling: Per the architecture review at Detent:de35bb27: delete the structural lint (R1-R12, inputs_structure.py, its S mutants) before it is written and move the registry (D1, D2, D8) out of this quest. This quest lands Detent:3dec6c78's code plus one table-first round: D4 host seam (Host::live outside the dumper; nm -u of the dumper lists no getpw*), the */--system-location rows, D5 launch as a value including its environment (r3 F3) and absolute(), D7 carry on equal leaf paths, D6 temp_directory reverted, and the door census (imports.sh, doors.sh) at the landing head with a row per own read. A8 gets its family mutants --for A8. r3 F1/F2 are superseded; closure against later readers (opaque Args by the compiler, one environment door and an import list per image by the linker) splits to operator-input-doors. The design re-review reads the revised document's D3-D7 and the launch environment.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-22 (converge): ruling: D244 (Detent:424df19b) on architecture r2 (Detent:68de23ef): revert the dumper's launch, the dump holds the parse and the shipped binary's record holds A4's acts; one bounded round R1-R5 (review section 4) before the tag; main's 56 glue lines split to operator-input-doors as run(configure(host,args)); the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-22 (converge): ruling: D245 (fabb7628) on architecture r3 (Detent:76e42429): the boundary is over fields; the dumper's own managed_settings call is deleted, every input-written field of main's results gets a dump line (managed_run settings incl. detach, max_clients_explicit, five loader copies), the rest is in the doc's field census; one bounded round R1-R4; whole-struct compile check goes to operator-input-doors A5; the count resets after a design-lens APPROVE reviewed after it.

## May land early

None.

## Tasks

One contributor: implementation, opus, high (critical risk).
