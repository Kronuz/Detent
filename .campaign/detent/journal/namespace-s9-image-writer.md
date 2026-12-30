# namespace-s9-image-writer: journal

State: ready for review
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

## Next

1. Read iteration job 261229-200952-a7191d's log (macOS digests between DIGESTS-BEGIN/END) and CI at `82b49c7d` (Linux digests in `test_local_seeded_image`'s failure message). Fix what they show.
2. Commit `tests/detent_local/seeded_image.sha256` once macOS and Linux print the same lines (A3).
3. Mutants: `python3 .scratch/s9-image/mutants.py <worktree>` builds `refs/mutants/namespace-s9-image-writer/{ordinal-1,random-generation-id,stray-lease}` from HEAD (re-run after the last code commit).
4. Round: commit State ready for review; suite job `--for A2,A4,A6`; 5M job `test_local_seeded_image --keys 5000000` light `--for A2` (no `--digests`); three `--fails-without --for A5 --commit refs/mutants/...` jobs running the 10K test; push for CI (A3, A6); State waiting on jobs.

## Blocked on

Nothing. A4's reader clause: answered by the lead (Detent:cfb4d6b7, quest file A4 reads through the lease): the bare image answers DETENT_UNAVAILABLE; the image plus one empty `.lease` per entry answers every key. The test checks both (`check_reads`), as option 1 proposed.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. Input is a W6 session body (the bytes a response carries, what `--frames FILE` will hold); only FullCopy frames with after 0, others refused.
2. One publication cycle for every namespace (one response, as the coordinator), so `selected` is at sequence 1.
3. The writer runs the real FreshEmpty DiskStore and then unlinks `owner.lock` and each `.lease`, rather than writing files itself: the bytes are the agent's by construction and no layout code is duplicated.
4. File mode default 0644 (the agent's `--system` default); directory 0700 plus the read/search bits the file mode grants.
5. T6 excludes `selected` and `change` besides `.lease` and `owner.lock`: their sequence and words count cycles (the agent test publishes one namespace per cycle).
6. The test's second writer run is a child process, so a per-process salt cannot pass as identity.
