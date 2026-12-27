# operator-input-doors review: correctness

Commit: e7826b561996133b47718481623dba10f979317e
Verdict: CHANGES
Date: 2026-12-26

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

All at e7826b56, read whole:

- Suite 261226-182120-a1a0a9 (passed): test_release_config_effective (the frozen golden, unchanged
  files), test_release_imports, test_state_census and the rest. Not rebuilt.
- A1 261226-182134-1f6a54 (clang++), 261226-182136-38cfa8 (g++-16): X1-X4, an entry beside the table
  and a copied entry refused; the control parses and refuses `--bogus`.
- A2 mutants, each killed (exit 1) for its own reason: cb2cb8 (X7: `popen`/`pclose` unclassified),
  f2d352 (X8: getenv in relay main.cc.o), c4ca00 (X9: setlocale), abf325 (X10: environ in the pinned
  logger's logger_timestamp.cc.o), a9e87c (getenv in detent_logging:logging.cc.o), f59ab0
  (census_environment_object), fdb286 (logging_flag_added).
- A5 binding probes 261226-182153-025a4a (13 of 13 structs refuse a field more) and the differential
  261226-192024-32651d against the branch base 3d6ca952 (A: 207 of 207 identical, 15 stand-in starts;
  B: 39 of 39). 261226-182155-1cdae0 failed only at SETUP (no `--ref BASE`); 32651d is its rerun.

## What I checked myself

Scripts under `.scratch/detent/review-operator-input-doors-correctness/` (home checkout); rerun each
at a fix with the same command.

1. Risk 1, behavior: `differential.sh` there is the quest's script with 146 vectors of my own
   (`differential_vectors.txt`: repeated mode and value flags, a value flag last or before another
   flag, words after a mode word and the order of help/version, `detent set` and `detent-agent set`,
   environment-only settings) and 13 more B cases. Job 261226-193021-8672f2 (`--ref BASE=3d6ca95248e4`):
   A 140 of 146 identical, 7 stand-in starts; the 6 differences are the version line's commit
   (`--version` vectors, which the quest's own set leaves out for that reason): each picks the same
   answer. B 52 of 52. Last word wins in the authority and the relay (auth-port-twice-bad-*,
   relay-max-clients-twice-*), the first in detent-agent and detent get (agent-validation-twice-*,
   get-default-twice), as at the base. Read by hand as well: agent `load` (main.cc:202-225) fills
   `Settings::words` from `Args::first`, base `arg_value`'s first-wins; the authority's and relay's
   `check` visits overwrite, base's loops' last-wins; the refusal orders of configure match base main
   and parse step for step.
2. Risk 3, exec: args.cc:8 makes argv[0] the program, as base `launch_plan` and `exec_set` did;
   execv passes the environment. The stand-in's record shows the words and environment (launch-*,
   set-sibling, set-sibling-env, set-path in 8672f2), but its `$0` is execve's path, not argv[0]: argv[0]
   rests on args.cc:8, which I read.
3. Risk 5, bindings: `binding_extra.py` runs binding_probes.py's mechanism on two structs its list
   leaves out. Job 261226-193013-eea82c: `detent_logging::Settings` with a field more compiles (F3);
   `detent_cli::Host` compiles (by design: the dumper's own host, note N2).
4. Risk 1/A1, Args' own results: `args_escape.sh` compiles five readers against args.hh. Job
   261226-193106-53de94: all five compile on clang++ and g++-16 (F1).
5. Risk 2, the class: `imports_proc_self_files.patch` makes relay main.cc read `/proc/self/cmdline` and
   `/proc/self/environ` with fopen/fread, called from main. Job 261226-193022-cd1cc8 (mutant.sh, exit
   0): test_release_imports passes (F2).
6. Risk 4, the seam: the observer's `key` reports are unchanged (json_fields_internal.hh:75-80,
   config.cc:288-293) and the golden files are untouched and pass; logging spellings come from
   `LoggingWords` and the logger's reads from LOGGER_SOURCES. The `request.*` lines print every field
   of Request (config_dump.cc:211-235 with the bindings); they are NOTE lines, never compared (N3).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | Words leave Args through its own public results, so a reader outside the table compiles: `Split::positionals` is a plain `std::vector<std::string>` (args.hh:220-223, built at 225-237) that any program may compare or index, the relay and authority included, whose tables have no positionals; `Forwarded`'s `operator==` against any vector (args.hh:62-64) compares the whole word list; `detent_cli::main` puts argv[0] in `Host::executable` (main.hh:21, host.hh:17), which every configure and run receives and nothing reads. This contradicts args.hh:3-4 and operator-input-freeze.md:289 ("no word, index or iterator leaves it") and the outcome's "a reader ... outside a program's table does not compile". | 261226-193106-53de94 shapes 1-3 compile on clang++ and g++-16; host.hh:17 | Positionals read through table entries (each table names its positionals, e.g. `GetInputs::name`, `SetInputs::name, definition`, and `args.positional(entry)`; a table with none has no reader); Forwarded's comparison through a test-only accessor; drop `Host::executable` (no reader) or keep argv[0] out of Host. Test: shapes 1-3 and a `host.executable` read added to args_probe.cc, refused on both compilers. | a word leaves Args | |
| F2 | yes | gap | this branch | The import list does not hold argv's and the environment's back doors read as files: `/proc/self/cmdline` and `/proc/self/environ` through fopen/fread (imports.txt:234, 238 are `c` lines) in an object that owns no door pass the check. The architecture review (Detent:de35bb27, its Channel table) assigns `/proc/self/cmdline` to "the import list"; the doc's stated misses (operator-input-freeze.md:372) do not name it. getauxval (imports.txt:259, AT_EXECFN) and syscall (:443) are the same class. | 261226-193022-cd1cc8 (the mutant survives, test_release_imports Passed) | Either a check that refuses the literal paths in each image's own objects (`/proc/self/cmdline`, `/proc/self/environ`; a computed name stays a stated miss), whose fails-without is this probe's patch as a mutant, or the stated miss in operator-input-freeze.md beside dlsym's and the architecture row corrected. The owner's or lead's choice; one of them before landing. | a door read without a door symbol | |
| F3 | yes | gap | this branch | A5's binding does not reach `detent_logging::Settings`, the `logging` field of every program's settings (relay, authority, Settings<AgentInputs>): put_logging (config_dump.cc:107-117) prints it field by field, so a field more compiles and reaches no dump line. binding_probes.py's 13 structs leave it out. | 261226-193013-eea82c (`FAIL src/detent_cli/logging.hh struct Settings with a field more: compiles`) | Bind it in put_logging (`const auto &[level, color, color_depth] = logging;`) and add `("src/detent_cli/logging.hh", "struct Settings {")` to binding_probes.py STRUCTS; that probe at the fix is the test (it compiles at e7826b56). | a configure result's struct reaches the dumper whole | |
| N1 | no | gap | this branch | Coverage no longer asks the table to name the location variables (XDG_CONFIG_HOME, HOME, XDG_STATE_HOME, XDG_RUNTIME_DIR, TMPDIR, TMP, TEMP, TEMPDIR): the observer's env reports listed them; `inputs ROLE` (config_dump.cc:604-636) prints only each program's own Variables. A stated miss in the doc; `Variable` is closed, so `inputs` could print the four location Variables (and temp_directory_path's list) for each role. | config_dump.cc:604-636 | Optional. | coverage of operator inputs | |
| N2 | no | nit | this branch | A binding names each field but does not print it: get's `daemonize`, `status`, `initialize_managed`, `logging`, `request`, `values`, `Get::launch`, `Produce::name`, `definition` and every `host` are bound and unprinted (the journal's rulings cover them). operator-input-freeze.md:317's "a field without its line does not compile" reads stronger than that: a field without a name does not compile. | config_dump.cc:204-235, 520-535 | Reword the doc line. | a configure result's struct reaches the dumper whole | |
| N3 | no | nit | this branch | The `request.*` lines are NOTE-only in the golden check (config_dump.py:493), never compared; their values are held indirectly, since configure's process.* lines come from the same Request through merged(). Recording them pins the words run reads again after founding. | config_dump.py:487-494 | Optional: `record` them. | | |
| N4 | no | nit | main | `inputs get` prints `env PATH` as "execvp's lookup of the agent it starts" (config_dump.cc:624); the launch is execv of the sibling of the own executable, never PATH (as at base's config_dump.cc:544). Hunt candidate. | config_dump.cc:624 | | | |
| N5 | no | defect | main | argc 0 (an execve with an empty argv) builds `argv + 1 .. argv + argc` and Host from a null argv[0] (main.hh:21-22): undefined behavior, as at base in every program. Hunt candidate. | main.hh:21-22 | | | |

## Not run

- Linux: every probe ran on this host (macOS, Apple clang, g++-16 for 53de94). F2's patch is
  platform-neutral in the check (fopen/fread are `c` on both), but its survival on GNU ld's map is
  not run; CI's import list on Linux is the suite's.
- The doors of shared libraries the images load (OpenSSL's OPENSSL_CONF, SSL_CERT_*): Q1, stated.
- A daemon start of any program with the new configure (the vectors stop at refusals, --status,
  the stand-in, or exec of `detent set`); the suite's operator and founding tests cover starts.
- A5's "56 glue lines read fields and nothing else": not re-counted.
