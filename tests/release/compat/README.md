# Release compatibility checks

Release 1 freezes its stored formats, wire surface, configuration and CLI; every later release
changes them only under the upgrade and rollback contract in
[`docs/DEPENDENCY_UPGRADES.md`](../../../docs/DEPENDENCY_UPGRADES.md#upgrade-and-rollback). These
scripts hold one release's binaries to another release's bytes. All are bash 3.2 compatible (macOS
`/bin/bash`), print `PASS`, `SKIP` and `FAIL` lines, and exit 1 on any `FAIL`.

## Fixtures

`tests/release/fixtures/release-1/` holds release 1's fixtures, written by `make_fixtures.sh` from the
corpus `knobs.json`:

| File | What |
| --- | --- |
| `knobs.json` | The knob corpus: every definition shape (default, group overrides, a percentage, a group percentage, the int64 bounds), across two namespaces, with a deletion, a whole-definition replacement, preconditions that apply and one that conflicts; the SDK probes (`reads`); and the transactions the round trip's HEAD writes (`upgrade`) |
| `identity.env` | The cluster, group and epoch and three throwaway tokens; certificates are made fresh at each run |
| `voter.tar`, `relay.tar`, `agent.tar` | The authority's directory (journal and history), the relay's mirror and the agent's store, archived with their modes: git keeps no directory modes, and the store and the mirror refuse a group-writable directory |
| `state.json` | What the running daemons held: the authority's `/read` of every key, its `/history/layouts` and the relay's (decoded), what `detent get` reads for each probe, each daemon's `--status` by shape, and the agent store by value (each name's mode and size, the `change` words, each `.lease`'s bytes, and `selected` decoded by release 1's layout) |
| `transcript.jsonl` | Every route's request and answer, at the authority and at the relay, refusals included |

Regenerate them at the candidate commit, from its build:

```sh
tests/release/compat/make_fixtures.sh --record BINDIR tests/release/fixtures/release-1
```

Without `--record`, `make_fixtures.sh` refuses any OUT under `tests/release/fixtures/`: the committed
set is a release's frozen bytes, and the ctests read it only. The configuration and operator goldens
are written the same way, each by its script's `--record`:

```sh
tests/release/compat/config_dump.sh --record BUILD/tests/release_config_dump tests/release/fixtures/config \
    tests/release/fixtures/release-1/config-effective.txt
tests/release/compat/operator.sh BINDIR tests/release/fixtures/release-1/operator --record
```

`BINDIR` holds `detent`, `detent-agent`, `detent-authority` and `detent-relay`. The run brings up one
authority voter, one relay mirroring it and one managed agent following the relay (a relay consumer
names one relay endpoint), publishes the corpus through the producer routes while recording the
transcript, waits until the agent holds every namespace at the authority's revision, collects the
state and stops all three with SIGTERM. A build keeps the fixtures of the previous release only.

## Scripts

| Script | Use |
| --- | --- |
| `make_fixtures.sh [--record] BINDIR OUT` | Writes OUT's fixtures from `OUT/knobs.json` |
| `check_fixtures.sh BINDIR FIXTURES` | BINDIR's SDK reads the extracted agent store; then BINDIR's authority recovers the voter directory, its relay starts on the mirror and its agent on the store, and their state must equal `state.json`; after one more publication, the agent store BINDIR's agent wrote must follow the fixture's by value (`selected`'s sequence, directory, profile, slots and namespaces, each changed slot's `change` word, each entry's files and empty lease); then a fresh authority and relay of the same identity answer the transcript's requests as recorded |
| `fixture_roundtrip.sh PREV_BIN HEAD_BIN KNOBS` | The round trip on one set of directories, below |
| `image_roundtrip.sh PREV_BIN HEAD_BIN KNOBS` | The authority image round trip on one voter directory, below |
| `compare_fixtures.py state A B [--sections S]`, `transcript A B`, `sets A B`, `consumer STATE OUT` | The comparisons, one `FAIL` line per difference: `sets` compares two runs' fixture sets with their random ids mapped |
| `transcript.py record/replay/publish/churn/reads/state/store/synced` | The HTTP side and the agent store: recording, replaying, publishing, collecting the state |
| `test_release_fixtures` (ctest) | `check_fixtures.sh` on the build's binaries and the committed set |
| `cross_version.sh PREV HEAD` | D9's cross-version job, below |
| `prev_mutant.sh PATCH HEAD` | The job's fails-without: PREV is HEAD with PATCH and its fixtures re-recorded; forward and backward must each run and fail naming a comparison (exit 1); 0 when either passes; 126, no verdict, when the mutant does not build or record or a case did not run to a verdict |
| `config_corpus.sh BINDIR CORPUS [KEYS_OF]`, `config_strict.sh BINDIR CORPUS` | The daemons start on the rendered corpus (`tests/release/fixtures/config/`); each loader refuses an unknown key in each object, naming it (`unknown field "x_unknown_field"`, the process loader's included) |
| `config_dump.sh [--record \| --later] DUMPER CORPUS [GOLDEN] [--image ROLE=IMAGE]...` | A4's effective configuration and operator inputs, by value: `release_config_dump` (`config_dump.cc`, test-only, links each loader and compiles each binary's `process` namespace) prints what the authority, relay, managed, agent and `detent get` loaders parsed from the corpus, from `minimal/` (required keys only, so every default shows) and with no file, the run's paths, identity, certificates (by SHA-256) and tokens as `@NAME@`. The dumper builds its own `detent_cli::Host` (D4 of `docs/mechanisms/operator-input-freeze.md`): its system locations under `ROOT/system` (`RELEASE_DUMP_ROOT`), UID 60123, the system publisher 60124 and `detent-row-user` 60125; it links no user-database reader and refuses to run without `RELEASE_DUMP_ROOT` (`test_release_dumper_hermetic`). The managed loader runs on detent-agent's own arguments (`managed - --managed FILE`) through `process::managed_run`, the call `run_agent` makes. The agent `detent get` starts is not in the dump: `launch.sh` records it from the shipped `detent`. Then each row of the corpus's `inputs.txt`, one per flag, environment variable and key of release 1 (built from the parsers, not `--help`), runs with its input set to a value that is not its default; the row's dump keys must differ from its base's and its role's minimal dump, so no input is checked by name only. Each `--image ROLE=IMAGE` is a built program of ROLE (authority, relay, agent, get; `test_release_config_effective` passes every image detent_cli's main starts, the tests' twins included): the census it carries (`census_read.py`) must equal `release_config_dump inputs ROLE` line by line, and a census that differs or is missing fails before coverage. The table must name every input of that census, every leaf key of the corpus and every key the loaders' field lists accept, or exclude it with a reason. `--record GOLDEN` writes the lines (`row/ID: key=value` for a row's keys and each line it changes); with GOLDEN each recorded line must hold, a row's dump equal to its base's lines overlaid with the row's (`test_release_config_effective` against `release-1/config-effective.txt`); `--later` is cross_version.sh's HEAD dumper on PREV's corpus, table and dump, where HEAD's inputs PREV does not name are new. `config_dump.py census --image ROLE=IMAGE... INPUTS_TXT` checks images' records against the table with no dumper (packaging/rpm/build.sh, on the packaged binaries) |
| `census_read.py lines\|sections FILE` | The census a built image carries (src/detent_cli/census.hh; `docs/mechanisms/operator-input-freeze.md`, "The census an image carries"): reads the `__TEXT,__detent_census` (Mach-O) or `.detent_census` (ELF) section with the standard library alone and prints the records' `table PROGRAM` and `KIND NAME` lines, sorted, or each section's size and record count. No section, no record or a malformed record is an error (exit 1), never an empty census |
| `cli_flags.sh PREV HEAD_BINDIR`, `cli_flags.sh --record GOLDEN BINDIR` | PREV's flags, `--version` line and exit codes held by HEAD; PREV is a bindir or a golden (`release-1/cli/`) |
| `operator.sh BINDIR GOLDEN [--record]` | Environment variables, file locations, flags over environment over file, `detent get`'s golden (`release-1/operator/`): its output and exit codes, and its per-read `--default`, `--switch` and `--hash`, each of which must change the answer; and the agent `detent get` starts, through `launch.sh` |
| `launch.sh BINDIR GOLDEN [--record] [--store CONFIG KNOB]` | The agent `detent get` starts, recorded whole from the shipped `detent`: under a closed environment beside a compiled stand-in (`launch_recorder.c`), each case's exit and output, and each start of the stand-in with every field of its exec (the file that runs, argv, the working directory, the umask, the open descriptors, the whole environment), against `release-1/operator/detent-launch.txt` (fourteen cases) or, beside a published store, `detent-launch-store.txt` (three) |
| `peers.sh PREV_BIN HEAD_BIN` | Two HEAD voters and one PREV voter commit the same entries |
| `ctest_mutant_check.sh` | `tests/ctest_mutant.sh`'s verdicts on a small project of its own (`test_ctest_mutant`): killed only by a test that ran and failed; a test not built, a failed fixture setup, setup-only FAIL lines or no such test give no verdict (126) |
| `mutant.sh PATCH TEST` | One frozen-family mutant (`mutants/`) and the ctest that must kill it: builds the four binaries and each target TEST's command names (its executable, or a tool a script is given; TEST's own when ctest lists no command); killed (exit 1) only when ctest reports TEST Failed and its output holds a FAIL line and no harness `setup:` one (`verdict.sh`); 0 when TEST passes; 126, no verdict, otherwise (a setup line, Not Run, a crash, a timeout, no such test, no build) |
| `verdict.sh` | `fail_verdict`, mutant.sh's rule on a subject's output: any `FAIL [LEG: ]setup:` line is no verdict, else its first FAIL line kills. A script that runs another prints the child's FAIL lines as they are and adds none of its own, so a child's setup failure stays one |
| `harness_selftest.sh [GOLDEN_DIR CORPUS DUMPER BINDIR]` | `test_release_harness_selftest`: `fail_verdict` on known outputs; launch.sh, both operator.sh launches, config_selftest.sh and cli_flags.sh with their setup failing (no C compiler, a missing golden or binary) print only setup FAIL lines; scratch_root under an exported CDPATH |
| `mutant_selftest.sh` | mutant.sh through the real build: `mutants/comment_only.patch` survives test_release_operator, and gives no verdict (126) from test_release_operator and test_release_config_selftest with `CC=false`. A job, not a ctest: it applies patches to the checkout |
| `test_peer_profile` (ctest) | The peer profile fingerprint's input bytes against `release-1/peer-profile.hex` |

## The cross-version job

`cross_version.sh PREV HEAD` takes two checkouts and builds the binaries and reader library of each
(once when they are the same commit). PREV's fixtures, transcript, scripts, `VOLATILE` list and
comparator come from PREV's checkout only, so a HEAD that changes a frozen byte and re-records the
fixtures still fails. The cases:

1. **PREV's set.** PREV's `make_fixtures.sh` writes a new set with PREV's binaries, and
   `compare_fixtures.py sets` requires it to equal the committed one, ids mapped.
2. **Forward.** PREV's `check_fixtures.sh HEAD_BIN` on PREV's fixtures: HEAD's SDK, voter, relay
   and agent on PREV's directories, and HEAD's servers on PREV's requests.
3. **Backward.** PREV's `make_fixtures.sh HEAD_BIN`, then its `check_fixtures.sh PREV_BIN` on them:
   a one-release rollback. With equal storage stamps (`authority.history/format`) the state must be
   the same; a refusal passes only when HEAD's stamp is newer and the text is the stamp's own,
   `authority storage format error: DIR is in storage format HEAD; this build reads storage format
   PREV; run a Detent release that reads format HEAD ...`. The job prints which outcome it took.
4. **Round trip.** `fixture_roundtrip.sh`: PREV's authority, relay, agent and SDK write the corpus;
   the SDK, the agent, the relay and the voter move to HEAD in D5's order, HEAD writes `upgrade`,
   and they move back to PREV in reverse. Each step must read every acknowledged value; the relay
   and the agent may instead refuse once and rebuild, which the log reports.
   Then `image_roundtrip.sh`, for the authority image (`DTAIMG04` at release 1), which the corpus's
   few entries never reach: PREV's voter, its log limit at the floor (`consensus_limits.log_entries`
   64, a checkpoint every 32 entries), applies 40 one-key transactions (`transcript.py churn`) until
   its directory holds an image; HEAD's voter recovers it and must answer every key's `/read` as PREV
   did; HEAD applies 40 more until it writes an image of its own, and PREV recovers that. A directory
   without the image the step waits for fails the case. `mutants/image_magic_refused.patch`, a HEAD
   decoder that refuses `DTAIMG04`, fails it.
5. **Consumer.** Three consumers built at PREV run on HEAD's `libdetent_reader` and read PREV's
   agent store: `tests/release/install/consumer.c` (PREV's headers), `consumer.py` (PREV's Python
   binding) and `rust-consumer` (PREV's Rust binding). Each prints the `detent_version()` it
   loaded, which must carry HEAD's commit, and its values and misses must equal PREV's SDK reads,
   a miss by its exact status. Then PREV's Python and Rust binding tests (the scenarios) run on
   HEAD's library.
6. **Configuration, CLI and operator.** PREV's `config_corpus.sh`, `config_strict.sh`,
   `cli_flags.sh` (PREV's goldens and PREV's binaries) and `operator.sh`.
7. **Peers.** PREV's `peers.sh PREV_BIN HEAD_BIN`: the voters agree on their committed index,
   revision and knob count, and each voter's `/read` answers the values written.

At release 1 PREV is the candidate commit, so every case runs head against head. Submit it as
`campaign job submit --ref PREV=<tag> --inputs cmake/dependencies.json -- bash -c 'tests/release/compat/cross_version.sh "$JOB_REF_PREV" .'`;
the dependency pins are among its inputs, so a pin bump voids a passed run.

## What a comparison masks

JSON compares as a strict client reads it: a leaf by type and value (`2`, `2.0` and `true` differ),
and an answer with a duplicate field or `NaN` fails (`test_release_comparators`). The state of a
recovered directory is compared field by field, random ids included: the same directory keeps its
incarnations and file names, and every history file the recovered authority's and relay's layouts
list is fetched through `/history/file` and must match its layout's size and SHA-256 and, for the
authority, the archived bytes (`test_release_fixtures_mutated` flips one byte in each archive). `--status` is compared by shape: equal exit codes,
and the previous release's JSON key paths and text lines (digits as `N`, hex ids as `H`) a subset of
the next one's, since a release may add and never remove.

A transcript is replayed against a fresh authority, whose namespace incarnations and session ids
are new random ids. The comparison maps them instead of masking them: each recorded incarnation to
the replayed one from the layouts answers, each session id from the session open, and between two
runs' sets the authority identity. A `/result` digest is derived, not literal: it is the SHA-256 of a
`/transactions` body (D257), so each recorded body's hash maps to the replayed body's, and a digest
that is not the run's own body's hash fails (D266). Every recorded request, header, file name, file
byte and frame payload is compared with them substituted. `VOLATILE` in `compare_fixtures.py` names the rest, each
with its reason: `/health`'s values (its field names are compared), a history file's digest (it
covers the incarnation) and a fragment's random update id. Between two runs' sets the agent store's
generation and segment ids are random and its `change` counts follow the run's publications, so
`sets` compares each suffix's count and modes, the number of `change` words and the leases' bytes;
`check_fixtures.sh` compares the archived store exactly.
