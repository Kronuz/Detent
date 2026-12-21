# rc5-operator-values review: correctness

Commit: b45ee559bae23de1c5c63e70489515fd1a5bcbfd
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The mechanism holds where it looks. Each of the nine fails-without jobs is killed by a value line
(config_key_renamed by the strict loader's refusal), `--later` lets no renamed flag or variable
through, and the three mains keep main's argument checks, order and refusals. Two gaps block, both
inputs release 1 honors that no test freezes: inputs read outside the lists coverage enumerates
(TMP, TEMP and TEMPDIR beside TMPDIR; `-vvv` and a repeated `-v`; NO_COLOR), and system mode, where
only the runtime and agent-state directories are frozen (not the configuration location, not the
publisher account).

## Evidence I relied on

- The contributor's fails-without jobs at b45ee559, logs read whole, each `MUTANT KILLED` by
  test_release_config_effective: config_key_renamed 261221-150121-ddd589 (`unknown field
  "publisher_name"`, the strict loader's refusal), ignored_application_keys 261221-150125-89035c
  (`application_limits.keys: 400000 became 500000`), flag_dropped 261221-150129-709263
  (`process.idle_timeout_ms: 70000 became 75000`, flag row and key row), ignored_authority_flag
  261221-150133-3cf058 (`process.reactors: 3 became 4`), ignored_system 261221-150137-1079d4
  (`process.system: true became false`), ignored_mapping_bytes 261221-150142-f90370
  (`process.mapping_bytes: 536870912 became 0`), env_dropped 261221-150146-9fca54 (the coverage line
  first, then `process.port: 40023 became @PORT@`), ignored_reader_env 261221-150150-f7862c
  (`process.reader.strings: 16777216 became 67108864`), ignored_runtime_dir 261221-150155-aae371
  (`process.runtime_dir: @ROOT@/authority-run became @ROOT@/run/detent`). Key, flag and variable
  families are each represented, and the ignored-but-accepted shape is in each of flag
  (ignored_authority_flag, ignored_system, ignored_mapping_bytes), variable (ignored_reader_env,
  ignored_runtime_dir) and key (ignored_application_keys).
- Suite 261221-150117-919ad5 at b45ee559: 256 tests, 100% passed (test_local_trusted_paths skipped),
  the release tests and the daemons' tests among them: the evidence for risk 5 beyond my reading.
- A4's `--status` golden is rc5-freeze's `status` in release-1/state.json (each daemon's lines by
  shape, exit code and JSON keys), compared by the fixture legs.

## What I checked myself

Scripts in `.scratch/detent/review-rc5-operator-values-correctness/` of the home checkout, rerun with `campaign job submit
--quest rc5-operator-values --slot detent-review-opv -- bash <script>`: build.sh first, the others
`--after` it (same slot, same build directory).

- build.sh 261221-151940-2d7233: mutant.sh's configuration; the four binaries and release_config_dump.
- build_and_probe.sh 261221-151941-495ff6 (exit 1 by its GAP lines): A4's release ctests at b45ee559,
  7/7 passed (bindir, cli_flags, cli_flags_removed, config_corpus, config_strict, config_effective,
  operator) from another checkout path than the contributor's, so neither golden holds a host path on
  macOS. With XDG_RUNTIME_DIR empty, each of TMP, TEMP and TEMPDIR moves `process.runtime_dir` to
  `<dir>/detent-501` (TMPDIR wins over TMP). `-vvv`, `-vvvv` and `-v -v` give `log_level=8`, as `-vv`.
- later_probe.sh 261221-151942-92ccff (risk 3), with this commit's print as PREV's reference, as
  cross_version.sh's effective() does: R0 unchanged passes; R1 `--reactors` renamed `--reactor-count`
  fails, `does not load: ... unknown argument: --reactors`; R2 env_dropped.patch fails by value,
  `process.port: 40023 became @PORT@`, with no coverage line; R3 an added flag passes as new under
  `--later` and fails coverage in check mode. A line HEAD stops printing fails as `dropped`
  (config_dump.py:375-376). `--later` skips coverage only; nothing removed or renamed passes as new.
- mutants.sh 261221-151943-5fd87f, the quest's mutant.sh on two patches: tmp_fallbacks.patch
  (default_runtime_dir reads TMPDIR only) survives test_release_config_effective and
  test_release_operator; system_dir.patch (system_config_dir() moved) survives
  test_release_config_effective, test_release_operator and test_release_cli_flags. Each log shows
  config.cc patched, the five targets built and the one test passing.
- uid_mask.py 261221-151903-ccfa83 (exit 1 by its FAIL lines): which recorded all-digit values the
  whole-value UID placeholder rewrites, for UIDs 501, 1001, 1000, 500 and 0.
- Risk 5, read against main: detent-agent's and detent get's argument checks, their order around
  load, the requires-a-value refusals (`-` for the agent, `--` for get), get's `--reader-validation`
  refusal and the `--status`/`--daemonize` exclusion are main's. `--status`, `--daemonize` and
  `--initialize-managed` now come from load, before the logging flags are removed: equivalent, as a
  logging flag's value cannot start with `-`. The authority's and relay's tables replace the same
  literals. The cli_flags goldens (flags, exit codes) pass in my rerun.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | Inputs release 1 honors outside the lists coverage enumerates have no row and no exclusion, so dropping one passes every A4 test. (a) TMP, TEMP and TEMPDIR, which `std::filesystem::temp_directory_path` reads after TMPDIR (src/detent_cli/config.cc:44, libc++ and libstdc++ alike): TMPDIR has rows (inputs.txt:46,153,277,316), the other three none, and `release_config_dump inputs` lists DETENT_* variables only. (b) `-vvv` and longer, and a repeated `-v`, which logging.cc:13 accepts and docs/LOGGING.md:21 documents ("Each `-v` increases the selected level"): kLoggingFlags (config_dump.cc:404) and the rows (inputs.txt:35-36,148-149,257-258) hold `-v` and `-vv` only. (c) NO_COLOR, documented for the daemons (site/src/content/docs/reference/configuration.md:156) and read by the pinned logger's term_color (collapse.hh:248-263): `process.color` dumps the mode, not NO_COLOR's effect, and no test sets it except tests/docs/run_e2e.py:542, for capture. | 261221-151941-495ff6 (each of TMP, TEMP, TEMPDIR moves `process.runtime_dir`; `-vvv`, `-vvvv`, `-v -v` give `log_level=8`); 261221-151943-5fd87f (tmp_fallbacks.patch survives test_release_config_effective and test_release_operator); (c) by file:line | Rows per role: `env:XDG_RUNTIME_DIR= env:TMP=@ROOT@/tmp` and the same for TEMP and TEMPDIR (SITE config.cc:44), plus one TMPDIR-over-TMP precedence row; `-vvv` and `-v -v`; `env:NO_COLOR=1` with a dump line that shows its effect (for example `term_color::colorize(mode, true)` as `process.color_terminal`). Or an owner-recorded exclusion naming each. Fails-without, each added under tests/release/compat/mutants/: tmp_fallbacks.patch (mine is in the probe directory) killed by test_release_config_effective; one patch refusing `-vvv`; one ignoring NO_COLOR. | every honored operator input has a by-value row | |
| F2 | yes | gap | this branch | System mode is frozen for the runtime and agent-state directories only (`@SYSTEM_RUN@`, `@SYSTEM_AGENT_STATE@`). (a) The system configuration location, A4's "configuration file locations" and rc5-freeze design F8(2)'s "search paths": `--system` without `--config`, and a missing user file, read `system_config_dir()` (src/detent_cli/config.cc:68-76, 99-102); every `--system` row's base passes `--config` (config-effective.txt:577-578, 723-724, 826-828, 922-924), and operator.sh:67-82 places files under XDG_CONFIG_HOME and HOME only. (b) The system publisher account, `_detent` on macOS and `detent` elsewhere (src/detent_agent/config.cc:14-20), a default under A4's "defaults included": every agent base sets publisher_user (minimal/detent-agent.json) or is not `--system`. Only release-services' lifecycle.sh relies on either (`--status --system` without `--config`, lifecycle.sh:235-241; no publisher_user, services/lib.sh:145): HEAD's own test, which a src/ change does not trigger (release-services.yml:9-18) and D9 never runs from PREV. | 261221-151943-5fd87f (system_dir.patch survives test_release_config_effective, test_release_operator and test_release_cli_flags); (b) by file:line | Dump `system_config_dir()` under a `SYSTEM_CONFIG` placeholder that config_dump.sh sets per platform, as it sets `SYSTEM_RUN`, and the path searched for `--system` and for a missing user file (config.cc, in the file set, keeps it in ConfigFile or exposes config_path). Dump the system publisher default by name under a placeholder: that needs a seam in src/detent_agent/config.cc, outside the file set, so the lead extends the set or rules. Fails-without, added under tests/release/compat/mutants/: system_dir.patch (mine is in the probe directory) killed by test_release_config_effective. | system-mode operator values frozen by value | |
| F3 | no | defect | main | The UID placeholder replaces a whole value (config_dump.py:122,130; main's config_dump.sh:30,68,72 did the same), so where the host's UID equals a recorded number the check rewrites it to `@UID@` and fails: UID 1000 rewrites 6 lines (`timing.election_min=1000`, `reconnect_maximum_ms=1000`), 500 rewrites 3 (`timing.rpc_timeout=500`), root 17 (12 on main). CI's UIDs (501 macOS, 1001 Linux runner, 2002 FreeBSD suite) pass; a Linux desktop's first user (1000) and a root container fail. Hunt candidate. | 261221-151903-ccfa83 | Mask `process.publisher_uid` by key, not by value. | placeholders are deterministic on every host | |
| F4 | no | gap | this branch | Inputs accepted without effect are frozen nowhere: `detent-agent --quiet` (excluded, inputs.txt:342) and `detent get --reader-validation prepared` (inputs.txt:347) are absent from the `--help`-derived flag goldens (release-1/cli/detent-agent.flags, detent.flags), so a release that refuses either passes. | inputs.txt:342,347; tests/release/fixtures/release-1/cli/detent-agent.flags, detent.flags | Options: a row kind with no KEYS whose dump must equal its base; or keep the exclusions. | accepted inputs stay accepted | |
| F5 | no | gap | this branch | Value domains are frozen by one or two values: `--color` documents 12 values (docs/LOGGING.md:21) and has rows for `always`, `256` and `--no-color`; `--log-level` documents 8 names and has rows for `debug` and `warning` (inputs.txt:28-34). A release that drops `on`, `24bit` or `notice` passes. The quest asks one row per input, so this is a scope choice. | inputs.txt:28-34; docs/LOGGING.md:21 | Options: a row per documented value of one role; or keep. | documented values stay accepted | |

Notes, non-blocking:

- `exclude get key ...` (inputs.txt:351-364) is never consulted: key coverage runs per loader and
  LOADER_OF (config_dump.py:48-58) has no `get`.
- A loader's field-list names are matched against the corpus's key names anywhere in a document
  (config_dump.py:315-321), not paths: complete for release 1, but a later nested key sharing a name
  with a covered one would pass.
- The TMPDIR rows cite config.cc:39 (XDG_RUNTIME_DIR's read); TMPDIR is read at config.cc:44.
- The pinned logger also reads TZ, TERM, COLORTERM, TERM_PROGRAM and LC_TERMINAL, terminal conventions
  no doc lists as Detent inputs; exclusions naming them would make the table's completeness explicit.
- `max_clients_explicit` is not dumped; the explicit `--max-clients` refusal is
  tests/detent_authority/test_daemon.sh:44-59 and tests/detent_system/test_relay_sigterm.py:147.

## Not run

- config-effective.txt and operator/detent-get.txt on Linux and FreeBSD: CI's legs. uid_mask.py covers
  the UID dimension for any host.
- The D9 chain end to end: later_probe.sh runs cross_version.sh effective()'s `--later` step with this
  commit as PREV.
- A run for F1(c) and F2(b): file:line only; the fix's fails-without patches are their probes.
