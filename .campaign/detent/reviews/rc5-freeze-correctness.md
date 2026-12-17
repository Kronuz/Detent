# rc5-freeze review: correctness

Commit: Detent:faf147187bc08b204a8bcb99e8fd7303ea04a275
Verdict: APPROVE
Date: 2026-12-17

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Re-review of 823ee4d7..faf14718 for R1-R4 and N1-N4, plus the mechanism the round added (the
binding consumers, D230's refused-hello log, SOVERSION and reader_soname.cmake) and the lead's
manifest fix. Each finding is closed by a test that runs in the suite or D9, and R1-R4 and N4 each
have a fails-without that ran and failed by value. The round-11 gates at 7c230385 pass whole, and
7c230385..faf14718 changes only clean_install.sh, expected/{agent,full,sdk}.txt and the journal.
faf14718's substitutions give exactly the names Release install CI found in the prefix on Linux
(x86_64, arm64), FreeBSD and macOS, and Release install passes there at faf14718. Nothing
blocks; four notes (N5-N8). The macOS arm64 test_relay_read_lease failure is the harness's retry,
not this diff.

## Evidence I relied on

- D9 261217-065835-70bc52 at 7c230385 (`--ref PREV=7c230385`, inputs cmake/dependencies.json), read
  whole: 458 lines, 405 PASS, no FAIL, SKIP or traceback. C, Python and Rust consumers each "loaded
  HEAD's library (1.0.0+7c230385...)" and matched PREV's SDK reads; PREV's Python binding tests (5)
  and Rust tests (7) passed on HEAD's library; backward "stamps 2 and 2"; peers agree "13 8 8", both
  hellos refused and logged by Peers' name, restart "14 8 8". One stderr line, `head: illegal byte
  count -- 0` (N7).
- Suite 261217-065839-001306 at 7c230385: 256/256 (test_local_trusted_paths Skipped), including
  test_release_comparators, _record_guard, _fixtures_mutated, _peers, _fixtures and
  test_reader_soname. Plain 261217-065851-f10e70: 30/30.
- Fails-without, each read: f3fa66 (7c230385, reader_override_value.patch, consumer cases): C, Python
  and Rust each FAIL by value (`app:batch switch=beta: expected "8", got "7"`) after their "loaded
  HEAD's library" PASS, so each consumer reads HEAD's library; MUTANT KILLED. The binding tests passed
  under that mutant although scenarios.json holds override reads, so they too read HEAD's library.
  da652d (storage: forward and backward fail by name), 0244cc (test_reader_soname, 3 checks by
  value), 428742 and f6b307 (test_release_fixtures_mutated, both cases), cae0cc (comparators),
  25a181 and ae0362 (record guard on the letter-case path).
- CI: Release install at fdc8fd56 (run 50072229037) failed on all four platforms with the same diff:
  two `+` lines, the reader's versioned names, and no `-` line. CI at d8191bd5 (run 50082344004):
  every job passed but macos-arm64 (1 of 257, test_relay_read_lease); ci / freebsd-x86_64 is skipped
  on quest branches (ci.yml `freebsd: false`). Release install at faf14718 (run 50103836627) passed on
  all four platforms, its Clean install and, on Linux and macOS, Git checkout version (git_version.sh);
  CI at faf14718 (run 50103837584) was in progress when this was written, and landing waits on it.

## What I checked myself

Scripts under `.scratch/detent/review-rc5-freeze-correctness/`; `install_names.sh` is this round's.

- Probe 261217-085112-49bcd7 (`install_names.sh . "$JOB_REF_BASE"`, BASE=fdc8fd56, at faf14718): runs
  clean_install.sh's own substitution lines with `uname -s` stubbed to Linux, FreeBSD and Darwin and
  CI's `lib` libdir, for each profile, and requires the result to equal CI's prefix at fdc8fd56
  (that commit's expected list plus CI's two `+` names; no src/, cmake/ or CMakeLists.txt change
  since). Control: fdc8fd56's own lines and manifests must miss those names. Passed (exit 0, 19
  PASS lines): all nine OS and profile pairs equal CI's prefix (27, 25 and 22 names; the reader's
  `.so`, `.so.1`, `.so.1.0.0` on Linux and FreeBSD, `.dylib`, `.1.dylib`, `.1.0.0.dylib` on Darwin),
  and each control lacks exactly the two versioned names, CI's failure.
- 261217-083922-a96079 (the lead's `clean_install.sh full agent sdk` at faf14718, macOS), read whole:
  exit 0; each prefix holds the 27, 25 and 22 files of its manifest, every --version and
  `detent_version()` names 1.0.0 and faf14718.
- By reading, faf14718 is right on each platform: `version` parses `1.0.0` from project()
  (clean_install.sh:13), the library's VERSION is `${PROJECT_VERSION}` with SOVERSION 1
  (src/detent_reader/CMakeLists.txt:22-24), so `so.1`/`so.1.0.0` (Linux, FreeBSD) and
  `1.dylib`/`1.0.0.dylib` (Darwin) are CMake's names and CI's; `@SO@` is no substring of
  `@SOMAJOR@`, so the sed order is free; `find -type f -o -type l` lists both symlinks; the C
  consumer (clean_install.sh:84-94) links by the namelink and now loads the versioned name, so the
  installed prefix is exercised too. git_version.sh:45 finds the build tree's namelink, which
  SOVERSION keeps. No package names the library: the development component (EXCLUDE_FROM_ALL) is
  installed by nothing but clean_install.sh; Homebrew and the RPM install binaries only.
- test_reader_soname's patterns: otool -D/-L on macOS, readelf -d SONAME and NEEDED elsewhere
  (reader_soname.cmake:29-43); it passed on every Linux and macOS CI job at d8191bd5, and 0244cc
  kills it by value.
- R2's class in the new code: peers.sh's `values()` compares /read defaults with Python `==`
  (peers.sh:115-118), but it checks agreement, not frozen bytes; HEAD's /read bytes are the
  transcript's, compared by `identical`. No site added.
- D230's hook (src/detent_authority/main.cc:367-371) catches whatever the logger throws, as Peers'
  `noexcept` caller needs; it is set only with peers. Its text is written nowhere else (git grep:
  main.cc:370), and peers.sh:186,196 waits for it, so the test cannot pass without it (N8).
- test_relay_read_lease on macos-arm64 (run 50082344004): not this diff's. (1) Neither the test nor
  its harness changed in 823ee4d7..faf14718 (their last commit, 3d7c6532, is on main). (2) The
  receipt is `no_change` for sequence 114 at revision 113; `write()` re-sends the same sequence after
  OSError, HTTPException or a non-200 (tests/detent_relay/test_relay_service.py:505-520, a 10 s
  timeout at :403), so an applied transaction whose answer was lost reads as refused, the hunt row's
  cause. (3) The diff's runtime changes cannot reach it: the refused hook logs only a refused hello or
  admission, and the failing run's three voter logs hold only their listening line; consensus 514f008
  (merged from main, on main too) changes refusal counting, close()'s exception handling and
  certificate backdating, none on the transaction path; SOVERSION is the shared reader's, which no
  daemon links (only the bindings and tests do).

## Closure of R1-R4 and N1-N4

| Finding | Fix | Test | Passes in | Fails without |
|---|---|---|---|---|
| R1 | 7c532ca3, cc929b7e, cb87f425 | D9 consumer_c, consumer_python, consumer_rust, binding_tests | 70bc52 | f3fa66 (consumers), da652d (storage) |
| R2 | 7c532ca3 (`identical`, `loads`, exact miss) | test_release_comparators (c1, c2, c5, c6, a duplicate field) | 001306, f10e70 | cae0cc |
| R3 | 7c532ca3, cc929b7e (served files against voter.tar and relay.tar) | test_release_fixtures_mutated (both archives) | 001306, f10e70 | f6b307 (no files check), 428742 (round 9's) |
| R4 | 7c532ca3 (`-ef` up the parents) | test_release_record_guard | 001306, f10e70 | 25a181, ae0362 |
| N1 | 7c532ca3 (`agent store table: layout`, store_table.cc:254) | test_release_fixtures | 001306 | none: unreached at release 1 |
| N2 | 7c532ca3 (the stamp's own text, service_runtime.cc:103-106) | D9 backward | 70bc52 | none: unreachable at equal stamps |
| N3 | cc929b7e, cb87f425 (the leader's /read by value) | test_release_peers, D9 peers | 001306, 70bc52 | none |
| N4 | 7c532ca3, cc929b7e (each consumer prints `detent_version()`; prev_mutant.sh `consumer`) | D9 | 70bc52 | f3fa66 |
| A6 | 09362e82 (SOVERSION 1, compatibility 1.0.0) | test_reader_soname | 001306, f10e70 | 0244cc |

The journal's own table still names round 10's jobs and swaps 0244cc and 29a869 (the architecture
review's note); this table is the one to `--confirm` from. ae0362 holds by content (faf14718 touches
neither make_fixtures.sh nor record_guard.sh), but `campaign status` voids it on the set change:
resubmit its command at faf14718 for A1.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N5 | no | nit | this branch | tests/release/compat/README.md:86-87 says each voter's /read answers the values written; the code reads at the leader only, as version 1 answers /read there. README.md:98-100 says the archived bytes are compared for the authority; transcript.py also requires each relay answer to be one of relay.tar's mirror files. | README.md:86-87, :98-100; peers.sh:108-119; transcript.py:531-534 | Say the leader's /read, and both archives. | doc drift | round 10 (cc929b7e) |
| N6 | no | nit | this branch | tests/release/install/README.md:35-36 names `@LIBDIR@` and `@SO@` but not faf14718's `@SOMAJOR@` and `@SOFULL@`. | install/README.md:35-36; clean_install.sh:63-67 | Name both placeholders. | doc drift | faf14718 |
| N7 | no | nit | this branch | The control dial sends `head -c 0 /dev/zero` (peers.sh:172, 180); BSD head refuses a zero count, so macOS and FreeBSD runs print `head: illegal byte count -- 0` in a passing log. The control still holds: `s_client -quiet` ignores stdin's end, and the dial is open at 2 s. 1.1's D9 runs this script. | D9 70bc52 log; peers.sh:169-182 | `[ "$3" = 0 ] \|\| head -c "$3" /dev/zero`. | | |
| N8 | no | gap | this branch | D230's refused-hello hook has no revert job. Its test waits for a text only the hook writes, so it cannot pass without it. | main.cc:367-371; git grep `peer refused`; peers.sh:186,196 | Optional: `mutant.sh` with the hook removed, test_release_peers, `--fails-without`. | fails-without per behavior change | |

## Not run

- FreeBSD: test_reader_soname's readelf patterns (elftoolchain's readelf) run only in
  release-platforms.yml's freebsd-suite; no FreeBSD ctest runs on quest branches.
- Byte flips in voter.tar's seal-*, layout and superseded block-*-1-1 files: not probed. R3's sites
  were the files the layouts list; recovery decodes seals (src/detent_authority/history.cc:467-487),
  and seals are not among A3's frozen families.
- D9 runs on macOS only; nothing of it on Linux or FreeBSD.
- I did not rerun the suite, D9 or the fails-without jobs: their jobs at 7c230385 pass, and
  7c230385..faf14718 changes none of their code.
- I ran as a subagent of the lead, not as a session titled `detent · reviewer rc5-freeze correctness`.
