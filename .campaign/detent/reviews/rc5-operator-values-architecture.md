# rc5-operator-values review: architecture

Commit: 54e4bf87026ba9428b27f1d54e7d0979f486a0e7
Verdict: Delete the dumper's last call of its own (the agent role's `managed_settings`, config_dump.cc:430) and give a dump line to every field of main's calls' results that an input writes and nothing prints (`managed_run(p, args).settings`, `max_clients_explicit` twice, five loader copies), with every other field named outside by one of four criteria in the doc; the compile-checked printing (the candidate's structured binding) stays operator-input-doors A5's, for every struct at once.
Date: 2026-12-22

This is the third architecture review. The first (Detent:de35bb27, D242) deleted the lint. The
second (Detent:68de23ef, D244) moved the launch to the shipped binary's record and ruled that the
dump holds the parse. Design r5 (Detent:adfce090) found R1, R2, R3 and R5 holding and one blocking
row, in R4.

The lead's question, answered:

1. **The class is a census of calls applied to an invariant over fields.** Every check since round
   4 asked whether each dump line comes from a call `main` makes. Design r5's F1 and F2 are
   fields: two of `managed_run`'s result printed from elsewhere, and one of `parse`'s printed
   nowhere. The same census over fields finds five more, all in the loaders' results, and nothing
   else.
2. **The design** deletes the dumper's one call of its own, prints the missing fields from
   `main`'s calls, and writes the census of fields into the doc, with a criterion for each field
   that has no line. The struct definitions close the set, so the next reviewer counts fields
   instead of finding them.
3. **The candidate**: printing the structs `main` hands its run code whole is this round (R1, R2).
   The structured binding guards later edits, which D9 never carries, and as stated it does not
   refuse a field with no line. It is A5's, applied there to `configure`'s result and to the loaders'
   structs at once.

Read: the quest file and its three converge rulings; PLAN D236, D242 and D244; architecture r1 and
r2; design r4 (Detent:3cdaa36d) and r5 (this commit's file, Detent:adfce090), with r5's probe
261222-045201-e95196; correctness r3 (Detent:2fd3b723); the journal at this commit. At
Detent:f759e47a (this commit's code): tests/release/compat/config_dump.cc whole, the three
`main.cc`, the three loaders (src/detent_authority/service_options.cc,
src/detent_relay/configuration.cc, src/detent_delivery/configuration.cc), and the definition of
every struct they return. My probes, at this commit on macOS x86_64: 261222-054405-51250c (the
binding) and 261222-054406-5f4f4e and 261222-054716-d43cb4 (the six loader copies).

## 1. The blocking rows

Rounds 1 to 4 are counted as architecture r2 counted them.

| Round (head) | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| 1 (Detent:b45ee559): correctness F1-F2, design F1-F3 | 0 | 0 | 3 | 2 | 0 |
| 2 (Detent:3dec6c78): correctness F1-F5, design F3 | 2 | 4 | 0 | 0 | 0 |
| 3 (Detent:f487a5e3): design F1-F3 | 0 | 3 | 0 | 0 | 0 |
| 4 (Detent:f5285d1e): design F1-F3, correctness F1 | 1 | 3 | 0 | 0 | 0 |
| 5 (Detent:54e4bf87, code Detent:f759e47a): design F1 | 1: F1. R4 moved run_daemon's detach into `managed_run`, and the dump kept load's field; the timeout half was always the dumper's own call (design r5's Regression column) | 0 | 0 | 0 | 0 |

Nineteen rows: 4 introduced, 10 the same class at a new site, 3 new, 2 proof gaps, none on main.

- **D244 ended the launch.** Round 5 has no row for the launch or the roots. Design r5 found R1,
  R2, R3 and R5 holding, with 21 of 21 round mutants killed on a value or record line.
- **The one row left is R4's own fix, half applied.** Architecture r2 3.2 ruled one function for
  what `run_agent` hands `run_managed`, `ManagedSettings` included. The function exists, but the
  dump reads two of its six fields elsewhere.
- **The class's other sites predate the branch.** Design r5's F2 (Introduced: main) and the five
  loader copies have had no line since rc5-freeze's dumper. By the review rules none of them
  blocks. All of them freeze at the tag (config_dump.sh:8-9: a later release adds keys, never
  changes or drops one), so a line added after the tag is never compared with release 1.

## 2. The invariant the current shape cannot hold

**Every field of what `main`'s own calls return (`parse`, `load`, `managed_run` and the three
loaders) is a dump line read from that very value, or is outside by a criterion the doc states.**

The dump is a hand projection: each role names the fields it prints, taken from the struct or from
a call beside it. Each round finds a field outside the projection.

```cpp
// main (agent main.cc:328-337, condensed)
const auto run = process::managed_run(g_settings, args);   // managed_settings runs inside it (:255)
run_daemon(run.settings.detach, ...);                      // :331
run_managed(run.configuration, run.directory, run.mode, run.system, run.settings, ...); // :337

// the dumper's agent role (config_dump.cc:423, :430)
put("process.daemonize", p.daemonize);                                                   // load's field
put("process.shutdown_timeout_ms", process::managed_settings(p, args).shutdown_timeout); // its own call
```

| Struct (main's call) | Field main's run code reads | What the dump prints | Found by |
|---|---|---|---|
| `ManagedRun` (`managed_run`, agent main.cc:249-256) | `settings.detach`, into run_daemon (:331); `settings.shutdown_timeout`, into the stop bound (:337, managed_host.cc:264-265) | load's `daemonize` (config_dump.cc:423); `managed_settings`'s own result (:430) | design r5 F1 (e95196) |
| authority and relay `Settings` (`parse`; authority main.cc:57 and :129, relay main.cc:47 and :100) | `max_clients_explicit`, into `fit_clients` (authority main.cc:349, relay main.cc:180): an explicit limit that RLIMIT_NOFILE cannot hold is refused, while the default shrinks | nothing (config_dump.cc:203-217, :304-316) | design r5 F2 (e95196) |
| `ManagedOptions` (`load_managed_options`) | `coordinator.view_limits.records`, `.namespaces`, `.strings` and `.overrides`, copied from the wire limits (delivery configuration.cc:186-189); they bound the coordinator's views (coordinator.cc:452, :535, :786) and the store's recovery (managed_host.cc:222) | the wire limits and the other three view fields only (config_dump.cc:387-396) | this review (pending 5f4f4e, d43cb4) |
| `ServiceOptions` (`load_service_options`) | `node.configuration.configuration`, the group copied into the consensus configuration (service_options.cc:239), handed to peers and consensus (peers.hh:11, :17) | `group`, from `node.context` (config_dump.cc:221) | this review (pending d43cb4) |

Why each fix moved the break:

1. **Round 4's F3** (`--system` never reached the loader) came from a call with the dumper's own
   arguments. R4 routed the loader's four arguments through `managed_run`. The check that proved it
   was a census of calls: "Every other product call takes the host, the row's arguments or a field
   of the parse result" (architecture r2 3.2).
2. **Round 5's F1** is the rest of `managed_run`'s result. Both of its lines come from `main`'s own
   code (load's field and `managed_settings`), so a census of calls passes them. The mutant that
   tells the two derivations apart sits on `managed_run`'s own line (:255). The round's mutant,
   `managed_settings_drops_timeout`, sits in the function both paths call and dies whichever path
   the dump reads. Detach had no mutant at all.
3. **F2 and the copies** are fields with no line. A census of calls cannot see them; a census of
   fields can. That set is closed: the fields of each struct, by its definition.

## 3. The design that ends it

### 3.1 Deletion first

The agent role's `managed_settings(p, args)` (config_dump.cc:430) is the last product call the
dumper makes that `main` makes only inside another call. It goes, and the role reads
`managed_run(p, args)`, as `run_agent` does (main.cc:328). After that, every call in config_dump.cc
is one `main` makes with `main`'s arguments, except the four rows of the doc's derivations table.
The role calls it on every row, as the managed role already does. `managed_run` reads neither
`--status` nor the `--system`-with-`--daemonize` refusal, so those rows print their base's lines.
`main`'s dispatch to `cmd_status` (main.cc:512-515) and that refusal (:327) are glue, which the cli
goldens and the census of consumers hold.

The cost is one golden line: none:agent's `process.shutdown_timeout_ms=35000`
(config-effective.txt:604). `main` never computes it: with no managed source, `managed_run` refuses
first (main.cc:250-251). The line becomes that refusal. The journal's round-3 ruling kept the line
on purpose ("so none:agent keeps its line"), and that ruling is what made the second derivation.

Nothing else is deleted. The copies are production's: the consensus library takes
`FixedConfiguration` whole (peers.hh:11), and the coordinator reads `view_limits`
(coordinator.cc:452). Keeping one value instead of two would be a production refactor under the
freeze. A dump line holds a copy and changes nothing.

### 3.2 The census of fields

Each struct's fields come from its definition, and each loader's writes from its body, read
whole. Four criteria cover every field that has no line:

1. **A constant**: `parse`, `load` and the loaders never write it, so no input reaches it.
2. **Run code's**: code the census of consumers lists fills it after the load, or rebuilds it
   from a printed field.
3. **Entropy**: host state.
4. **Held through another line**: the loader refuses any value other than a printed one, or a
   printed result depends on it.

| Root (main's call) | Outside, by criterion | No line and no criterion: the round |
|---|---|---|
| authority `process::parse` (main.cc:51-61: 14 fields, logging's 3) | none: the other 15 have lines | `max_clients_explicit` (R2) |
| relay `process::parse` (main.cc:44-49: 6 fields; `HostSettings`, host.hh:10-16: 7; logging's 3) | none: the other 13 have lines | `max_clients_explicit` (R2) |
| agent `process::load` (main.cc:53-60: 9 fields, logging's 3) | 4: `config`, which only the namespace reads (`setting`, main.cc:79; `load`, :125-134), whose results are lines | |
| agent `process::managed_run` (main.cc:242-247: 5 fields; `ManagedSettings`, config.hh:11-14: 2) | 4: `configuration`, `directory`, `mode` and `system`, through the managed role's loader call (design r5's managed_run_ignores_system, managed_run_ignores_initialize and managed_run_other_directory, killed) | `settings.detach`, `settings.shutdown_timeout` (R1) |
| `load_service_options`: `ServiceOptions` (service.hh:36-58), `NodeOptions` (node.hh:13-30), consensus's `FixedConfiguration` and `Timing` (consensus types.h:43-48, :113-123), `PeerOptions`, `Credential` and the limit structs | 1: `requests`, `queued_bytes`, `reply_bytes`, `seal_after`, `timeout`, `waiters`, `Timing`'s `snapshot_timeout`, `quiesce` and `lease_drift`, and `storage`'s two scalars after its three printed pools (node.hh:27-28; the loader writes only the pools, service_options.cc:157-162). 2: `Credential::grants`, which Service rebuilds from the printed namespaces (service.cc:79), and `peers->refused`, `main`'s hook (authority main.cc:376-379). 4: `node.configuration.cluster`, which `validate_node_options` refuses unless it equals the printed `context.cluster` (node.cc:93, called at service_options.cc:362; pending 5f4f4e) | `node.configuration.configuration` (R3) |
| `load_host_options`: `HostOptions` (configuration.hh:14-25), `MirrorServiceOptions`, `HttpUpstreamOptions`, `ConfiguredCredential` | 1: `mirror.service.idle` and `.maximum_wait_ms` (mirror_service.hh:25, :29), `mirror.upstream.maximum_bytes` and `.range_bytes` (http_upstream.hh:18, :21). 4: each credential's grants, printed as `allows` for each mirrored namespace (config_dump.cc:349-350) | |
| `load_managed_options`: `ManagedOptions` (configuration.hh:5-10), `CoordinatorOptions`, `ClientOptions`, `ViewLimits`, `DiskStoreOptions` | 1: `source.request_bytes` and `source.connections` (client.hh:25, :27). 2: `view_limits.retirement_domain` and `.mapping_account`, `disk.recovery_limits`, `disk.residency` and `source.scheduler` (managed_host.cc:219-228). 3: `coordinator.reconnect_seed` (configuration.cc:156, `RAND_bytes`) | `view_limits.records`, `.namespaces`, `.strings`, `.overrides` (R3) |

The agent's other `process` results are printed whole already: `runtime_dir`, `prepared_reader`,
`publisher`, `mapping_bytes`, and `ReaderCapacity`'s nine limits (config_dump.cc:427-450,
:460-465). Every other field each loader writes has a line today.

### 3.3 The rule, closed

D244's rule reads: "A mutant is in the freeze when it changes what a `process` function or a loader
returns for an input PREV could give." Read literally, it takes constants in: a mutant of
`ServiceOptions::timeout`'s 5000 (service.hh:56) changes what the loader returns for every input,
and it survives every dump because no input sets the value. The doc's Boundary states the rule over
the census instead:

- **In the freeze**: a field that `parse`, `load`, `managed_run` or a loader writes, for an input
  PREV could give, and an act the record names.
- **Outside**: a field none of them writes, and the census's other three criteria.
- **The census decides which.** A new site is a field the census lacks, and counting a definition
  finds it.

This is D244's boundary applied to a closed set, not a new reading of D236: a constant is not an
input, and the round changes no production line.

### 3.4 The candidate, judged

The candidate: the dumper prints each struct `main` hands its run function
(`managed_run(p, args).settings` and the authority's and relay's parsed settings) whole, through a
structured binding per struct, so that a field without a dump line fails to compile.

| Part | Verdict | Why |
|---|---|---|
| Print those structs whole, from `main`'s call | Yes: R1, R2 | It ends F1 and F2. The lines freeze at the tag, so this half cannot wait |
| Only those structs | No: R3 adds the loaders' copies | The loaders' results come from `main`'s calls too, and five copies have no line (configuration.cc:186-189, service_options.cc:239; their mutants pending in 5f4f4e and d43cb4) |
| A structured binding per struct | Not as stated | A binding refuses a field without a name, not a name without a line. Pending 51250c, whose `unused_name` case must compile on both compilers at -Wall -Wextra -Werror. The form that keeps the promise binds and prints from one list, `put_fields(prefix, s, "k1", ..., "kN")`, binding N = `sizeof...(keys)`: 51250c's three helper cases |
| The binding before the tag | No: operator-input-doors A5 | It guards later edits, and D9 never carries them: PREV's golden decides what is compared, and HEAD's binding checks only HEAD's dumper. At the tag the census gives the same fact. A5's `configure` result replaces `ManagedRun` and the parse structs, so binding them now is work A5 redoes, and config_dump.cc would print in two shapes until then |

What each row kills:

- R1 kills design r5's `managed_run_default_settings` and `managed_settings_ignores_daemonize`.
- R2 kills `authority_max_clients_implicit` and `relay_max_clients_implicit`.
- R3 kills this review's five copy mutants.
- Design r5's `run_managed_loader_drops_system` (N1) is a consumer line in run code
  (managed_host.cc:210), outside the namespace the dumper compiles. No dump line can hold it: it is
  the census of consumers' row (operator-input-doors).

## 4. What lands now and what splits

**At the current code, unchanged**: everything design r5 found holding, which is R1-R3 and R5 of
D244, the record (launch.sh's ten cases), the physical roots, the census of consumers and the 21
round mutants. A4 and A8 have their evidence at this code (`campaign status`).

**One bounded round, table first, then land**:

| Row | Change | Test | Mutants it must kill, each on a value line |
|---|---|---|---|
| R1 | 3.1: the agent role calls `managed_run(p, args)` once, as `run_agent` does, and prints its `settings`: `process.shutdown_timeout_ms` from `settings.shutdown_timeout`, and a new `process.detach` from `settings.detach`. `process.daemonize` stays load's field, which `main`'s own refusals read (main.cc:327, :513). When `managed_run` refuses (none:agent), the role catches the refusal and prints `main`'s message as one line in place of the two, so the base keeps its other lines: an uncaught throw fails the whole role (config_dump.cc:529-531). The role's own `managed_settings` call goes | test_release_config_effective: agent/--daemonize (inputs.txt:265) adds `process.detach` to its KEYS; agent/--shutdown-timeout-ms (:274) and agent/key:shutdown_timeout_ms (:332) keep theirs; the two none:agent rows that place a managed file (:317, :318) gain both lines. Correctness r3's differential.sh, rerun: part A (the binaries) stays 207 of 207, and part B differs only on `agent agent-plain.json` with no `DETENT_MANAGED_CONFIG`, whose `shutdown_timeout_ms` main's dumper printed and main's binary never computes | `managed_run_default_settings` and `managed_settings_ignores_daemonize` (design r5's r5/patches/); `managed_settings_drops_timeout` stays killed |
| R2 | `process.max_clients_explicit` in the authority and relay roles | The full bases set `max_clients` (fixtures/config/detent-authority.json:28, detent-relay.json:6), so they print `true` and the minimal bases `false`, and those base lines kill both mutants. The four `max_clients` rows (inputs.txt:26, :68, :153, :186) sit on the full bases and cannot key it, as design r5 proposed: check_row_changes refuses a KEYS line equal to its base's (config_dump.py:281). The round adds one `--max-clients` row on each minimal base, keyed `process.max_clients process.max_clients_explicit` | `authority_max_clients_implicit` and `relay_max_clients_implicit` (r5/patches/) |
| R3 | The copies as lines: the managed role's `view_limits.records`, `.namespaces`, `.strings` and `.overrides`, and the authority's `node.configuration.configuration` | managed/key:image_limits.records (:245), .namespaces (:246), .string_bytes (:248) and .overrides (:253), and authority/key:group (:74), key them | `managed_view_records_copy`, `managed_view_namespaces_copy`, `managed_view_strings_copy`, `managed_view_overrides_copy` and `authority_configuration_group_copy` (this review's patches/) |
| R4 | The doc: 3.3's rule in the Boundary (:30-33); 3.2's census of fields beside the census of consumers; D3's sentence on the agent role (:45-46); and the consumers' rows :143 and :144 | the docs check; the design re-review counts each struct's fields against the census | none |

The size: nine mutants, every one already written, and each patch applies at this commit. The
change is about a dozen lines of config_dump.cc, six rows' KEYS and two new rows, with the golden re-recorded
under `--record`; no production line changes. The design re-review reads R1-R4 and the census, and
the only new site it can find is a field the census lacks.

Design r5's N2 (no case where get cannot execute the agent) belongs to the record, not to this
class. It is one launch.sh case, and it freezes at the tag like the lines, so it can ride with the
round if the lead takes it.

**Splits**:

1. **operator-input-doors A5** keeps the compile-checked printing, for `configure`'s result and
   every struct of the loaders at once, in one shape. Its criterion says "a structured binding per
   struct, so a field without its dump line fails to compile". A bare binding does not do that: the
   language asks for a name per field, not a use per name (51250c, pending, measures both
   compilers). A5's test should bind and print from one list, with one compile-fail case for a
   field without a key and one for a struct that gains a field.
2. **Design r5's N1** stays the census of consumers' row (run_managed's own loader call), with row
   :143 corrected to say so (R4).
3. **The hunt list** gains nothing: design r5's F2 is in R2, not a hunt row.

**Options the lead or the owner may take instead**:

1. **Design r5's fix alone (R1)**, with F2 and the copies as hunt rows. That is two rows less work.
   The cost: seven fields, each one an input's effect, are never compared with release 1, and the
   next reviewer finds the copies the way this one did, by reading three loaders.
2. **The candidate as stated**, binding the process structs now. It adds no fact at the tag that
   the census lacks, it leaves the loaders' copies open, and it puts two printing shapes in one file
   until A5.

I recommend the round as written.

## 5. Process causes

| Cause | Where | The change that stops it |
|---|---|---|
| A fix row named a line's source, not the mutant that tells two derivations apart | Architecture r2 3.2: ":423-424 ... the function's `ManagedSettings` (R4)", with R4's mutant "dropping the shutdown timeout". The contributor's `managed_settings_drops_timeout` sits in the function that both the dump and `managed_run` call, and detach had no mutant | A fix that ends a second derivation names its mutant at the one line only `main`'s path runs (here main.cc:255), one mutant per field it moves |
| A golden line was kept over the rule | The journal's round-3 ruling: "The agent role prints the shutdown line through `managed_settings`, so none:agent keeps its line" | Before the tag, a golden line that only the dumper's own call produces goes. A ruling that keeps one names the derivation it keeps, and the design review reads that as a finding |
| A census of calls was used for an invariant over fields | Architecture r2 3.2 read the dumper's derivations call by call. Design r5 did the same, and it found F2 by reading `parse`. The copies are no call's argument | A by-value freeze's census runs over the fields of each struct its calls return, taken from the definitions, and the doc keeps it |
| A gap of this class already on main was left as a hunt candidate before the tag | Design r5 F2: "Otherwise a hunt candidate"; `campaign status` asks for a hunt.md row | Before a tag, a freeze quest takes a main row of its own class into the round when the fix is a dump line, because after the tag the line is never compared with the release |
| Rounds stay expensive | `campaign brief` puts the last round (R1-R5 and design r5) at 10.2M weighted tokens | This round is four rows with every mutant already written. Review the table first |

## Notes

- **Probes.** The scripts are in `.scratch/detent/architecture-rc5-r3/` (`.purpose` says what and
  until when). `binding.sh` compiles six cases with Apple clang 17 and g++-16.
  `make_patches.py CHECKOUT COMMIT OUT` writes the six copy mutants, and `mutants.sh` is design
  r5's runner, copied. Rerun each with `campaign job submit --quest rc5-operator-values --level
  light --cpus 4 --minutes 60 -- bash SCRIPT ARGS`.
- **Pending at hand-off, and what each log must show** (`campaign job log ID`). All three were
  queued behind another campaign's strict job, itself behind a light hold that runs until 07:29.
  1. 261222-054405-51250c (binding.sh): the `ok`, `unused_name` and `helper_ok` cases compile, and
     `added_field`, `helper_missing_key` and `helper_added_field` are refused, on both compilers. If
     `unused_name` is refused on one, 3.4's third row is wrong for that compiler.
  2. 261222-054406-5f4f4e: `PROBE authority_configuration_cluster_copy` killed on both tests, by
     `validate_node_options`' refusal (the control for criterion 4); `managed_view_records_copy` and
     `managed_view_strings_copy` survive test_release_config_effective.
  3. 261222-054716-d43cb4: `authority_configuration_group_copy`, `managed_view_namespaces_copy` and
     `managed_view_overrides_copy` survive test_release_config_effective.

  A copy that is killed leaves R3 under criterion 4, and a cluster copy that survives joins it. The
  claims rest on the lines cited until then: configuration.cc:186-189 copies and nothing in the
  loader compares the copies again, and config_dump.cc:387-396 prints the wire limits and the three
  other view fields.
- **Limits.** Everything ran on macOS x86_64 only. Not run: the round's code, and the copies against
  test_release_operator (operator.sh's managed files set no `image_limits`).
- **The get role compiles the agent's flavor of `process::load`** (config_dump.cc:143, :459), while
  detent compiles `DETENT_READER`. Inside the namespace the flavors differ only in the logging member
  and its parse (main.cc:56-58, :126-128). get prints no logging line, and check_get_args refuses
  logging flags before load runs (main.cc:98-116), so no row reaches the difference. A field census
  of get's `Settings` counts the reader's eight fields, not nine.
- I ran as a subagent of the lead, not in a session titled `detent · reviewer rc5-operator-values
  architecture`.
