# rc5-operator-values review: design

Commit: 7bf4341173399fb217a2bc57cf310426f3a87f97
Verdict: APPROVE
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 6 on this lens is the re-review that D245 (Detent:fabb7628) waits for, after architecture r3
(Detent:76e42429). It covers 54e4bf87..7bf43411:

- The code is Detent:c1e9fefb: config_dump.cc, inputs.txt, the golden and the mechanism doc.
- Detent:bcdf11d6 adds the nine mutants. The other commits change only the journal.
- No file under src/ or include/ changes.

I judged the whole mechanism against D245's invariant over fields. R1-R4 hold, and design r5's F1,
F2 and N1 are closed. The invariant has three clauses:

1. **The dumper makes no call of its own.** Every product call in config_dump.cc is one main makes,
   with the row's host and arguments:
   - the authority's parse and load_service_options (:204, :219);
   - the relay's parse and load_host_options (:307, :320);
   - the agent's load, check_args, runtime_dir, managed_run, prepared_reader, publisher and
     ReaderCapacity (:424-469);
   - get's check_get_args, load, runtime_dir, publisher and mapping_bytes (:471-482).

   The managed role's loader call (:364) takes managed_run's four results, as run_managed's own call
   does (census of consumers, doc :152). No managed_settings call remains.
2. **Every field that an input writes has a dump line.** I counted each struct from its definition and
   each loader's writes from its body. Every field that parse, load, managed_run or a loader writes for
   an input has a line, or sits in one of the census's criterion-2 and criterion-4 entries, and those
   entries hold.
3. **Every other field is in the census.** This clause does not fully hold yet:
   - 51 fields that nothing writes are missing from the census of fields (N1).
   - get's load and launch_plan have no census row (N2).

   Each missing field is a constant by criterion 1, or run code's by criterion 2. The golden misses no
   value, and the fix is doc text.

## Evidence I relied on

- **The suite.** 261222-064609-37ee82 ran at Detent:36c2bae1 and passed 258 of 258, among them
  test_release_operator, _dumper_hermetic, _config_effective and _config_selftest. From 36c2bae1 to
  7bf43411 only the journal changes.
- **The round's nine mutants**, at 36c2bae1. Each is `--fails-without`, and each is killed on a value
  line by test_release_config_effective. I read the logs whole:
  - managed_run_default_settings (261222-064416-8aef46): `row agent/--shutdown-timeout-ms:
    process.shutdown_timeout_ms: 30000 became 35000`, and `25000 became 35000` on
    agent/key:shutdown_timeout_ms.
  - managed_settings_ignores_daemonize (261222-064423-98f784): `row agent/--daemonize: process.detach:
    true became false`.
  - authority_max_clients_implicit (261222-064431-2700ce) and relay_max_clients_implicit
    (261222-064442-a66f42): `process.max_clients_explicit: true became false`, on the full bases and on
    the new `--max-clients:minimal` rows.
  - The five copy mutants:
    - managed_view_records_copy (261222-064454-1f14a1): `view_limits.records: 100000 became 500000`.
    - _namespaces_copy (261222-064506-2a5103): `64 became 4096`.
    - _strings_copy (261222-064517-913513): `16777216 became 134217728`.
    - _overrides_copy (261222-064529-987f81): `row managed/key:image_limits.overrides:
      view_limits.overrides: 128 became 256`.
    - authority_configuration_group_copy (261222-064540-0a0854): `configuration: @GROUP@ became
      @CLUSTER@`.
  - The first runs at 1a94cb93 (261222-062009-8bd39c to 261222-062050-186987) gave no verdict, `can't
    open patch`, because the patches arrived only in bcdf11d6.
  - Each patch mutates the line its name says: main.cc:252-255 and :234, authority main.cc:129, relay
    main.cc:100, delivery configuration.cc:186-189 and service_options.cc:239.
- **The differential.** 261222-062113-670186 ran at 1a94cb93, which has the head's code. Its exit 1 is
  D245's intended change, not a change in what the binaries do:
  - Part A: "207 of 207 vectors identical; 13 exit 0, 194 exit nonzero, 16 started the stand-in". The
    head's detent-agent answers agent-none, agent-daemonize and agent-system with `detent: no source
    configured; pass --managed PRIVATE_CONFIG or set managed_path`, the text golden :627 holds.
  - Part B: "38 of 39 identical". The one difference is `agent agent-plain.json`, `-out:
    process.shutdown_timeout_ms=35000`. Main's dumper printed a timeout that main's binary never
    computes: managed_run refuses (main.cc:250-251) before it builds ManagedSettings (:255).
  - Part B compares only the keys main's dumper prints. The round's new lines are held by the mutants
    above, not by the differential.
- **A4's jobs** at 36c2bae1: behavior 261222-064627-3d4fe8, account_probe 261222-064629-65f9f6 and
  carry_default 261222-064630-30cac8.
- **Architecture r3's 261222-054406-5f4f4e.** The cluster mutant is killed by validate_node_options'
  refusal, which holds `node.configuration.cluster` by criterion 4.
- **CI at Detent:3c8ca758.** Its tree is the head's, apart from .campaign and the nine patches, which no
  target builds.
  - CI run 51056116122 and Docs run 51056115102 passed; ci/freebsd-x86_64 was skipped.
  - linux-x86_64-gcc ran the four release tests.
  - The later run 51061176337 at Detent:a07636eb, on the same tree, is what `campaign status` reads as
    "CI at 7bf434117339: failed". Its macos-arm64 and bindings-macos-15 jobs never got a hosted runner,
    and every job that ran passed.

## What I checked myself

The probes are in `.scratch/detent/review-rc5-operator-values-design/r6/` in the home checkout:

- make_patches.py writes each patch from git (`make_patches.py CHECKOUT COMMIT OUT`).
- mutants.sh runs tests/release/compat/mutant.sh for each `PATCH=TEST[,TEST]` and prints one PROBE
  line per run.

Job 261222-074453-f9aca6 ran them at 7bf43411:

| Probe | Mutation | Test | Result |
|---|---|---|---|
| managed_run_refusal_text | the message at main.cc:251 loses `or set managed_path` | _config_effective | killed: `none:agent: process.managed_run: refused: no source configured; pass --managed PRIVATE_CONFIG or set managed_path became refused: no source configured; pass --managed PRIVATE_CONFIG`, and the same on row agent/--system-config |
| managed_run_accepts_no_source | managed_run returns `settings.managed.value_or("")` in place of the refusal (main.cc:250-251) | _config_effective | killed: `none:agent: process.managed_run: dropped (was refused: no source configured; ...)`, and the same on row agent/--system-config (N3) |
| managed_settings_drops_timeout, the control | tests/release/compat/mutants/ | _config_effective | killed: `row agent/--shutdown-timeout-ms: process.shutdown_timeout_ms: 30000 became 35000` and `row agent/key:shutdown_timeout_ms: 25000 became 35000` |

Each named risk:

1. **Field closure.** I read each root struct's definition, and each loader's body whole:
   service_options.cc:80-364, relay configuration.cc:84-235 and delivery configuration.cc:48-201.
   - Four roots match their census rows (doc :180-183) field for field: the authority's parse
     (main.cc:51-61), the relay's parse (main.cc:44-49, host.hh:10-16), the agent's load
     (main.cc:53-60) and managed_run (main.cc:242-247, config.hh:11-14).
   - load_service_options writes two fields that have no line, and both are in the census:
     `configuration.cluster` (criterion 4, node.cc:93) and each credential's `grants` (criterion 2,
     service.cc:79). `peers->refused` is main's (authority main.cc:377).
   - load_host_options and load_managed_options: every field they write has a line. The view copies
     (configuration.cc:186-189) are written only under `image_limits`, which the four
     managed/key:image_limits rows give.
   - The fields with neither a line nor a census row are all unwritten (N1). get's load and launch_plan
     have no row (N2).
2. **R1.**
   - The agent role calls managed_run(p, args) once (config_dump.cc:440) and prints `run.settings`
     (:441-442). That is the value run_agent hands to run_daemon and run_managed (main.cc:327-338).
   - The refusal line is read from the exception managed_run throws (:443-447), so it is main's message
     by value, and rewording it in main.cc kills the golden (f9aca6).
   - The catch is narrow: it takes a std::runtime_error only when no managed source is set. So
     shutdown_timeout's std::invalid_argument (main.cc:151-161) fails the row, as it fails main.
   - r5's two mutants die (8aef46, 98f784), and the timeout control stays killed (f9aca6).
3. **R2 and R3.** Each new row's KEYS lines differ from its base's and from the role's minimal dump,
   which check_row_changes requires (config_dump.py:264-282):
   - authority/ and relay/--max-clients:minimal print 512 and true (golden :660-661 and :830-831). The
     minimal bases print 1024 and false (:409-410, :500-501).
   - managed/key:image_limits.records, .namespaces, .string_bytes and .overrides print 50000, 32,
     8388608 and 128 (:934, :936, :939, :945). The full base prints 100000, 64, 16777216 and 256
     (:287-290); the minimal base prints 500000, 4096, 134217728 and 256 (:574-577).
   - authority/key:group prints `configuration=c2c2...` (:718), against `@GROUP@` in the bases (:22,
     :417).
   - Each line's mutant dies on it: 2700ce, a66f42, 1f14a1, 2a5103, 913513, 987f81 and 0a0854.
4. **The differential.** Its one difference is D245's intended change (see Evidence): main's dumper
   printed `process.shutdown_timeout_ms=35000` for none:agent, a value main's binary refuses before it
   computes it. The binaries agree on all 207 vectors.
5. **What freezes at the tag.**
   - `process.detach`, `process.max_clients_explicit`, the four `view_limits.*` copies and
     `configuration` can all be kept: a later dumper can print each from the same input.
   - The `<absent>` lines (golden :1038, :1056) ask a later release to keep accepting a start whose
     file names a source. That is release 1's behavior.
   - The refusal line (:627) freezes both the message text and the refusal itself (N3).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | gap | this branch | The census of fields leaves out 51 fields that no parse, load or loader writes. The doc says every field is a dump line or is outside by one of four criteria (:167-169), and its rows name some constants. The golden misses nothing: each missing field is criterion 1, or criterion 2 where run code fills it. The load_service_options row (:184) leaves out:<br>ServiceOptions::delivery's `string_bytes`, `records`, `overrides_per_definition`, `definition_bytes`, `storage_bytes`, `storage_page_bytes`, `storage_allocate`, `storage_release` and `storage_account` (protocol.hh:14-21; the loader writes only `bytes` and `namespaces`, service_options.cc:207, :211).<br>NodeOptions::consensus's `voters`, `command_bytes`, `control_entries`, `rpc_bytes`, `rpc_entries`, `reads`, `uncommitted_entries` and `members` (consensus types.h:56-65). The loader reads `voters` as a bound (service_options.cc:264).<br>NodeOptions::scheduling's `foreground_burst`, `scan_entries`, `async_appends`, `async_storage` (run code's, service_runtime.cc:951), `follower_batch_bytes` and `follower_batch_entries`, and `flow`'s `pipeline`, `window_bytes` and `frame_bytes` (worker.h:43-46, types.h:130-132).<br>`application.layout.log_entries` and `.log_bytes` (state.hh:34). node.cc:346-347 fills a command's copy of them from the printed consensus limits.<br>PeerOptions' `incoming_bytes`, `outgoing_bytes`, `queued_messages`, `handshakes`, `pipeline_frames`, `window_bytes`, `deadline`, `resolve_deadline`, `stagger`, `resolver`, `reader`, `fetches`, `fetch_deadline`, `wake` and `clock` (peers.h:36-60). `reader`, `wake` and `clock` are run code's (service_runtime.cc:970-975).<br>tls::Options' `system_roots` and `strict`, for both peer_tls and publisher_tls (reactor_tls.h:59-60).<br>The load_managed_options row (:186) leaves out `source.limits.storage_page_bytes`, `.storage_allocate` and `.storage_release` (criterion 1), and `.storage_account` (criterion 2: coordinator.cc:1197). | the definitions cited; config_dump.cc:228-291, :364-404; service_options.cc:80-364 and delivery configuration.cc:48-201, read whole | Name them in rows :184 and :186. Where a sub-struct is constant but for the printed fields, name it whole ("PeerOptions but `tls`, `listen`, `addresses`, `pins` and `fetch_bytes`: 1; `reader`, `wake`, `clock` and `refused`: 2"). Architecture r3's own census (3.2, rows :142 and :144) has the same gaps. A doc edit the lead can fold into the landing; operator-input-doors A5's compiled printing later replaces the count | the census of fields names every field (D245) | this round's R4, copied from architecture r3 3.2 |
| N2 | no | nit | this branch | Two roots of main's calls have no census row:<br>get's `process::load`, in the DETENT_READER flavor. The dump prints `system`, `managed`, `generation_dir` and `runtime_dir`. `daemonize`, `status` and `initialize_managed` stay false, because check_get_args refuses their flags (main.cc:98-116). `config` is criterion 4.<br>`launch_plan`'s LaunchPlan (main.cc:185-205). launch.sh's record holds it (D5), yet doc :188 says the agent's other `process` results are printed whole. | main.cc:98-135, :185-205, :401; config_dump.cc:471-482 | Add both rows | the census of fields names every field (D245) | this round's R4 |
| N3 | no | nit | this branch | Golden :627 freezes the agent's no-source refusal: both its text and the refusal itself. A later release that rewords the message fails D9. So does a release that accepts a start with no source: the compare reads the line as dropped (config_dump.py:484), although D209 counts an accepted start as an addition. Keeping the line matches three things: D11 (PLAN.md:282, a start with no source is a hard error), detent-get.txt:10, which freezes get's no-source stderr the same way, and agent-default-source A3, which keeps release 1's "no source" golden. agent-default-source changes this path, so it must keep :627 or re-record it before the tag | f9aca6: managed_run_refusal_text and managed_run_accepts_no_source, both killed | The owner's call, with three options: (1) Keep the line, my recommendation. (2) Print `refused` without the text. (3) Let the compare accept a PREV `refused:` line that becomes an accepted start. If the line stays, r6/patches/managed_run_refusal_text.patch can join tests/release/compat/mutants/ as its fails-without test | what the tag freezes | this round's R1 |
| N4 | no | nit | this branch | The agent role prints managed_run's lines on agent/--status (inputs.txt:268), although main dispatches cmd_status (main.cc:512-515) before run_agent calls managed_run. The row inherits its base's lines, so nothing freezes beyond the base. Architecture r3 counts this as glue | config_dump.cc:437-447; main.cc:512-515 | None, or let operator-input-doors' `configure` model the dispatch | the dump holds what main computes | |
| N5 | no | nit | this branch | Design r5 N7 is still open. The door census says imports.sh and doors.sh were "both rerun at the round's head" (doc :196-197), while its proof row cites jobs at 11a4b0a2 (:230). c1e9fefb changes no src file, so 11a4b0a2's census still answers | `git diff --stat 54e4bf87 7bf43411 -- src include` is empty | Say "at 11a4b0a2", or rerun them at the landing head (agent-default-source A4 reruns them) | | |
| N6 | no | nit | this branch | Design r5's N2 (no record case for an agent that cannot be executed), N3, N4, N8 and N9, and design r4's N2-N4, are unchanged: no file they cite changed this round. r5 N5 and N6 are main's (hunt candidates) | `git diff --stat 54e4bf87 7bf43411` | As in design r5 | | |

Design r5's findings that this round closes:

- **F1** (ManagedSettings read beside managed_run): closed by R1. 8aef46 and 98f784 are killed, and
  the role makes no managed_settings call.
- **F2** (`max_clients_explicit` printed nowhere): closed by R2. 2700ce and a66f42 are killed.
- **N1** (run_managed's own loader call): census of consumers row :152.

## Not run

- The shipped detent-agent under a managed source with `--daemonize` or `--shutdown-timeout-ms`. That
  the dump's lines are the values run_daemon and run_managed get rests on reading main.cc:327-338 and
  on the mutants.
- A later release's D9 run over this golden. f9aca6's two refusal mutants stand in for it at this
  commit.
- FreeBSD: ci/freebsd-x86_64 was skipped at 3c8ca758.
- The value domains are the owner's call (doc :38-39). I did not probe them.
- My session: I ran as a subagent of the lead, not in a session titled `detent · reviewer
  rc5-operator-values design`.
