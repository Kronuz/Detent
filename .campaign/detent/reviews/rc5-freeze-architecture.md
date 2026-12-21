# rc5-freeze review: architecture

Commit: 1f1b7f65
Verdict: Split, not extend: revert 25445570, and move A4 with A3's three operator families into rc5-operator-values, a before-tag Release quest. It checks every PREV operator input (flag, environment variable, configuration key) by its effective value through the existing dumper, from one table whose every row must change the dump at PREV. A1, A2, a restated A3, and A5-A7 land at faf14718's code.
Date: 2026-12-21

The lead's leaning holds in substance: split, not extend. It needs three amendments.

1. Revert 25445570 instead of landing it.
2. Widen the split from CLI flags to every operator input. The configuration-key clause has the same
   gap, and environment variables share the mechanism. Probe e86933 shows the key gap:
   test_release_config_effective lets a key that is accepted and ignored at its corpus default
   survive, and kills one whose value is not the default.
3. Take A3's operator families with A4, and restate A3 so it stops claiming a dropped flag its
   suite no longer kills.

Since D232 the harness's own classes (V, S, W) have stayed closed. The loop is one new class: an
operator input that HEAD accepts and then ignores. It surfaced when flag_dropped was regenerated in
a new shape. Each strengthening of cli_flags.sh moves the break, because the script watches
binaries from outside, with no daemon running. The oracle that can see effective values already
exists: config_dump.cc compiles each binary's own parse. Today it reads only `--config FILE`, and
it is fed a corpus whose optional values are mostly the defaults.

1f1b7f65 is the quest head; its code is Detent:25445570's. Read: the quest file,
reviews/rc5-freeze-design.md (462fc142, F1-F11), every round of reviews/rc5-freeze-correctness.md
(1776e57e CHANGES at 823ee4d7, ec982ce0 APPROVE at faf14718, 57a26dd9 CHANGES B1 at 25445570), the
previous architecture review (Detent:618a22f8), the journal at 1f1b7f65, PLAN D210 and D228-D234,
`git log main..HEAD` (85 commits) and the diffs of 851b0c88, a84d3755 and 25445570. Also read:
cli_flags.sh, config_dump.cc and .sh, cross_version.sh, operator.sh, the four `process` namespaces
in main.cc, reader_capacity.cc, docs/USAGE.md, the configuration corpus and
release-1/config-effective.txt, the logs of 2a374c and 9b30f1, and the specs of 49f5f3, 0227e7 and
9bff31. Probe 261221-112239-e86933 is my own (section 2).

## 1. The blocking rows

Rounds 0-11 are in Detent:618a22f8's table: 32 rows, all `this branch`, in classes V (a verdict not
taken from its check running), S (an expected side the subject wrote) and W (an equality wider than
the frozen bytes). The rows since D232:

| Round (head) | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| 11, gates (7c230385) | 0 | 0 | 0 | 0 | 0 |
| 11, CI (fdc8fd56, d8191bd5) | 1: Release install failed on all four platforms. Round 10's SOVERSION (09362e82) installs two names the manifests lacked (run 50072229037); fixed at faf14718 | 0 | 0 | 0 | 1: test_relay_read_lease on macOS arm64, from the harness's resend (D234, relay-write-retry) |
| correctness re-review (faf14718) | 0 | 0 | 0 | 0 | 0 (APPROVE) |
| A3 rerun (ff9035c8) | 0 | 0 | 1: flag_dropped, regenerated as "accepted, read into nothing", survives the `--help` check (2a374c). Class I: an operator input accepted and ignored | 0 | 0 |
| correctness re-review (25445570) | 0 | 1, B1: three more inputs of 2a374c's shape survive 25445570's check (49f5f3, 0227e7, 9bff31) | 0 | 0 | 0 |
| this review (1f1b7f65) | 0 | 1: a configuration key accepted and ignored at its corpus default survives test_release_config_effective (e86933: flag_dropped and ignored_application_keys) | 0 | 0 | 0 |

Since D232 there are 5 rows. Four are this branch's, and none is V, S or W. Three are class I, and
2a374c opened the class, which is why B1 has no Regression round. The fourth, the manifest, was
fixed in one step. D232's rule held: 25445570 ran whole as probes (a31bcb, 9b30f1) before any gate.

## 2. The invariant the current shape cannot hold

An operator input that release 1 accepts (a flag, an environment variable, a configuration key) has
the same effective value at HEAD.

Each check sees an input only where that input's value changes what the check observes:

1. **CLI flags.** cli_flags.sh watches each binary from outside, with no daemon running. At
   faf14718 it compared `--help` text. At 25445570 it adds `accepts()` (the parser does not call
   the flag unknown) and `parsed()`: `FLAG @bogus@` and `FLAG 1` must print differently under
   `--status` or `get k` (cli_flags.sh:69-80).
   - A value the binary applies after that point is invisible to that output. `cmd_get` throws
     "no source configured" before it reads five of detent's flags
     (src/detent_agent/main.cc:301-303).
   - Under `--status`, the daemons' --runtime-dir, --upstream-ca and --color change nothing.
   - For a no-value flag, the `.parsed` entry is the next word, echoed back by the
     unknown-argument error.
   - So each strengthening kills the mutant it was written for and moves the break to the next
     invisible input: 2a374c survived, 9b30f1 was killed, and then 49f5f3, 0227e7 and 9bff31
     survived test_release_cli_flags.
2. **Configuration keys.** config_dump.cc does see effective values. It compiles each daemon's
   `process::parse` and the agent's `process::load` (config_dump.cc:15-18) and needs no daemon. But
   it passes only `--config FILE` (config_dump.cc:82, 179, 258), and the corpus mostly sets optional
   keys to their defaults.
   - Compared with the minimal file's dump, only 5 of detent-authority.json's 85 dumped lines
     differ, 6 of detent-relay.json's 34 and 15 of managed.json's 31
     (release-1/config-effective.txt).
     The equal lines include the required keys that both files set.
   - For example, every `application_limits` value in fixtures/config/detent-authority.json is the
     default. The relay's `idle_timeout_ms` is 75000 in both the full and the minimal dump.
   - So A4's "same effective value for every PREV key" holds for these keys by name (the strict
     loader) and by their default, not by value.
   - Probe e86933 runs three mutants through `mutant.sh PATCH test_release_config_effective`.
     flag_dropped (the relay's key and flag read into nothing) and ignored_application_keys
     (`set("keys", ...)` deleted; the key is still accepted) are expected to survive.
     ignored_runtime_dir (0227e7's patch; the corpus's runtime_dir is not the default) is expected
     to be killed.
   - Result, read whole: all three as expected. flag_dropped and ignored_application_keys survived.
     ignored_runtime_dir was killed: `FAIL config-effective: full/detent-authority.json:
     process.runtime_dir: @ROOT@/authority-run became @ROOT@/run/detent`.
   - So B1's authority probe already dies in the suite, through its key and not its flag. The
     dumper is the right oracle. What it lacks is flags, variables, and values that are not the
     defaults.
3. **Environment variables.** operator.sh exercises eight variables release 1 reads, and one removed
   name's refusal (operator.sh:46-120). reader_capacity.cc builds a flag and a variable for each of
   ten reader fields (reader_capacity.cc:24-28), and docs/USAGE.md:217 documents both.
   - Two of those ten variables are exercised.
   - None of detent-agent's ten `--reader-<field>` flags is in its `--help`, so none is in
     cli_flags.sh's set (release-1/cli/detent-agent.flags). Only detent's --reader-mapping-bytes is.
   - The set of inputs is hand-picked or comes from `--help` text, not from the parsers.

So an outside look at a binary that has no daemon cannot hold the invariant. The dumper can, given
inputs whose values differ from the defaults.

## 3. The design that ends it

**Deletion first: revert 25445570.** It adds cli_flags.sh's `accepts()` and `parsed()` and the four
release-1/cli/*.parsed goldens.

1. Its PASS line, "checks the N values PREV checks" (cli_flags.sh:138), is the claim B1 shows false.
2. It would ship in release 1's tree, and 1.1's D9 runs that tree's scripts (cross_version.sh:15,
   227).
3. The design below supersedes both of its halves. A row whose flag HEAD calls unknown fails its
   dump, and so does a row whose value HEAD ignores. Landing it now means two mechanisms for one
   invariant until the next quest deletes it.
4. The revert costs one commit and no new code. cli_flags.sh returns to faf14718's version, which the
   correctness lens approved and CI ran. flag_dropped then survives rc5-freeze's checks again,
   test_release_cli_flags (2a374c) and test_release_config_effective (e86933). That is why the
   dropped-flag family moves with A4 (section 4).

**Keep:**

- The regenerated patches (851b0c88, a84d3755). env_dropped is killed (322ffa), and flag_dropped
  becomes the new quest's first fails-without.
- The rest of A4's code. It lands with rc5-freeze, and its tests stay in the suite and in D9. It
  holds what it shows:
  - strictness (config_strict.sh; config_key_renamed killed by ef2c30);
  - the defaults (155a28);
  - the locations and two precedence chains;
  - `detent get`'s golden.

**No new oracle: extend the dumper to the other two input kinds.**

1. Each role takes trailing arguments (`authority FILE [ARGS...]` runs
   `process::parse({"--config", FILE, ARGS...})`) and reads the environment config_dump.sh gives it.
   A `get` role prints `detent get`'s settings. That means moving `validate_get_args` and
   `mapping_bytes` into the `process` namespace the dumper compiles; today they sit outside it
   (src/detent_agent/main.cc:220-298).
   - This follows the lead's 2026-12-16 ruling: a schema lives in one function the binary and the
     dumper both call.
   - A flag's value and its key's already meet in one map in the daemons (relay main.cc:53-65 and
     76-81; authority main.cc:83-89 for the environment). So one dumper call shows a flag, a
     variable or a key.
2. **The table comes first; the design review reads it before code.** It holds one row per PREV
   operator input:
   - every flag each parser accepts, documented or not (the ten `--reader-<field>` flags, and the
     no-value mode flags, which the dump can print as booleans);
   - every environment variable the binaries read;
   - every key of the key tables.

   Each row has a value that is valid and not the default, and the dump keys it sets. Exclusions
   go by name, each with a reason: `--help`, `-h`, `--version`; DETENT_AUTHORITY_STOP_AT and
   _SIGNAL; `--quiet`, which `detent get` passes to the detent-agent beside it. Precedence rows give
   two sources different values. Coverage comes from the parsers' own accepted lists, which the
   `process` namespaces expose to the dumper; `--help` text is not the source.
3. **Each row checks itself.**
   - At PREV, the row's dump must differ from the minimal dump in the row's keys. A row that cannot
     change the dump fails, so no row is checked by name only.
   - At HEAD, the row's dump must equal PREV's: the committed golden at release 1, and PREV's
     dumper in D9, as cross_version.sh:219-220 already compares.
4. `detent get`'s per-read flags (--hash, --switch, --default) are lookups, not settings. They are
   rows in operator.sh's detent-get golden (release-1/operator/detent-get.txt), on a store with a
   switch and a hash override, and each value must change the printed answer.

**The tests that prove it:** one fails-without per input kind and binary, each in the "accepted and
ignored" shape:

- flag_dropped (the relay's flag and key) and ignored_application_keys (an authority key at its
  default; this review's scratch). Both survive today's suite check (e86933);
- ignored_mapping_bytes (detent) and ignored_system (the relay, a no-value flag), both from the
  correctness review's scratch;
- an authority flag whose value the argument loop drops while its key is still read.
  ignored_runtime_dir's patch is not this case: it dies today through its key (e86933);
- one reader variable operator.sh does not set, for example DETENT_READER_STRING_BYTES.

Each must be killed by the new check. The re-recorded corpus and config-effective.txt are release
1's, recorded before any tag.

## 4. What lands now and what splits

**The split.** Before the split, the lead restates A3 in the quest file:

- **A3:** the byte, wire, ABI and peer families, and the two revert jobs.
- **A8:** one killed mutant per operator input kind (a renamed configuration key, a dropped flag, a
  dropped environment variable), in both shapes: removed or renamed, and accepted and ignored.

Then: `campaign converge rc5-freeze --split rc5-operator-values --criteria A4,A8`.

**Why A3's flag family moves.** At the reverted head, neither test_release_cli_flags (2a374c) nor
test_release_config_effective (e86933) kills flag_dropped. The renamed key and the dropped variable
are killed (ef2c30, 322ffa), but by A4's tests, which the new quest rewrites. So the whole operator
family goes with A4.

**What lands now.** rc5-freeze lands A1, A2, the restated A3, and A5-A7 at faf14718's code, plus
851b0c88, a84d3755 and the revert, once:

1. relay-write-retry lands and rc5-freeze merges main (D234);
2. the landing head's suite, plain run and D9 pass (`--inputs cmake/dependencies.json`), with A3's
   kills holding or rerun;
3. CI is green on every platform, macOS arm64 included;
4. correctness: an owner's row defers B1 to rc5-operator-values (`campaign accept rc5-freeze
   correctness --deferred B1=<row>`), and N9-N11 go with it. The revert restores files the lens
   approved at faf14718; use `--fix-scope` if the tool asks;
5. design: the journal's accept command cites 2a374c as "flag_dropped killed" under F8 and F9
   (journal lines 57, 106-107 and 120-121). Its log reads "MUTANT SURVIVED". Drop it. F8's A4 part
   and F9's dropped flag go with the split, under the same owner's row.

**rc5-operator-values.** It is a Release quest that lands before the tag.

- cross_version.sh runs PREV's compat scripts (cross_version.sh:15) and SKIPs a case whose script
  PREV lacks (:33-37). So a check landed after the tag first guards 1.1 to 1.2, not 1.0 to 1.1.
- Risk is critical, because it freezes release-1 surfaces and ships in the tag. That means one
  design review of the table before code, then one correctness review.
- It needs rc5-freeze, whose harness it extends. rc5-release-candidate, whose A8 is the owner's
  tag, adds it to its needs.
- The split does not delay the tag. rc5-release-candidate is blocked on three adoption quests
  (state.json), and rc5-docs, which waits only on rc5-freeze, is unblocked by this split.

**The owner's call.** D210's words are "a check holds PREV's CLI flags a subset of HEAD's": names
only. "By effective value" for flags and variables, and non-default values for keys, go beyond
D210's text and grow the release's scope. The owner confirms the split, as D231 and D233 confirmed
the earlier converge decisions.

The alternative is to keep D210's letter for 1.0 and file "by value" after the tag. That leaves 1.0
to 1.1's D9 blind to an ignored input. I recommend against it.

## 5. Process causes

| Cause | Evidence | Change that stops it |
|---|---|---|
| A regenerated mutant changed its family's shape, and nothing recorded it | flag_dropped at 851b0c88^ removed --idle-timeout-ms from `--help`, the parser and the read. a84d3755 keeps `--help` and the parser and only renames the read. 851b0c88 says "the same surface as before" | A regenerated mutant keeps its shape. A new shape is a criterion change, recorded, with its class named |
| A fix aimed at one mutant instead of its class | 25445570 made flag_dropped fail through output differences. The next round found three survivors of the same shape (49f5f3, 0227e7, 9bff31) | A surviving mutant names its class: the invariant, the input kinds, the sites. The fix is a site table, design-checked before code, and each row checks itself |
| Mutants run against one test | `mutant.sh PATCH TEST` takes one test. 2a374c and the three B1 probes ran only test_release_cli_flags, so nobody asked how far config_effective reaches. e86933 shows that it kills one of B1's three probes and neither default-valued key | A class sweep runs each site's mutant against all of the surface's tests (`-R '^test_release_'`) |
| A by-value check whose inputs are the defaults passed two reviews | config-effective: 5 of 85, 6 of 34 and 15 of 31 dumped lines differ from the minimal dump. F10 asked for "the same effective values"; correctness APPROVED faf14718 | A by-value row must change what it observes at PREV, so the row is its own fails-without |
| A survived job cited as a kill | The journal lists 2a374c as killed (lines 57, 106-107, 120-121); its log reads "MUTANT SURVIVED" | Cite a mutant job by its verdict line, read whole |
| Not a cause: unprobed gates, red CI | D232's rule held (a31bcb and 9b30f1 at the same code). The red CI is main's harness (D234) | None |

## Notes

- B1's hunt row (Detent:43c011c5) closes with the split.
- Probe scripts are in `.scratch/detent/review-rc5-freeze-architecture/`: `reach.sh` and
  `ignored_application_keys.patch`. Rerun with `campaign job submit --quest rc5-freeze --commit
  1f1b7f65 --level light --minutes 40 -- bash <dir>/reach.sh 'PATCH|TEST|EXPECT' ...`, where
  EXPECT is `killed` or `survived`.
- I ran as a subagent of the lead, not as a session titled `detent · reviewer rc5-freeze
  architecture`.
