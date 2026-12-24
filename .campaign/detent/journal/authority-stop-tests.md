# authority-stop-tests: journal

State: ready for review (suite rerun 261214-225529-8a95f6)
Quest: .campaign/detent/quests/authority-stop-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 at Detent:492ada24 (code): daemon_stop's precondition counted the wrong name. A1 is done
(261214-202815-b4c9b0; fails without 261214-202822-d88e34) at round 1's code. Round 2 jobs at
9de2b138: A2 x3 261214-213705-6b7ac2; A3 suite 261214-213707-1283ea; A1 x3 rerun 261214-213727-3e0084;
fails-without A1 261214-213744-68bdad, A2 261214-213747-4ec247 (main's 0164e1cf setups).
Results: A2 x3 passed (restart reported 'authority stopped before a leader was elected');
A1 x3 passed; A1 fails-without failed as intended. Suite 261214-213707-1283ea: 244/245, only
test_authority_frames_service failed ("frames service invariant at 389", the byte-for-byte frames
check), outside this quest's files and untouched by it. Probes: frames_service x20 at main c4ccd3a0
261214-221947-3253d7 and at the quest head 261214-221949-e40e41; suite rerun 261214-221951-fa21d3.
Round 2 close: A2 fails-without 261214-213747-4ec247 failed as intended ("a runtime failure did not
reach the parent (status 0)"). frames_service x20 passed alone at main (261214-221947-3253d7) and at
head (261214-221949-e40e41); the suite rerun 261214-221951-fa21d3 failed again only on it (line 389).
agent-residency-cap's suite 261214-192632-93df7a (942d5c4d) failed on the same invariant: a
load-sensitive flake outside this quest, not caused by it (this quest changes only two test files
that do not build into it). Lead (frames_service is a hunt row, a separate quest takes it; do not investigate): main-suite probe
261214-225522-fc944b cancelled; the lead reran the suite as 261214-225529-8a95f6.

Round 1 jobs at Detent:5e0a6ce3: A2 261214-202819-578b39 failed on the setup's own check, "the first
start left 1 journal data files: journal-0000000000000001" (plus manifest, owner.lock): the glob
`generation-*` matched nothing and stayed literal. At journal:496f8be a version 1 frontier's data file
is `journal-<16 hex>` (`generation_name`), version 2's `generation-<32 hex>`; the authority's is
version 1. Suite 261214-201730-b5f375 failed only on daemon_stop. A2 fails-without at main's chmod 500
setup 261214-202825-21962a failed as intended.

## Cause (both preconditions, not authority behavior)

- The owned journal's append is one barrier (journal:d2f0907, docs/mechanisms/append.md at
  journal:496f8be): batch writes and one `SyncData`, no manifest create/rename/directory sync. An
  owned journal has no close write (`Journal::close` is shared-only).
- restart_wake: main's round 0 line (job 261214-190514-cb24c6) shows the stop's syncs are only the
  persist's first (101 ms after blocks), 0 delayed after it: the guard counted the persist's manifest
  and directory syncs, which no longer exist. The stop still waits for the write's one barrier.
- daemon_stop: `chmod 500` on the data dir stopped failing because recovery and the election's append
  write only inside the existing data file (no rename, no new file). A directory that cannot gain
  entries is not a fault for the authority until it needs a new file: not a product bug.

## Next

1. Lead: read suite rerun 261214-225529-8a95f6 for A3.

## Blocked on

Nothing (frames_service is the lead's hunt row). Kept for the record:
- A3's suite failed only on test_authority_frames_service ("frames service invariant at 389",
  byte-for-byte frames vs oracle) under suite load: 2 of 2 suites here, and agent-residency-cap's
  261214-192632-93df7a; passes x20 alone at main and head. Outside this file set. Options: waive A3's
  suite on it (`land --waive 261214-221951-fa21d3`), or a quest to fix the flake. Recommend the waive
  now (main is red on daemon_stop/restart_wake, which this fixes) plus a flake quest.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261214-213727-3e0084; fails without: 261214-213744-68bdad |
| A2 | 261214-213705-6b7ac2; fails without: 261214-213747-4ec247 |
| A3 | 261214-225529-8a95f6 (lead's rerun, pending) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

Answer to the lead's round-2 message: table set; ids corrected to what the tool accepts at the
head. A1 b4c9b0/d88e34 ran round 1's code (cleared by 492ada24's change to the build), so A1 is the
rerun 3e0084 and fails-without 68bdad at this head. 3253d7/e40e41 are the frames_service x20 probes,
not A2: A2 is daemon_stop x3 6b7ac2, fails without 4ec247. Other jobs examined: 1283ea and fa21d3
(suites, frames_service only), 3253d7, e40e41 (probes, passed), fc944b (cancelled).

## Rulings I made

- restart_wake: round 0's persist sync (the one that takes block stage 1) is held in the sync hook
  until `begin_shutdown` returned (`stop_begun`), then counted and delayed 250 ms: the write's whole
  barrier runs within the stop. The guard (`sync_lagged == stop_lagged`) is unchanged.
- daemon_stop: the fault is RLIMIT_FSIZE at the journal data file's size with SIGXFSZ ignored (set by
  the python exec wrapper the script already uses), replacing `chmod 500`. Recovery rewrites only
  within the file; the election's append grows it and fails with EFBIG, so the worker fences in the
  leader wait. docs/mechanisms/server-composition.md row T8 says "a read-only directory": outside
  this quest's file set, for the lead.
- daemon_stop round 2: the data file is matched by both of the journal's names under nullglob, and
  exactly one is still required (D152: the check is kept, it counted the wrong name). The journal
  truncates its data file to the frontier at close and never preallocates it (only turn_log does,
  unused here), so the election's append must grow it past the limit.
