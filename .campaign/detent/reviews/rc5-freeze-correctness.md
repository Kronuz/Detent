# rc5-freeze review: correctness

Commit: Detent:25445570ee05d192e2b186911bc86faefcbadee6
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Re-review of faf14718..25445570 (the prior round APPROVED faf14718): the regenerated env_dropped and
flag_dropped mutants, and cli_flags.sh's new parser checks with the `release-1/cli/<binary>.parsed`
goldens. The mutants are A3's surfaces and both are killed. The parser check kills flag_dropped, but
it proves "HEAD parses PREV's flag by value" only for the flags whose bogus value changes the
`--status` or `get k` output; three probes of flag_dropped's own shape, one per remaining binary,
survive it (B1). Nothing else blocks.

## Evidence I relied on

- 261217-104510-a31bcb at 25445570: test_release_bindir, test_release_cli_flags and _removed, 3/3
  passed; HEAD's parser holds the committed goldens on macOS.
- 261217-104513-9b30f1 at 25445570 (flag_dropped by test_release_cli_flags), read: the three other
  binaries PASS, then `FAIL cli: detent-relay: HEAD's parser no longer checks the values of PREV's
  flags: --idle-timeout-ms`, `MUTANT KILLED`. The patch now renames only the read key
  (`value("--idle-timeout")`), leaving --help and the parser's accepted list: the harder mutant.
- 261217-103318-322ffa at ff9035c8 (env_dropped by test_release_operator, fails_without): `FAIL
  operator: authority: DETENT_AUTHORITY_PORT=28561 does not serve over the file's port`, KILLED.
  ff9035c8..25445570 changes no src/ file.
- Both regenerated patches are A3's families: env_dropped renames the environment variable
  DETENT_AUTHORITY_PORT (src/detent_authority/main.cc:84-88), flag_dropped drops the relay's
  --idle-timeout-ms (src/detent_relay/main.cc:97). Same surfaces as before; only their context moved
  to today's `parse()`.

## What I checked myself

Scripts and patches under `.scratch/detent/review-rc5-freeze-correctness/`; this round's are
`ignored_mapping_bytes.patch`, `ignored_runtime_dir.patch`, `ignored_system.patch`, each run as
`bash tests/release/compat/mutant.sh PATCH test_release_cli_flags` at 25445570 (exit 0 = survives).

- 261221-110635-49f5f3: detent's `mapping_bytes()` reads `--reader-map-bytes`
  (src/detent_agent/main.cc:287); `validate_get_args` still accepts `--reader-mapping-bytes`.
  Applied (1 file changed), 2/2 passed, MUTANT SURVIVED.
- 261221-110637-0227e7: the authority reads `value("--runtime-directory")`
  (src/detent_authority/main.cc:129); the parser still stores `--runtime-dir`. MUTANT SURVIVED.
- 261221-110638-9bff31: the relay parses `--system` and sets `settings.system = false`
  (src/detent_relay/main.cc:71), a no-value flag ignored. MUTANT SURVIVED.
- Why, by reading: `parsed()` (cli_flags.sh:74-80) records a flag only if `FLAG @bogus@` and
  `FLAG 1` print differently. For detent, `cmd_get` throws "no source configured" before it reads
  --reader-mapping-bytes, --hash, --switch, --default or --publisher-user (main.cc:300-311), and a
  missing --generation-dir or --runtime-dir reads the same either way, so 8 of detent's 10 value flags
  are checked by name only. For the daemons, --runtime-dir, --upstream-ca and --color change nothing
  under --status. The no-value entries in the goldens (--system in all four, -v, -vv,
  --initialize-managed) are there only because the next word is echoed by the unknown-argument
  error (authority main.cc:110, relay main.cc:83, agent main.cc:446, detent's `validate_get_args`
  at agent main.cc:241): their check holds for any HEAD that still names them. So the PASS line's
  "checks the N values PREV checks" counts 2, 7, 12 and 6 flags of which 1, 4, 3 and 1 are such echoes.
- The goldens: `.parsed` is written only by `cli_flags.sh --record` (cli_flags.sh:86-96), like
  `.flags` and `.exits`; the comparison never writes it. They are release 1's own binaries' output,
  and a31bcb shows HEAD holds them. Same guard as the other cli goldens; no finding.
- Network and daemons: no remote host is reachable. The authority's --status with no config (HOME
  and XDG_CONFIG_HOME are scratch) probes 127.0.0.1:8317 or the --port value (main.cc:249-259); the
  relay's and agent's read local pid and generation files; `detent get k` reads local generations,
  and `--managed` launches detent-agent only after a lookup with a valid managed config named
  `@bogus@` or `1` (main.cc:322-330), which the build directory does not hold. `accepts()` runs
  `--system --status`, which reads a system config's bind address if the host has one (its own
  address). The runtime directory is the real TMPDIR or XDG_RUNTIME_DIR one, not scratch (N10).

## Closure of R1-R4 and N1-N4 (prior round, unchanged)

| Finding | Fix | Test | Passes in | Fails without |
|---|---|---|---|---|
| R1 | 7c532ca3, cc929b7e, cb87f425 | D9 consumer_c, consumer_python, consumer_rust, binding_tests | 70bc52 | f3fa66 (consumers), da652d (storage) |
| R2 | 7c532ca3 (`identical`, `loads`, exact miss) | test_release_comparators (c1, c2, c5, c6, a duplicate field) | 001306, f10e70 | cae0cc |
| R3 | 7c532ca3, cc929b7e (served files against voter.tar and relay.tar) | test_release_fixtures_mutated (both archives) | 001306, f10e70 | f6b307 (no files check), 428742 (round 9's) |
| R4 | 7c532ca3 (`-ef` up the parents) | test_release_record_guard | 001306, f10e70 | 25a181, ae0362 |
| N1 | 7c532ca3 (`agent store table: layout`, store_table.cc:254) | test_release_fixtures | 001306 | none: unreached at release 1 |
| N2 | 7c532ca3 (the stamp's own text, service_runtime.cc:103-106) | D9 backward | 70bc52 | none: unreachable at equal stamps |
| N3 | cc929b7e, cb87f425 (the leader's /read by value) | test_release_peers, D9 peers | 001306, 70bc52 | none |
| N4 | 7c532ca3, cc929b7e (each consumer prints `detent_version()`; prev_mutant.sh `consumer`) | D9 | 70bc52 | f3fa66 |
| A6 | 09362e82 (SOVERSION 1, compatibility 1.0.0) | test_reader_soname | 001306, f10e70 | 0244cc |

N5-N8 of the prior round stand as written there (git history of this file).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B1 | yes | gap | this branch | cli_flags.sh proves a PREV flag is parsed by value only when its bogus value changes `--status`/`get k` output. A flag HEAD accepts and then ignores passes for detent's 8 value flags outside detent.parsed, the daemons' --runtime-dir, --upstream-ca and --color, and every no-value flag (whose .parsed entry is the echoed next word). flag_dropped's shape survives on three binaries. A4's "by value" is not shown for these flags. | 49f5f3, 0227e7, 9bff31 (each SURVIVED); cli_flags.sh:74-80; detent_agent/main.cc:300-311 | Check each PREV flag by its effective value, not by its error text: e.g. config_dump.cc already compiles each daemon's `process::parse`; a mode that dumps `parse({FLAG, VALUE})` against PREV's dump (as A4's corpus does) covers the daemons, and detent's get flags need the same through its settings or a fixture generation. Fails-without: the three scratch patches and flag_dropped. | PREV's flag parsed by HEAD by value | "" (25445570 narrowed it) |
| N9 | no | gap | this branch | 9b30f1 (flag_dropped killed) was submitted without `--fails-without`, so `campaign status` reads it failed; A3's row needs the same command resubmitted with `--fails-without`. | `campaign job show 261217-104513-9b30f1` (no fails_without; state failed) | Resubmit with `--fails-without --for A3`. | evidence form | |
| N10 | no | nit | this branch | `run_flag` scratches HOME and XDG_CONFIG_HOME but not XDG_RUNTIME_DIR/TMPDIR, so --status reads the host's real runtime directory: a user's running agent changes the output (compared within one run, so no false result today). | cli_flags.sh:59-67; detent_cli/config.cc:31-45 | Set XDG_RUNTIME_DIR to the scratch directory in `run_flag` and `exit_of`. | hermetic probes | |
| N11 | no | gap | this branch | The .parsed goldens and checks have run on macOS only; no CI at 25445570 (last CI is faf14718). Landing waits on CI's Linux and FreeBSD runs of test_release_cli_flags. | `gh run list --branch quest/detent/rc5-freeze` | Push the head; read the cli lines on each platform. | | |

## Not run

- CI or any Linux/FreeBSD run at 25445570.
- A HEAD that moves a PREV flag into `reject_removed_options`: `accepts()` greps only "unknown ...:
  FLAG", so such a flag passes it, and the value check catches it only for .parsed flags; B1's fix
  covers it. Not probed.
- I did not rerun a31bcb, 9b30f1 or 322ffa.
- I ran as a subagent of the lead, not as a session titled `detent · reviewer rc5-freeze correctness`.
