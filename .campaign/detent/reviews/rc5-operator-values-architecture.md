# rc5-operator-values review: architecture

Commit: Detent:f487a5e3 (the code is Detent:3dec6c78's; Detent:f487a5e3 adds the converge design, `docs/mechanisms/operator-input-freeze.md`)
Verdict: Delete the structural lint (R1-R12) before it is written and take the registry out of this quest. rc5-operator-values lands release 1's freeze after one bounded round on today's gaps, its table proved complete by a door census at the landing head. Closure against later readers splits into a new quest, operator-input-doors, where the compiler (an opaque `Args`) and the linker (an import list per image) hold it. Q1: outside.
Date: 2026-12-21

The lead's question, answered:

1. **The invariant** is closure: no shipped program reads operator input except through an entry
   of the table. A rule over source text lists spellings of a reader, and C++ has no finite list of
   them, so each probe finds the next spelling and each fix lengthens the list.
2. **The design** gives each channel the holder that sees every read whatever its spelling: the
   strict loader for keys (it exists), the type system for argv, the linker for the environment and
   the platform's other doors.
3. **The split**: the freeze needs release 1's table complete at the tag, which a census proves.
   Closure is each tree's check on itself, which D9 never carries, so it splits from the freeze.

Read: the quest file and its converge ruling, PLAN D43, D152, D193, D210 and D230-D241, the journal
at Detent:f487a5e3, every round of both reviews (correctness Detent:fe63148d and r2; design
Detent:de913043, Detent:3c46eabc, Detent:ae05750c), the converge design, the branch's parsers and
tests/release/compat, and design r3's probes (261221-191037-3d616c, 261221-191035-e99c0b,
261221-191047-2b3b8c). My probes, both green at Detent:f487a5e3: 261221-201455-744e23 (the linker's
census) and 261221-201036-f074ec (the door probes).

## 1. The blocking rows

| Round (head) | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| 1 (Detent:b45ee559): correctness F1-F2, design F1-F3 | 0 | 0 | 3: C-F1 (TMP, TEMP, TEMPDIR, `-vvv` and NO_COLOR honored with no row); C-F2 (system mode frozen for two directories only); D-F2 (four accepted inputs excluded and held by nothing) | 2: D-F1 (D9 does not carry the table from release to release); D-F3 (coverage by regex over hand-kept file lists) | 0 (the corpus half of D-F1 predates the branch) |
| 2 (Detent:3dec6c78): correctness F1-F5, design F3 | 2: C-F1 (the golden depends on the host's publisher account); C-F5 (carry lets minimal/ gain keys) | 4: C-F2 (the host's system file is read); C-F3 (authority and relay `--system` location); C-F4 (get's launch: PATH, the sibling, forwarded flags); D-F3 (five sites with a reader beside its list) | 0 | 0 | 0 |
| 3 (Detent:f487a5e3, the converge design): design F1-F3 | 0 | 3: F1 (ten reader shapes pass R1-R12); F2 (asio's computed `getenv` is outside the census and R8); F3 (the launch's inherited environment) | 0 | 0 | 0 |

Fourteen rows: 2 introduced, 7 the same class at a new site, 3 new, 2 proof gaps, none on main. Two
kinds of row ran under the class names:

- **Today: 10 rows.** An input honored today with no row, or a golden that differs by host. The
  set is finite. It gave one new site per round (the TMP family, then PATH and the launch, then the
  launch's environment) because the table was built from what the parsers list, and these inputs
  arrive through library calls no parser lists: `temp_directory_path`, `execvp`, `getpwnam_r`.
- **A later edit: 4 rows** (design F3 in rounds 1 and 2, F1 and F2 in round 3). None names an input
  missed today. Each says a reader could be added without a row. This is the loop: one row per
  design round, each against the mechanism the round before built.

## 2. The invariant the current shape cannot hold

**Closure: no shipped program reads operator input (a word of argv, an environment variable, a
configuration key, a location) except through an entry of the table.**

Three mechanisms tried to hold it. Each is a list of spellings:

1. **Detent:b45ee559.** Coverage read source text by regex over hand-kept file lists (design r1 F3).
2. **Detent:3dec6c78.** The parsers report their lists (`input_observer`,
   json_fields_internal.hh:26-31) and coverage compares the table with the reports
   (config_dump.py:312-355). A report is a list beside its reader: config.cc:21-24 beside the
   literals at :40, :43, :62, :79 and :82, and logging.cc:13 beside `verbose_flag` (:19-21).
   Dependencies stayed a regex, `getenv\("(\w+)"\)` (config_dump.py:367).
3. **Detent:f487a5e3.** Twelve rules refuse a reader outside the registry
   (operator-input-freeze.md:211-222). R1 names four identifiers, R2 six names, R3 one literal
   shape, R4 the word `argv`, R10 five path prefixes. X1-X10 are ten readers no rule matches
   (3d616c). Round 3's fix is the next list: six more names for R2, nineteen more prefixes for R10
   and a list of 29 files for R5.

Each proves "no reader spelled like these", and the invariant says "no reader". The compiler fails
the same way when it is used to match names: a deprecation mark on `getenv`, placed after
`<cstdlib>`, reported 6 of 10 spellings and none of the own reads, all written `std::getenv`
(261221-195904-60c99c: libc++'s using-declaration keeps the declaration it saw; marked before the
include, f074ec reports 10 of 10).

What is finite is the set of doors, and two tools see every use of one whatever its spelling:

- **argv** reaches code only through `main`'s parameter. When one function receives it and hands on
  a type with no word, index or iterator, a reader outside the table does not compile.
- **The environment** is read only through a symbol the reading object leaves undefined, whoever
  wrote the read. X8, `asio::config_from_env` named in own code, is `_getenv` in the object and
  nothing in its control (f074ec).

The freeze does not carry closure. D9 runs PREV's scripts (cross_version.sh:15) with `--later`
(:219-221), and that mode skips coverage (config_dump.py:514): HEAD's inputs that PREV's table does
not name are new, not gaps. So a later-edit row protects the table of the tree the edit lands in,
never an earlier release's. Release 1 needs its table complete at the tag, once.

## 3. The design that ends it

### Deletion first

1. **The structural test, before it is written**: R1-R12, `inputs_structure.py`, its S mutants and
   the lifecycle's first row as a text rule (operator-input-freeze.md:200-226, :246). Nothing is
   built yet, so this costs nothing.
2. **The registry, out of this quest**: D1, D2 and D8. They refactor four parsers to serve the
   lint. The doors quest does that refactor once, for the compiler.
3. **Fix round 1's `temp_directory()`** (config.cc:26-36), back to
   `std::filesystem::temp_directory_path` as on main (C-F6, D-N7, the ruling's last clause).
4. **In the doors quest, the reporting seam**: `input_observer`'s flag and environment reports, the
   hand lists (`kModeFlags`, `kValueFlags`, `kVariables`, `kSpellings`, config.cc:21-24) and
   `Dumper.inputs` go. The table the matcher runs on is the list.

### One holder per channel

| Channel | Holder | Refuses | Stated misses |
|---|---|---|---|
| Configuration keys | The strict loader, as today: `fields()` refuses a key outside the list it reports (json_fields_internal.hh:74-104), and config_strict.sh proves it for every object of every corpus file | a key read with no row | a file parsed outside `fields()` (X5) |
| argv | The compiler. detent_cli owns the only `main`; it builds `Args` from the program's table and passes that. `Args` matches every word against the table or refuses it, and its readers take an entry of the program's enum | X1-X4: a compared word, an index, a character matcher, a name built from pieces | argv's back doors (`_NSGetArgv`, `/proc/self/cmdline`): the import list |
| Environment, launch, user database, locale, time zone, resolver | The linker. An import list per image: every symbol the linked image leaves undefined is classified, an unclassified one fails, and only a door's one owner object may reference it. `getenv` belongs to detent_cli's environment object, whose one function takes an entry. Dependencies' objects are listed at their pin | X7-X10: `system`, a library that reads the environment for the caller, `setlocale`, an `environ` scan | a second use inside an owner object; a door linked and dormant going live; reads inside shared libraries (Q1) |
| Locations and files | Values. Each location is a dump line under the injected root (D4), and a mutant moves it | a location that changes | a new file at a literal or joined path (X5, X6): a hunt row |

The import list must be the complement of a door list. My census names 14 door families and its
first form missed one: `std::filesystem::absolute`, the cwd read of config.cc:213 and :218 and of
the launch (agent main.cc:302). A list of doors fails as a list of spellings does, only slower.
The four shipped images leave 177, 459, 497 and 483 symbols undefined (744e23), 542 distinct (317
C, 225 C++), so classifying every one is a file of that size, most of it by library: OpenSSL, the
compressors, the C++ runtime.

### What the linker sees at Detent:f487a5e3

Job 744e23, macOS x86_64: the four shipped images (39, 88, 43 and 61 objects) and the dumper (36).

| Door | Own objects | Pinned dependencies' objects | What it means |
|---|---|---|---|
| `getenv` (no image imports `environ`, `setenv`, `putenv` or `unsetenv`) | 3, by source file: agent main.cc, authority main.cc, detent_cli's config.cc | 2: the logger's logger.cc.o and logger_timestamp.cc.o | Nine shipped reads in three files; two more sit behind `DETENT_AUTHORITY_STOP_HOOK` (authority main.cc:198). The compiler's census finds the same eleven sites as r3's text census (f074ec, e99c0b). asio's reader (config.ipp:318) is in no image: none holds a `config_from_env` symbol |
| `execvp` | 1: agent main.cc.o (:320) | 0 | PATH, the sibling and the inherited environment: C-F4, D-F3 r3 |
| `getpwnam_r` | 1: agent config.cc.o (:39), also compiled into the dumper | 0 | the publisher account: C-F1 r2 |
| `geteuid` | 14, from seven sites (f074ec) | 0 | the runtime directory's name, the publisher default, ownership checks: C-F7 |
| `setlocale`, a named `std::locale` | 0 | 0 | LANG and LC_* are not read today |
| `localtime_r` | 0 | 1: logger_timestamp.cc.o | TZ, which has rows |
| `SSL_CTX_set_default_verify_paths` | 5, compiled from reactor_tls.h:328 behind `system_roots` (false by default, :59), which no Detent source names | | SSL_CERT_FILE and SSL_CERT_DIR are dormant |
| `getaddrinfo` | 1: service_options.cc.o, compiled from a pinned header; the loader resolves no name (service_options.cc:14) | | the platform's resolver, at run time only |

Every operator door open today is one the reviews already name. The rest are the host's
(`sysconf`, `getrlimit`, `isatty`, the cwd) or the platform's (Q1). I read all 317 C imports of
the four images and their C++ library families (`union-imports.txt` in the scratch directory):
they hold no other door to the environment, argv, a launch, the user database or the locale. The
census lists them in one 24-second job, where three review rounds found them one at a time.

### The candidates, judged

| Shape | Cost | Misses | Proof | Verdict |
|---|---|---|---|---|
| An opaque argument type only a loader reads | The four parse loops and logging's become one matcher over each program's table; one `main` in detent_cli | argv's back doors | X1-X4 and an entry made beside the table do not compile on clang 17 and g++ 16; the control parses its table and refuses an unknown word (f074ec) | Take |
| One captured environment object | Nine reads in three objects move behind `environment(Entry)` | Alone it is a convention, R1 again; platform libraries read the live environment whatever it captured | With the import list: one own object imports `getenv` | Take, with the import list |
| `getenv` poisoned | None to write | It refuses a unit that includes asio and reads nothing, by `-I` and by `-isystem` alike: config.ipp:318 names the identifier, and 18 of 140 own units compile that line | f074ec | No |
| `getenv` marked deprecated, `-Werror` | Dependencies become system includes: authority main.cc has 31 dependency directories by `-I` and 2 by `-isystem` (compile_commands.json) | By `-I` it refuses the same unit that reads nothing. By `-isystem` it is silent on X8. Marked after `<cstdlib>` it misses every `std::` spelling | f074ec, 60c99c | A census tool, not a gate |
| Link wrapping (`--wrap`) | A wrapper in every shipped image, so a production link change; GNU ld and lld only, ld64 has none: two shapes | It sees what `nm -u` sees | | No: the import list sees the same and ships nothing |
| Dependencies by a measured census | The import list at each pin; a pin bump is already a reviewed change | Names computed at run time | X8's read is `_getenv` in the object that instantiates it; no image holds it today | Take |
| A pinned, scrubbed environment at exec | In tests it exists: each dump runs with five variables (config_dump.py:160-167), and D4 pins PATH and OPENSSL_CONF too. In production it changes behavior, cannot reach what the loader and the allocator read before `main` without a re-exec, and freezes that a variable arrives, not what it does | | | Tests only, unless Q1 is "inside" |

### Q1: platform libraries' variables

**Outside, as the lead recommends, by a criterion and not a list.** A variable is Detent's when
Detent's own code reads it or Detent's documentation gives it a meaning: DETENT_*, HOME and XDG_*,
the TMP family, PATH for the launch, TZ and the logger's color variables. It is the platform's when
a platform library defines its meaning and Detent neither reads nor documents it: libc, the loader,
the resolver, OpenSSL.

The criterion is whose contract the variable is, not how its reader is linked, because the reason
on record does not hold for one package. The design says Detent does not pin the host's OpenSSL
(operator-input-freeze.md:290-292). The RPM links OpenSSL 3.5.10 statically from Detent's own pin
(packaging/rpm/pins.json:12-17, build.sh:69-74 and :93), configured to read the host's
/etc/pki/tls. There Detent releases the reader of OPENSSL_CONF, so a pin bump is a Detent change.

Today (744e23, a Homebrew OpenSSL): no image imports a locale door; SSL_CERT_FILE and
SSL_CERT_DIR are dormant; OPENSSL_CONF is live in the three TLS images by OpenSSL's own default,
since no Detent or pinned source calls `OPENSSL_init_*` or turns configuration loading off (by
grep, not by a run).

- **Outside** changes nothing in the design. One PLAN row holds the criterion, and with it the
  RPM's line: its OpenSSL pin stays on the 3.x series for release 1's life, since pins.json is
  already a reviewed file. The import list names the platform doors (`setlocale`,
  `SSL_CTX_set_default_verify_paths`, `getaddrinfo`, `dlopen`, `localtime_r`), so calling a new
  one is a reviewed edit, and it classifies a static OpenSSL's own imports by library (r3 N7).
  The one promise Detent can keep is tested: no shipped image imports `setenv`, `putenv` or
  `unsetenv` (true today), and the launch passes its environment on (mutant
  start_scrubs_environment).
- **Inside** needs, for each such variable, a row whose effect shows in the dump. The effect is the
  host library's, so the golden depends on the host's OpenSSL and its openssl.cnf: correctness F1's
  class, by construction. Only pass-through can be frozen, and holding it by construction is the
  production pin of the table above. It would have to land before the tag, because afterwards
  dropping a variable the platform honors today is itself "stops honoring". So the doors quest
  moves before the tag with a pass-through arity, and the release waits for it.

### The tests that prove it (the doors quest)

1. X1-X4 as compile-fail cases with a control, on every CI compiler.
2. The import list's selftest: X7-X10 as mutants, each failing on its symbol, and an unclassified
   symbol failing.
3. No behavior change: release 1's goldens (config-effective.txt, cli/, operator/) pass unchanged.
   The freeze is the refactor's regression test, which is why the refactor follows it.

## 4. What lands now and what splits

**Lands in rc5-operator-values: Detent:3dec6c78's code plus one round, table first.** The round
is the converge design without D1, D2, D8 and "The structural test". Design r3 raised nothing
blocking against D4, D6 or D7, and its F3 extends D5. D3 rides only where `load(args, host)` needs
it. r3's notes N1-N6, N8, N10 and N11 ride with their decisions; N7 and N9 fall with the rules.

| Fix | Ends | Proof, with no rule over text |
|---|---|---|
| D4, the host seam (root, UID, account), with `Host::live` in a unit the dumper does not link | C-F1, C-F2, C-F7; r3 N2 | The golden passes with and without the publisher account (r2's 261221-175357-0eb665 rerun); the injected UID equals no row's value; `nm -u release_config_dump` lists no `getpw*` (today it lists `getpwnam_r`, 744e23) |
| Rows `*/--system-location`, a user and a system file under the root | C-F3 | authority_system_location and relay_system_location killed |
| D5, the launch as a value, with r3 F3's environment lines and N1's `absolute()` | C-F4, D-F3 r3 | get_launch_no_path, launch_drops_generation_dir, launch_sibling_ignored and start_scrubs_environment killed |
| D7, carry requires equal leaf paths in minimal/ | C-F5 | selftest case minimal_key_added; r2's carry_default.sh |
| D6, `temp_directory()` reverted | C-F6, D-N7 | r2's behavior differential against main |
| The door census at the landing head | The table names every door open today | imports.sh and doors.sh rerun; each own read has a row |

Rules for the round:

1. A later-edit row is the doors quest's and does not block here. Design r2 F3's five sites stay as
   they are: their lists agree with their readers today (the census, and config.cc:21-24 read
   against :28-82).
2. Design r3 F1 and F2 are superseded by this review, and F3 is in the table above. The design
   re-review reads the revised document: D3-D7 and the launch's environment.
3. A8 has no cited job (`campaign status`): the round submits its family mutants `--for A8`.
4. rc5-release-candidate reruns the door census at the tag commit.

**Splits:**

1. **operator-input-doors** (new). Outcome: a reader outside the table does not compile or does not
   link. It holds the opaque `Args` and the shared `main`, the one environment door, the import
   list, D1, D2 and D8 without R1-R12, and section 3's deletions, with section 3's tests as its
   criteria. It starts when rc5-operator-values lands (the file sets overlap).
   - D9 does not need it for the tag, but the first later edit is already planned: D239-D241 add
     operator inputs before v1.0.0 (`detent set`, founding under `--system`). Recommended: it
     lands before quickstart-zero-config's implementation quests start, so their parsers are born
     on the table. That design is still in review, so nothing waits on it today.
   - If the lead does not hold them for it, each of those landings reruns the door census and
     diffs it against the last, and the doors land before any release after v1.0.0.
   - If Q1 is "inside", it is a before-tag item with no fallback.
2. **Q1**, to the owner as a PLAN decision, with "outside" recommended.
3. **Value domains** (correctness r1 F5, design N1, the design's Q2) stay the owner's open call.
   They are not this loop.
4. **A hunt row**: a census of the files each program opens under the injected root (X5, X6).

## 5. Process causes

| What let the loop run | The change that stops it |
|---|---|
| Two rulings named a mechanism without naming who can see every reader: the first architecture review's "coverage comes from the parsers' own accepted lists" (Detent:41e0a20c), then the converge ruling's "a structural test refuses any getenv, argv parse or loader call outside the registry files". Each design round then reviewed lists. | A converge ruling names the invariant and its holder: a type, the linker, or a value in a golden. A ruling that adds a rule over text says which closed set the rule ranges over. |
| One class name covered two kinds of row: an input missed today, and a reader a later edit could add. No row closes the second, so it reopened the item in every design round. | A coverage row says "today" and names the input, or "later edit" and names the edit. A later-edit row blocks only where the criteria promise closure. |
| The table came from what the parsers list. Inputs that arrive through a library call surfaced one per round, and each reviewer's census was wider than the last (census.py read six extensions and skipped four dependencies by name, r3 F2). | Table first means census first: a quest that freezes inputs opens with a door census by a closed method (the images' imports), and its table is checked against it. |
| Fix round 1 changed production behavior and added masks: two blocking rows (C-F1, C-F5) and two non-blocking (C-F6, C-F7) came from it. | A fix round on a freeze quest runs the behavior differential against main before its review. |
| Five review rounds ran in one day; rounds 3-5 cost 8.4M, 4.8M and 5.6M weighted tokens (`campaign brief`), and A8 still has no cited job. | Evidence before review: a round is not reviewed while a criterion has no job at its head. |

## Notes

- Scripts: `.scratch/detent/rc5-operator-values-architecture/` in the home checkout. `imports.sh`
  with `imports.py` is the linker's census. `doors.sh` with `doors/` and `door_census.py` is the
  argv model (`doors/args.hh`), the X cases and the compiler's census. Rerun each with
  `campaign job submit --quest rc5-operator-values --slot detent-review-opv --level light --minutes
  30 -- bash PATH`; `doors.sh` needs the slot's build, which `imports.sh` makes. X5 and X6 have no
  case: they are the stated misses.
- Probes ran on macOS x86_64 with Apple clang 17 and g++ 16 only. GNU ld's and lld's link maps have
  another format than ld64's, so the import list's Linux half is unproven here.
- Three earlier jobs of mine failed by the probe scripts, not the tree. 60c99c exits 1 by its part
  B: my census header marked `getenv` after `<cstdlib>`, the miss section 2 cites.
  261221-195610-7b1153 and 261221-200909-73edbf are setup failures of imports.py (relative paths;
  an archive member that imports nothing). 261221-201035-1bb70f passed with a door list that
  lacked `absolute`; 744e23 replaces it.
- OPENSSL_CONF's liveness rests on OpenSSL's documented default, not on a run.
- I ran as a subagent of the lead, not as a session titled
  `detent · reviewer rc5-operator-values architecture`.
