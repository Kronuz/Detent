# rc5-operator-values review: design

Commit: f487a5e31d18254bd0f0c09b5db39778da13473c
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 3 reviews the converge design, docs/mechanisms/operator-input-freeze.md at f487a5e3, before any
code. The code at f487a5e3 is 3dec6c78's: the round adds only the doc and journal lines. The shape is
right: one registry per program, the dumper calling each program's own loaders, the Host seam, the
launch as a value, and D7's carry. At the sites it names, it ends correctness F1-F7 and design F3
(a)-(e) (status table below). Three gaps block the code round. Each fix is a change to the doc, with
a check that runs before any code:

1. The structural rules, as written, let ten reader shapes outside the registry pass (F1, model job
   261221-191037-3d616c).
2. The census and R8 miss asio's computed-name getenv, which R8's SOURCE_DIR walk cannot reach (F2,
   census job 261221-191035-e99c0b).
3. get's agent launch hands its settings down through the environment, which neither the Boundary
   nor D5's stand-in freezes (F3, probe job 261221-191047-2b3b8c).

F1 and F2 repeat round 2's F3 class (coverage from the parsers' own lists), and F3 repeats round 2's
F2 class, all inside the converge item that is already open. `campaign status` names the step a
repeat takes before the lead's ruling: an architecture review. All three fixes are text:
1. An argument type whose readers take entries.
2. Longer rule lists.
3. R8 walking include directories.
4. The launch's recorded environment.

## The five questions

1. **Is the site table complete?** No. The extended census 261221-191035-e99c0b covers every C/C++
   extension and every dependency, plus host state, non-flag argument reads, absolute paths and file
   reads. It finds two reads the table does not row, and one row whose tests vary none of its modes:
   1. asio/impl/config.ipp:318 (F2).
   2. The knob name, read at agent main.cc:341 (`args[0]` in cmd_get, outside the region). The
      table's row cites :91-109, the check, and D1 has no positional arity (F1 X2).
   3. managed_host.cc:210's row names `system`, but its tests pass no `--system`. agent/--system
      reaches the loader's system default through D3 (N11).

   Everything else it lists is a row, a definition or outside the Boundary:
   1. Host capacity: reactor.h:752-764 (getrlimit, kern.maxfilesperproc), work_pool.hh:266, and the
      CPU features crc32c.hh:195 and sha256_arm.cc:48-51.
   2. Trust checks: the geteuid calls the doc names, plus completion's, task's and faultlab's.
   3. The logger's isatty (logger.cc:357; the dumper forces a terminal) and localtime_r
      (logger_timestamp.cc:86; TZ, rowed).
   4. Name resolution: consensus resolve.h:43 and asio's getaddrinfo (Q1's class).
   5. The cwd for relative generation paths (generation_file_access.hh:103, a value domain).
   6. faultlab's FAULTLAB_MAP and FAULTLAB_SCENARIO (filesystem.h:46, scenario.h:109). These are
      test-only: faultlab is on no shipped translation unit's include path (compile_commands.json).

   Own code has no setlocale, setuid, seteuid or stdin read.
2. **Do R1-R12 refuse every reader outside the registry, each with a mutant?** No (F1, F2). Each
   rule has a mutant, and the model refuses the doc's controls C1-C9 by the rules the table names.
   Ten shapes pass every rule:
   1. A command word compared without an entry.
   2. A second positional.
   3. A count family matched by characters.
   4. A computed flag name.
   5. A configuration file parsed outside R5's names.
   6. A system location outside R10's five prefixes.
   7. A shell launch.
   8. `asio::config_from_env`.
   9. `setlocale`.
   10. A dependency's `environ` scan.

   The table's own `get`/`help` row (main.cc:449-461) cites `main_argv_literal: S R3`, but R3's
   regex matches only dash-shaped literals. Two clauses have no mutant (N9): R2's
   temp_directory_path, and R8's "an entry of that source no call reads".
3. **Byte-identical in production, hermetic in the dump?** In production, yes by construction:
   1. The system paths: with root `/`, `"/" / "etc/detent"` is today's string.
   2. The UID: neither own code nor the dependencies call setuid or seteuid, so one `geteuid()` in
      main() equals today's lazy calls.
   3. The account loop and its message move as is.
   4. The eleven reads: each tests set and nonempty, and the STOP hooks compare with a phase, so
      empty equals unset.

   Two caveats: D5 must keep `absolute()` (N1), and the launch hands down its environment (F3).

   In the dump, accounts, UIDs, system files under R10's prefixes and OpenSSL's configuration become
   hermetic. Today's dumper reads the host's OpenSSL configuration, because SSL contexts are built:
   1. By the relay's and managed loaders at load (relay configuration.cc:125-126 and 229-230,
      delivery configuration.cc:147-148).
   2. By the authority's run() when it serves HTTPS (main.cc:387-388).

   D4's empty OPENSSL_CONF ends that. Three inputs stay host-dependent:
   1. The corpus's `@UID@`, rendered from `id -u` (N3).
   2. `process.system_publisher`, if SYSTEM_PUBLISHER goes with the KEYED masks (N2).
   3. A system location outside R10's prefixes (F1 X6). Only this one escapes CI.
4. **Do the lifecycle and carry hold for release 1's life?** Yes, with D7. Each release's D9 checks
   its predecessor's rows, exclusions, corpus leaves and minimal/ keys, so the chain is transitive
   with no per-release case. Defaults stay visible in the minimal/ and none: dumps. A mode's defaults
   show in that mode's rows; agent/--system reaches the managed loader's (N11). One exception:
   lifecycle row 1 ("R1-R5 refuse the literal or the call") fails for F1's shapes. D7's premise needs
   restating (N4).
5. **Q1 and Q2:** my reading is at the end. The owner rules on Q1.

## Evidence I relied on

- Code identity: `git diff --stat 22fc416d f487a5e3` touches only operator-input-freeze.md and the
  two journal files, and 22fc416d is 3dec6c78 plus a journal commit. So these describe this code:
  1. Suite 261221-172621-9f97d1: 257 of 257 at 22fc416d.
  2. Correctness behavior.sh 261221-175033-6b6ca6: main's logging.cc and config.cc against this
     branch's.
  3. mutants.sh 261221-175037-61398d: round 2's F3 and F4 survivors.
  4. account_probe.sh 261221-175357-0eb665: correctness F1.
  5. carry_default.sh 261221-180823-e7d798: correctness F5.
  6. Design probe.sh 261221-175121-23dbc8: E1 shows libc++ refusing an empty TMPDIR.
- The contributor's census 261221-184606-35e024 (census.py): 177 lines, read whole. I extended it
  rather than trust its scope: it scans six extensions and skips openssl, rapidjson, faultlab and
  googletest by name.
- CI: the Docs run passed at f487a5e3, and the CI and Docs runs passed at 22fc416d, whose code this
  head keeps (`gh run list --branch quest/detent/rc5-operator-values`).

## What I checked myself

- I read the quest file, PLAN D235 and D236, the round's journal diff, the doc whole and both
  round-2 reviews.
- Code I read:
  1. detent_cli: config.cc and logging.cc.
  2. Agent: main.cc, config.cc and managed_host.cc.
  3. Authority and relay: main.cc each, plus the relay's host.hh, host.cc and configuration.cc.
  4. Delivery: configuration.cc.
  5. The dumper: config_dump.cc, .py and .sh, inputs.txt and the corpus's minimal/ files.
  6. Dependencies: reactor_tls.h, reactor's and http_lib's CMakeLists, and asio's config.ipp and
     ssl/impl/context.ipp.
- Packaging and build: packaging/rpm/build.sh, the four binaries' link lines in build.ninja and
  their include paths in compile_commands.json.
- Probes, with scripts in `.scratch/detent/review-rc5-operator-values-design-r3/` of the home
  checkout:
  - census_ext.py, 261221-191035-e99c0b (done, exit 0). It runs at f487a5e3 over src/, include/
    and every `_deps/*-src` of a build of the same pins, with every extension and no name skipped.
    Pins: each fetched dependency is at its pinned revision. lz4 and zstd come from the system
    here, and repr, split and strings are not fetched.
    - Own code: 11 environment reads (census.py's) and 14 host-state lines.
    - 13 argument reads that are not dash-shaped literals:
      1. The words `get`, `help` and `prepared`.
      2. Positionals at main.cc:92, :341, :446 and :449.
      3. Character matchers at logging.cc:20 and :39 and main.cc:83 and :92.
      4. Names computed at reader_capacity.cc:28 and agent config.cc:65.
    - 40 file reads in 22 files, and 10 JSON parses in 10 files (29 files in all).
    - The only absolute literals outside R10's prefixes are `"/"`, round 1's `"/tmp"`
      (config.cc:34, gone with D6) and HTTP routes.
    - Dependencies: 10 environment reads in library code: three in the logger, four in term_color,
      two in faultlab (test-only), and asio/impl/config.ipp:318, which census.py's extension list
      hides.
  - rules_model.py, 261221-191037-3d616c (done, exit 0, "19 of 19 as expected"). The structural test
    is not written yet. The model applies each rule's pattern as the doc states it (R3's regex
    verbatim) to the lines a mutant adds outside every table span. R1 runs on own code, and R8 on
    dependency sources.
    1. C1-C9 are the doc's own S mutants, each refused by its named rule.
    2. X1-X10 are readers that no rule refuses (F1).
  - launch_env.sh, 261221-191047-2b3b8c (done, exit 0, "all as expected"). It builds `detent` in
    slot detent-review-opv at f487a5e3 and starts it against a stand-in detent-agent that records
    `$0`, its arguments and the variables it inherits.
    1. L1: configured by DETENT_MANAGED_CONFIG and DETENT_GENERATION_DIR only, the agent gets
       `args: --daemonize --quiet`, and both variables are in its environment.
    2. L2, the control: configured by flags, it forwards them as arguments.
    3. L3: configured by a file found through XDG_CONFIG_HOME, the agent gets
       `args: --daemonize --quiet`, and `XDG_CONFIG_HOME` is in its environment.
    4. L4: `./detent` starts `@R@/sib/./detent-agent`.
  - To rerun each at a fixed commit, use `campaign job submit --quest rc5-operator-values --level
    light -- ...` with:
    1. census_ext.py as `bash -c 'set -o pipefail; python3 -I DIR/census_ext.py "$JOB_SRC" DEPS'`.
    2. rules_model.py with its RULES updated to the revised doc. X1-X10 must then be refused.
    3. launch_env.sh with `--slot detent-review-opv`. It records today's launch, which the `exec:`
       rows must reproduce.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | The structural rules do not refuse every reader outside the registry, so lifecycle row 1 fails for ten shapes. Four are argument reads, since R3 matches only dash-shaped literals and R4 only `argv`. X1: a command word compared without an entry. D1 has a `command` arity, but the table's `get`/`help` row cites R3, which cannot match a word. X2: a second positional. D1 has no positional arity, so the knob name read at agent main.cc:341 has no entry. X3: a count family matched by characters, as logging.cc:19-21 matches `-v` today. X4: a flag name built from pieces, as reader_capacity.cc:28 and agent config.cc:65 build `--reader-*` today. Six are other readers. X5: a configuration file parsed outside R5's named functions. X6: a system location under a prefix R10 omits. X7: a launch through `system` or `popen`, which R2's exec list omits. X8 and X9: own code calling a library that reads the environment for it, `asio::config_from_env` and `setlocale(LC_ALL, "")`. X10: a dependency's `environ` scan, which R8 passes because it checks getenv and secure_getenv calls only. | 261221-191037-3d616c: C1-C9 refused by the rule the doc names, X1-X10 by none. Census 261221-191035-e99c0b for the shapes present today (own-arg-positional, own-arg-charwise, own-arg-computed, own-file-read, own-json-parse) | Write X1-X10 as S mutants that fail inputs_structure.py with their rules' lines, and rerun rules_model.py on the revised rules. One way: (1) An opaque `detent_cli::Args`, built only in main(), whose readers take entries (`flag_value`, `has`, `count`, `command`, and a `positional` arity for the knob name). R4 refuses element access on Args outside detent_cli's matcher, which closes X1-X4 by type rather than by pattern. (2) R2 adds `system`, `popen`, `wordexp`, `setlocale`, `std::locale("")` and `config_from_env`. (3) R5 refuses a file read or JSON parse outside the 29 files the census lists today, so a new configuration file needs that list edited beside its loader entry. (4) R10 refuses literals under every other top-level directory too (opt, private, srv, home, tmp, nix, snap, System, Users, Applications, Volumes, mnt, media, bin, sbin, lib, dev, proc, sys). (5) R8 refuses `environ` and `_NSGetEnviron` in dependency sources. | coverage from the parsers' own lists (D-F3's: a repeat) | |
| F2 | yes | gap | this branch | The census and R8 miss a dependency reader. asio/impl/config.ipp:318 calls `std::getenv` with a name it builds as PREFIX_SECTION_KEY in upper case (`config_from_env`'s service, :303-318). census.py scans six extensions and skips `.ipp`, and the doc counts seven dependency getenv calls. R8 walks the targets' SOURCE_DIRs, and asio has no CMake target. It reaches every TLS daemon through reactor's and http_lib's INTERFACE include directory and is on 28 of 140 own translation units' include paths, so the walk never scans it. If the walk did scan it, R8 would refuse the line. Nothing names `config_from_env` today. The first Detent source or pinned library that does gives the daemons new variables, and no test fails. | 261221-191035-e99c0b (`dep-env-lib asio-src/asio/include/asio/impl/config.ipp:318`); reactor-src/CMakeLists.txt:26-30, 41; http_lib-src/CMakeLists.txt:59-63; compile_commands.json | The census and R8 scan every C/C++ extension under the include directories of the four targets' closure (INTERFACE_INCLUDE_DIRECTORIES as well as SOURCE_DIR). R8 lists asio's read as a dormant reader and refuses the name `config_from_env` in every other scanned source, own or dependency. Tests: S mutants naming `asio::config_from_env{"detent"}` in a daemon's source and in a pinned library's, plus the census rerun with asio's line listed. | coverage from the parsers' own lists (D-F3's: a repeat) | |
| F3 | yes | gap | this branch | get's agent launch hands its settings down through the environment, and nothing holds that. Configured by DETENT_MANAGED_CONFIG and DETENT_GENERATION_DIR alone, or by a file found through XDG_CONFIG_HOME, get starts the agent with `--daemonize --quiet` and nothing else (agent main.cc:304-311, 320). The agent finds its source only in the environment it inherits. The Boundary freezes "the launch's program and arguments", and D5's stand-in records only `$0` and the arguments. A release whose start() drops or rewrites the environment would pass every row. The agent it starts would have no source (main.cc:245-246), so get would stop honoring those inputs. | 261221-191047-2b3b8c: L1 shows `args: --daemonize --quiet` with `env: DETENT_MANAGED_CONFIG=@R@/managed.json` and `env: DETENT_GENERATION_DIR=@R@/gen`. L2, by flags, forwards them as arguments. L3 shows `args: --daemonize --quiet` with `env: XDG_CONFIG_HOME=@R@/xdg` | The Boundary freezes the launch's environment as well. The stand-in also records the registry variables it inherits (`process.launch.env.NAME` lines). Add rows `get/launch-env` (the two variables only) and `get/launch-config-home` (XDG_CONFIG_HOME only), and mutant start_scrubs_environment (unsetenv of the DETENT_* variables before execvp), killed by E. | every accepted input has a check that holds it (D-F2's; C-F4's mechanism) | |
| N1 | no | nit | this branch | D5's "dirname(executable)" does not match today's program string, `absolute(executable).parent_path() / "detent-agent"` (agent main.cc:301-302). With dirname, `./detent` would start `./detent-agent` instead of `<cwd>/./detent-agent`, changing the child's argv[0] and the error text. absolute() reads the cwd, a host input outside Host. | 261221-191047-2b3b8c L4 | Keep absolute() in launch_plan, add a relative argv[0] to step 6's differential, and keep rows bare or absolute | | |
| N2 | no | nit | this branch | D4 drops the KEYED masks but does not say SYSTEM_PUBLISHER stays a value placeholder. config_dump.py:133 keeps it out of the value placeholders only because KEYED names it. With KEYED gone, it becomes a whole-value placeholder (:134) and `process.system_publisher` stays `@SYSTEM_PUBLISHER@`. If it is dropped with the UID placeholder, the golden holds `_detent` on macOS and `detent` on Linux and FreeBSD (agent config.cc:17-21), and the first two-platform CI run fails. | config_dump.py:67, 133-136; config_dump.sh:42-48, 59 | Say that SYSTEM_PUBLISHER stays, one whole value per platform | placeholders are deterministic on every host | |
| N3 | no | defect | this branch | The corpus renders `@UID@` from `id -u` (config_dump.sh:57) into `publisher_user` in detent-agent.json:7 and minimal/detent-agent.json:1. D4 injects UID 60123 and drops the UID placeholder, so `process.publisher_uid` prints the host's UID as "the numeric value given", and the first CI run under another UID fails. | file:line; doc :235-236 | Write 60123, or `detent-row-user`, in those two files, and drop UID from config_dump.sh's values | placeholders are deterministic on every host | |
| N4 | no | nit | this branch | D7's premise ("minimal/ holds required keys only") is inexact. minimal/detent-agent.json holds two optional keys, managed_path and publisher_user, since the agent loads with no file at all. Equality still costs nothing, and those defaults show in none:agent and none:get. | minimal/detent-agent.json:1 | Restate the premise | | |
| N5 | no | nit | this branch | The dumper's Host constants (root `$ROOT/system`, UIDs 60123-60125, the account names) join the surface D9 freezes. PREV's goldens hold them, so a later dumper that changes them fails D9, which is fail-closed. | D4; config_dump.cc:8-10 | Name them in config_dump.cc's frozen-surface sentence | | |
| N6 | no | nit | this branch | The `exec:` stand-in must start with `#!/bin/sh`: the dumper's PATH is `@ROOT@/no-bin`, so `#!/usr/bin/env bash` cannot run. | D4, D5 | Say so in D5 | | |
| N7 | no | gap | this branch | R9's secure_getenv clause conflicts with static platform libraries. The RPM links OpenSSL statically (packaging/rpm/build.sh:72, 93), and OpenSSL 3's ossl_safe_getenv calls secure_getenv on glibc. The suite does not run on that build (build.sh:98), so nothing fails today. | file:line; OpenSSL's crypto/getenv.c, read, not probed | Run R9 on Detent's own archives and objects, or drop the clause with Q1 | | |
| N8 | no | nit | this branch | R7 reaches registry accessors only. The Boundary puts neither in Frozen nor in Outside the values a mode derives at run time outside the loaders. Examples: the authority's stop grace `min(kShutdownGrace, shutdown_timeout)` (main.cc:399, 418), and the generation directory's mode, 0755 under `--system` and 0700 otherwise (managed_host.cc:237). | file:line; doc :10-20 | Name them in the Boundary, frozen or outside, or row them | | |
| N9 | no | gap | this branch | Two rule clauses have no mutant: R2's `temp_directory_path` outside the runtime location, and R8's "an entry of that source no call reads". | doc :212, :218 | One S mutant each | | |
| N10 | no | nit | this branch | Round 2's N5 (config_dump.sh passes CONFIG twice) is not in the doc's finding map. | config_dump.sh:69-70; doc :259-277 | Fold it or rule on it | | |
| N11 | no | gap | this branch | managed_host.cc:210's row names `system` among its inputs, but its tests (managed sets, agent/--initialize-managed) pass no `--system`, and the dumper's managed role passes `false` (config_dump.cc:338-339). The loader's only `system` use is artifact_mode's default, 0644 under `--system` (delivery configuration.cc:196), and today's golden holds only 384 and 416. "Derived values the dump adds" prints each program's role options through its loader. So agent/--system, through minimal/detent-agent.json's managed_path, reaches it with system=true. | config-effective.txt:260, 294, 528, 878; inputs.txt:255; doc :176, :230-232 | Name agent/--system (`artifact_mode=420`) in the row's test cell, and add mutant managed_system_ignored if A8 wants one | every derived value is dumped | |

Status of the earlier findings (correctness r2 and design r2, at 3dec6c78):

| Finding | Status | Evidence |
|---|---|---|
| correctness F1, system account | Ends by D4: the dumper's account table gives the system publisher 60124 on every host, and host_account holds it. N3 remains. | D4; the failure it ends: 261221-175357-0eb665 |
| correctness F2, host system file | Ends by D4's root for every location under R10's prefixes. A location outside them escapes (F1 X6). | 261221-191037-3d616c X6 |
| correctness F3, authority and relay `--system` location | Ends by the */--system-location rows and the mutants authority_system_location and relay_system_location (E). | the survivors they kill: 261221-175037-61398d |
| correctness F4, get's launch | The program, PATH, sibling and forwarded flags end by D5. The inherited environment does not (F3). | 261221-191047-2b3b8c |
| correctness F5, minimal/ keys | Ends by D7 (N4). | the failure it ends: 261221-180823-e7d798 |
| correctness F6, design N7, empty TMP value | Ends by D6: main's library behavior returns (Q2). | E1 in 261221-175121-23dbc8 |
| correctness F7, UID collisions | Ends by the injected UID, given N3. | D4 |
| design F1 carry, F2 accepted inputs | Closed in round 2. D7 extends the carry to minimal/ keys. | |
| design F3 (a), XDG and HOME reads | Ends by R1. | C1 |
| design F3 (b), logging switches and `-v` | Dash-shaped switches end by R3 (C2). A family matched by characters does not (F1 X3). | X3 |
| design F3 (c), setting() names | Ends by typed entries and R3. | C8 |
| design F3 (d), get's mode flag and reader names | Dash-shaped names end by R3. get's command words and positional do not (F1 X1, X2). | X1, X2 |
| design F3 (e), loader calls | Named loaders end by D3 and R5 (C6). A parse outside them does not (F1 X5). | C6, X5 |
| design N1, value domains | Open, the owner's call. | |
| design N2, where effective stops | Ends by the Boundary section, except the run-time values in this round's N8. | |
| design N3, the frozen surface | Closed in round 2. This round's N5 adds the Host constants. | |
| design N4, get compiles the agent's flavor | Ends by `load(args, host, program)`. | |
| design N5, CONFIG passed twice | Not in the map (N10). | |
| design N6, the table grammar | Ends by the grammar sentence and config_dump.py's docstring. | |
| design N8, SITE lines | Ends by D8. | |
| design N9, the logger rule's reach | secure_getenv, computed names and subdirectories end by R8. environ scans and include-directory dependencies do not (F1 X10, F2). | |
| correctness note, `exclude get key` | Ends: get's key exclusions go. | |

## Q1 and Q2: my reading

- **Q1, the platform libraries' own variables.** Rule them outside D236 in one PLAN line that names
  the class: the C and C++ runtime, the dynamic loader, the resolver and OpenSSL, whether linked
  statically or dynamically. The consequences:
  1. Nothing in release 1 reads SSL_CERT_FILE or SSL_CERT_DIR. OpenSSL reads them for its default
     verify paths. Detent reaches those only through asio's set_default_verify_paths
     (ssl/impl/context.ipp:613). Reactor calls that only for `system_roots` (reactor_tls.h:328),
     which defaults to false (:59) and which no Detent source sets. A later release that trusts
     system roots adds inputs, and the registry then takes them as entries.
  2. Nothing reads LANG or LC_*, because nothing calls setlocale or std::locale(""). TZ is rowed.
  3. OPENSSL_CONF is read when OpenSSL loads its configuration, which every TLS daemon reaches (Q3
     lists where). Homebrew's binaries read it through the host's libssl. The RPM's static OpenSSL is
     configured with `--openssldir=/etc/pki/tls` so that EL's configuration and crypto policy apply
     (packaging/rpm/build.sh:70-73). That is Detent's packaging choice, not the host's. If OpenSSL is
     ruled outside D236, no test notices a later RPM that changes that directory or stops loading
     the configuration. If the owner wants that held, it belongs in the RPM smoke test (rpm.yml),
     not in a row.

  D4's empty OPENSSL_CONF is needed either way, and N7 follows from the ruling.
- **Q2, the empty TMP-family value.** No row, as the doc recommends. The refusal comes from the
  library: libc++ says `path "" is not a directory` (round 2's E1), and libstdc++'s status("") fails.
  The message differs by platform, so a row would need a golden per library. Under D236, refusing is
  not honoring. A release that later accepts the value honors more, which D210 allows. The non-empty
  rows and the precedence row freeze what is honored. One consequence: a toolchain upgrade can
  change the empty-value behavior with no Detent change and no failing test.

## Not run

- Linux and FreeBSD: every probe ran on macOS. libstdc++'s empty-TMPDIR path and OpenSSL's
  secure_getenv on glibc come from reading those libraries' sources.
- OpenSSL reading OPENSSL_CONF at initialization in the dumper. That comes from OpenSSL's documented
  automatic configuration loading, which the doc's D4 also assumes; neither of us disputes it.
- The structural test, which is not written yet. rules_model.py applies the rules' patterns as the
  doc states them. R6, R7 and R11 check registry code that does not exist, so they are not modeled.
- The real detent-agent started without its inherited environment. Only the stand-in's record was
  taken, and the "no source" consequence comes from reading agent main.cc:245-246.
- A CMake walk of the four targets' link closure. I compared compile_commands.json's include paths
  with build.ninja's link lines instead.
- Step 6's differential, since no code exists yet.
- Which CI runners run D9's cross_version.sh on each platform.
- My session: I ran as a subagent of the lead, not in a session titled `detent · reviewer
  rc5-operator-values design`.
