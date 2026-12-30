# namespace-s9-image-writer: journal

State: waiting on jobs 261230-012813-6111c7 (suite), 261230-012815-22f44f (10K), 261230-012817-09f43d (fails-without), 261230-012804-93a01c (P2 probe); CI on push
Quest: .campaign/detent/quests/namespace-s9-image-writer.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-29 Writer `write_seeded_image` (`src/detent_local/seeded_image.cc`: W6 body -> FrameInput -> PagedSnapshotPlanBuilder with no base, as coordinator.cc's records full copy -> one FreshEmpty DiskStore cycle, recover, confirm -> `owner.lock` and each `.lease` unlinked -> chown when the uid differs) and test `test_local_seeded_image` (two writer runs, the second a child process, vs an agent build one namespace per cycle under the agent's default limits; A4 contents; reader core bare and with leases; refusals) and `docs/mechanisms/seeded-image.md` written at `04f38085`. Nothing compiled yet: the machine's queue held every job.
- Iteration job 261229-195057-5ff716 (queued, untagged) builds the test and prints this platform's digests between DIGESTS-BEGIN/END. CI run 52657730839 (pushed `04f38085`) runs the suite on Linux and macOS; `test_local_seeded_image` fails there by design (no digest file yet) and prints each platform's digests in its failure message.
- Unverified claim in the doc and test: the reader core on a bare image answers DETENT_UNAVAILABLE (PreparedReader::attach needs the `.lease`, `src/detent_local/prepared_reader.cc:81-84`). The lead ruled A4 this way (Detent:cfb4d6b7); the job proves it.
- CI 52657730839 at `04f38085`: everything compiles on GCC and clang (Linux x86_64 gcc/clang, arm64 gcc); `test_local_seeded_image` failed at once, "seeded image directory: No such file or directory": `run()` never created its case directory. Fixed at `82b49c7d` (plus a GCC -Wformat-truncation buffer). Iteration jobs 261229-195057-5ff716, 261229-200952-a7191d and 261229-203717-620648 never started (queue) and were cancelled as superseded.
- CI 52660518668 at `82b49c7d`: 1x10000 passed T6 and A4 (bare reader UNAVAILABLE, leased reader every key); 10 namespaces threw "invalid directory update": the fixture's directory cursor (position 7) cannot hold 10 entries from 0. Fixed at `010fc582` (position 64).
- CI 52664308948 at `010fc582`: Linux x86_64 gcc, x86_64 clang and arm64 gcc pass both cases (4 and 40 files equal across two writer runs and the agent's build) and print the same 44 digest lines (one SHA-256 of the three blocks: 7f8ea6905e8bd63a...). Committed as `tests/detent_local/seeded_image.sha256` at `61e6fcf0`; macOS reproduces it in the suite job and the CI macOS legs.
- Mutants built from `61e6fcf0`: ordinal-1 27c99947, random-generation-id 5b61de14, stray-lease 4fd90e16.
- Round at `61e6fcf0`'s code: suite 261229-205010-51b449 passed on macOS arm64 (271 of 271, `test_local_seeded_image` with the committed digests). The 10K ctest at head 261229-205028-5029a8 passed. Each fails-without failed the test for its own reason: ordinal-1 "build ordinal 0 for ns01" (32e8df), random-generation-id "two writer runs: generation-30f1...image only on one side" (ae130d), stray-lease "a name outside the store layout: generation-1db0...lease" (a8da3b). The 5M job 261229-214731-8688ad passed in 233 s: 248 files (1 x 5,000,000) and 280 files (10 x 500,000) equal across two writer runs and the agent's build.
- 5M job 261229-205026-257686 interrupted, and the lead's rerun 261229-215916-53fe28 failed its build: `--cwd` inside the build directory makes the runner start `--build` there too (CMake "does not contain CMakeLists.txt"). Not code failures; 8688ad replaces both. Reported to campaign-v3 as msg-745.
- CI 52666103069 at `61402f61`: green on every leg; Linux x86_64 gcc, x86_64 clang, arm64 gcc and macOS x86_64, arm64 each pass `test_local_seeded_image` against `tests/detent_local/seeded_image.sha256`.

- Fix round at `e0a9c47c` (review CHANGES at 61e6fcf0): F1 uid dropped (lchown path and its refusal test removed; doc: ownership for another account is S9.3's). F2 owner.lock is now the last step (lease removals, layout check, then owner.lock; the hook `SeededImageTesting::install` throws before each of those steps; any throw earlier leaves owner.lock beside selected, so nothing adoptable); test `failed_writes` checks each step (4 faults with 2 namespaces). N3: selected and change join the two-writer-run comparison (the agent comparison excludes them); the digest file needs regenerating (its 44 lines gain selected/change: 4 x 2... run prints them).
- CORRECTION: `e0a9c47c` lacked the test's `failed_writes` (the edit did not apply); job 261229-224913-372c29 failed to build for it. `aeb2e9c1` adds it. Iteration job 261229-233914-beb31a (build + `--write-digests`, prints between DIGESTS-BEGIN/END) at `aeb2e9c1` has queued for hours behind other quests' holds.

- Digests regenerated from beb31a (48 lines: selected and change added) at `00446420`. Mutant (owner.lock first, hooks kept) 2a8fd6a7, branch mutant-lock-first. Fixed-head round jobs: suite 261230-012813-6111c7, 10K 261230-012815-22f44f, fails-without 261230-012817-09f43d, reviewer's P2 probe 261230-012804-93a01c (script stray-during-write.sh, must exit 0). Classes: F2 invariant 'a failed write leaves no adoptable image', sites: each lease removal, layout check, owner.lock removal (one fault each, `failed_writes`); F1 removed.

## Next

1. When beb31a runs: put its printed digests in `tests/detent_local/seeded_image.sha256`, commit; mutant commit restoring the old order (owner.lock removed first; hook calls kept before each removal) for the fails-without; submit suite, 10K ctest, fails-without, the reviewer's P2 probe (`.scratch/detent/review-namespace-s9-image-writer/stray-during-write.sh`, 261229-220546-3a22ed's) at the fixed head; push, CI.
2. The test currently fails against the old digest file by design until step 1.

## Blocked on

Nothing (machine queue only). A4's reader clause: answered by the lead (Detent:cfb4d6b7, quest file A4 reads through the lease): the bare image answers DETENT_UNAVAILABLE; the image plus one empty `.lease` per entry answers every key. The test checks both (`check_reads`), as option 1 proposed.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/mechanisms/seeded-image.md`: "What an image holds" (names, ordinal 0, no `owner.lock` or `.lease`, owner and mode), "T6: identity" with its two exclusions, "What S9.2's adoption relies on" (trigger "no `owner.lock`", D211; leases; ordinal 0; owners; catch-up) |
| A2 | 261229-205010-51b449, 261229-214731-8688ad |
| A3 | CI green at 61402f610711 (run 52666103069; all five platform legs pass the digest check) |
| A4 | 261229-205010-51b449 |
| A5 | 261229-205028-5029a8; fails without: 261229-205031-32e8df, 261229-205033-ae130d, 261229-205035-a8da3b |
| A6 | 261229-205010-51b449; CI green at 61402f610711 |

Other jobs examined: 261229-205026-257686 (interrupted) and 261229-215916-53fe28 (build failed on the `--cwd` quirk), both replaced by 261229-214731-8688ad. Iteration jobs 261229-192225-78fc57, 261229-192756-342111, 261229-195057-5ff716, 261229-200939-bdc463, 261229-200952-a7191d, 261229-203717-620648: cancelled, never started.

## Result

`detent::local::write_seeded_image` (`include/detent_local/seeded_image.hh`, `src/detent_local/seeded_image.cc`, library `detent::seeded_image`) writes a seeded store image from a W6 session body of full-copy frames: PagedSnapshotPlanBuilder with no base, one FreshEmpty DiskStore cycle, recovery and confirm, then `owner.lock` and each `.lease` unlinked and files chowned to the requested uid. Agent, reader, CLI and layout are unchanged. `test_local_seeded_image` proves T6 (every generation and segment file equal across two writer runs, the second in a child process, and an agent's one-namespace-per-cycle build) at 10K and 5M keys in 1 and 10 namespaces, and the committed `tests/detent_local/seeded_image.sha256` (44 lines) reproduces on Linux x86_64 gcc and clang, Linux arm64 gcc, and macOS x86_64 and arm64. A4: a reader on the bare image answers DETENT_UNAVAILABLE; with one empty `.lease` per entry it answers every key by value. How it works: `docs/mechanisms/seeded-image.md`. Open: S9.2 adoption, S9.3 the CLI, and the owner decisions the quest file lists.

## Rulings I made

1. Input is a W6 session body (the bytes a response carries, what `--frames FILE` will hold); only FullCopy frames with after 0, others refused.
2. One publication cycle for every namespace (one response, as the coordinator), so `selected` is at sequence 1.
3. The writer runs the real FreshEmpty DiskStore and then unlinks `owner.lock` and each `.lease`, rather than writing files itself: the bytes are the agent's by construction and no layout code is duplicated.
4. File mode default 0644 (the agent's `--system` default); directory 0700 plus the read/search bits the file mode grants.
5. T6 excludes `selected` and `change` besides `.lease` and `owner.lock`: their sequence and words count cycles (the agent test publishes one namespace per cycle).
6. The test's second writer run is a child process, so a per-process salt cannot pass as identity.
