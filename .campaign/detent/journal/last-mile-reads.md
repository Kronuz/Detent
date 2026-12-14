# last-mile-reads: journal

State: waiting on jobs a7480a 711b94 d7b126 6b6e27 36fd20 330ca5 45de5f (ready for review at Detent:91ecc204)
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 18 (lead: CI 49271439807 still fails test_store_residency in linux-tsan and linux-asan-ubsan;
fix at the cause, merge main, verify, rerun evidence, push). Fresh contributor.
- Cause, read whole: both failures (49222538731 line 313, 49271439807 line 328) are the same check,
  refused's `state == Off && refusals == 1` under RLIMIT_MEMLOCK 0; session 17 misread 313 as the
  eviction check. Only the sanitizer legs fail; linux-x86_64-clang, -gcc and arm64-gcc pass it. The
  ASan and TSan runtimes replace mlock with a no-op returning 0 (the runtime's string "%s ignores
  mlock/mlockall/munlock/munlockall", also in this host's clang 17 asan/tsan dylibs), so the store
  counted every file wired under limit 0. Not the runner's limit.
- Fix at Detent:b2d990d6 (store_residency.cc, its mechanism doc): outside macOS the store calls
  `syscall(SYS_mlock, ...)`, so sanitizer builds lock, refuse and count as release builds; the test is
  unchanged (its VmLck checks from b7e60e00 stand). Proof is the sanitizer legs: fails without at
  49271439807 and 49222538731, the run at this head with it. Probe of the runtimes on macOS below.
- macos-x86_64 (cancelled at 60 min): never built or tested; its "LLVM (macOS)" install step ran the
  whole 60 minutes, as in rc5-services' run 49267448347 and this branch's 49222538731: the shared
  workflow's runner setup, not the suite. The lead's.
- Native 25aabd timed out at 120 min with 30 of 244 tests done (test_agent_store_crash 404 s): host
  load; 40faae passed the same suite in time. Rerun at the head by `campaign verify`.
- Main merged at Detent:80202f88 (git merge, clean; no file under src, include, tests or tools changed).

Session 17 (lead: read the fix round whole; l1-prepass's fails-without passed; af6783; resubmit 10ee18).
Fresh contributor (the last one's context filled).
- l1-prepass (b5faa6 exit 0, read whole: test_local_disk_store passed): the mutant was wrong, not
  the test. Its branch held only the `if (!core->refusal)` half; the refusal pass before the lock
  was missing, so it reverted nothing. Rebuilt with mutants.py `refusal-before-lock` at
  mutant/lmr-l1-prepass Detent:3457b7dd (parent Detent:9f64a7c2); refused_under_lock checks the
  table's bytes by value after the rejected open, so it must fail there. Fails-without 7f6dd9.
- af6783 (at c7f24bc3, exit 8, read whole): only test_local_disk_store failed, "namespace revision
  exceeds snapshot" (table_reserved at revision 41 under the fixture's 42). Not at the head:
  9f64a7c2 changes only that test's revisions; 6661d1 and 565d54 pass it at the head's code.
- Read whole (full logs, `campaign job log -n`): 565d54 (18 of 18), the six other fails-without each
  exit 8 at a check or a refused open (b63f10 "agent store table unreadable", 068f06 line 427, 0ee8a6
  line 448, ebbaf8 line 427, ae30a6 line 295, 4cd410 "FAIL test_store_residency: partial"), native
  40faae (244: 100% passed, test_local_trusted_paths skipped as before), pins cb7478 "0 mismatches",
  smokes 8588ec and ee2d19 (exit 0, light, numbers not used), the seven A3 reruns (exit 0, no FAIL).
- Branch CI (49222538731, at a3fdbe8a, code 9f64a7c2) failed in linux-asan-ubsan and linux-tsan, only
  "FAIL test_store_residency: check failed at test_store_residency.cc:313 / refused: the child failed":
  Linux's POSIX_FADV_DONTNEED keeps pages any mapping holds, and the store maps reader files it does
  not wire, so the refused case's eviction could not show "nothing wired". Fixed at Detent:b7e60e00
  (test only): on Linux refused, partial and wired check `VmLck` (0; the two wired files' pages; the
  wanted files' pages). Class: every eviction-based wiring check in the file (wired, refused,
  partial; granted's after-close and collected checks run with no mapping left, so they stand).
  Proof is CI on Linux: the run at the fix (pushed).
- Docs CI (49222538362) fails on `tests/docs/rule_exceptions.txt` line 16 (outside the file set):
  Blocked on.
- Perf note at the head: Verdict, release table (29 of 31 met; C3 S4, C3 S1000 miss; C2 S4 unchanged
  met at 935 us p99), the misses' phases, step 3's section. 10ee18 resubmitted as 86a7b4 (after
  a906a7, so the slot runs one exclusive at a time).

Session 16 (resumed session 15's uncommitted fix work after a quota stop; kept all 15 files after
reading them; its iteration job 261209-071349-43f042 at its wip commit e5974ec2 passed the 11 targeted
tests, read whole, no FAIL). Added: `table_reserved` (L4 at the store), the compare driver's per-arm
stores and binding (why 8719ce and the seven A3 jobs failed: each base arm read the head's layout 4
store, "detent_open: source_failure"; the Python base arms imported the head's binding since session 8).
Code at Detent:c7f24bc3 and Detent:9f64a7c2 (the reserved-table check last, at revision 43: the
fixture's namespace revision is 42). Iterations: af6783 (18 targeted tests; only test_local_disk_store
failed, at table_reserved's revision 41, read whole), 6661d1 (test_local_disk_store at 9f64a7c2: passed).
Mutants parented on Detent:9f64a7c2, refs mutant/lmr-{l1-head (startup's head check gone), l1-reader
(readers' head check gone), l1-root (verify's older root gone), l1-prepass (the refusal pass before the
lock restored), l1-base (src and include as bc37e3ce had them), l4-reserve (table_bytes(1)), t1-unwire
(a refused mlock drops what the pass wired)}.

The class (L1): every path that reads an agent-store table before it knows its layout. Full table in
docs/design/last-mile-step3.md "Where the layout is decided".

| Path | Before (bc37e3ce) | Now | Test (fails-without mutant) |
|---|---|---|---|
| `AgentStore::startup`, table any size | refusal pass outside the lock read one entry's bound; wide threw at `decode_table` | `read_table` decides the layout first, refuses under `owner.lock` (unlink `selected`, open empty) | other_layouts x1,000 and huge (l1-head, l1-base) |
| startup, root of an older format, any entry | only via the one-entry unnamed read | `verify` throws LayoutRefused per entry | other_layouts root format x1,000 (l1-root) |
| second open over a running agent | pre-pass removed the running agent's `selected` (L3) | lock refuses first; nothing removed | refused_under_lock (l1-prepass) |
| readers: unnamed, named, `read_store_table`, `detent status` | one-entry bound (unnamed) or `table_bytes(2^20)`; over it, generic damage | `table_bytes(2^20)`; over it the 12-byte head decides | other_layouts readers before the open, x1,000 and huge (l1-reader) |
| trusted restart, relay, `first_read`, verifier | startup's / none | unchanged | (startup's) |

Session 15 (lead: correctness review CHANGES, L1 blocking; table-first: every path that reads an
agent-store table before knowing its layout, refusal inside `AgentStore::startup` under `owner.lock`
(closes L3); a wide-table test per row with fails-without; L2, L4, T1; then one code commit,
measurements resubmitted at the head, suite, C2 S4 and C3 against 1 ms honestly (P1)). Fresh
contributor (the last one's context filled).

Session 14 (lead answered msg-1010: file set widened to every outside site; finish step 3). Fresh
contributor (the last one's context filled). Done locally:
- Outside sites: prepared_client_probe.cc checks `.image`'s tail is the recovered metadata;
  test_trusted_restart.cc flips `.image`'s metadata and its digest, and a root-only `.image` (the
  missing `.read` case) is refused. Decision 6: `validate_reader_metadata_prefix` and
  `metadata_ready`'s declaration gone; test_reader_metadata's prefix cases become decode cases of a
  resealed record (offset 68 nonzero, maximum overrides 0: refused under a valid digest).
- Comments (trusted_restart.hh, paged_publication_artifacts.hh, reader_metadata.hh) and docs
  (LOCAL_IMAGE_FORMAT, HOW_IT_WORKS, DISK_LIFECYCLE_ARCHITECTURE, ACTORS, PREPARED_ACTIVATION,
  READER_CAPSULE (superseded, not built), mechanisms trusted-restart, generation-writer, sync-groups,
  read-counters) describe the one 512-byte `.image`, layout 4.
- Test 1 (republish crash points, one inode): test_agent_store_crash's every recovered table and
  every republished one must reach `.image`s that are whole built records (`one_record`), beside
  `table_verifies`. Test 2 (layout 3 refused, refetched): test_disk_store other_layouts "layout 3".
  Test 3 (no `.read` survives collection): test_agent_store collection_suffixes, other_layouts.
- Local (quiet light): 21 targeted tests pass (t3, t4); the refusals test's SR2 shape decoded the whole
  512-byte `.image` as a root: it decodes the first 320 now. Mutant reuse-root-only fails the crash
  test at the republish check (`one_record`/`table_verifies`, "repair power cut after event 0").
- Mutants rebuilt from Detent:143ea8e6 (refs mutant/lmr-s3-*). Superseded measurement jobs 9b9b7a,
  a6ad0c (queued at e81150c5, whose src changed) cancelled; resubmitted at the head.

Session 13 (lead: step 3 approved at e372732b; record C3; build step 3; tests by value with mutants;
verify; measure C2 S4 p99 before/after; then ready for review). Fresh contributor (the last one's
context filled). Done:
- C3 with residency in the perf note's release table and Verdict (d47571 S4, 9f1ce8 S1000; read whole,
  exit 0, no FAIL) and dense-pages.md:46 (any other layout refused once and refetched) at Detent:0d32e11c.
- Step 3 in the file set at Detent:e81150c5: `.image` = root (320) + metadata (192), `.read` gone,
  layout 4, collection by `parse_generation_id` (any suffix), residency wires `.image` only, the peak
  four files, `PreparedReader::metadata_ready` gone. Local (quiet light): 32 targeted tests pass;
  the two out-of-set tests below do not compile.
- Mutant branches (parent Detent:e81150c5): mutant/lmr-s3-{verify-root-only, reuse-root-only,
  layout-3, collect-known, separate-record}.

Session 12 (lead: build residency now; design review CHANGES F1-F4; F1+F2 one rule). Built:
- Layout rule (review F1, F2 as the lead's one rule, rc5 D5) at Detent:a9cd77ef: `PagedTable` refuses
  any table whose layout field is not this build's, older or newer, as `LayoutRefused`, no per-version
  shape check; the store removes `selected` and refetches. Tests: `test_disk_store` other_layouts (an
  older and a newer current-shape table, only the field rewritten: refused once, refetched, reopened
  without refusal, generation recovered); `test_table_pages` (layouts 1, 2 and newer: `L` at any size
  holding the field, damaged too; under 12 bytes `T`).
- Residency (D201 a) at Detent:818049d4 and Detent:aeb7892a: `detail::StoreResidency` in the agent
  store; counters AgentStore -> DiskStore -> CoordinatorStatus; managed host turns it on and logs at a
  new state, refusal or skip (N3). F3: a remap unmaps before it locks; F4: open/stat/map failures are
  skips counted apart, only mlock's ENOMEM/EPERM/EAGAIN stop the walk; failed namespaces not wanted.
  Tests `tests/detent_agent/test_store_residency.cc` (granted, remaps under exact limits, failed
  namespace, skipped file, refused under RLIMIT_MEMLOCK 0 with every knob read, report) and
  `test_disk_store` residency_reported. Local runs (quiet light): head passes; mutants double-lock,
  unreported, skip-stops, refusal-throws each fail it.
- Design doc (F1 text, F2 upgrade/rollback, N1 0.94-0.99 ms and the miss, N5 sites) and residency doc
  (F3, F4, N2-N4, N6) updated. Measurement: probe `agent` mode, cell `core-resident`.
- Mutant branches (parent Detent:598bbf79): mutant/lmr-res-{unreported,refusal-throws,double-lock,
  skip-stops}, mutant/lmr-layout-{older-shape,newer-fences}.

Session 11 (lead: D201, residency (a) and step 3 (b); step 3's design first). Main merged at
Detent:881bac88 (git merge; agent-no-tree-builds and others, no reader file). Step 3 design written:
docs/design/last-mile-step3.md (design ready for review): one 512-byte `.image` (root, then today's
192-byte metadata unchanged), the table and `.live` keep their bytes (`read` = the tail's SHA-256),
`agent_store_layout` 3 -> 4 (refused once, refetched: D43), collection takes any
`generation-<id>.*` name, sites (~45 in 14 source files, ~80 in 16 test files), crash story,
expected C2 S4 p99 about 0.94-0.96 ms. Residency (D201 a) needs code outside the file set (the agent
store, delivery status, managed host): its lifecycle table, report and tests are in
docs/mechanisms/store-residency.md, not built. Probe job (mlock under RLIMIT_MEMLOCK 0 on this host)
below in Evidence.

Session 10 (lead: explain C2 S4's 1,027 us; a small reader fix if one closes it; step 3's size; the
mlock requirements, not built). Read whole (no FAIL): 5e1aeb (residency: perf note "C3's bounds",
table and "Residency, if the owner takes it"), 2e9f28 ("ok"), f0683d and cc1260 (fail as they must),
fac827 (step 7 kept: perf note "Step 7"). Instrument Detent:4c489d1e: mark counts (segments opened,
adopted, pages hashed) and DETENT_READ_COUNTERS in the profile build; counts job 261208-192437-c7d73e
(strict, head and base, core-replace:S4; exit 0, no FAIL): perf note "Step 7's remainder". Cause: at
head both reads open one segment (base: 324 of 600 unchanged opened two); the unchanged read still
hashes 1-3 more pages (a never-verified leaf: a first touch, 32 us full / ~75 us slow) and adopts with
an fstatat (11 / 20 us); step 7 added one fstatat per carried offer to every table built (12.5 us full,
45 us slow, changed reads too). No reader change closes 27 us with margin under the tests (D152):
dropping the construction check is the carry-unnamed mutant (fails shared_chain), an age bound fails
shared_chain's last step. Step 3 sized (~0.94-0.96 ms expected, 300-500 lines, mostly outside the
file set). Nothing built, so no exclusive compare.

Session 9 (lead: oracle, residency, C2 S4 option 1). Oracle read whole (226fa0 exit 0, smoke 9f0acf
exit 0, no FAIL): perf note "C3's bounds" (Detent:9e397527). S4 oracle 724 / 984 us (p99.9 1,070; 5 of
12 runs' p99 over 1 ms); S1000 oracle 1,301 / 2,102 us (every run over): no overlap reaches the bar at
S1000. Residency probe Detent:2cf936e0 (`lmr_probe lock`, cell `core-locked`): smoke 261208-181217-66a7b6
(light), exclusive 261208-181231-5e1aeb (C3p, locked C3p, C1; S4 and S1000). Step 7 (carried offers):
lifecycle table first (Detent:9e397527, perf note "Step 7" and reader-core.md), code and tests
Detent:5b4c85f0; test_reader_core at head 261208-181825-2e9f28 (light). Mutants (refs
mutant/lmr-carry-none Detent:c6dc01ab, mutant/lmr-carry-unnamed Detent:7fd65a47): fails-without
after the head test passes; then the exclusive compare of core-replace:S4 against Detent:9e397527.

Session 8. A3 compares read whole (all seven exit 0, no FAIL): release table in the perf note
("Release table (A3)"): 28 of 31 in-process cases meet 1 ms at head; misses C3 S4 (2.24 / 4.27 ms),
C3 S1000 (2.60 / 4.88 ms), C2 S4 unchanged p99 (1.08 ms). C2 S1000 meets at head (0.46 / 0.71-0.96 ms),
over at main (1.14 / 1.57 ms). Next: an oracle probe (every page the cold read pulls in, prefetched in
parallel at t0) bounds what any page-in overlap can do for C3; then the options per miss; then merge main.
Oracle probe at Detent:7dd4f233 (core-oracle cell): smoke 261208-172923-9f0acf (light), exclusive
261208-172930-226fa0 (after the smoke, 10 min). Main merged at Detent:98c52f9a (campaign files only).
macos-native-counts not landed (active, its A1-A2 jobs queued): the final suite waits on it.

Session 7. Round jobs read whole (grep FAIL): gate 13df91 exit 0 (reader core "ok", switch passed);
compares 5994ca, 72fad4, 99536c exit 0. Step 6 KEPT (perf note "Step 6", Detent:7aefbfe9): C2 S1000
p50 -29 us changed, -32 us unchanged (A/A at most 13 / 6 us; five of six rounds), C4 -1.0 us (A/A
0.45); no row regresses past its A/A (largest: C2 S4 unchanged p99 +31 us, A/A 59 / 61). Its target,
C2 S4 unchanged p99, did not move (0.99 base, 1.02 ms head): the offers rule misses about half of the
probe's unchanged reads (a changed read maps only its delta segment); recorded, not measured.
Native f50551 failed only test_authority_restart_wake (its own quest authority-restart-wake-timeout);
the lead's rerun bf5886 at Detent:de0fbc80: 100% of 240 passed (test_local_trusted_paths skipped).
Main merged at Detent:2b848c3d (git merge; no reader, local or binding file changed by main).
A3 round at Detent:d6251ad5 (pushed), seven exclusive compares, head vs main Detent:299d16cf, --inputs
src, include, bindings, cmake, probes (so macos-native-counts' test-only merge keeps them): b9d646 (S4
warm, first, touch), 2913e7 (S4 evict, replace), f63b51 (S1000 warm), 3c65db (S1000 first), aac2b3
(S1000 evict), 941bfe (S1000 replace), eca74c (Python, Rust, detent get).
Fails-without done (state done, exit 1, read whole): 427436 "FAIL shared_segments: adopted: the
unchanged knob's read verified 3 pages, want none"; 6ee97f "FAIL shared_chain: publish 3 holds 487684
mapped bytes, the full segment (471956) still among them".

Session 6 (fork_adoption): the extra mapping was the in-process writer's (diagnosis bb1348); fix
Detent:1942a75c (writer gone before the fork, no store file mapped after close in either process);
fails-without 7e7390 at mutant Detent:6764f2fc (FAIL "the child maps 1 files of the store after
close"). Class swept: every store-mapping baseline in tests/detent_reader (switch 244/318, cold_forks
586/672/696, capacity 710/724, core fork_adoption); only fork_adoption publishes in-process between
its baseline and its check. Docs CI fix Detent:f320e4fe; pins 84b844 "0 mismatches", docs 7e27c9.

msg-1 (lead: step 6 approved with four conditions; file set widened): done at Detent:c9769788.
1. Identity: adoption `fstatat`s the segment's name and requires the device, inode and size recorded at
   the donor's open; ids can be reused (derived from the generation id, so a collected generation
   published again rewrites the same names): stated in reader-core.md; test shared_segments "replaced"
   (every .pack replaced by a copy under its name: re-verifies, values checked).
2. Chains: offers are the donor's slots only; bound stated (own segments plus the donor's mapped ones);
   test shared_chain (twenty deltas; the first generation's full segment leaves when the second is
   freed; mutant lmr-chain-offers must fail it).
3. Kept only on the exclusive before/after beyond the A/A (jobs below); dropped otherwise.
4. fork_adoption checks both processes' values and store mappings at baseline; ASan/TSan via CI on push.
msg-2 (owner D200: `detent get`'s bar is the in-process read): recorded in the perf note (Verdict, the
`detent get` section, plan step 5). That read is the core's detent_open + first detent_get, which the C1
and C3 cells time; spawn to exit (5.19 / 7.06 ms) reported beside it. Step 5 needs no code.

## Next

1. When the seven reruns end: read each whole; if a row moves past its A/A against 4acffb0c's
   table, update the perf note (its commit no longer touches their inputs).

2. `campaign accept last-mile-reads correctness --confirm L1=565d54 ...` is the lead's.

## Blocked on

- (answered: the lead fixed it at Detent:b1ccdc04.) Lead: Docs CI fails since step 3's doc edit (Detent:143ea8e6): `tests/docs/rule_exceptions.txt` line
  16 lists trusted-restart.md's old sentence (with `.read`), so check_docs.py reports it REMOVED and
  the new sentence (line 66, "the 512-byte `.image` (its 320-byte root ...") unlisted. Fix: replace
  line 16's second field with line 66's text, reason unchanged ("a size of 320 bytes, not a mode").
  Recommend widening the file set to that one file, or the lead commits it.
- (answered: msg-1010, the lead widened the file set to every site below; done at Detent:143ea8e6.)
- Lead (msg-1010, historical): step 3 needs sites outside the file set. Needed to compile once `ReaderMetadata`
  leaves names.hh: `tests/detent_system/prepared_client_probe.cc` (writes a `.read`; becomes `.image`'s
  tail) and `tests/detent_testing/test_trusted_restart.cc` (`read_path`, "flip in .read", "missing
  .read" become the record's metadata half and a root-only record). Decision 6's dead code:
  `src/detent_local/prepared_reader.hh` (`metadata_ready`'s declaration; its definition is gone),
  `src/detent_local/reader_metadata.{cc,hh}` (`validate_reader_metadata_prefix`, and its `.read`
  comment). Comments: `src/detent_local/paged_publication_artifacts.hh`, `trusted_restart.hh`. Docs
  naming `.read`: LOCAL_IMAGE_FORMAT.md, HOW_IT_WORKS.md, DISK_LIFECYCLE_ARCHITECTURE.md, mechanisms
  trusted-restart.md, generation-writer.md, sync-groups.md, read-counters.md (and ACTORS.md,
  PREPARED_ACTIVATION_ARCHITECTURE.md, READER_CAPSULE_ARCHITECTURE.md if they describe the files).
  Recommend widening to all; the suite job waits on the two tests.
- Owner (review N2): residency has no cap of its own (macOS RLIMIT_MEMLOCK unlimited; Linux one
  mapping per file toward vm.max_map_count). Kept as D201 states; a cap option is the owner's call.

msg (lead, mid-session): file set widened to tests/detent_reader/test_reader_core.cc: done at
Detent:8fbe4de8 (`moved_together`, `refresh_pages`).

## Evidence

Session 18 (code Detent:b2d990d6 + main at Detent:80202f88), read whole, no FAIL in any:
- Suite at 2712cdd6/53c76d7 (counts at the head: docs-only after): native 261214-071339-e25a3b "100%
  tests passed out of 244", pins 261214-071340-f5d21c "0 mismatches".
- A5 head tests: 261214-071409-005df0 (13 of 13), 261214-071409-ff87e1 (4 of 4), 261214-071410-f41270
  (18 of 18), 261214-071410-04ac80 (residency, 1 of 1).
- Probe 261214-071424-80609a: mlock of a page under RLIMIT_MEMLOCK 0: plain rc -1 EAGAIN; ASan rc 0;
  TSan rc 0 (the cause).
- Linux: CI 49319051320 at 2712cdd6, sanitizer legs pass test_store_residency (fails without:
  49271439807, 49222538731); not green only macos-x86_64 (LLVM setup, quest cpp-libraries-intel-llvm)
  and bindings-macos-15 (cancelled).
- A3/A4 compares at 2712cdd6 (exit 0, numbers in the perf note at Detent:4acffb0c): 28ffcd, cbd6bc,
  569a20, 6afe3a, 437c59, 1f0dab, d3151d. Their inputs globbed `docs/perf/last-mile-reads*`, the perf
  note included, so its commit made them other code. Reruns with the driver's files only as inputs,
  pending at Detent:91ecc204: 261214-091426-a7480a (S4 W, C1, C4), 261214-091428-711b94 (S4 C3, C2),
  261214-091430-d7b126 (S1000 W), 261214-091432-6b6e27 (S1000 C1), 261214-091434-36fd20 (S1000 C3),
  261214-091435-330ca5 (S1000 C2), 261214-091437-45de5f (Python, Rust, `detent get`).

Correctness findings for `accept --confirm` (suite job e25a3b each): L1 Detent:c7f24bc3 (tests f41270;
fails-without b63f10 068f06 0ee8a6 ebbaf8 7f6dd9); L2 c7f24bc3 (store_table.hh says any other layout);
L3 c7f24bc3 (refused under owner.lock; f41270, 7f6dd9); L4 c7f24bc3 + 9f64a7c2 (table_reserved; ae30a6);
T1 c7f24bc3 (partial child; 04ac80, 4cd410); P1 Detent:4acffb0c (perf note: C3 resident S4 not settled).

Session 17 (at Detent:4eb8801e, code Detent:9f64a7c2):
- At the fix Detent:b7e60e00 (State at Detent:adb0521a): test_store_residency 261214-025251-8aa6e3
  (macOS), native 261214-025245-25aabd, pins 261214-025245-868599; Linux by the branch's CI at the push.
- Fails-without l1-prepass at the rebuilt mutant Detent:3457b7dd: 261214-024817-7f6dd9 (replaces
  b5faa6, whose mutant reverted nothing).
- Step 3 before/after, C2 S4 head vs e372732b: 261214-024809-86a7b4 (exclusive, after a906a7;
  replaces 10ee18, cancelled by the owner).
- Pending, cited: residency compares 261213-215042-91b18f (S4), 261213-215043-a906a7 (S1000).
- Read whole: 7f6dd9 exit 8, "disk store invariant at line 488" (refused_under_lock's table bytes
  after the rejected open): the rebuilt l1-prepass is killed. 8aa6e3 exit 0 (macOS residency test at
  the fix). Pins 868599 exit 0, "0 mismatches". 91b18f exit 0, no FAIL, load 3.4 / 8.0 / 13.1 at
  start: C3 resident S4 at head 606 us / 968 us p99 (p99.9 1.28 ms), before (C3p, a9f59af6) 2.12 /
  3.88 ms; A/A head +11 / +284 us, before -14 / -113 us; every round -1.46 to -1.77 ms p50; 3 of the
  head's 12 runs have a p99 over 1 ms (1.01, 1.11, 1.42 ms). At the bar within the A/A (32 us margin,
  284 us A/A): not settled (P1).
- a906a7 failed exit 125 before running ("slot moved": pins 868599 ran in the slot at adb0521a);
  86a7b4 skipped (its --after). Resubmitted in fresh checkouts at the head: 261214-030230-1d0ef8 (C3
  resident S1000), 261214-030231-f1f6d2 (step 3, C2 S4 vs e372732b).

Session 16 (fix round, code at Detent:9f64a7c2, State ready for review at Detent:bdac811b):
- A5 head tests 261213-214838-565d54 (light: disk store, agent store, crash, residency, disk ledger, paged
  disk store, table pages, foreign generation, reader core, read counters, reader metadata, trusted
  restart x6, partial reclaim).
- Fails-without (after 565d54), at mutant/lmr-*: 261213-214847-b63f10 (l1-head), 261213-214851-068f06
  (l1-reader), 261213-214854-0ee8a6 (l1-root), 261213-214856-b5faa6 (l1-prepass), 261213-214859-ebbaf8
  (l1-base), 261213-214901-ae30a6 (l4-reserve): test_local_disk_store; 261213-214909-4cd410 (t1-unwire):
  test_store_residency.
- Suite: native 261213-214922-40faae, pins 261213-214932-cb7478 (read whole: "0 mismatches", exit 0).
- Measurements (reruns at bdac811b, each arm on its own build's stores): smoke 261213-215004-8588ec,
  C2 S4 step 3 before/after vs e372732b 261213-215010-10ee18; A3 vs main 299d16cf:
  261213-215015-7d169d (S4 W, C1, C4), 261213-215020-9d885c (S4 C3, C2), 261213-215020-4c6ca3 (S1000 W),
  261213-215021-41eb58 (S1000 C1), 261213-215022-e346b2 (S1000 C3), 261213-215024-34871a (S1000 C2),
  261213-215024-5f52a9 (Python, Rust, detent get); C3 resident vs a9f59af6: smoke 261213-215041-ee2d19,
  S4 261213-215042-91b18f, S1000 261213-215043-a906a7.
- Failed at bc37e3ce/74571fcd, read whole: 8719ce and the seven A3 jobs each failed in a base arm
  ("detent_get load0:tick: unavailable", "detent_open: source_failure", Rust "SourceFailure"): the base
  build read the head's layout 4 stores. Iterations 261213-213628-af6783 (failed: table_reserved's
  revision 41), 261213-214517-6661d1 (passed). Cancelled: 261213-213600-6ed7c9 (wrong target name).

Session 15 (pending at Detent:74571fcd when the fix round started; cited before the head moves):
- A3 exclusive compares queued by the lead at Detent:74571fcd: 261209-065153-4c7653 (core S4 warm,
  first, touch), 261209-065159-ba920a (S4 evict, replace), 261209-065205-92745f (S1000 warm),
  261209-065211-464969 (S1000 first), 261209-065217-b3c13d (S1000 evict), 261209-065223-7f1b31
  (S1000 replace), 261209-065229-e15339 (Python, Rust, detent get).
- C2 S4 step 3 before/after 261209-064100-8719ce (exclusive, at bc37e3ce), smoke 261209-064058-eaf5c4.
- Suite at bc37e3ce: native 261209-064056-0e4e8f (exit 0), pins 261209-064057-013d77 (exit 0).
- Step 3 fails-without: 261209-064040-25bcc3 (exit 8, fails as it must), 261209-064042-ead6b0,
  261209-064044-097823, 261209-064046-9bb19a, 261209-064048-7e2ded; residency head rerun
  261209-064141-de44a2.
- Review probe 261209-064703-33a6a2 (reviewer's, at bc37e3ce): N=40 foreign table, exit 1 = L1.

Session 14 (step 3 finished, Detent:143ea8e6; State ready for review at Detent:bc37e3ce):
- A5 head tests 261209-064038-c56513 (light: crash, agent store, disk store, reader metadata, trusted
  restart x6, reader core, partial reclaim, read counters): read whole, exit 0, "100% tests passed out of
  13", no FAIL. Pins 261209-064057-013d77: "0 mismatches".
- Fails-without (after c56513), each its rule's test at mutant/lmr-s3-*: 261209-064040-25bcc3
  (verify-root-only: test_agent_store), 261209-064042-ead6b0 (reuse-root-only: test_agent_store_crash),
  261209-064044-097823 (layout-3: test_local_disk_store), 261209-064046-9bb19a (collect-known:
  test_agent_store), 261209-064048-7e2ded (separate-record: test_reader_core).
- Suite: native 261209-064056-0e4e8f, pins 261209-064057-013d77.
- Measurement: smoke 261209-064058-eaf5c4 (light), exclusive 261209-064100-8719ce (C2 S4
  core-replace, head vs e372732b, 10 min).
- Residency head tests rerun at the head: 261209-064141-de44a2 (of 241cb6).
- Cancelled as superseded: 261209-061938-9b9b7a, 261209-061943-a6ad0c.

Session 13 (step 3, Detent:e81150c5): smoke 261209-061938-9b9b7a (light, core-replace:S4 at head and
at e372732b), then exclusive 261209-061943-a6ad0c (C2 S4 head vs e372732b, 10 min).

msg (lead, smoke 2's rpath failure): fixed at e119516b (RUSTFLAGS rpath); smoke 3 and the four
baselines resubmitted behind it.

| Criterion | Evidence |
|---|---|
| A1 | [artifact] docs/design/last-mile-reads.md |
| A2 | [artifact] `docs/perf/last-mile-reads.md`: "\| Path \| State \| Shape \| Publisher \| Case \| n \| p50 \| p99 \| p99.9 \| max \| A/A p50 / p99 \| Bar \| Job \|" (baselines ran at main with --ref PROBE by design: fe0fc1, 0a601b, 50b50f, 104a2d; profiles 28056a, 3c4120, 731a64) |
| A3 | 261214-100731-5c4b04, 261214-100732-131674, 261214-100732-b67629, 261214-100733-326926, 261214-100733-383983, 261214-100734-62e1ad, 261214-100734-518693 (head vs main, perf note "Release table"); 261214-030231-f1f6d2 (step 3); 261213-215042-91b18f, 261214-030230-1d0ef8 (C3 resident) |
| A4 | 261214-100732-131674, 261214-100733-383983 (C3 S4 and S1000, the two misses: perf note "The misses", "C3's bounds" 5e1aeb 226fa0, "Step 7's remainder" c7d73e fac827) |
| A5 | 261214-071339-e25a3b, 261214-071340-f5d21c, 261214-071410-04ac80, 261214-071410-f41270, 261214-071409-005df0, 261214-071409-ff87e1; Linux: branch CI 49319051320 (fails without: 49271439807, 49222538731); fails without: 261208-113953-c37899, 261208-113958-cabf87, 261208-114246-4dd39a, 261208-131357-fdbea4, 261208-141826-7e7390, 261208-184951-f0683d, 261208-184952-cc1260, 261209-045141-354f69, 261209-064040-25bcc3, 261213-214847-b63f10, 261213-214851-068f06, 261213-214854-0ee8a6, 261213-214859-ebbaf8, 261213-214901-ae30a6, 261213-214909-4cd410, 261214-024817-7f6dd9 |

Session 12 round at Detent:71bcffee (read each whole, grep FAIL, before using it):
- A5 head tests 261209-045140-241cb6 (light: test_store_residency, test_local_disk_store,
  test_local_table_pages, test_agent_store): read whole, exit 0, "100% tests passed out of 4", no
  FAIL or SKIP. Pins 261209-045155-3e1ce1: "0 mismatches".
- Fails-without (after 241cb6): 261209-045141-354f69 (residency unreported), 261209-045142-191492
  (refusal-throws), 261209-045143-0043c4 (double-lock), 261209-045144-927b04 (skip-stops),
  261209-045146-4cb955 (layout older-shape: test_disk_store's older case), 261209-045147-e3cc43
  (layout newer-fences: the newer case).
- Suite: native 261209-045154-e64aab, pins 261209-045155-3e1ce1.
- Measurement: smoke 261209-045156-35dbff (light, core-resident at head and at base), then exclusive
  compares (10 min each, head vs Detent:a9f59af6, whose arm is C3p): S4 261209-045157-d47571, S1000
  261209-045158-9f1ce8.

Session 11 probes (read whole): 261209-042854-eddf61 (light, exit 0): mlock of 64 KiB in a child
under RLIMIT_MEMLOCK 0 and 16 KiB fails EAGAIN, unlimited granted (residency's refused-test lever
holds on macOS); 261209-042839-99c352 (exit 0, the child's lines lost to an unflushed buffer; host
`ulimit -l` unlimited, vm.user_wire_limit 27.1 GB).

Other jobs examined: 261208-101859-127c8e (light smoke of the profile instrument, exit 0; loaded host,
numbers not used); 261208-080523-734423 (marked C1 smoke). Cancelled as superseded: 261208-101739-aeda72,
261208-101753-60f460, 261208-101759-862100, 261208-101804-b884e5.

## Result

T1 (A1, A2): docs/design/last-mile-reads.md defines the workload and paths; docs/perf/last-mile-reads.md
holds the exclusive baseline (27 of 34 cells meet 1 ms), where the time goes in each of the 7 over-bar
cells, and the ranked plan. No product code changed. Open: A3 to A5, which need the file set above.

## Rulings I made

- The store calls `syscall(SYS_mlock, ...)` outside macOS rather than the test learning to expect a
  no-op mlock: under the sanitizers the store's own report was false (every file "wired", nothing
  locked), and refused, partial and the exact-limit remap tests proved nothing there. Release builds
  issue the same system call libc does. macOS keeps `::mlock` (no supported raw call, and CI runs
  no sanitizer there); its mechanism doc says a macOS sanitizer build over-reports.
- On Linux the residency test checks wiring by `VmLck` instead of by eviction: fadvise cannot drop
  a page a mapping holds, so the eviction check there tested the kernel, not the store. Not a
  loosening (D152): the count is the lock itself, exact, and macOS keeps the eviction checks.
- mutant/lmr-l1-prepass rebuilt (Detent:3457b7dd): its first branch carried only half of mutants.py's
  `refusal-before-lock`; the test was right.
- L1's refusal moved into `AgentStore::startup` (the review's preferred fix): the layout field first,
  the 12-byte head past the bound, an older root at any entry in `verify`; readers report and touch
  nothing. `read_selected`'s unnamed bound is `table_bytes(2^20)` like the named one: the one-entry
  bound hid the layout of any wider table.
- L4: `generation_peak` takes the table the cycle writes (`table_bytes` of the selection's entries,
  plus new names, less dropped ones); its test compares two stores' reservations of one plan.
- The compare driver gives each arm its own build's probes, binding and stores (D152 untouched: no
  check loosened); session 8's Python "main" rows measured the head's binding, stated in the perf note.

- test_reader_metadata's prefix cases go with `validate_reader_metadata_prefix` (decision 6); its two
  field checks (offset 68 nonzero, maximum overrides 0) move to the decoder under a resealed digest,
  so the decoder's own range checks are tested, not only its digest.
- READER_CAPSULE_ARCHITECTURE.md is marked superseded, not built (the capsule extended `.read`); its
  body is left as the proposal it was. Design docs outside the set still name `.read`:
  docs/design/{agent-no-tree-builds,dense-pages,namespace-delivery,reader}.md, docs/dev/docs-site-audit.md
  (decision records; the lead's to touch).

- Step 3's pin: `derived_ids` hashes the layout, so test_agent_store's pinned name moves with layout 4
  (generation-a3a0f029... to generation-3b8e0e8b...): the design's intended change, not a drift.
- The reader tests that hid `.read` to fail an attach hide `.image` (same GenerationUnavailable). The
  race in `values` hides the fifth record after the hook's publish, not before: the GenerationWriter
  recovers its selected generation (`.image` and lease) to publish over it ("managed recovery selection
  changed" otherwise). Its checks are unchanged (t:rev 6, four attaches).
- test_read_counters: an open reads three records, not four (512 bytes either way): tighter.
- `describe` stays (decision 6 corrected in the design): trusted_records.hh and the probe use it.
- test_paged_root_partial_reclaim's generation limit 400 -> 600: 513 cut records (0 to 512) instead of
  321; a capacity, not a check.

- Residency is off by default in `AgentStore::Options` and `DiskStoreOptions`; the managed host turns
  it on. `GenerationWriter` (outside the file set) keeps it off, so reader tests that count a store's
  mappings by path (test_reader_core, test_reader_switch) count the reader's alone.
- `test_table_pages`' older-layout cases changed from `T` (damage) to `L` for short or damaged tables
  holding a layout field: the lead's rule (no per-version shape check) makes them refused-and-refetched,
  not fenced. Not a loosening (D152): each is still refused, by the rule the lead set; the case under
  12 bytes stays damage.
- The F3 test runs each remap under a limit of exactly the pages wired after it, at a pass whose
  peak is the remap: the first version (a publish adding a namespace) let the double-lock mutant pass,
  since the new namespace's files came after `change` and left headroom. The store-level case replaces
  `selected` with nothing more to wire; `change`'s growth is tested on the class directly. Each runs in
  a spawned child so the limit is the process's from its start.
- The core-resident compare's base arm is C3p: the probe's `agent` mode compiles out without
  residency, so before (Detent:a9f59af6) and after run in one exclusive job.
- No reader change for C2 S4's last 27 us: each candidate either fails shared_chain (a loosened
  bound, D152) or rests on the lease instead of the name check `replaced` asserts and closes about
  20 us on half the reads. Measured cause and options in the perf note; the format changes are the
  owner's.
- The step 7 compare's slow-read counts are a lower bound at base (the driver lists at most five a
  run; six base runs fill it).
- Residency is measured as C3p with the store wired, not as the clone C3: wired pages belong to the
  agent's files, and a fresh clone's pages are never the agent's. C3p equals C3 within the A/A
  ("C3's attribution"). The probe wires every file of the store (2.8 MB at S4, 20 MB at S1000).
- Step 7's carry check is the adoption check (device, inode, size by name) run at construction, so
  the bound is the store's own retention: collection removes a segment no current or reader-held
  generation reaches. shared_chain's old assertion (the full segment leaves once the second
  generation is freed) is the step 6 bound the lead's option 1 replaces; the test now asserts the new
  bound (with collection the charge stops growing; an unchanged read after twenty deltas maps nothing
  more), and the mutant without the name check must fail it.

- fork_adoption's check is "no store file mapped after close" with the writer gone, not the baseline
  before the delta: the baseline counted the writer's mappings, which the delta publish changes
  (diagnosis bb1348). Stricter than before (0), not loosened (D152). The parent ends the reader's park
  after the fork so the mutant that does not wait fails rather than hangs.
- 2a reverted on the decision rule (wins beyond the A/A spread, no row regressing): no row won.
- The reader test's runner takes test names so a fails-without reaches its target; the full run is
  unchanged (same order, atfork_refused first), and a failure prints `FAIL <test>: <what>`.
- Every lookup checks a reference's length and key count against its own generation's bounds before
  using a mark (two compares), so a mark set under the donor answers within the adopter's bounds.
- An offered segment whose file changed is opened as an ordinary miss, never refused: the table's
  generation is still valid.
- C3p (page-out) is a measurement cell, not a redefinition of C3: A1's C3 stays the clone; C3p splits
  its cost.

- Lead ruling 3 sequences step 1's code right after its lifecycle table, so the design check of the
  table runs with the quest's review rather than as a stop.
- The carry rule: not `detent_refresh`; same `change` file (device and inode); the entry watches its
  own generation's slot; its sequence loaded before the new table equals `seen`. A failed attach at
  its generation's slot is carried without retrying until its slot moves or `detent_refresh`, as
  reader-core.md already states; before, every refresh retried it.
- Before/after jobs measure the quest head against its base in one exclusive job, four arms a round
  (base, head, head', base'), so each build has its own A/A beside the difference.
- Step 4's probe runs at the quest head: the slow mode is the same at main (the baseline), and the
  probe changes only the probe.

- Release workload: 100K int64 knobs in two shapes, S4 (4 x 25,000, the pinned 100K corpus's shape)
  and S1000 (1,000 x 100); 5M is after release (D193). Written by GenerationWriter, the agent's own
  paged publication.
- The agent serves no local read socket in the release (no listener in src/detent_agent); that path
  is recorded as absent, not measured.
- C3 (eviction) uses a fresh APFS clone per sample: `purge` needs root, and a clone's data is not in
  the page cache under its new vnodes.
- Probes live beside the perf note as docs/perf/last-mile-reads{.sh,.py,-probe.cc,-python.py,-rust.rs}
  (the quest allows probes that change no behaviour to land early); they are outside the named file
  set, which the lead may widen to them. Jobs run at main with the probes from this branch.
- Profile instrument: the marked build also marks `detent get`'s main.cc (main, config, args, open,
  lookup, print) in the job's checkout, restored after the build like first-read-probe.py's marks, and
  dumps marks with absolute times; a hook library (the probe built with LMR_HOOK, inserted with
  DYLD_INSERT_LIBRARIES) gives exec and exit times on the same clock. /usr/bin/true is a platform
  binary (dyld ignores the hook), so it stays an unhooked reference.
- design note: Python is 3.15.2 (what /usr/local/bin/python3 is and the binding was built for), not 3.14.
- Reused: first-read-probe.py's marks (the core's phase profile) and the first-read gate's toolchain
  and build settings. reader_bench and first_read_core do not cover p99.9, C2-C4, the bindings or
  `detent get`, so the probe is new.
