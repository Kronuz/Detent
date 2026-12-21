# rc5-operator-values: journal

State: waiting on jobs 261221-150117-919ad5 261221-150121-ddd589 261221-150125-89035c 261221-150129-709263 261221-150133-3cf058 261221-150137-1079d4 261221-150142-f90370 261221-150146-9fca54 261221-150150-f7862c 261221-150155-aae371
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Input table (the first artifact): `tests/release/fixtures/config/inputs.txt`, one row per
  input of detent, detent-agent, detent-authority, detent-relay and the managed file: ID, BASE
  dump set, INPUTS (flag, `env:`, `key:`, `place:`), the dump KEYS it changes, and the parser
  site file:line. Built from the parsers (main.cc process namespaces, logging.cc, config.cc
  location functions, reader_capacity.cc, the loaders' `fields()` lists), not `--help`.
  Exclusions are `exclude ROLE KIND NAME: reason` lines at its end (--config, --help/-h,
  --version, removed --workers/DETENT_AUTHORITY_WORKERS, the STOP_AT/STOP_SIGNAL hooks,
  agent --quiet, get's --hash/--switch/--default lookups and --reader-validation, the
  detent-agent keys detent get never reads).
- Mechanism (0485c9d3, unbuilt): each process namespace exposes the flag and variable lists its
  parser runs on; `release_config_dump ROLE FILE|- [ARGS...]` dumps flags, variables and keys
  (roles authority, relay, managed, agent, get) and `inputs ROLE` lists them; config_dump.sh
  reads CORPUS/inputs.txt, dumps each row, requires each KEYS line to differ from the BASE dump
  and the role's minimal dump, records `row/ID: key=value` lines in config-effective.txt
  (`--record`), and checks HEAD's row dump against PREV's base overlaid with the row's lines.

## Next

1. Read each job's log whole (`/Users/kronuz/.scratch/campaign/jobs/<id>/a1/log`): A4 suite
   261221-150117-919ad5 (must pass); A8 fails-without (each must print MUTANT KILLED with a value
   line, env_dropped's second FAIL, config_key_renamed's load refusal): config_key_renamed
   261221-150121-ddd589, ignored_application_keys 150125-89035c, flag_dropped 150129-709263,
   ignored_authority_flag 150133-3cf058, ignored_system 150137-1079d4, ignored_mapping_bytes
   150142-f90370, env_dropped 150146-9fca54, ignored_reader_env 150150-f7862c,
   ignored_runtime_dir 150155-aae371.
2. Paste `campaign brief`'s Evidence table, write the Result; the lead pushes (not pushed) and
   launches the correctness and design reviews.

## Blocked on

Nothing. The table is ready for the design lens (architecture review section 3 asks the design
review to read it before code); I continue with the code meanwhile and fold in its findings.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A4 | suite 261221-150117-919ad5 (pending) at b45ee559: test_release_config_effective (HEAD loads PREV's corpus, every key, defaults and row by value; coverage of loader key tables, flags and variables), test_release_config_strict (PREV refuses a HEAD-only key, naming it), test_release_cli_flags (flag and variable subsets, STOP_AT/STOP_SIGNAL excluded), test_release_operator (locations, precedence, detent get golden, --status); goldens `tests/release/fixtures/release-1/config-effective.txt`, `operator/detent-get.txt` |
| A8 | fails-without, `mutant.sh PATCH test_release_config_effective` (pending): renamed key config_key_renamed 261221-150121-ddd589, ignored_application_keys 150125-89035c; flag flag_dropped 150129-709263, ignored_authority_flag 150133-3cf058, ignored_system 150137-1079d4, ignored_mapping_bytes 150142-f90370; env env_dropped 150146-9fca54, ignored_reader_env 150150-f7862c, ignored_runtime_dir 150155-aae371. Probe 261221-143801-25a0eb (unversioned) killed all nine |

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Resume (for a fresh contributor)

- Iteration probes are unversioned jobs, never evidence: `.scratch/probe/build.sh print` (configure,
  build dumper + 4 binaries in `.scratch/build`, print to `.scratch/probe/print.txt`) and
  `.scratch/probe/record.sh` (full build, `config_dump.sh --record` into
  release-1/config-effective.txt, operator.sh --record into release-1/operator, then the release
  ctests except fixtures_mutated; logs in `.scratch/probe/`). Submit with
  `campaign job submit --quest rc5-operator-values --unversioned --cwd <worktree> --minutes 40 -- bash <script>`.
- Done: print mode passes at the working tree (job 261221-142850-888f75: 951 lines, 375 row lines,
  coverage clean, no host path leaks). Fixes since 0485c9d3 (committed with this entry): dumper
  `publisher_text` (ADL ambiguity), owner probe uses `struct Owner : RetirementNode`, row values for
  retained_state.*, image_bytes, replacement_bytes raised (full corpus is at the floor), compression
  row on minimal/managed.json, SITE lines refreshed (computed names keep their old lines).
- Pending: job 261221-143045-695d6d (record + release ctests). Read its log whole
  (`/Users/kronuz/.scratch/campaign/jobs/261221-143045-695d6d/a1/log`, then `.scratch/probe/ctest.log`
  and `operator-record.log`). If green: inspect `git diff tests/release/fixtures/release-1` (the
  operator golden gains the overridden/--switch/--hash cases), commit goldens.
- Then the probe-before-gate (D232): as unversioned jobs, `tests/release/compat/mutant.sh PATCH
  test_release_config_effective` per patch in tests/release/compat/mutants/ (flag_dropped,
  env_dropped, config_key_renamed, ignored_system, ignored_mapping_bytes, ignored_runtime_dir,
  ignored_application_keys, ignored_authority_flag, ignored_reader_env); each must print killed by
  the row's value line. Read each log whole.
- Then the round: commit State "ready for review"; `campaign job submit --quest rc5-operator-values
  --for A8 --fails-without <patch> -- <test>` per family (renamed key: config_key_renamed; flag:
  flag_dropped + ignored_authority_flag + ignored_system + ignored_mapping_bytes; env: env_dropped +
  ignored_reader_env + ignored_runtime_dir); `campaign verify rc5-operator-values --for A4`; commit
  State "waiting on jobs <ids>"; push the branch; `campaign wait` in background.
- Open: cross_version's effective() now passes `--later` (PREV is head at release 1, so head vs
  head). The A4 "PREV's loader refuses a key only HEAD has" and flag/env subset clauses are the
  existing config_strict/cli_flags tests; cite them in Evidence.

## Rulings I made

- The table lives in the corpus (`tests/release/fixtures/config/inputs.txt`): D9 runs PREV's
  config_dump.sh on PREV's corpus, so PREV's rows and PREV's dumper make the reference and HEAD's
  dumper is checked against it with no new cross_version case (`--later` marks HEAD's extra
  inputs as new, not gaps).
- Coverage of the role loaders' keys: no loader exposes its `fields()` lists (service_options.cc,
  relay and delivery configuration.cc are outside the file set), so config_dump.py reads them from
  the sources (F10's "checked against their key tables"), and each must be a corpus key; each
  corpus leaf needs a row. Flags and variables come from the process namespaces' own lists through
  `release_config_dump inputs`; detent_logging's flags are a list in the dumper (logging.cc is
  outside the file set).
- Agent dump drops the raw file values (`--flag=` lines) for effective ones; adds the mode flags,
  publisher UID, reader heap, mapping and owner limits (owners by what the retirement domain
  admits). TLS contexts dump by digest (certificate, SPKI, trusted CAs), so a ca, certificate or
  key file the loader keeps only inside a context is checked by value.
- The agent has no config-path output (detent_agent::load_config drops it, outside the file set):
  its location rows use base `none:agent` and place a file.
- A8 families: renamed key = config_key_renamed (refusal: a strict loader can only show a rename
  as refusing PREV's key) + ignored_application_keys (key read under no name: a value line);
  flag = flag_dropped, ignored_authority_flag, ignored_system, ignored_mapping_bytes; env =
  env_dropped, ignored_reader_env, ignored_runtime_dir. All nine run as fails-without.
- Mutants regenerated in their shapes: env_dropped (variable renamed in kVariables),
  ignored_system (accepted into a dummy), ignored_mapping_bytes (read under another name); new
  ignored_authority_flag (--reactors dropped by the loop, key still read) and ignored_reader_env
  (DETENT_READER_STRING_BYTES not read).
