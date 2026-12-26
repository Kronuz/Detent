# Upgrades and library pins

## Upgrade and rollback

Release 1 (`v1.0.0`) marks nothing unstable: every surface it ships is frozen, and changes only by
the rules below. Every later release is a minor or a patch; a change that would break a frozen
surface lands before the tag or not at all.

**Order.** Upgrade runs the SDK (applications), then agents, then relays, then the voters in one
coordinated restart, then producers (whatever writes knob JSON or admin commands to the authority).
Rollback runs in reverse. Adjacent components are at most one release apart; a skip upgrade goes
through each release.

**Two steps.** Every change to a frozen format takes two releases, and the *reader* is whoever
parses the bytes:

1. Release K reads F and F' and writes F.
2. Release K+1 writes F' and still reads F.

| Bytes | Reader | Writer | So |
|---|---|---|---|
| Stored formats (agent store, relay mirror, authority, history) | the component that opens them, and the SDK for the agent store | the component that writes them | a one-release rollback reads what K+1 wrote |
| Requests (session, transactions, knob JSON, layouts and file requests) | the server | the client or producer | K's servers accept the new field; K+1's clients send it. Under the order above a K+1 agent meets a K relay or voter, which accepts it |
| Responses | the client | the server | K's clients accept the new shape; K+1's servers send it |
| Replicated commands and images | every voter | the leader | K applies a K+1 command to the state K+1 reaches; voters of two releases never share a group, since the hello refuses a mixed one (below) |
| Formats a pinned library owns (journal, consensus, strata, http) | the library at Detent's pin | the same | below |

The SDK and the agent stay within one release: K+1's SDK reads K's layout, and the agent changes
layout in one step because the SDK upgraded first. On a rollback past that window the SDK reports
`DETENT_SOURCE_FAILURE` and serves fallbacks until the agent republishes or the SDK rolls back.

**Configuration and CLI.** Configuration files stay strict: unknown keys are refused. A release may
add keys; a key added in K+1 is optional, and its absence keeps K's behavior. A rollback restores
K's configuration file with K's binaries. A release may add CLI flags and never removes or renames
one: PREV's flags are a subset of HEAD's. Requests and knob JSON also refuse unknown fields, so an
added field takes the two steps.

**Voter peer protocol.** Voters restart together, so the protocol may change between releases if a
mixed group refuses at the hello, naming both version ranges, and never commits divergent entries.

**Pinned libraries.** A pin bump that changes a stored byte or a recovery rule either follows the two
steps inside the library (K's pin recovers the new bytes, K+1's pin writes them), or bumps the
authority's `storage_format`, so the older release refuses at the stamp, which runs before the
journal opens ([format refusal](mechanisms/format-refusal.md)). The libraries' own version fields
(the journal's turn-log version and consensus's hello range) refuse a newer
format as unsupported, never as damage. Release 1's journal is already one-barrier, so no rollback
onto an older recovery rule truncates acknowledged batches. `detent-on-drivers` moves the voters to
the host journal layout in two releases: K reads the per-group and the host layout and writes
per-group, K+1 migrates.

**Refusals, by store** (a rollback past the window, or a change that skipped the two steps):

- *Agent store.* Any other layout, older or newer, is refused once and refetched; no data is lost.
- *Relay mirror.* The same rule: a table of another layout is refused once at startup, the mirror
  starts empty and rebuilds from upstream ([relay layout](RELAY.md#layout)). In an upstream's answer
  another layout is a sync error naming both layouts.
- *Authority.* The stamp refuses a format the release does not read, before the journal opens, and
  changes nothing: `authority storage format error: <directory> is in storage format N; this build
  reads storage format 2; run a Detent release that reads format N (the directory is unchanged)`.

**What is frozen, and its check.**

| Surface | Check |
|---|---|
| Agent store, relay mirror, authority directories and history | fixtures in `tests/release/fixtures/release-1/`; `check_fixtures.sh` |
| Wire: routes, request and response bytes and headers, `/health` | the fixtures' transcript, replayed by `check_fixtures.sh` |
| Voter peer protocol | `tests/release/compat/peers.sh`: two HEAD voters and one PREV voter agree; a HEAD voter refuses another hello and logs Peers' name for it |
| C ABI of `libdetent_reader` | `tests/detent_reader/test_reader_abi.c`: offsets, sizes, status values, `detent_version()` |
| `libdetent_reader`'s install name (D228) | `test_reader_soname`: `libdetent_reader.so.1` (SONAME and a consumer's NEEDED), `@rpath/libdetent_reader.1.dylib` with compatibility version 1.0.0 (LC_ID_DYLIB and a consumer's load command) |
| Daemon configuration | `tests/release/fixtures/config/` (every accepted key); `config_corpus.sh` loads it, `config_strict.sh` refuses an unknown key in each object |
| CLI flags, `--version`, exit codes | `tests/release/compat/cli_flags.sh` |
| Relay layout rule and authority refusal | `test_relay_mirror` (`foreign_layout`), `test_authority_format_refusal` |

`tests/release/compat/cross_version.sh PREV HEAD` builds both commits and runs every check across
them: HEAD on PREV's fixtures (forward), PREV on fixtures HEAD makes (backward, a one-release
rollback), PREV's servers on HEAD's requests, each loader on the other's configuration corpus
(PREV's restricted to its own keys), the CLI subset and the peer case. At release 1 PREV is the
candidate commit, so it runs head against head and release 2 inherits a working job. The ctests
`test_reader_abi` and `test_release_*` run the same checks at one build.

The sections from here on are dated records of dependency passes; the pins themselves are in `cmake/dependencies.json`.

## The November pin wave, November 24

All 30 Kronuz pins in `cmake/dependencies.json` move to their library's default-branch head of
2026-11-24; faultlab enters the manifest for the authority's faultfs tests.

- **What moved and what it changed:** [CHANGELOG, "Pins: the November wave"](../CHANGELOG.md) has the
  old and new pin of every library, the library pin commit and its CI run, the sections of the
  upgrade guide acted on (completion's required `FlushMode`, journal's MemoryIO moving to faultfs,
  http's `Limits`), the results that changed and the owner decisions.
- **Evidence:** [docs/perf/pin-wave.md](perf/pin-wave.md) has the syscall trace at the old and new
  completion, the input-class diffs and the hot-path A/B with an A/A control.
- **Procedure:** the libraries' own pins cascade to heads bottom-up first, each a pin commit on its
  main once its CI is green: task, term-color, repr, sha256, hashes; reactor, completion, strings,
  enum-reflection, logger; journal, http-parser; http; consensus last. Then Detent pins those heads
  and `pin-check` compares each with every declaring library.

## M1: every Kronuz pin at its library's head, November 4

All 30 Kronuz pins in `cmake/dependencies.json` equal their library's default-branch head (the manifest had 33 on 2026-11-02, all behind; legacy wave 2 dropped cluster, generation-cache and http-log with the classic distributor, and lru-cache left with the verification cache). The sections below this one describe the October qualification passes against the old pins and are history; the pins they discuss have moved.

- **What moved and what it changed:** [CHANGELOG, "M1: dependency pins at the libraries' heads"](../CHANGELOG.md) has the old and new pin of every library, the sections of cpp-libraries' upgrade guide acted on, the results that changed and the owner decisions.
- **Evidence:** [docs/perf/m1-w5-evidence.md](perf/m1-w5-evidence.md) has the input-class diffs through the old build (`Detent:bf20f94`) and the new build, the hot-path A/B with an A/A control, and the commands to rerun both. The drivers are in `tools/w5/`.
- **Procedure:** pins moved in waves, leaves first (`docs/status/m1-pins.md`): leaves, the completion chain, enum-reflection, strings, cluster, http-parser, consensus, http, then scheduler, logger and http-log. Each library commit has its own CI run; Detent's CI is green on every job, including `pin-check`, ASan/UBSan and TSan.
- **Rule from here:** a pin moves only to a commit outside every "Commits not to pin" range, and a library that declares a shared dependency is re-pinned in the library first, so `pin-check` stays green.

## Xapiand log colors and HTTP access logging, October 20

The shared daemon initialization enables the pinned logger's existing severity tint by default, with no tint option or logger upgrade. The `--color` depth modes and aliases match Xapiand's `src/main.cc`; method/status colors come from the existing shared `http-log` palettes rather than a Detent copy. Live comparison uses installed Xapiand 0.40.0 and source revision `855f752`. Forced color survives redirection; automatic mode respects `NO_COLOR`. The environment the logger and term-color read is frozen with release 1's inputs (D236): `kLoggerVariables` in `src/detent_cli/logging.cc` names their `getenv` calls, each has a row in `tests/release/fixtures/config/inputs.txt`, and `test_release_config_effective` fails an upgrade that reads another.

HTTP-log `962c1c844efc9d11b4e9b29bcabb90074d6eda6a` adds an optional metadata-only preset and contains diagnostic rendering/capture failures. Xapiand's detailed rendering remains the default. Detent selects bounded escaped method/path labels, handler status and body size without headers, bodies, query values or exception descriptions. Native and ASan/UBSan/object-size/pointer-overflow library tests pass; buffered and fallback writers cover secret omission and throwing observation/rendering. [Preliminary evidence](../benchmarks/xapiand-logging-preliminary-20261020.json) records the revisions and six live daemon color modes, each verifying 200/400/200/200/304/404 responses and matching RGB palette values.

Adoption pairs HTTP `6a07f99a1fe0c28e92b83357548c617e4c0ec657` with HTTP-log `2f066ee41ad0cd36a0d7a63e5e7db8bfaaf97c97`. An unchanged-middleware regression proves that setting status 200 then throwing could become a false success. The additive `BufferedResponse::response_ended()` exposes Asio's existing completion flag; middleware maps errors only before successful end and uses the transport's exact 500 fallback writes. Native/sanitizer suites pass HTTP 9/9 and HTTP-log 2/2, including five real TCP wrapped/unwrapped comparisons. The virtual-interface extension is source compatible but requires a complete consumer rebuild; custom buffered writers retain their historical started approximation until they override the new query. Both [HTTP CI](https://github.com/Kronuz/http/actions/runs/39533048546) and [HTTP-log CI](https://github.com/Kronuz/http-log/actions/runs/39533095002) pass all eight jobs.

Only the synchronous classic Distributor is wrapped. Authority and relay transfer response ownership through deferred replies and owned streams; current middleware cannot observe their final status safely. Their access logging waits for one shared transport completion-observation seam, preserving existing settlement/accounting and authentic final-write lifetimes. All daemons share lifecycle tinting. Handler-response logs do not establish network delivery or post-transform status.

The frozen, unstripped x86_64 `-O2 -UNDEBUG` classic profile grows from 2,151,240 to 2,208,792 bytes for the authority daemon (+57,552; 2.68%) and 1,409,384 to 1,409,472 bytes for the agent (+88). The baseline already enables tint; this comparison isolates the subsequent color-depth/access-log integration, not the full historical logging addition. The clean public-pin all-product build passes, verifies 35 populated revisions without source overrides, and passes 4/4 selected logging/CLI/HTTP tests in 6.72 seconds. The 67-page documentation build passes. Functional runs under a light hold establish no performance result. Catalog `d894c23` records completion, coupled pins and the synchronous boundary.

The [accepted exploratory repeat](../benchmarks/logging-cost-comparison-20261021.json) completes 18 samples under a strict hold; all 38 snapshots contain no recognized competing build/test process. Default CPU medians are 0.51/0.52 seconds per 20k polls, with a zero paired median change and substantial variation (-24.64% to +6.00%). Ordinary macOS background activity remains, so no statistical-equivalence or zero-overhead claim follows. Verbose plain/RGB medians are 1.44/1.46 seconds; added paired costs are 47/47.5 CPU seconds per million polls (about 0.013 core-hours). Every verbose candidate retains all 20,103 request and response logs. The component review approves adoption with the explicit 57,552-byte (2.68%) distributor file-size exception; RSS is sampled after work, not peak memory. The [initial run](../benchmarks/logging-cost-comparison-20261020.json) and [first repeat](../benchmarks/logging-cost-comparison-20261021-rejected.json) remain rejected for competing compiler/test work. Allocation/peak qualification, asynchronous observation and fleet capacity remain open.

**Date:** 2026-10-15

Detent pins its direct and transitive dependencies in `cmake/dependencies.json`. Qualification uses immutable archives of those revisions. The sibling repositories may advance independently; their current working directories are not reproducible build inputs.

## Active adoption pass, October 17

The user requested adoption of the latest libraries, before/after benchmarks and an audit for duplicated mechanisms. The [validated adoption blueprint](LIBRARY_ADOPTION_ARCHITECTURE.md) governs this pass. Published default-branch heads differ for 27 of 28 Kronuz pins in the [new inventory](../benchmarks/library-adoption-candidates-20261017.json); older candidate rows below retain their historical qualification only. Freeze the transport application baseline before changing pins, capture preliminary old-library measurements, then compare old/new builds from identical application sources in alternating pairs.

The [refreshed published inventory](../benchmarks/library-adoption-candidates-20261017-r2.json) includes completion `5251cf9` with the per-device macOS flush correction, threadpool `628679a` with defined restart behavior, and compressors `ed590c8` with subset tests and all-disabled rejection. Journal `3dccf50` and consensus `fc66c0e` now pin the coherent dependency set. These supersede the earlier local-only warnings; Detent integration qualification remains pending. Keep pin adoption separate from helper consolidation and new storage mechanisms.

Heavy work now follows the shared `quiet` protocol. Run `quiet check` before compilation, tests or measurements: strict holds permit only reading/editing; light holds allow nice-19 builds/tests with at most four jobs. Wrap measurements with `quiet run`. The interrupted preliminary durable sample is invalid and must be repeated; its suspended processes have been stopped. No dependency pin has changed on main.

Source preparation lives in separate detached checkouts under `.scratch/library-adoption-20261017/`: `candidate` contains published pin updates, `reuse` contains independent helper consolidations, and `comparison-base` retains old pins. Remove the earlier staged timing override: both comparison arms now derive synthetic election delays from `Timing` and use each library revision's defaults. No old implementation or compatibility mode is retained for Detent.

Group F has a source-derived recovery-resource gate. Latest consensus reads retained state against library ceilings, while parts of incremental encoding still use operating limits. Fix that inconsistency through one shared library policy/validator across decode, replay, encode and Core recovery, rather than parallel legacy functionality. Keep configured checkpoint reservation sizing unchanged. Validate allocation bounds before growth and preserve historical group-limit semantics. Prefer library defaults; document a custom bound only after proving why the defaults are insufficient. This remains a source finding pending runtime qualification.

## Baseline measurements

The [old-library baseline](../benchmarks/library-adoption-baseline-20261017.json) contains one valid sample for each of 37 workloads, under strict `quiet` holds. It covers reads, hashing, codecs, deltas, authority/local-state operations at 100k/500k, durable 16/64-producer runs, and the existing maximum-definition scenario. The harness initially selected an invalid 100k/64 heavy case, which exceeds proposal and retained-log limits; that failure remains recorded, and the supported 128/1 heavy case passes. These are preliminary samples, not a nonregression claim. Paired comparisons alternate arm order and skip byte-identical binaries with identical dynamic linkage.

## First dependency group qualification

The frozen group A build passes eight initial Core/semantic checks and ten transport checks. [Preliminary footprint evidence](../benchmarks/library-adoption-progress-20261017.json) records every comparison binary. The authority daemon grows by 73,776 bytes (1.59%) and the relay by 73,984 bytes (1.51%); these exceed the review threshold. In the authority daemon, the executable text section grows by 30,992 bytes and the link-edit segment by 40,960 bytes. The largest symbol extent increases include HTTP progress-write/deadline templates and TLS failure reporting; these estimates do not isolate each feature's cost. Runtime comparison is pending, so this group is not accepted or pinned.

The A–E native suite exposed a pre-existing trust fixture failure, reproduced with old libraries: the fixture closed persistent HTTP/1.1 responses without declaring `Connection: close`. A transport retry could then reach the secondary endpoint before the intended profile rejection. The fixture now declares its connection behavior; its assertions remain unchanged. All ten negative trust cases pass with both old and A–E binaries. This changes test behavior only; it is not an introduced library regression or a production trust fix.

### Completed A–E comparison, October 18

The [paired results](../benchmarks/library-adoption-paired-ae-20261017.json) contain 54 successful samples: three alternating pairs for each of nine workloads with changed executables. Another 28 workloads have byte-identical executables and identical dynamic linkage and were skipped. The full native run passes 213 of 214 tests in 1,209.39 seconds; the sole trust-fixture failure above passes in a corrected two-test rerun. This is not a single 214/214 invocation.

The 500k paged-collection case exceeds the CPU review gate: median process CPU rises from 9.98 to 11.30 seconds (13.23%). Both arms have unchanged segment, I/O, CPU-turn and sampled-heap counts. Individual CPU samples are 11.32/9.92/9.98 seconds before and 11.31/11.30/9.93 after, so both arms span the observed range. The focused repeat below does not reproduce this result; it remains evidence requiring interpretation rather than proof of an introduced regression. The other eight changed workloads have median CPU differences between -0.75% and +0.24%.

These microbenchmarks do not discharge the HTTP daemon CPU gate. Fleet process-CPU instrumentation passes Ruff, strict type checking, seven focused unit tests and reduced raw/zstd end-to-end checks with complete state verification. The initial manual checks used an expired one-day TLS fixture and failed before measurement; fresh isolated certificates pass. Those functional checks overlap other host work and establish no performance result. The controlled comparison and adoption review below are complete. No A–E pin is adopted on benchmark evidence alone.

The [complete A–E footprint record](../benchmarks/library-adoption-progress-20261017.json) embeds its effective dependency revisions and binary hashes. The authority daemon grows by 95,472 bytes (2.06%), the relay by 90,736 bytes (1.85%), and the agent by 14,008 bytes (0.43%). The first two exceed the footprint review threshold; the exception is recorded below. An initial October 18 retry exits before measurement because existing builds remain active. A subsequent strict quiet run completes all 14 samples. The [seven-pair repeat](../benchmarks/library-adoption-collection-repeat-20261018.json) measures median CPU of 10.52 seconds before and 10.46 after (-0.57%), median wall time -0.62%, and median RSS +0.84%. Median paired CPU difference is 0.0%; individual pairs range from -2.16% to +2.68%. The original +13.23% median result is not reproduced, and its cause remains unresolved. Both frozen executable hashes are unchanged; resource-component changes are outside these arms.

### Frozen daemon CPU comparison, October 18

The [daemon comparison](../benchmarks/library-adoption-daemon-cpu-20261018.json) completes three alternating before/after pairs for each of raw and zstd, using the frozen executable hashes. Every run verifies all 256 records across 16 transport probes and two durable readers. Four writers schedule 32 workloads per second during a 60-second window; the bounded generator refuses work while its producer is occupied, so admitted/acknowledged counts are recorded separately from scheduling. CPU is normalized by acknowledged logical commands.

Median CPU per command changes by +0.35% for raw and +2.58% for zstd. Paired differences range from -10.53% to +10.13% for raw and +2.11% to +10.99% for zstd. Both median observations are below the 5% review threshold; the spread prevents a statistical-equivalence or causal performance claim. Source editing and worktree creation continue under the quiet policy, while compilation, tests and competing benchmarks are excluded. This small workload does not qualify sustained fleet capacity. The artifact preserves process CPU counters, accepted/refused scheduling counts, verification results and source/binary provenance. The footprint exception is recorded below.

### A–E adoption review

The completed component review accepts the recorded executable-size increases as an explicit exception for the compatibility and correctness changes. This is a file-size cost, with no claimed RSS, power or dollar benefit. The daemon medians stay below the 5% investigation threshold, while the small sample and pair variation remain limitations. Proceed with compatible A–E pin adoption after the independent cpp-btree layout correction passes downstream sanitizer qualification. Retained-state resources, new extraction overhead and finalized transport/F remain separate gates and cannot reuse these measurements as their qualification.

### Compatible pins adopted, October 19

A separate clean build at `fbd15d5` fetches all dependency pins without local source overrides. Default Release (`-O3 -DNDEBUG`) builds the authority, distributor, managed agent and relay against OpenSSL 4.0.3; all four command help checks pass. Tests are disabled in this profile. Its [build evidence](../benchmarks/library-adoption-closure-20261019.json) supplements the assertion-enabled functional suite below and establishes no performance result.

The [closure record](../benchmarks/library-adoption-closure-20261019.json) identifies the adopted A–E revisions, including the independently qualified cpp-btree `dd984d9` correction. A clean application build passes 201/201 tests in 957.12 seconds. The relay invocation passes 15/15 tests in 273.19 seconds: 13 newly enabled cases and two repeated prerequisite fixtures, for 214 distinct tests across both invocations. Assertions remain active. This is not a single 214-test invocation or a sustained-capacity measurement. The application source matches the qualified checkout; input snapshots preserve the declared public revisions.

Consensus `b7073bb` and Journal `57e6250` remain unchanged in production. The published resource extraction and finalized transport/F have separate adoption gates. Clean product builds without local source overrides remain part of release qualification.

## Retained-state consistency findings

The published consensus encoder rejects historical payloads after lowering operating limits, although checkpoint decoding and Core recovery accept them. Consensus commit `c2cbf2e` shares the existing Recovery entry validator with the incremental encoder, preserves record budgets, and gives configuration payloads their membership encoding bound. A regression fails on published `fc66c0e`; the corrected checkpoint, Core, membership, Worker, compatibility, decoder-corpus and terminal suites pass (7/7, 88.91 seconds). Source review reports no P1/P2 findings for this scope. This correction is published in the qualified library closure below; Detent production pins remain unchanged.

Consensus commit `ef30b4f` fixes delivery byte-budget underflow after a historical first entry exceeds a lowered RPC limit. Its regression fails before the guard; three focused suites pass afterward, and the 200-seed, 10,000-step simulation passes. Exact-boundary and zero-byte following entries are covered. The correction is published in the qualified library closure below; Detent production pins remain unchanged.

The [validated retained-state blueprint](RETAINED_STATE_ARCHITECTURE.md) defines the coherent remaining component. Journal reservation growth is published and qualified below; it remains outside the frozen A–E comparison.

The shared retained-state policy now covers checkpoint funding, Store recovery batches, Worker output accounting, live admission, follower replacement and transport. It preserves retirement credit for one bounded replacement batch. Detent integration qualification and coordinated Group F adoption remain open.

The October 18 checkpoint-funding regression exposes another historical-limit boundary: shutdown can spin indefinitely when retirement budgets use the lowered command limit and refuse a larger retained payload on every turn. A finite-drain regression fails both funded and pressure/canceled cases (25 checks, two failures). The untouched published revision also fails a minimal reproducer, retaining all three entries after 1,000 turns. Consensus `3c60f47` drains them in three turns through one shared oversized-first allowance and saturating byte accounting. Its isolated Core, retained-log, retirement and compatibility suites pass (4/4, 6.16 seconds). The broader component's retained-state/log suites pass (2/2), and all 25 focused Worker checks pass. Platform qualification passes in the published closure below; Group F adoption remains pending. The shared catalog records the contract in `63d9288`.

### Published resource component, October 18

Consensus `61149a2e43a4871676163198bde896fae3ac4ef6` and Journal `cb66f3d4e644ee5f3c3e86cd61a8c83d2b36be62` are pushed to their public main branches. [Consensus CI](https://github.com/Kronuz/consensus/actions/runs/39168898196) and [Journal CI](https://github.com/Kronuz/journal/actions/runs/39168323988) each pass all eight jobs, including Linux sanitizers, macOS and FreeBSD. The consensus test allocation probe uses the sanitizer allocation hook under TSan to avoid conflicting global allocation operators; its calibrated retained-state suite passes 286 checks.

The isolated Detent integration uses these public revisions and the immutable A–E closure. Linux passes all three host tests in 13.03 seconds; FreeBSD passes in 14.79 seconds with libc++19's explicit `-fexperimental-library` option. The tests replay history above each reduced command, RPC-byte, log-byte and entry-count limit, then checkpoint and reopen with receipts preserved. macOS sanitizer qualification remains open. These results do not change production dependency pins or discharge default-footprint and final transport qualification.

## Consensus peer protocol

### Shared transport agreement, October 18

Detent agrees to the [shared peer transport revision 1](SHARED_LIBRARY_DECISIONS.md#6-the-peer-transport-revision-1-strata-designpeer-transport-2026-10-17): use one coordinated restart directly from the qualified version-1 transport into finalized version 2. Do not adopt `d7192f7` or revisions in `0307308..fc66c0e`. Those revisions remain historical inspection and regression inputs only. Group F waits for Track C's transport work and its coherent dependency closure; the October 17 inventory is not an approved Group F target.

Do not freeze unfinished consensus wire bytes. Qualify N/N-1 negotiation when the shared implementation lands; its future availability does not make the current version-1 transition rolling-compatible. Keep fixed voters and the named-file backend. Record Detent's transport-suite results at each additive step in [LIBRARY_BOUNDARIES.md](LIBRARY_BOUNDARIES.md), including the tested revision and dependency closure.

Detent joins the journal backend decision after Track C T6 measures both backends at 1,000 groups. Keep existing backend use until those results exist. The shared recovery-bound work must reconcile with [the retained-state resource blueprint](RETAINED_STATE_ARCHITECTURE.md) before either implementation lands: a checkpoint length cap alone does not cover replay allocation, retained-log accounting or checkpoint funding. Use one shared policy and implementation.

SPKI pins, service-group key permissions and reactor exception logging need source verification and focused qualification before adoption. Existing certificate-pin rotation documentation needs a restart-order audit against the PKI finding. These are open integration items, not security fixes established by this handoff.

The qualified consensus revision `b7073bbe4d94e66dce526f193b0dd81a57cdb661` uses DTC1 peer control frames. The historical inspection candidate `d7192f728b98fa42866e5829818bb19b11ae89a9` uses DTC2 and is excluded from adoption by the agreement above. Replacing the dependency alone does not support a rolling upgrade with old voters. Detent uses the coordinated restart; no application-specific dual codec is planned. Mixed-version rejection and recovery tests remain release gates.

The candidate also adds dynamic membership and shared turn-log support. Their availability in the library does not imply Detent exposes or qualifies them. Existing fixed-voter disk compatibility fixtures cover a different boundary from peer wire compatibility.

## Storage and other additions

Completion adds `File::sync_data`, `Directory::sync_files` and read-only file mappings. Journal and consensus add a shared turn-log backend. These APIs need workload and durability qualification before Detent adopts them. In particular, a fix to the new shared manifest decoder is not evidence that Detent's existing named-file recovery path has the same defect.

Other candidate changes include bounded zstd decompression, thread-pool join behavior and owner-scoped task groups. Each adoption must preserve the public behavior Detent relies on and include the relevant focused and end-to-end tests. Performance claims require measurements against the recorded qualified revision.

An independent Release build of the authority daemon, `detent-agent` and `detent-relay` passes against immutable snapshots of the candidate sibling revisions. A three-voter writer smoke also passes with 1,000 keys and 16 producers, including final state and receipt reconciliation. This establishes basic build and writer compatibility for a uniform new-version cluster. It does not qualify mixed-version peers, a shared backend migration or the full production gate. No candidate revision or new backend is part of the qualified baseline.

## Reserved adoption passes

This file is the shared handoff between Detent integration work and library maintenance. Update the candidate revisions and findings here before starting an overlapping library change. Keep Detent's measured fleet baseline frozen; qualify upgrades in a separate build, then change pins in small commits.

| Pass | Reserved investigation time | Scope | Required exit gate |
| --- | --- | --- | --- |
| 1 | Next focused 60–90 minute pass after the measurement/pacing harness | Compatible leaf/runtime updates, starting with compressors and threadpool; adopt one dependency or tightly coupled set at a time | Public API/disk/wire diff, focused regression and sanitizer checks, daemon smoke, binary footprint and relevant before/after workload |
| 2 | Following 2–4 hour pass | Completion upgrade, including the cross-device fix below; retain Detent's existing storage backend | Local publication/recovery/cancellation and authority disk suites on macOS/Linux/FreeBSD, native versus fallback I/O accounting, no durability or resource regression |
| 3 | Separate 2 hour architecture/compatibility pass before implementation | Finalized version-2 journal/consensus closure and coordinated restart from DTC1 | Qualify old-state recovery, mixed-version refusal behavior and rollback boundary; exclude intermediate DTC2 candidates |
| 4 | Separately budgeted after measurements | Optional shared turn logs, batched device barriers, mappings and task groups | A demonstrated bottleneck, representative before/after data, lifetime/admission design and crash/power-loss model gates |

These are reserved investigation budgets, not completion promises. A failed gate produces a concrete finding here and leaves the qualified pin unchanged. A long-running benchmark may continue on the old immutable build while compatibility work uses another build; measurements used for capacity claims must record or exclude that contention.

## Proposals from the library maintainer, October 17

A heads-up while this pass is held: the library-side work below lands in the Kronuz libraries, additively. No Detent source, pin or baseline changed. Each item is a candidate for a later pass, adopted and measured like any other.

| Proposal | Library change | What Detent would adopt | Notes |
| --- | --- | --- | --- |
| Colored request logs | None: `Kronuz/http-log` exists | Wrap the publisher, relay and status handlers in `http_log::AccessLog`, as Xapiand does (`manager.cc:187`) | Measure its CPU on the request path before enabling it by default |
| Severity-tinted messages | `logger`: opt-in `LogConfig::tint`, coloring each message in its severity's palette color | Set `tint` | Off by default; output is unchanged unless set |
| A color per voter, peer and bundle | `term-color`: `name_color(name)`, Xapiand's per-node color (FNV-1a hue, golden-ratio spread) | Color node, voter and bundle names in log lines | Same name, same color on every host |
| Startup banner | `term-color`: `gradient_banner(art, top, bottom, info)` | A wordmark with version and build lines at startup | Optional |
| TLS servers without a private CA | `reactor::tls`: the `Server` role may omit the CA, and a system-roots option for clients and `--status` | Publisher or relay listeners with public certificates | Additive: contexts that pass a CA behave as today |
| A strict TLS option | `reactor::tls::Options::strict` (planned with Xapiand's HTTPS): TLS 1.2 restricted to ECDHE with AEAD ciphers, no session tickets in TLS 1.2 or 1.3, and no TLS 1.2 session-ID resumption | Setting `strict` on the peer, publisher, and relay contexts, after Detent's TLS tests | Off by default; contexts without it are unchanged. OpenSSL's default TLS 1.2 list includes four static-RSA suites without forward secrecy |
| Consistent pins | Every Kronuz library pins its own dependencies since October 17, and a consistency pass moves lagging pins to each dependency's current commit | Closed library-side on October 17: journal `3dccf50` pins completion `5251cf9`, and consensus `fc66c0e` pins journal `3dccf50` and reactor `e19afd9`, each 8/8 and 22/22 tests natively and under ASan/UBSan. Every Kronuz library's consumers now pin one commit of it | Pass 3 can take these heads as its coherent set; Detent's own pins are unchanged until then |
| Generated certificates (later) | `Kronuz/pki`: first-start CA, signed node certificates, single-use enrollment tokens bound to the CA fingerprint | An optional mode beside bring-your-own CA; pinned voters can pin issued leaves | Xapiand qualifies it first; reviewed as security code before any adoption |

## Coordination ledger

| Library / candidate | Owner | Finding and action | State |
| --- | --- | --- | --- |
| completion `86ca1a26c419238e851359a5199d9c8a04061d8e` | Library fix completed; Detent integration pending | macOS `sync_files` previously staged every file but full-flushed only the final descriptor's device. It now flushes one representative per distinct device. Public APIs and Linux/FreeBSD behavior are preserved. | Committed locally, not pushed by this session. macOS/Linux/FreeBSD 12/12 each, ASan/UBSan 12/12, focused TSan 1/1. Cross-device regression uses a syscall model; physical power loss remains untested. Detent pin unchanged. |
| compressors `6f6d7c05b74c3f790e23e4b994d945f12a0ea7aa` | Detent integration | Adds bounded zstd decoding and backend build switches. Check production fragment bounds and malformed/truncated streams before adopting; measure raw/zstd footprint and workload effects. | Pass 1 candidate; isolated daemon build and three-voter smoke pass as part of the candidate set. |
| threadpool `fdc0a1ef216aaf5357c92a6d09d6b60af65e66db` | Detent integration | Changes join settlement and adds TaskGroup. Verify authentic original completion and shutdown races; adopting the revision does not require replacing existing ownership mechanisms with TaskGroup. | Pass 1 candidate; isolated daemon build and three-voter smoke pass as part of the candidate set. |
| scheduler `3ec5d7d` / random | Detent integration, coordinated with library maintainer | Scheduler now links `random::random` instead of compiling vendored definitions. Detent already makes `random_lib` available before reactor/http/cluster, which can populate scheduler. Preserve that order and verify one shared target when adopting the pin. | New Pass 1 candidate reported in the maintainer handoff; not part of the captured compatibility build. Source ordering checked; no compilation or duplicate-symbol reproduction during the benchmark hold. |
| journal `a678e44e7fffd6b745bd89ac9589fdc15796be6e` / consensus `d7192f728b98fa42866e5829818bb19b11ae89a9` | Joint architecture/integration | New journal headers require completion's `File::sync_data`. Consensus changes peer frames to DTC2. Upgrade this dependency stack coherently; do not interpret old disk fixtures as wire compatibility. | Pass 3 required; no pin bump or rolling-upgrade claim. |

The candidate build captured 27 immutable first-party library revisions. Its successful three-daemon build and 1,000-key/16-producer smoke establish basic compatibility for that combined candidate set, not an independently qualified pin bump for each row. The completion durability fix landed afterward and needs its own Detent integration run.

For each adoption, record old/new commit IDs, the source/API/format audit, exact test commands and results, measured effects, known limitations and the Detent commit that changes the pin. Coordinate file ownership with an active library maintainer before editing; never reset their work or point qualification builds at a changing sibling checkout. Publishing library commits and changing an application's dependency pin are separate actions.

## Application-side performance findings

The preliminary 500-session/128-exchange run passed checkpoint and full SDK verification, but spent 283.23 seconds around a 10.83-second measured write interval. Probe CPU was 9.54 seconds over the full process lifetime and 2.13 seconds during measurement. The qualification driver retained already-verified probes in the polling loop and queued operations could use the pre-checkpoint goal. Both paths are corrected in `55d6978`. The [paired rerun](../benchmarks/fleet-checkpoint-comparison.json) preserves the same fleet settings and reduces checkpoint plus SDK verification from 272.01 to 32.60 seconds. Full native lifetime changes from 283.23 to 73.58 seconds, CPU from 9.54 to 8.24 seconds, and peak RSS from 60.61 to 67.02 MB. Closed-loop write totals and background contention differ, so this is a checkpoint scheduling observation rather than an ingestion-throughput comparison. This is a benchmark scheduling issue, not evidence of a library or production-daemon performance defect.


The library maintainer's [C4 handoff](LIBRARY_BOUNDARIES.md) records later consensus pipeline, follower batching and control-priority work (`6af73ae`, `7e23145`, `24d5399`, `906383c`). The 27-library compatibility snapshot above predates those commits. Re-capture a coherent revision set before adoption, and wait for the documented DTC2 frame/tag boundary to settle; a passing build of `d7192f7` does not qualify the later C4 revisions.

The subsequent handoff adds snapshot windows (`fcc18e6`) and append payload caps (`c752657`). Defaults preserve the prior one-chunk snapshot window and RPC-sized append cap, but snapshot inactivity timeout behavior changes. Include slow-progress snapshot installation and configured window memory bounds in Pass 3 qualification. The maintainer also records leaf fixes in boolean-parser, time-point, cartesian, md5 and ctrie; inventory actual Detent consumers before adding them to Pass 1. Their library test results do not establish Detent integration results.

## Source findings awaiting the shared benchmark window

The user reopened compilation and load runs on October 16. The following source findings still need focused reproductions and fixes; they do not change the qualification baseline.

| Finding | Evidence | Next action |
| --- | --- | --- |
| Compressor subset configurations skip the current test executable | Candidate `6f6d7c0` registers tests only when all three backends are enabled. Disabling all three also leaves a static target with no sources. | Library maintainer: define the all-disabled configuration contract, then qualify each supported backend subset. Confirm generation behavior after the compilation hold before claiming a reproduced failure. Library side fixed, October 17: compressors `ed590c8` tests every built subset and refuses all-off at configure. |
| Thread wrapper restart semantics need explicit qualification | Candidate `fdc0a1e` changes join settlement, but `Thread::run()` still gates on `_running`; it does not recreate the one-shot promise/future after completion. README calls `run()` idempotent while running and does not specify post-join restart. | Library maintainer: reproduce run → join → run and concurrent completion/start boundaries under sanitizers, then define and implement restart or one-shot behavior without silently breaking consumers. No new runtime failure is claimed from this source inspection. Library side fixed, October 17: threadpool `628679a` defines run() after a run ends (joins it, rethrows, fresh promise) and adds running(); the old code crashes on run -> join -> run. |
| HTTP offload refusal bypasses application protocol errors | Pinned `http_asio.h` emits plaintext HTTP 503 without `Content-Type` when its offload gate is full. Delivery clients require bounded JSON controls. This is a source-confirmed defect matching the earlier checkpoint error; the diagnostic rerun did not reproduce that error. | Relay integration sizes each reactor gate to the existing global connection cap. Sequential request handling holds at most one offload permit per connection, making that redundant refusal unreachable while preserving application admission bounds. A reusable library overload-response hook remains a separate improvement. |

## Durability modes agreement, October 19

Detent agrees to the wire-v3 contract in strata's [durability-modes revision 50245a1](https://github.com/Kronuz/strata/blob/50245a1084df3a4744cc855876a9e24f27ffdbe6/docs/design/durability-modes.md#for-detent), before that design's step 4 lands. The exact bytes, optional interfaces and conditions are recorded in [shared decision 7](SHARED_LIBRARY_DECISIONS.md#7-the-durability-modes-strata-designdurability-modes-2026-10-19). There is no objection to its stated growth or behavior for Detent.

The existing coordinated restart goes directly from qualified DTC1 to finalized v2. Version 3 then uses the N/N-1 range without a second flag day. Preserve version-independent host-profile compatibility, negotiated-version frame sizing and credit accounting. Do not confuse wire negotiation with activation of new disk formats or start another adjacent-version upgrade while the previous one remains incomplete.

Keep all durable authority groups `synced` on the named-file, per-group journal. Do not opt into turn-log forgetfulness, memory acknowledgements or recovery elections. Preserve absent-`acks` membership bytes, batch/checkpoint formats, barrier-before-reply ordering and equal commit cursors. The per-group backend must reject `written`; Detent's current configuration has no selector and rejects unknown fields. `src/detent_authority/node.cc` constructs the existing consensus Worker, and its configuration in `service.cc` names no turn-log or acknowledgement opt-in. The classic UDP distributor is a separate legacy path, outside this consensus wire upgrade.

`Unsupported` must retain storage and stop recovery safely, even through existing `Corruption` catches. New v3 flags must not opt a synced-only receiver into recovery behavior. New APIs remain optional and require full C++ rebuilds and their own fault, format and platform checks. This agreement changes no production dependency pin or runtime behavior.

Every additive library step must run the enabled-product Detent suite with its exact commit in a scratch manifest. Record the dependency closure, commands, results and limitations in [LIBRARY_BOUNDARIES.md](LIBRARY_BOUNDARIES.md#durability-modes-additive-commit-gate-october-19); a later combined head is insufficient. The existing journal-backend decision still waits for T6's per-group/shared comparison at 1,000 groups.

## Library changes past the production pins, October 19

This source review records the handoff without moving production pins. The proposed durability-mode APIs remain design-only unless an immutable implementation commit says otherwise. Each subsequent library step follows the [scratch consumer-suite gate](LIBRARY_BOUNDARIES.md#durability-modes-additive-commit-gate-october-19).

| Library | Production pin → reviewed head | Verdict and evidence |
| --- | --- | --- |
| completion | `5251cf9` → `7734544` | Accept as a qualification candidate. Seven strata commits add directory ownership, filesystem/trust reporting and opt-in root handling; head also includes the separately qualified `21809c7` resource alias change. The handoff reports 214/214 Detent tests with the seven strata changes replayed onto the old pin. That is reported replay evidence, not a fresh Detent run against the complete `7734544` closure or a production adoption. |
| reactor | `e19afd9` → `1c37def` | Accept the receive-loop correction, subject to the Detent checks below. Seven commits contain CR1–CR4, tests and review. A throwing UDP handler is reported through `L_EXC` and dropped; a throwing hook is also contained. A receive error still exits the loop; explicit `stop()` stops its io_context and joins the thread. |
| threadpool | `628679a` → `394aaea` | Accept as a dependency-only candidate. The diff changes research/docs and top-level CMake's default-OFF `THREADPOOL_BUILD_RESEARCH`; linked pool code is unchanged. Detent does not enable research. `feature/scheduler` and its futex wake, per-group DRR and work classes are a separate future adoption, with their own lifecycle and cost qualification. |
| hashes | `7ab0c23`; SipHash-2-4 proposed | Accept the additive primitive and qualify its eventual immutable commit. No SipHash implementation is present at the reviewed head. Detent has no new call site or pin change; rollout buckets, persisted digests and token identities retain their existing algorithms and bytes. |

### Completion behavior and ownership

`acquire_directory_owner()` flocks the directory descriptor without creating a lock file. It attempts the filesystem's lock operation and reports unsupported locking; it no longer refuses merely from a filesystem-type classification. `directory_filesystem()` and `directory_trust()` report facts through the IO base. `PosixIOOptions::follow_root_symlink` and `allow_shared_directory` remain opt-ins with strict path/permission defaults. Current Detent uses neither option nor filesystem classification, and its actual refusal set must stay unchanged by a later policy preset.

There is one behavior change for an existing method: on macOS, `sync_directory()` without an acquired file owner performs directory `fsync` followed by `F_FULLFSYNC` through the directory descriptor, replacing its former `logic_error`. Unsupported barriers still fail closed. With `owner.lock` held, the full device barrier still uses that file. Detent's storage sessions and named-file journal retain file ownership across publication, so this is not an intended barrier change for those paths; qualify ownerless and owned paths separately.

Completion now depends on `allocators::resources`. Its `AllocationContext` is the canonical alias from `21809c7`; use one immutable allocators revision throughout the closure and rebuild every C++ consumer. The [resource extraction evidence](../benchmarks/resource-extraction-qualification-20261019.json) covers that earlier component, separately from the handoff's replay. Do not substitute the directory lock for Detent's file lock: they do not exclude each other. The [CL-2 response](CONSOLIDATION_RESPONSE.md#cl-2-one-ownership-protocol) requires a coordinated dual-lock migration.

### Reactor behavior in Detent

The affected consumer is the classic distributor's `cluster::Bus` callback (since removed), through `on_bus_message()` and `DetentRaftDelegate`. Shutdown explicitly calls `bus_->stop()` in the distributor destructor. No deliberate throw-as-stop contract is present. The durable authority's consensus transport is a separate TCP/TLS path.

A persistence or allocation exception can still escape `on_raft_apply()`: the snapshot code persists before changing live state, and Raft advances `last_applied_` only after the delegate returns. These application failures need qualification under the continuing-loop behavior. Require a bad/throwing datagram followed by a valid one, a throwing diagnostic hook, explicit shutdown, and persistence failure followed by recovery, without silently accepting an unapplied command. No existing source check establishes those runtime results. Keep the shared diagnostic hook visible using Detent's logging adapter; do not add another logging engine or rely on the default hook to report an error.

### Adoption conditions

Keep transitive pins coherent, including reactor users in cluster/http/consensus and completion users in journal/consensus. The finalized-v2 restriction still applies to consensus; a pin-skew fix does not authorize an intermediate wire adoption. Record each scratch run separately, then move ready production pins in a reviewed component commit. No new benchmark or runtime result is claimed by this source review.

## Consolidation coordination, October 19

The [audit response](CONSOLIDATION_RESPONSE.md) records Detent's position on all ten requested items. Owner-lock unification precedes any directory-lock substitution: require `both` for migrated Detent owners, including locks acquired inside Journal. Strata's directory-only exception is accepted within its supported-build boundary, which excludes pre-lock development creators; the response records the create-time race and the bridge required for any future supported legacy owner. Preserve file bootstrap accounting and legacy exclusion, use directory-then-file ordering, and qualify the full multiprocess matrix. Two legacy owners using different protocols remain unsafe until migration; no new overload fixes those binaries automatically.

Keep existing source names only as forwards to one engine. In particular, remove the duplicate CRC table when forwarding Journal to `hashes::crc32c`; preserve the actual strict directory refusal set rather than adding filesystem refusals under the same preset name. The existing HTTP/resource adoption components own CL-17/18 and their remaining tests. Shared-library implementation and production pin changes remain separate from this agreement.

## SHA-256 namespaced candidate, October 19

Prepare `2bb34f0` to `45b7123c295f8c416eb6b7a852b0b0b2c47d1286` as a separate candidate. The library adds SHA-NI and ARMv8 kernels behind runtime dispatch and `kronuz::sha256::hasher`, sharing the existing digest semantics. Migrate Detent's types and calls directly; retain no local wrapper or second hash engine. Remove the `peers.hh` include-order workaround after all call sites use the namespace. Frozen HTTP and MessagePack comparison arms remain unchanged. Local qualification covers portable dispatch on this Intel Mac; hardware and performance evidence must identify a capable CPU. The [consolidation follow-up](CONSOLIDATION_RESPONSE.md#strata-follow-up-sha-256) records the adoption boundary.

The SHA-256 candidate now passes an all-products native build and 191 selected functional tests, plus all three standalone library suites natively and under ASan/UBSan, object-size and pointer-overflow checks. The library suite includes OpenSSL header coexistence and digest comparison. All 14 captured logical production payloads match the earlier wire baseline. [Preliminary evidence](../benchmarks/sha256-adoption-preliminary-20261020.json) records the exact scope. Five alternating cost pairs are queued for an exclusive host window after active HTTP qualification and other holds; production adoption remains pending.

## Classic Raft apply-retry finding, October 20

The reactor upgrade's four UDP contract checks pass, including a throwing handler followed by a valid datagram, an ordinary diagnostic hook, a throwing diagnostic hook and explicit shutdown. The application persistence qualification exposes a separate existing defect in `cluster` `84e6b016406b9f16a6dd78882dabd0dcdf63deff`: follower `on_append_entries()` updates the commit index before `delegate.apply()`, but its apply loop runs only when the advertised commit increases. A thrown persistence error leaves `last_applied` behind; after storage recovers, an unchanged-commit heartbeat skips the failed application. A reproducer using Detent's real `Distributor::on_raft_apply()` leaves version zero and reports one attempt after that heartbeat. It fails the expected recovery invariant.

Qualify a compatible shared-library correction for follower and leader retries, preserving exception propagation, successful-prefix ordering and wire bytes. The delegate must be atomic or idempotent when an exception permits retry. Exceptions from posted signals or timer callbacks are a separate boundary: `UdpServer` catches datagram-handler errors, while its `io_context::run()` thread and these callbacks have no equivalent exception containment. Do not imply the receive-loop fix covers those paths or silently mark a failed application successful. The production reactor and cluster pins remain unchanged while this gate is open.

## Consolidation handoff, October 20

### CL-2: unified owner locking landed

**Verdict: accept the API; schedule Detent's `both` migration as a qualified component.** Completion `ca0889dadd2d745e7b91cfb7707fb7b34ad2c7ca` provides `acquire_owner(OwnerLockOptions)` with `file`, `directory` and `both`. Both locks acquire directory first and release file first, unwind partial failures, unify EINTR/error handling and fail closed without a file-only fallback. Atomic held claims protect concurrent acquisition through one IO. Legacy calls forward with their previous modes; the library commit changes no consumer protocol. Explicit `OwnerLockOptions{}` selects both with an existing owner file. Bare `acquire_owner({})` is rejected at compile time so it cannot silently select the bool overload; `true`, `false` and `0` preserve legacy calls.

The handoff reports the 25-pairing by three-topology owner-lock matrix in `test/owner_lock_test.cc`. [CI 39388526504](https://github.com/Kronuz/completion/actions/runs/39388526504) is confirmed successful at the exact revision; platform results belong to that upstream run, not a new Detent run. Detent's per-step scratch suite and migration remain pending. Preserve exclusive-create versus existing-open bootstrap accounting and locks held through original completions, including Journal-owned acquisition. `tests/detent_local/test_inventory.cc` supplies a no-op legacy lock, which does not model the new contract. When migrating that test, override `lock_owner()` with real modeled exclusion and competing-owner/lifetime checks, or explicitly leave unsupported operations unused. Do not add a success-only stub or silently fall back to the legacy method.

### CL-1: CRC-32C remains in review

**Verdict: accept the one-engine extraction; do not adopt the review branches yet.** Hashes `cl-1-crc32c-leaf` at `233254bc6552cd9c718d4120a850c5487825b32a` adds `hashes::crc32c`; Journal `cl-1-crc32c-forward` at `f91a4ae4ab85b802e0328e82f1b3c59174d55c98` forwards and removes its table in the same change. Old-table journal/snapshot fixtures establish byte identity in the handoff; Detent has not rerun them here. Its production hashes pin `7ab0c23` lacks the leaf target, so hashes moves coherently with Journal and the rebuilt consensus closure.

The original `HASHES_FAMILIES`/FetchContent order design is superseded by the accepted leaf-subdirectory design below; its immutable implementation remains an adoption gate. A CRC-only consumer must fetch no family dependencies, and a composed consumer that also needs `hashes::hashes` must configure regardless of which dependency is declared first. Neither a global OFF switch set by a transitive consumer nor silently losing the family target is acceptable. Qualify both declaration orders, bounded leaf-only configuration and a clean public composed build after review resolves the target policy. No second CRC engine is retained for compatibility.

### Detent failures found during replays

**Verdict: track as existing correctness/stability issues, not CL-2 regressions.** The handoff reproduces `test_local_paged_snapshot_plan` throwing uncaught `StoragePressure` in 2/300 runs on unmodified main headers and 1/300 with CL-2. An earlier handoff also reported failures or segmentation faults in the distribution/snapshot catch-up group (`poll_publisher`, `snapshot_catchup`, `multivoter`) in 2/3 unmodified runs under `-j3`/`-j4` load. The follow-up below narrows the reproduced evidence: concurrent-copy timeout is confirmed, while the segmentation fault has no stack or reviewer reproduction. These are reported replay results, not locally repeated measurements.

The passing serial 191-test qualification does not resolve those schedules. Capture exact commands, seeds and sanitizer/core diagnostics, reproduce each failure against an immutable unmodified baseline, then isolate pressure lifetime and concurrent startup/teardown paths. Keep fixes separate from dependency adoption. Do not change capacity limits, serialize the failing tests or call a segmentation fault harmless to obtain a green comparison. These findings remain open release-qualification work.

The later macOS x86-64 run 40859403284 fails the snapshot-plan refusal assertion at `Detent:1a7faae`. `Detent:12bad92` isolates that pressure case in a child ledger and separate retirement domain, preserving its refusal, optional-release, rebuild and state-conservation checks. An explicit unrelated parent release reproduces the shared-account failure with a reverting mutant in both resource closures; thirty corrected runs pass per closure. The evidence closes this injected-pressure race, while the earlier uncaught-pressure report and unstacked distribution failure are not attributed to it. Full hosted qualification is pending in run 40896437482.

### Stash task loss and cleanup lifetime

**Verdict: prioritize the correctness upgrade, accepting a measured footprint/cost tradeoff after consumer qualification.** Stash `fa1936ee2ff07afe55276722de12d712b15f17c7` contains the descent-window lost-task correction and cleanup use-after-free fix. The API is unchanged. Detent currently pins `2908b48`; logger `8c5afcd` reaches stash through scheduler, so qualify the logger/scheduler/stash closure coherently and rebuild consumers rather than assume the transitive pin moves itself.

The handoff reports `StashContext` growing from 56 bytes to about 4.3 KB, with two contexts in Detent, approximately 8.5 KB additional context storage. It reports 1–4% slower tight insertion loops and unchanged bursty many-thread behavior. Those are upstream measurements; record Detent's actual object/executable/RSS footprint and logger scheduling cost separately. A correctness fix that prevents dropped tasks and use-after-free justifies reviewing that bounded increase rather than retaining the unsafe implementation for a small insertion-rate advantage.

The scheduler Debouncer lazy re-arm and `try_add` are pending review, separate from this landed fix. The reported roughly 100 MB to 1.5 MB at 100k hot-key touches/second is an upstream prototype result, not a Detent memory claim. Consider the re-arm change after its own review and tests. Adopt explicit past-horizon rejection reporting when available without creating a parallel scheduler or silently changing the existing scheduling horizon.


## Strata review follow-up, October 20

### CL-1: independent CRC leaf population

**Verdict: accept the revised design, pending final SHAs and qualification.** Hashes supplies a guarded target in `crc32c-leaf/` and removes `HASHES_FAMILIES`. Journal fetches that subdirectory with its own FetchContent name, `hashes_crc32c`, using `SOURCE_SUBDIR crc32c-leaf`; it leaves the consumer's `hashes` population untouched. Accept a possible second repository clone to preserve independent population and one CRC implementation. The frozen header and journal forwarding must retain existing bytes.

The reviewer reports both population orders working against Detent's actual dependency closure with its pins unchanged, including hashes `7ab0c23`. This resolves the design objection; it is reported prototype evidence. Landing proceeds hashes, Journal pinned to that published revision, then the catalog. Record the final immutable revisions and rerun both population orders, leaf-only configuration, byte fixtures and the enabled-product scratch suite before adoption. This replaces the earlier requirement that the consumer's family hashes pin necessarily move with Journal: the independent leaf population permits the old family pin to remain when otherwise compatible.

### Poll-publisher: confirmed timeout, unconfirmed crash

The reviewer reports six `-j3` runs passing on both baseline and replay, with no reproduced segmentation fault. Concurrent copies fail on both at `tests/detent_authority/test_distribution_ownership.cc:382`, the 45-second wall-clock guard. That loop already checks poll count and publisher completion; the deadline also imposes a host-speed bound under contention. The reported crash at 48.19 seconds suggests investigating timeout unwinding, but establishes no cause without a stack.

Preserve an immutable baseline, exact concurrency command and failure log or stack before the next pin bump. Separate completion/progress correctness from an arbitrary timing threshold when fixing the test, with a generous outer hang bound. Increasing the deadline alone does not resolve an unconfirmed crash. The publisher future joins before the locals it captures are destroyed, so this source inspection does not establish a captured-local use-after-free. StoragePressure and catch-up stability findings remain open independently.

2026-11-21 disposition: the catch-up group (`test_authority_distribution_poll_publisher`, `test_authority_multivoter`, `test_authority_snapshot_catchup`) ran 8 rounds under `ctest -j4` at main with no segmentation fault and no timeout; the segmentation fault has no stack and no reproduction, and its timeout causes were fixed by ci-test-flakes. It is retired with a measured zero rate. The `test_local_paged_publication_artifacts` StoragePressure failure (flakes 5 and 8) ran 0 of 200 plain and 0 of 100 under TSan after `Detent:9b85fdf6`. Flake 3 (`managed agent did not converge`, partition) is a product defect against failover gate 2, fixed by `managed-failover-isolated-leader`. Flake 4 and the silent wait in `test_managed_process.sh` are in `docs/status/http-coroutines.md`.

### Scheduler/stash refusal reporting and lazy re-arm

**Verdict: accept the proposed explicit refusal contract for qualification after review.** Scheduler `add` overloads become `noexcept` and return `bool`; false covers the 24-hour horizon, shutdown and allocation failure. Stash `add` returns false for the horizon while `bad_alloc` still throws. Its applicable walk/peep/clean methods become `noexcept`. Ignored return values remain source-compatible; callers that need delivery must handle refusal.

Source audit of Detent's `src/`, `include/`, `tests/` and `benchmarks/` finds no direct Kronuz scheduler or stash calls beyond the logger dependency. Logger `8c5afcd`, `logger.cc:585`, calls `scheduler().add(entry, wakeup)` without checking a result, after setting `scheduled` and incrementing `pending`. Its destructor at lines 488–495 refunds that count, so this observation does not prove a permanent counter leak. The logger review must choose a refusal policy for ordinary, severe and deferred entries, preserve exactly-once pending accounting and handle retained `Log` lifetimes without recursive logging or shutdown deadlock. Its current severe/deferred “never dropped” comment needs reconciliation with scheduling refusal.

The Debouncer lazy re-arm updates pending calls in place and addresses the reported Throttler erase-new-pending race. The reported approximately 100 MB to 1.5 MB heap and 3.6× CPU reduction at 100k hot-key touches/second are upstream review measurements. They are not Detent results. Qualify the final scheduler/stash/logger closure, refusal paths and shutdown races without adding a second scheduling mechanism. This pending API work remains separate from the landed `fa1936e` task-loss and cleanup fix.


## Classic Raft retry component qualification, October 20

The isolated correction passes the all-products Detent build and 192/192 selected functional tests, including a new real-Distributor persistence-failure/recovery regression. The library suites pass reactor 8/8 and cluster 4/4 natively and with ASan/UBSan, object-size and pointer-overflow checks on macOS, Linux and FreeBSD. The final callback-test unwind guard also passes focused native and sanitizer reruns on macOS. [Recorded evidence](../benchmarks/raft-apply-retry-qualification-20261020.json) identifies source hashes, log digests and exclusions. Runs under the shared light hold provide functional evidence only.

Cluster now drains committed-but-unapplied entries independently of commit-index growth, advances the applied cursor only after callback return, and preserves a wake for queued commands after an application exception. Reactor contains escaped posted/timer callback exceptions on its UDP owner thread, reports through the existing diagnostic hook and keeps repeat timers armed. Explicit stop stays terminal. Detent's isolated integration connects that hook to its existing logger and verifies storage recovery without accepting an unapplied update. Public API, wire bytes and quorum rules remain unchanged.

Reactor `fe8c5ced4207508b32ebe96a4dcc524c08081414` and cluster `f053a822134ab4287a40a9319b4b8db452143089` are published. [Reactor CI](https://github.com/Kronuz/reactor/actions/runs/39422378127) and [cluster CI](https://github.com/Kronuz/cluster/actions/runs/39422666787) both complete successfully across eight jobs; catalog `785e6a8` records the contracts. A fresh cluster build using its public pins passes 4/4 tests. Xapiand’s actual discovery/Raft translation unit compiles with its existing production flags against the candidate headers; that is not a full relink or cluster-process qualification. The clean immutable all-products Detent build passes and its selected functional suite passes 192/192 in 821.33 seconds. Detent adopts the two pins and its diagnostic hook in `3547901`. The initial 192-test run uses local source overrides; the later clean public-pin run passes the same selection. Both exclude system, relay-network and fanout groups. A separate source finding remains open in `Distributor::resolve_and_commit()`: diff/history preparation, compression and ETag construction can throw after persistence, with some visible fields already changed. Missing-parent persistence recovery passes, but it does not establish atomicity for these later failures. Prepare all fallible publication state before persistence and prove a no-throw final publication in a separate component.


### Distributor publication atomicity: validated next component

The architect accepts a private prepared-state aggregate owned through `unique_ptr`. PUT and PATCH resolve under the existing exclusive lock, prepare the snapshot, identity/compressed bytes, ETag and diff before persistence, stage one additional history entry with rollback, and invalidate the existing generation cache before persistence. Preserve its monotonic generation even after a failed attempt; do not copy the entire history or add a second cache. Check stream open, write, flush and close before rename. Install through a nonthrowing ownership swap, then evict old history. Startup uses the same preparation/installation mechanism and preserves exact persisted identity bytes. GET selects validators and body under one lock and invokes the response writer after releasing it.

Superseded: W2's owner-thread publication replaces `Detent:0d20dc1`, which is reverted, and the classic distributor is removed in legacy step E. `Detent:0d20dc1` implemented that plan. `test_publication_atomic` covers reentrant publication between response headers and payload, allocation-failure positions across PUT and PATCH (38 and 40), stream open, write, flush and close refusals, rename refusal, recovery, and history limits of zero, one and the default. It passes natively and under AddressSanitizer, UndefinedBehaviorSanitizer and LeakSanitizer; it is not built under ThreadSanitizer because it injects failures through `tests/support/allocation_probe.hh`, like `test_model_alloc_failure`. The failure evidence is in [the salvage table](status/salvage-2026-11-03.md): the test stops at `test_publication_atomic.cc:98` without the change, and a mutant that drops the history rollback stops at line 186. The cost of publishing 100k nested maps is measured separately; this section makes no cost claim. Checked replacement preserves the legacy contract; no file/directory fsync or power-loss durability is claimed. The separate btree exception-safety and const-key findings remain open.


### Publication failure matrix: btree lifetime leaks

[Preliminary publication evidence](../benchmarks/distributor-publication-preliminary-20261020.json) records 245 PUT and 277 PATCH C++ allocation-failure positions, including exact prior-state preservation, history rollback, monotonic cache generations and reentrant full/conditional/composed GET consistency. Linux functional assertions pass, but LeakSanitizer reports 222,608 bytes in 1,032 outstanding allocations. Keep this failure enabled and keep the application candidate unadopted.

The untouched `cpp-btree` pin `dd984d92540674d0794ce338712691ae9afa3d10` independently leaks a 24-byte node when a one-element map copy throws after allocation. Its copy constructor calls `assign()` without cleanup when construction fails. The larger report also contains allocations from compact-root growth reached during parsing, diff construction and assignment; source review identifies an unowned replacement allocation and fallible transfers whose occupancy is published late. The isolated copy result proves a pre-existing library defect, while growth still needs its own positioned reproduction. A first-copy throw before allocation correctly conserves storage, so that position alone is insufficient.

The architect's bounded upstream plan uses guarded topology cloning for copies and assignment, and guarded non-destructive compact-root transfer with per-slot lifetime tracking. Constructor-level catch-and-clear alone is insufficient because reinsertion can reach partially relocated nodes. Preserve compact layout, real const-key pairs, allocator ownership and move-only support. Probe promotion, sibling allocation, split and rebalance failures before freezing scope. General const-key mutation and throwing-mutation correctness remain open unless implemented and qualified. Require zero outstanding allocations under Linux LeakSanitizer, three-platform library/consumer gates and Xapiand compatibility before publication and pin adoption. No suppression or application-local replacement is accepted.

The isolated upstream implementation now stages subtree clones and compact-root transfers with cleanup of every constructed prefix. The counting-allocator suite adds exhaustive copy/allocation failure positions over empty, compact and multilevel trees, assignment across distinct allocator states, and compact-root retries after throwing value copies. The initial native C++17/C++20 Debug/Release matrix passes all four variants, each with 482,791 checks. Additional nested-map failure positions, sanitizer and consumer qualification remain pending. No library revision or production pin changes until the sanitizer, consumer and mutation-cost gates above pass.

The component review identifies a further pre-existing split risk by source: the full-leaf split decrements the source count before constructing its separator in the parent. A throwing separator transfer can exclude a still-live value and leave its sibling unlinked. Attribute this with an exact full-root `try_emplace` reproduction on both the published pin and candidate before freezing scope; the copy/compact-root tests do not close the application LeakSanitizer gate.

### Btree component qualification, October 21

[Partial qualification](../benchmarks/btree-exception-safety-preliminary-20261021.json) attributes the tail-size and root/sibling-allocation defects on untouched `dd984d9`; both isolated probes pass with the bounded repairs. A separator-transfer failure remains on both revisions: six expected entries become five iterable entries, with 840 allocated node bytes but only 584 reachable bytes (256 unreachable). This is a reproduced pre-existing defect, not closure of the application leak.

The bounded guard suite passes four native and four sanitizer layout variants on macOS, each with 546,600 checks, plus native/sanitized mixed-mode combinations. The ownership-move draft passes those profiles on macOS and FreeBSD with 546,877 checks per layout variant; Linux Clang/libstdc++13 C++20 exposes a nested non-default-allocator constructor-trait compile failure. The follow-up uses constrained default-construction presets while preserving explicit stateful construction, rather than adding a fake default to the allocator fixture. The corrected headers pass all four native and four sanitized layout variants on macOS, Linux and FreeBSD, each with 546,886 checks, plus 16 native and 16 sanitized mixed-mode link combinations per platform.

The draft also corrects previously uninstantiable iterator-returning overloads whose declarations incorrectly promised a pair: duplicate-key `emplace`, generic hinted unique `insert`, and its internal hinted-emplace forwarding seam. Signature-inspection code using the former declarations must update. Header consumers require a complete rebuild. Existing copy/member-swap allocator propagation stays unchanged; the new ownership moves carry allocator state with the tree under that legacy convention.

The [validated implementation blueprint](BTREE_EXCEPTION_SAFETY_ARCHITECTURE.md) keeps one insertion engine over sparse node images and stable entry identities, then materializes actual const-key pairs once in their final slots. Insertion staging, generic throwing transfers, the full publication LeakSanitizer sweep and cost/consumer qualification remain open. No repaired cpp-btree pin is adopted yet.

### Documentation renderer qualification, October 21

The Pages run for HTTP logging fails before site compilation because D2's latest-version installer receives HTTP 403 from GitHub's release API. `5c45e82` replaces it with a direct v0.9.0 release download and a SHA-256 verified against the published asset metadata and local archive. The [replacement build and deployment](https://github.com/Kronuz/Detent/actions/runs/39595457380) both complete successfully. The renderer version and checksum are explicit; no unauthenticated latest-release lookup remains in this workflow.

### Btree foundation cost gate, October 21

**Verdict: do not adopt the foundation draft yet.** The [five-pair comparison](../benchmarks/btree-foundation-cost-20261021.json) exposes a deterministic copy-memory regression. The guarded topology clone preserves sparse node occupancy; the published ordered-reinsertion copy compacts it. Full-tree copies grow from 3,461,464 to 4,405,512 container bytes (+27.27%); pruned-tree copies grow from 866,056 to 1,543,704 bytes (+78.25%). These counts exclude string allocations and temporary storage. Exception safety must preserve compact copies before pin adoption.

| Workload | Baseline median process CPU | Draft median process CPU | Median paired change |
| --- | ---: | ---: | ---: |
| Mutation | 266.746 ms | 279.528 ms | +3.75% |
| Full copy | 89.936 ms | 90.918 ms | +2.13% |
| Pruned copy | 13.353 ms | 14.645 ms | +8.47% |
| Nested ownership move | 190.717 ms | 0.003 ms | Below useful ratio resolution |

The timing run uses five alternating pairs under a strict hold, with 80 process snapshots and no recognized competing build or test process. Ordinary background activity includes iStat Menus above 70% CPU in two snapshots; paired timing ranges remain wide, so these are exploratory CPU results. The memory counts are reproducible structural observations. The move timer excludes construction and final destruction, and its draft samples approach clock resolution; no precise speedup ratio or fleet savings follows.

These executables contain the qualified ownership-move foundation, not the insertion transaction. Follow-up review selects a single compact ordered builder, described below. The reproduced separator-transfer probe passes with the isolated transaction candidate; the consumer sweep result is recorded below.

### Combined btree repair qualification, October 21

The component review selects one compact ordered copy builder and finds no remaining P1/P2 production defect in the insertion mechanism after its corrections. The builder constructs actual const-key pairs directly from a const source iterator, with separate completed-child and live-prefix guards. Its retained shape depends on entry count rather than source occupancy. The insertion engine plans stable identities through shared split/rebalance kernels, then uses a prepared nonthrowing transfer phase or guarded affected-node replacements. Header-only retained nodes avoid expanding child arrays. These are source-review conclusions; final cost and consumer gates remain open.

The review also identifies two [attributed pre-existing boundary defects](../benchmarks/btree-boundary-attribution-20261021.json). Cached end hints cause a null-pointer sanitizer error during range insertion on `dd984d9`; each iteration now reacquires its end hint. A throwing comparator copy during first-entry lookup leaves an allocated zero-count root (32 bytes including the tree object in the probe); first insertion now bypasses empty-tree lookup. The original-pin probes fail and the corrected probes pass. Neither correction changes the public API.

The combined candidate includes targeted failures for throwing move-only mapped values, lvalue aliases under relocation and duplicate `try_emplace`, plus history-independent compact-copy footprints and distinct-allocator assignment refusals. Qualification runs use frozen source archives. An initial combined snapshot fails to compile because its new fixtures use initializer-list constructors that the library does not provide; the corrected fixtures exercise the existing initializer-list insertion API. Earlier layout counts are evidence for earlier source snapshots, not qualification of the final combined repair.

Documented insertion guarantees distinguish copyable values, moved-from move-only mapped values and destructive recovery for a failed consuming move-only set key (an empty reusable set). Caller-requested moves from contained arguments can consume those arguments before a later failure. The separate erase/merge const-key and throwing-mutation findings remain outside this component. No repaired library pin, final composed-product qualification or release approval is claimed.

### Combined copy/insertion runtime gates, October 21

The [frozen combined repair](../benchmarks/btree-copy-insertion-qualification-20261021.json) passes 24 layout variants and 96 mixed-mode runs across macOS, Linux and FreeBSD, covering C++17/C++20, Debug/Release and native/sanitized profiles. The archived 23-file source manifest remains unchanged throughout qualification. This supersedes the incomplete R1 fixture snapshot, without replacing its failure record.

Rebuilding the original failing Detent publication candidate with only this cpp-btree override passes publication atomicity, application retry and diff-cache tests under Linux ASan/UBSan with LeakSanitizer explicitly enabled and no suppression setting. The publication sweep covers 161 PUT and 173 PATCH failure positions; all three tests finish in 0.86 seconds with no leak report. This closes the reproduced 222,608-byte/1,032-allocation leak for that consumer snapshot. Failure-position counts are not allocation-performance measurements, and this is not a clean current-product qualification.

Matched cost checks and the separate erase/merge correction still block adoption. The [validated erase/reclamation blueprint](BTREE_ERASE_ARCHITECTURE.md) requires one shared mutation engine and an owning allocation-free drain cursor for Detent's `noexcept` retirement paths. Xapiand at `c625977` has no cpp-btree include/target in inspected source, CMake or built dependency metadata; its gate is N/A for this library. Strata at `88a56e7` uses only the opt-in buffer prototype and must repin when the correction is published.

### Btree erase and bounded reclamation, October 21

**Verdict: source GO; adoption remains gated on qualification and costs.** The [preliminary evidence](../benchmarks/btree-erase-reclamation-preliminary-20261021.json) records the shared mutation engine extended to erase, with stable successor identities through merges and collapse. Native const-key mutation bodies are removed. Ordinary clear and the owning drain cursor share one iterative destruction walker. The four-check component review finds no confirmed P1/P2 production defect; this does not approve publication or a production pin change.

The same nine production headers pass four native and four ASan/UBSan layout profiles on macOS, covering C++17/C++20 and Debug/Release. Allocation-denial drain fixtures pass in each profile. The default-allocator cursor measures 24 bytes; enclosing consumer padding, staging peak and CPU remain unmeasured. A frozen consumer passes state, service, export-capture and reclamation tests (4/4, 10.88 seconds). An expanded fixture also passes against those unchanged libraries with allocations denied during actual State-copy/ExportCapture alternation, decoder discard at six partial points, and application discard and partial-progress unwind. Extra erase/move-only/range and allocator-preparation fixtures, other platforms, mixed-mode, composed sanitizers and final publication LeakSanitizer remain pending.

One cost attempt is rejected because the process guard detects an active LLVM compiler despite its quiet reservation. No result from that attempt is usable. Production remains pinned to `dd984d9`; the earlier foundation's retained-byte regression is not accepted by these functional passes.

### macOS SDK selection during btree integration, October 21

A clean consumer build with Homebrew LLVM 23.1.2 fails in unchanged compressor sources: LLVM's implicit include list selects `MacOSX15.sdk` (15.4), while FindZLIB imports `MacOSX.sdk` (26.2). The resulting explicit SDK C-header include precedes libc++'s wrapper headers, which reject the ordering. This is a toolchain/SDK configuration mismatch, not evidence of a compressor or btree source regression. Configuring a fresh build with `-DCMAKE_OSX_SYSROOT="$(xcrun --show-sdk-path)"` makes its implicit SDK match dependency discovery; compressor and service compilation then pass, along with all four selected consumer tests. No dependency implementation or public API changes for this qualification.

### Measurement interference guard, October 21

The process-name guard misses a standalone `cad_br` workload using a full CPU, and could similarly miss active guest-VM compilers. It now rejects any other process reporting at least 50% of one CPU, alongside the existing build/test-name checks, and excludes its own driver from that CPU check. Ruff and Pyrefly pass, as do four mocked process cases covering an unfamiliar busy workload, its idle counterpart, a recognized idle test process and the driver itself. The guard still samples before and after workloads; it is not continuous isolation. Earlier exploratory results keep their recorded interference limits.

### Final erase/drain functional gates, October 21

The [final frozen erase/drain source](../benchmarks/btree-erase-reclamation-qualification-20261021.json) passes all 24 native/sanitized layout profiles and 96 mixed-mode runs across macOS, Linux and FreeBSD. The final fixtures cover move-only erase failures, all four families' range and duplicate-key erasure, allocator-preparation refusals, source reuse/destruction with partial cursors, and ordinary clear under allocation denial. Raw node mutation helpers are removed; direct `btree_node` users must migrate to public container operations, and all consumers require a full header-revision rebuild. This internal source incompatibility is explicit; public container signatures retain the documented overload corrections and additive drain API.

A composed current-pin consumer includes both the collector migration and the previously reviewed classic-publication atomicity fix. Linux ASan/UBSan with LeakSanitizer explicitly enabled passes all seven selected state, service, export, reclamation, publication, retry and diff-cache tests in 17.20 seconds, with no leak report and `LSAN_OPTIONS` verified unset. Publication covers 161 PUT and 173 PATCH allocation-failure positions. This supersedes the old-consumer-only leak gate; it does not qualify the full product or establish a performance improvement.

Production still pins `dd984d9`. Matched costs, the 100k nested-publication gate, fixed-owner footprint and final integration/publication remain open. The first final-cost attempt is rejected by the improved interference guard because iTerm reports more than half a CPU; it yields no usable timings.

The guard's final policy applies the 50%-of-one-CPU check to command-line workloads. Desktop application bundles remain visible in every snapshot; recognized compiler/test names are refused even inside a bundle. This follows the host quiet policy's allowance for ordinary desktop activity. Six cases pass with Ruff/Pyrefly clean. CPU comparisons with sustained desktop load remain exploratory and report paired variation; deterministic allocation counts do not establish timing precision. The earlier iTerm refusals remain recorded as rejected attempts.

### Independent btree fixes and rejected transaction costs, October 21

The [final cost report](../benchmarks/btree-transaction-cost-20261021.json) blocks the uncommitted transaction draft: five alternating pairs measure approximately 5.75 times baseline mutation CPU. Short-random insertion requests 2,108,692 allocations versus 16,587; short-random erasure requests 1,818,137 versus zero. Peak live growth stays small, so this is transient allocation churn. Exact per-structure CPU attribution remains unprofiled. Recorded desktop load limits timing precision.

The first extracted fix, cpp-btree `13370b0`, only refreshes the end hint during range insertion. The original three-entry probe fails under UBSan (exit 134); the fix passes. Four native and four sanitized layout profiles plus 32 mixed-mode runs pass. The [paired comparison](../benchmarks/btree-isolated-range-20261021.json) measures median mutation CPU of 326.720 versus 327.914 ms, with identical copied-tree sizes. Other correctness fixes remain separate; Detent has not moved its production pin.

The second independent fix, cpp-btree `fbecd36`, checks comparator results using unevaluated const references instead of constructing temporary keys. Map/set fixtures with deleted key and comparator default constructors fail to compile against `13370b0` and pass with the fix. All eight native/sanitized layout profiles and 32 mixed-mode runs pass. The existing mutation/copy benchmark executable is byte-identical before and after; [qualification evidence](../benchmarks/btree-isolated-comparator-20261021.json) records both hashes and the limits of that check.

### Reassessing btree release requirements, October 21

A source recheck corrects the proposed duplicate-count repair: `dd984d9` already uses `distance(lower_bound(key), upper_bound(key))`. There is no demonstrated iterator-subtraction defect in that revision; remove that item from scope. The remaining uninstantiable iterator overloads are library cleanup, not automatically Detent release blockers. The [release risk evaluation](BTREE_RELEASE_RISK.md) separates required application safety from optional generic guarantees and rejects the current transaction cost.

The third independent fix, cpp-btree `2e93b45`, constructs the initial value before publishing its one-slot root and frees the unpublished leaf on refusal. The preceding revision fails the positioned first-value probe (exit 1); the fix passes. All four container families pass allocation/value-copy failures, retry and comparator-copy refusal fixtures across eight layout profiles and 32 mixed-mode runs. [Five paired comparisons](../benchmarks/btree-isolated-first-insert-20261021.json) measure mutation medians of 329.867 versus 328.987 ms with unchanged copied-tree sizes. Timing remains exploratory; no general mutation guarantee or Detent pin adoption follows.

### Standard-map release alternative, October 21

The [four-field prototype](../benchmarks/standard-map-prototype-20261021.json) passes all 10 selected core tests. With 100k knobs and three overrides each, requested live allocation bytes increase from 21.02 to 29.60 MB for short keys and from 84.60 to 93.60 MB for exactly-sized legal maximum-length keys. All allocation ledgers return to zero after destruction. Source probes and the isolated patch are in [container-alternative](../benchmarks/container-alternative/README.md).

Both five-pair publication timing attempts are rejected on interference, first `fseventsd`, then `PerfPowerServices`. Their partial samples stay labeled rejected. Completed allocation counters are recorded with their main-thread limitations; the original baseline also lacks the proposed ownership-move and compact-copy changes. No accepted timing comparison, public type change, library retirement or production pin adoption is claimed. The independent compact-copy candidate is now under three-platform qualification without mutation staging.

### Independent compact-copy repair, October 22

cpp-btree `5aadde0` replaces copy reinsertion with one guarded compact ordered builder. The [independent evidence](../benchmarks/btree-isolated-copy-20261022.json) records all 24 native/sanitized layout profiles across macOS/Linux/FreeBSD and 96 mixed-mode runs using identical runtime headers. Nested mapped-value and allocator refusals conserve exact live objects, node extents and bytes; aligned set and duplicate multiset copies pass. A positioned copy probe strands one live value on `2e93b45` and none on the correction. Component review closes the nested-coverage finding and finds no P1/P2 source defect.

Five guarded operation pairs measure median mutation CPU of 332.742 versus 327.903 ms, ordinary copy 103.037 versus 102.730 ms, and nested-copy fallback 209.383 versus 76.846 ms. This is exploratory synthetic evidence, not a fleet-capacity claim. The separate allocation timing phase is rejected on XprotectService interference. Three deterministic allocation-ledger repetitions instead verify unchanged retained full/pruned bytes (3,461,456 / 866,048), unchanged singleton cost (one allocation / 64 bytes), and 128 additional peak planning bytes in full/pruned copies. There is no staged mutation engine in this correction.

The fresh current-pin consumer with the publication atomicity candidate passes diff-cache and application-retry tests, but its publication failure sweep still reports 3,120 bytes leaked in 20 allocations under unsuppressed Linux LeakSanitizer. Stacks reach native compact-root growth, not the new copy builder. A separate actual-Detent-type refusal probe leaves one allocation unreleased both before and after this correction. The singleton probe's LeakSanitizer run alone misses that block; explicit allocation balance exposes it. General mutation remains a release blocker; the copy commit does not claim full publication closure.

Nested nondefault allocators also expose a pre-existing constructor-trait issue with Clang/libstdc++13 C++20. It remains documented separately. Nested refusal fixtures forward through the existing counting allocator with a default-constructible adapter; flat nondefault allocator coverage remains intact. No constructor API change or generic mutation repair is bundled here, and Detent still pins `dd984d9`.

### Adopt the four independent btree corrections, October 22

The production pin moves from `dd984d92540674d0794ce338712691ae9afa3d10` to `5aadde0c1b415b33c48d6515704ae7bdc32bb259`. A fresh GitHub fetch resolves that exact commit. A Release build with authority, relay, managed agent, examples and tests enabled completes, and all 207 registered tests pass in 640.81 seconds (`ctest -j2`). Benchmarks and optional language bindings are outside this profile. Logs remain under `.scratch/library-adoption-20261017/independent-adoption-{configure,build,tests}.log`.

This adopts the range-hint, comparator-trait, first-root and guarded-copy corrections together after their separate qualification. The compact-root growth repair remains a separate candidate; the publication failure-sweep leak and other mutation findings still block release. No transaction staging or new drain API enters production.

### Localized compact-root repair and automated CI, October 22

The [bounded growth evidence](../benchmarks/btree-isolated-growth-20261022.json) qualifies a direct guarded replacement leaf, independently of the rejected transaction engine. It passes three-platform native/sanitizer and mixed-mode fixtures, all three actual-type refusal shapes, and the Linux publication/retry/diff-cache sanitizer suite with LeakSanitizer enabled. The latter passes 3/3 in 0.91 seconds, including 131 PUT and 147 PATCH refusal positions. Ordinary split, insertion-shift, rebalance and erase findings remain outside this correction.

Five guarded synthetic operation pairs measure mutation medians of 340.358 versus 334.451 ms with wide variation. The first actual-type CPU comparison is rejected on Xprotect interference. A later guarded five-pair retry completes, with small-case medians ranging from about 2% lower to 5% higher; instrumented cycle times are only 1.3–14.8 ms per 5,000 constructions, so no equivalence or throughput claim follows. Three independent allocation-ledger repetitions verify unchanged calls, requested totals and retained bytes, with temporary ownership peaks recorded explicitly. The long-key two-entry construction peaks at 2,632 versus 3,600 requested live bytes. No sustained-throughput or power improvement is claimed.

cpp-btree `9d623cc` adds its own dependency-free CMake target and registers 20 existing regression fixtures with the shared CI workflow. Local CTest passes 20/20 in 6.48 seconds. The [first hosted run](https://github.com/Kronuz/cpp-btree/actions/runs/39769650414) covers the standard compiler/platform/sanitizer matrix; hosted qualification is tracked to completion separately. This removes the previous reliance on manual library qualification alone.

### Adopt guarded growth and the library-owned target, October 22

The production pin moves to `19db54c0baa6747f9d8ba9a4052820c7b554cdb5` from `Kronuz/btree`. A fresh immutable fetch, all-product Release build and all 207 registered tests pass in 639.30 seconds with two jobs. Authority, relay, managed agent and examples are enabled; benchmarks and optional bindings remain outside this profile. The exact pin's [seven-job hosted matrix](https://github.com/Kronuz/btree/actions/runs/39771138527) is green. Logs remain under `.scratch/library-adoption-20261017/growth-adoption-{configure,build,tests}.log`.

Detent now links `btree::btree` and deletes its private header-target wrapper. The library retains `cpp_btree::cpp_btree` for existing consumers, and GitHub redirects the old repository URL. Subsequent attribution-only changes add current copyright notices and a catalog link without changing the runtime repair.

The localized growth leak is closed in the composed publication fault fixture. Other mutation paths remain open in the [release risk evaluation](BTREE_RELEASE_RISK.md); the [next bounded component](BTREE_NONFULL_INSERTION_ARCHITECTURE.md) addresses nonfull-leaf insertion and append accounting. This pin does not include the unpublished general transaction engine or prepared-state publication integration.

### Reject the first nonfull-leaf replacement cost, October 22

The [frozen prototype](../benchmarks/btree-nonfull-replacement-20261022.json) passes its first native C++20 Release fixture, including root/nonroot first/interior/last leaves and both comparator orders. Five guarded synthetic mutation pairs measure 329.422 versus 421.937 ms, about 28.1% more process CPU. Flat random insertion requests 37,118 node allocations instead of 16,587, while retained node bytes remain 4,405,504. These node counters omit ordinary string allocations. The nested-eight-override case improves in this comparison, but that does not remove the flat mutation regression.

This candidate remains unadopted and stops at the early cost gate. The independent counter defect is reproducible: an incoming-constructor refusal on a nonfull append changes reported size from 160 to 161. A separate six-line accounting correction defers only nonfull-path size publication until insertion succeeds, without replacement allocation or changes to full-node split accounting. Its completed three-platform and cost qualification is recorded below. The revised prepared-insertion blueprint remains a separate component.

### Isolate nonfull insertion accounting, October 22

Btree `bb2ad1d` fixes the independently reproduced refused append that reports size 161 for 160 values. It publishes the internal-root size after construction, with no replacement allocation or changes to split accounting. The [frozen report](../benchmarks/btree-isolated-accounting-20261022.json) records 24 native/sanitizer layout profiles and 96 mixed profiles across macOS, Linux and FreeBSD. The three composed Linux publication/retry/diff-cache tests pass with unsuppressed LeakSanitizer in 0.90 seconds. The [seven-job hosted matrix](https://github.com/Kronuz/btree/actions/runs/39779777919) is green. Detent adopts this immutable pin after the all-product Release rebuild and 207/207 registered tests (624.81 seconds, two jobs). Authority, relay, managed agent and examples are enabled; optional bindings and benchmarks are disabled.

Five alternating synthetic pairs measure mutation medians of 328.663 and 332.723 ms (+1.2%). Node allocation counts, requested bytes, retained bytes and peaks match across all measured workloads. These counters omit ordinary string heaps and RSS; the CPU samples establish neither a speedup nor statistical equivalence. The broader prepared-insertion repair remains unadopted.

### Prepared nonfull insertion, October 22

Btree `cbc35762bc4a98ad91361be29d05f0ae715a1339` replaces const-key swapping on nonfull insertion with prepared reconstruction, keeping direct append and guarded generic replacement. The [component blueprint](BTREE_NONFULL_INSERTION_ARCHITECTURE.md) and [frozen report](../benchmarks/btree-prepared-insertion-20261022.json) record source/cost GO, all three platform profiles, complete-heap commitment denial, actual-type refusal conservation and composed Linux LeakSanitizer success. The candidate's immutable [seven-job hosted CI](https://github.com/Kronuz/btree/actions/runs/39810560178) and all-product Release rebuild pass. All 207 registered tests pass in 630.01 seconds; this qualifies the new header independently of the earlier baseline.

The cost decision accepts the explicit +6.83% long-key and +32.6% generic throwing-move insertion measurements. Extended mixed mutation is +0.282%, and actual 100k×3 model retained bytes match in every case. Preserve both timing lengths and the small random-long peak increase; no blanket faster-or-equal claim follows. Ownership moves and full-node/erase safety remain independent components.

### Ownership-move qualification and pre-existing API defects, October 22

The [ownership-move blueprint](BTREE_OWNERSHIP_MOVE_ARCHITECTURE.md) follows the adopted nonfull insertion repair. Its tests expose two pre-existing API compilation defects: `btree_container::get_allocator()` calls the core's private allocator accessor, and multi-container `emplace` declares a pair return while returning an iterator. Keep these independent of move implementation and qualify them separately; ownership tests can use the working insert API and tracked allocator ownership. Isolated C++20 translation units fail on both `cbc3576` and the move draft, confirming attribution. Logs and sources remain under `.scratch/library-adoption-20261017/btree-api-attribution/`. Neither defect is closed by the ownership work.

### Reviewed ownership candidate, October 22

Btree `25f9494b64c02a63827e7294cb25a79762b7544f` publishes the reviewed ownership-move component for qualification. Detent continues using `cbc3576` until the candidate's platform, hosted CI, separate assignment/publication measurements and clean full-product rebuild finish. The new product fixture preserves actual model move traits and nested element addresses.

Review identifies an inherited comparator `operator&` that can bypass a raw self-address guard. The candidate uses `std::addressof` for move and the matching pre-existing copy guard; the permanent regression covers throwing address overloads across all four families. Corrected C++17/C++20 Release/Debug ownership fixtures pass. The reviewed state preparation, exact allocator transfer and conditional exception declarations have no other reported production P1/P2.

The [cost evidence](../benchmarks/btree-ownership-moves-20261022.json) retains five paired actual-model samples, unchanged retained requested bytes and explicit CPU scope. The corrected operation, node-allocation and actual-model benchmark executables match their measured predecessors byte-for-byte; the separate assignment executable also matches its earlier unmeasured build. This preserves those samples without asserting unmeasured publication or fleet savings.

### Ownership qualification complete; container selection active, October 22

Btree `25f9494` passes native/sanitizer and mixed profiles on macOS, Linux and FreeBSD, composed unsuppressed Linux leak checks, seven hosted jobs and a clean immutable-pin all-product build. All 208 registered tests pass in 627.94 seconds. The [updated report](../benchmarks/btree-ownership-moves-20261022.json) includes separate assignment, persisted publication and final/pruned snapshot transfer measurements. Genuine moves retain capacity; the pruned short-key final snapshot costs approximately 13.3–13.5% more requested heap than the old compact-copy transfer. Original construction retention alone must not be presented as a universal memory-neutral result.

Detent remains pinned to `cbc3576` while the [container comparison](CONTAINER_SELECTION_ARCHITECTURE.md) evaluates standard ordered maps and a hash snapshot index against the qualified ownership baseline. Further structural btree implementation is on hold. The [capacity qualification](CAPACITY_QUALIFICATION.md) makes 5M knobs the primary scale target and 10M exploratory tier; existing hard and downstream admission limits are explicitly unclosed requirements.

### Flat-map extraction and consumer qualification, October 24

The candidate replaces the four public btree model fields with the sorted-vector map from [Kronuz/flat-map](https://github.com/Kronuz/flat-map), immutable revision `a9a52b02e387ab054ff38647d3f141f9f8c00593`. Its seven-job library matrix passes. The private implementation is removed; `detent/flat_map.hh` forwards names to the shared engine. The [architecture recheck](reviews/container-extraction-architect-2026-10-24.md) rejects `44cb140` as a portable btree lifetime repair, so that prototype is not adopted.

The public C++ model layout and iterator types change, requiring consumers to rebuild. Exact canonical JSON and mapped payload comparisons pass. A clean public-pin build passes 224/224 native checks; Rust and Python each pass five binding checks. The [container report](CONTAINER_SELECTION_REPORT.md#reconciliation-qualification) records source revisions and scope. These are correctness and packaging checks, not a new performance or capacity measurement.

Adoption remains off main while hosted lifecycle failures are investigated. [Run 40117311416](https://github.com/Kronuz/Detent/actions/runs/40117311416) passes Linux Clang and macOS ARM but reports a Raft port collision, ARM migration timeout, sanitizer cancellation timeout and Intel macOS publication deadline. The port fixture repair passes ten repetitions. Cancellation passes 100 serial and 300 contended local repetitions; these results do not resolve the hosted stalls. [Run 40119681958](https://github.com/Kronuz/Detent/actions/runs/40119681958) includes phase checkpoints without relaxed deadlines.


### Busy owner-loop maintenance investigation, October 25

The 5M export control uses consensus `b7073bbe4d94e66dce526f193b0dd81a57cdb661` and journal `57e6250e1b714925feddc210641c1c6ea49d5337`. During an approximately 48-second counting interval without application writes, owner turns increase by 2,121,366, completed storage-job observations by 108,018, and fallback primitive submissions by 126,021. These counters identify churn to investigate; they do not assign a causal fraction of snapshot latency to one library.

The pinned [worker maintenance path](https://github.com/Kronuz/consensus/blob/b7073bbe4d94e66dce526f193b0dd81a57cdb661/include/consensus/worker.h) schedules `Store::begin_reclaim(1)` independently of pending preparation or snapshot-source work. The pinned [journal implementation](https://github.com/Kronuz/journal/blob/57e6250e1b714925feddc210641c1c6ea49d5337/include/journal/journal.h) creates a reclamation operation that advances a directory cursor. The authority also submits timer work and samples election entropy on every owner turn, including repeated clock milliseconds. A one-second profiler sample contains completion dispatch and worker activity between small export slices.

**Verdict:** measure timer duplication and reclaim operations before changing defaults. Do not throttle accepted persistence or original-operation reaping. A shared-library optimization needs an authoritative pending-work condition plus a documented periodic maintenance fallback, with the existing API extended at its source. Keep one reclamation mechanism and preserve strata/Xapiand behavior. Detent-side export bursts must retain bounded credits and a wall-clock cap, then yield to peer, storage and publisher work. No library pin or default changes in this investigation.

Raw control evidence is `.scratch/capacity-trials/5000000-restore-r10/events.jsonl`; the [capacity report](../benchmarks/system-capacity-5m-20261024.json) identifies the corpus and preceding controls. The R10 control is deliberately stopped after repeated export errors; its incomplete bootstrap is not performance qualification.

### lru-cache removed, November 3

Detent no longer depends on lru-cache. The lazy page reader's verified-page bitmap (reader design D3, `docs/mechanisms/verified-page-bitmap.md`) replaces the checked-page cache, and `cmake/dependencies.json` no longer lists the library.

### LRU allocator support for checked client pages, October 25

The fast-client candidate adds [Kronuz/lru-cache](https://github.com/Kronuz/lru-cache) at `lru-cache:827ba676761b621c167e397985e9cfb54f4b3003`. Its existing cache engine accepts an explicit allocator through an additive constructor; the existing constructor delegates with its default allocator. This lets checked-page cache nodes and buckets share the client's storage admission rather than introducing a second cache implementation. Page mappings remain independently retained when verification entries are evicted.

The library's allocator regression and existing example pass native and AddressSanitizer/UndefinedBehaviorSanitizer checks, two checks in each configuration. The [eight-job hosted matrix](https://github.com/Kronuz/lru-cache/actions/runs/40245146506) passes. The candidate's metadata and lazy-page attachment checks pass locally; this does not qualify final-client latency, complete publication or the full consumer matrix.

At `lru-cache:827ba67`, `erase(const Key&)` can report zero after erasing the final entry because it derives its count from the successor iterator. The fix at `lru-cache:7dd23eb` reports one for a successful removal. Its regression fails on the unchanged header; native checks pass 3/3 afterward, with plain and aging caches, and all eight hosted jobs pass in run 40861405646. Detent's checked-page cache uses iterator erasure and does not depend on the corrected count. The pinned fix changes no allocation layout or eviction policy and makes no speed or memory claim. A clean public-pin SDK build passes the lazy-page, reader-metadata and retained-source checks (3/3); the complete hosted Detent matrix follows the pin update. The inherited `std::iterator` deprecation remains.

## HTTP qualification cost screen and deflate iterator (2026-10-28)

The isolated shared HTTP candidate remains unadopted. A partial exclusive screen with identical public dependency closures records three alternating-order pairs for each completed case. For a 100K-knob uncompressed response, median caller CPU per request is 4.95 ms before and 14.64 ms after migration. The plain blocking adapter requires investigation; these are partial results, not component acceptance or fleet measurements. The small-response cases also exceed the component cost gate. Raw captures and the common driver are retained under `.scratch/http-adoption-20261027/benchmarks/` pending a complete reproducible measurement record.

The large gzip fixture stops because `DeflateBlockStreaming::iterator::operator==` compares the current output string to the empty end string. Compression can legitimately produce an empty intermediate block, so range iteration terminates early and produces a truncated stream. The library's helper and Detent's existing decoder use `for (auto it = compressor.begin(); it; ++it)`, whose boolean condition checks the stream state. Use that existing iteration contract in the fixture; it requires no alternate codec. The range-iterator defect remains a library follow-up, not a decoder regression attributed by the failed benchmark. A focused library repair should compare exhaustion state and cover empty intermediate output, preserving compressed bytes.

The [complete follow-up screens](https://github.com/Kronuz/Detent/blob/e70bad8/docs/measurements/http-blocking-followup-20261028/README.md) retain a +13.2% 100K identity caller-CPU gap and about 8–9 microseconds per small request with fixed-length reservation plus 16 KiB POSIX socket batching. Parser feeds remain 4 KiB. The changes are separate commits http:cd3b2b6 and http:bd3e8e1 on the isolated qualification branch, with 14/14 native HTTP tests passing; their hosted matrix is pending. Consumer functional qualification at http:c64fb43 passes all six required hosted jobs. No HTTP adoption or reader performance waiver follows from those passes.

The isolated deflate iterator repair is compressors:f9fa22d, included with current attribution/catalog updates at compressors:e8dbcd6. The two MiB range regression fails before repair and both native suites pass afterward (2/2, 1.31 seconds), with byte identity against state-based iteration and an empty first gzip member. All eight hosted jobs pass in run 40719835085 after rerunning only a macOS ARM job that never acquired a runner. HTTP buffer/socket changes at http:bd3e8e1 also pass all sixteen hosted jobs in run 40714309738 after the same diagnosed runner-capacity refusal. Production pins remain unchanged.

The bounded MessagePack prerequisite is msgpack:f8975e3 on its qualification branch, not the older msgpack:3c408cf main. The saved extension was uncommitted; a public-pin configure detects the missing target. The recovered library passes bounded-only 2/2, default DOM 4/4 and all eight hosted jobs in run 40721775099. The isolated consumer Detent:4c37ca6 builds all enabled products, passes 66 focused and three retention/TLS-fixture checks, and preserves fourteen captured logical payload hashes. Production-path costs and full consumer qualification remain open.

### Stash safety qualification, October 29

The isolated consumer moves only stash from `stash:2908b488c10dbd6830c384f53358783639a36965` to `stash:fa1936ee2ff07afe55276722de12d712b15f17c7`. Logger `logger:8c5afcd` and scheduler `scheduler:fb464cb` remain pinned, so this takes the reviewed descent-window and cleanup correction without the later scheduler/API work. A clean public-pin SDK build passes seven agent/logging/CLI checks; the stash suite passes both smoke and concurrent cases with assertions enabled. Full-product hosted qualification remains pending.

The [footprint record](measurements/stash-safety-20261029/README.md) measures `StashContext` at 56 bytes/alignment 8 before and 4,352 bytes/alignment 64 after. The logger scheduler embeds two contexts; their sizes alone grow by 8,592 bytes, excluding surrounding-object padding. This is not RSS or a throughput measurement. Rebuild all C++ consumers because the embedded layout changes even though the callable API remains compatible.

The pinned standalone stash smoke test uses `assert`, while its default Release profile defines `NDEBUG`. Qualification explicitly uses `-O2 -UNDEBUG`; the earlier ordinary Release run is superseded. Upstream test targets should preserve assertions independently of build type. No shared-library source or CI is changed in this dependency-only step.

The full-product stash update run [40944720188](https://github.com/Kronuz/Detent/actions/runs/40944720188) passes five required jobs and fails the unrelated encoded-update pressure fixture in Linux ASan/UBSan. Its target does not link stash or logger. A [dedicated-account correction](measurements/encoded-update-pressure-20261029/README.md) passes thirty checks in each resource closure and rejects both shared-account mutants. The complete capsule candidate with the same stash pin passes all six jobs in run 40944723261; main requires its own corrected hosted run before this step is closed.
