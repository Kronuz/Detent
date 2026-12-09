# agent-no-tree-builds review: correctness

Commit: Detent:368bb1cf4829f01451375464923922bc40f39892
Verdict: CHANGES
Date: 2026-12-08

The code is right on every path I read: every page or pack the agent composes runs inside one
`build()` job with its site fixed at submission, the counts are written and read on the one owner
thread, and D9 returns unchanged only when every row equals the base's. One blocking gap: mutant 2
does not prove D2's invariant is live, because the relay boot's own `built == 0` check catches it
first. Most of the round's evidence is still queued (see Not run).

## Evidence I relied on

- `261208-144126-c9552c` (done, read whole): the snapshot-plan test at the D9 mutant
  (`mutant/agent-no-tree-builds-d9-r4`, Detent:fdda799e, head with main's two plan files) fails
  with `FAIL snapshot plan invariant at 151`, which is `check(unchanged.unchanged() && built_bytes()
  == built)`: the one D9 claim, nothing before it. C2b's fails-without holds.
- `261208-144103-b53a9b` (pins at 368bb1cf, exit 0) and `261208-144150-778bab` (B8 table step,
  exit 0, no FAIL line).

## What I checked myself

Q1, every build through a counted site. Page digests and pack checksums are counted as builds in
exactly two places, `paged_packer.cc:560` and `paged_segment_builder.cc:100`. Their callers in the
agent process are the snapshot encoder, the delta finalizer, compaction and the transfer plan's
finalizer, and each runs only inside a `build()` lambda: `coordinator.cc:466` (pages full copy),
`:491` (records full copy), `:515` (records delta), `:539` (pages delta) and `:788` (compaction).
`recover()` (`:330`), scrub (`:876`, `:894`) and the store's disk work (`:954`) share the worker
but compose nothing. `page_copy.cc` and `paged_canonical_copy.cc` are relay code. The `selected`
table is counted at its one encoder call (`agent_store.cc:468-480`). D9's walk reads base pages and
hashes nothing to build.

Q2, site and bytes under retry, cancel and coalescing. Each `build()` call counts once, at the site
in its own argument, after `settle` returns or throws. `settle` terminates if the job is not ready
(`coordinator.cc:313-314`), so no job is counted before its bytes are final. A retry is a new job and
counts again, as D2 defines. A posted job is never cancelled. Nothing coalesces: one frame is one
job. Frames and compaction both run in `candidate_loop` (`:685`, `:1043`), so at most one build job
is in flight and the single `worker_pending` flag covers it. `diagnostic.builds` is written in
`count_build` and read by `Coordinator::status()` (`:1301`); its only callers are
`managed_host.cc:41` and `:133`, on the one-thread `io_context` (`managed_host.cc:190`). That is
the coordinator's owner scheduler, so reads and writes are on one thread. The worker's relaxed
counter increments happen before `worker_done` is posted, so the owner's read after `settle` sees
them. The task library resumes a finished `settle` inline on the same scheduler
(`task/coroutine.hh:47-55`), so the monitor cannot run between `worker_pending = false` and
`count_build`.

Q3, D9. Same as main, the walk runs only when the copy's cursor equals the base's and the copy is
not a repair (main's `Maintenance` intent). It compares the profile, both counts, each namespace
(name, revision), each record (namespace, key, revision, default, rollout percentage, rollout value,
override count) and each override (group, value). That is every field of the paged `Definition`
and namespace leaf (`paged_snapshot_builder.cc:139-150`). Row order matches: the decoder enforces
(namespace index, key) order (`protocol.cc:408-410`), and `encode_definition_key` ends the
namespace with a 0 byte (`paged_layout.cc:93-101`), so the trie walks rows in that order. The base
`StateCursor` is built inside the job from the `RecoveredGeneration` captured at submission. That
generation is immutable, and the selection cannot move before the job ends because publication
runs in the same loop. So the walk has no stale cursor. The plan reuses no pages: on equality it
publishes nothing. Probe `261208-145006-f69fba` (head) against `261208-145008-31281d` (the D9
mutant, main's encode-first order) runs both over every single-bit or single-byte mutation of the
fixture that still decodes. It prints each outcome (unchanged, plan intent, refused) so the two
can be diffed. It also runs mutant 2's packer snippet alone. Script:
`.scratch/detent/review-agent-no-tree-builds-correctness/probe.sh` (with `probe_d9.cc`) in the
quest worktree. Both jobs are still queued behind another campaign's strict and exclusive holds,
so they have no result. When they finish, diff the outcome column of the two `probe.txt` files
(the `built` column differs by design). Any other difference makes D9 a blocking defect. The
`mutant2 snippet` line shows whether the snippet composes bytes without throwing. If it throws,
the relayed agent falls back to records and mutant 2 proves nothing about the sites.

Q4, values and mutants. C2b checks values: 0 build bytes across the unchanged plan, and
`table_bytes` equal to the file's size. C2's invariant is an equality on bytes, and the relay boot
checks `built == 0`. The other phase checks are `> 0` or counts. The relay-root-forced mutant
breaks one claim: the relay boot's `records_full_copy == 0`. The invariant still holds there,
since records builds are counted. The D9 mutant breaks one claim (line 151 above). Mutant 2
breaks two at once (F1).

## Findings

| ID | Blocking | Kind | Where | Finding | Fix |
|---|---|---|---|---|---|
| F1 | yes | gap | `tests/detent_system/mutants/agent-build-outside-sites.patch`; `run_agent_build_sites.py:180-190` | Mutant 2 packs its page in the relay boot's pages-full-copy job. There the boot predicate's `b.built == 0` fails as well as `holds()`, so fails-without `583d89` passes even if `Builds.holds()` were vacuous. No job shows D2's invariant catching a build outside the sites in a phase where builds are expected (steady, pages delta, compaction, restart), and A3's exactness rests on it there. | Move the snippet into the pages-delta job (`coordinator.cc:539-569`). The pages-delta phase's predicate checks counts only, so `holds()` is the one check that can fail. Rerun the fails-without job and confirm its FAIL line names `relayed-0 pages delta`. |
| F2 | no | gap | `run_agent_build_sites.py:102` | `plans`, `unchanged` and `failed` are parsed and discarded. D2 says they sum to the sites' counts, and no test reads them. | In `holds()`, add `plans + unchanged + failed == sum of every site's count`. |
| F3 | no | nit | `src/detent_local/agent_store.cc:479-480` | The table is counted as made durable before `replace`, so a failed rename counts a table that was never installed. The store fences on that error anyway. | Count after `rename table`, or leave it. |

## Not run

- Still queued at this writing, so not read: suite `261208-144103-868ba7`, C2 `261208-144111-72d898`,
  its fails-without jobs `261208-144112-5639cf` (relay-root-forced) and `261208-144114-583d89`
  (mutant 2), C2b plain `261208-144123-653272`, and A1's reruns `d92b47`, `db395b`, `ec6ac8`,
  `bc586d` and `af07d5` (all `261208-144…`). `778bab` passed. A2 and A3 have no passing run at this
  code until `72d898` and `653272` pass.
- My probes `261208-145006-f69fba` and `261208-145008-31281d` are queued (see Q3).
- C3's A/B arms `261208-144331-6c37fc` (main) and `261208-144338-9bb206` (head) both failed in
  the harness (`FAIL ab run 1: ab_probe.py exited non-zero`), on main as well as head. That is
  A4's harness, outside this lens.
- CI at cc8bb26e is still running.
- Not checked: A1's completeness for structures outside `count_build_hash` (the design review's
  scope), sanitizers (CI's), and TSan on the build counters. The counters are single-threaded by
  construction, as Q2 shows.
