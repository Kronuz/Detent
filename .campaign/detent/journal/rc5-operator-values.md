# rc5-operator-values: journal

State: working (code committed at 0485c9d3, first build queued: job 261221-132456-7f787e)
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

1. Build (job 261221-132456-7f787e, unversioned, `.scratch/probe/build.sh print`); fix the
   table's values the self-check refuses.
2. Record config-effective.txt (`config_dump.sh --record`) and operator/detent-get.txt.
5. Probe (D232): plain run and every mutant as jobs, logs read whole; then gates.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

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
- Mutants regenerated in their shapes: env_dropped (variable renamed in kVariables),
  ignored_system (accepted into a dummy), ignored_mapping_bytes (read under another name); new
  ignored_authority_flag (--reactors dropped by the loop, key still read) and ignored_reader_env
  (DETENT_READER_STRING_BYTES not read).
