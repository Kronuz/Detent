# journal-reopen-after-restore: journal

State: waiting on jobs 261216-193359-7ac274 261216-193403-c14621 261216-193407-1060a0 261216-193411-a0111e 261216-193415-395b35
Quest: .campaign/detent/quests/journal-reopen-after-restore.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-16 round 1: fix at journal:d6c48ea. `recover_shared` reads the entry, admits, takes the
  owner lock, restores, and only then `reopen_group`s (restore reads nothing reopen sets up: PrefixIO's
  owner lock is a no-op and artifacts open by name, not through the view's range scan). Test
  `journal_shared_store_test reopen_judged` (ctest journal_shared_store_reopen_judged): restore /
  admit / hard-state refusals, entry by value + files byte-identical after refusal, vs a twin disk
  after group 9's table commit and after a host restart; then an accepting recovery (A4). Mutant
  `reopen-before-restore`. Doc: docs/mechanisms/compatibility.md "Admission". Probes 261216-191539-64eb9b
  (build+run), 261216-191540-11a35b (mutant).
- 2026-12-16 probe 261216-191539-64eb9b failed on setup: `recover_group` appended (reserve_append)
  before the recovered Store's inventory scan, so `ready()` threw "storage inventory not ready" and
  each case's last steps never ran. Fix journal:cf89a67 (scan inventory after recovery; no check
  loosened). Merged journal main fa01cde (journal:87b0dfa, CHANGELOG conflict resolved, both entries
  kept). Probe 261216-192029-bc3f2d at 87b0dfa: `reopen_judged: 42 checks, 0 failures` (14 per kind).
  The earlier mutant run 261216-191540-11a35b killed on non-setup lines ("restore: the refusal leaves
  the table entry closed" and 5 more); re-proved at head by the A3 job.
- 2026-12-16 State ready for review at journal:87b0dfa; pushed the quest branch; gate jobs A1-A5 above.
- 2026-12-16 msg (lead): A5 suite 261216-192234-e69bc8 failed at 87b0dfa: reopen_judged aborted
  under ctest ("mutex lock failed: Invalid argument"). Repro 261216-193109-1e95e5 (aborts 3/3 run
  directly from .scratch/build; passed once under ctest: flaky). Backtrace 261216-193205-5d2487:
  ~StoreAppend -> ~Journal -> ~Hold -> Host::unhold on a destroyed Host, at reopen_judged's end.
  Cause: the test kept the b1 append handle past `store.reset(); host.reset();`, so its Journal
  outlived its Host (journal.h: "the host outlives the journal"); use-after-free, so it passes or
  aborts by memory layout. Fix journal:9e507b4 (test only): the handle is scoped to its host.
  Class: every Journal on a host (Store, append or publication handle) ends before that host.
  Sites: setup host, refused host, twin, restarted twin, reopening host (the bug), last host; each
  now ends through `end_host`, which checks by value that `Host::holding` is false for groups 7, 9
  (and leaks rather than destroys a held host). create_other's and the refusal's Stores end inside
  their scope before any host end. A correctness review was running at 87b0dfa: re-point it to
  journal:9e507b4 (diff 87b0dfa..9e507b4 is test/shared_store_test.cc only).

## Next

1. Read the A1-A5 gate jobs at journal:9e507b4; fill the Evidence table from `campaign brief`.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | <261216-193359-7ac274>; fails without: <261216-193403-c14621> (BASE=journal@fa01cde's journal.h) |
| A2 | <261216-193359-7ac274> |
| A3 | <261216-193411-a0111e> |
| A4 | <261216-193359-7ac274> |
| A5 | <suite 261216-193415-395b35>; host-lifetime fix fails without: <261216-193407-1060a0> (b1 handle unscoped) |

All at journal:9e507b4. Superseded at 87b0dfa: 261216-192029-bc3f2d, 261216-192228-a97106 and
261216-192231-846eda passed (A3 killed on six restore FAILs); suite 261216-192234-e69bc8 failed
(the host-lifetime use-after-free, Doing above); probes 261216-193109-1e95e5, 261216-193205-5d2487.
- Examined: 261216-191539-64eb9b failed (test setup, fixed in cf89a67); 261216-191540-11a35b
  (mutant at d6c48ea, KILLED on the same restore lines) superseded by 261216-192231-846eda.
- `brief` flags bench/completion_bench.cc, test/completion_test.cc, test/linux_completion_test.cc as
  outside the file set: they come from merging journal main fa01cde (the pin bump); the local
  `main` ref of ../journal is still 496f8be. `git diff origin/main..HEAD` touches only the set.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Test lives in test/shared_store_test.cc (own `main` arg `reopen_judged`), not journal_reopen_test.cc:
  journal_test's case list (test/journal_test.cc, journal_support.h) is outside the file set.
- "Files byte-identical after another group's table commit / restart" is checked against a twin
  disk (snapshot taken before the refusal) that ran the same steps with no refused recovery.
- The invariant is stated once, in docs/mechanisms/compatibility.md's Admission bullet; journal.h's
  comment points there.
