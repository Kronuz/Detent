# rc5-operator-values: journal history

Doing entries trimmed from the journal, oldest first.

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

- Fix round 1 (9b02d9ac and the working tree): observer lists, TMP/TEMP/TEMPDIR, -vvv, system mode,
  carry, UID by key; then D236's logger environment (logging.cc kLoggerVariables, LOGGER_SOURCES
  match, rows for all six per daemon), stale exclusions of unlisted inputs dropped, SITE lines refreshed.

- Committed 6747dd8a (logger environment, goldens; record probe 261221-164324-c9df3c recorded
  them, probe 261221-164558-eb2181 passed config_effective at that tree and killed
  logger_variable_unlisted); merged main 4e8b61e8 (site docs and tests/docs only).

