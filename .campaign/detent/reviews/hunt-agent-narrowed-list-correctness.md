# hunt-agent-narrowed-list review: correctness

Commit: aaa5f0663b049c88b091f7f7773571a17c180737
Verdict: CHANGES
Date: 2027-01-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- 270101-022846-34f3d1 (A1, the F32 test passes at 121477f8, same code as aaa5f066).
- 270101-022916-0f86f6 (A1 fails-without at mutant c89f2d70, `note_published` inserting every
  selected name: "timed out waiting for b dropped").
- 270101-024204-53b34a (A2, the 7 coordinator tests at 01f40359, same code as aaa5f066).
- CI (A3) is still running at 1850dd77; every commit after aaa5f066 touches only the journal.

## What I checked myself

Scripts: `.scratch/detent/review-hunt-agent-narrowed-list-correctness/` (`mutate.py` makes each
named edit, `run.sh PROBE_DIR CASE...` builds and runs `test_namespace_coordinator` per case on a
clean tree at the job's commit).

- 270101-025733-2303b6: each of the guards this commit added, removed alone, against the F32 test
  as committed. `idle` (no drop on an idle response) FAIL ("timed out waiting for b dropped ...
  namespaces a@6 b@9"), so the idle path is covered. `repair` PASS, `reconcile` PASS, `compact`
  PASS: the test reaches none of those three sites.
- 270101-025734-d8cff9: `last` is F32 with the kept name sorting after the dropped one (a renamed
  to m: list {b, m} narrowed to {m}). PASS at the fix; `last+compact` FAIL ("timed out waiting for
  b dropped ... namespaces b@9 m@6"). `failed` is F32 with b's `.live` removed before the narrowed
  restart, so b fails startup verification: FAIL at the fix and at `failed+repair` alike, at
  `check(unavailable(narrow_root, limits, "b"))`: a reader still opens b (F2).

Risks from the prompt, answered:

1. A listed name never leaves: `follows()` (coordinator.cc:174-177) reads the configuration, the
   constructor seeds `followed` with every listed name (:218-219), and `following()` still asks every
   listed name (:631). A listed name not yet published stays followed and is fetched (F32's `late`
   block, A2 job). A listed name the authority drops is erased (:763-764) and re-enters through
   `build_frame`'s `followed[name]` (:470) when it is re-added, as on main. `all` is unchanged:
   `follows()` is true, `stores_unfollowed()` is false, and the drop stays under `!options.all`
   (:747). Restart mid-publish: `pending()` names only the last cycle's names (disk_store.cc:400-405),
   so a kept name gets its base (:622-623) as before.
2. The idle drop: an idle response is a 204 with no body (the 204 branches of namespace_session.cc:167 and :215), so
   `apply` on it publishes only the drop. It runs after `following()` has called `note_published`
   in the same iteration on the owner executor, so a listed selected name is already in `followed`.
   It goes through the same `publish` as a frames response: `cancelled()` returns false before
   `begin` (:588-589), teardown is the loop's existing path. Nothing extra publishes: the guard at
   :1097 is false under `all` and once the selection holds only followed names; after the drop
   publishes, `select` erases b (disk_store.cc:113-115), and F32's "a moved" step shows b stays gone.
   D139: `note_published` is unchanged for followed names, and F32 checks the kept descriptor equal
   across the narrowed restart.
3. Sites: `base_of` (:402) runs from `build_frame`/`build_delta` for requested names and from
   `compact`, now guarded. The compact guard is load-bearing: the first compaction check at startup
   picks the first selected name (:786-793), and when that is the dropped name the unguarded
   `followed[name].repair` inserts it and the drop never fires (`last+compact`). F32 keeps the
   first name, so it never reaches that site (F1). The reconcile and repair guards are not
   reachable today (F3). Failed entries are outside the selection, so the drop never sees them (F2).
4. Values: F32 checks the kept name's exact descriptor (test :263), a reader refused on b (:265),
   no frame answered (:264) and `matches` on a. The mutant fails at the wait whose predicate is b's
   absence from the selection, and its status line shows b still selected, so it fails on the
   value, not on a slow run.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | The compact guard (coordinator.cc:793) has no test that fails without it. F32 drops b and keeps a, and the startup compaction check lands on a, so the `compact` mutant passes F32. When the dropped name sorts first, the guard is what lets the drop fire. | 270101-025733-2303b6 (`compact` PASS); 270101-025734-d8cff9 (`last` PASS, `last+compact` FAIL) | Make F32 drop the name that sorts first (`mutate.py`'s `variant_last`: keep m, drop b). Then submit `--fails-without` jobs at the compact mutant and at c89f2d70's note_published mutant. | followed holds only configured names | "" |
| F2 | no | defect | main | A stored name that failed startup verification and is no longer listed is never dropped, and readers keep opening its last generation. `DiskStore` leaves failed entries out of the selection (disk_store.cc:508-511; `fail()` at :419-420), so neither `stores_unfollowed()` (:190-196) nor `apply`'s drop (:747-751) sees them. On main the same name sat in `followed` with `repair` set and was never asked, so the result is the same. It is still the quest's outcome, reached by another path. | 270101-025734-d8cff9 (`failed` and `failed+repair` both FAIL at `check(unavailable(..., "b"))`) | Lead's call. Fold it in: add every `store->failed()` name that `!follows()` to the drop and to `stores_unfollowed()`, which makes the repair guard at :249 load-bearing, with the `failed` variant as its test and fails-without. Or file it as a hunt row. | followed holds only configured names | "" |
| F3 | no | nit | this branch | The reconcile guard (:622) and the repair guard (:249) cannot be reached today. `pending()` names are the cycle's names, which are requested frames or followed compactions. An unlisted `store->failed()` name is never in the selection or in `following()`, so `request_repair` on it only moves a counter. Both mutants pass. | 270101-025733-2303b6 (`repair`, `reconcile` PASS) | Keep them as the one `follows()` shape, or drop them. F2's fold-in gives the repair guard a test. | followed holds only configured names | "" |
| F4 | no | nit | this branch | An idle drop reports phase Building and counts a `diagnostic.responses` (:683, :773), although no response frames arrived. | reading | Leave it, or count drops apart. | diagnostics | "" |

## Not run

- Whether the session decoder refuses a frame for a name the agent did not request. If it does
  not, `build_frame`'s `followed[name]` (:470) would let an authority plant an unlisted name that
  is never dropped. This predates the branch; it is a hunt question, not this quest's.
- No sanitizer or Debug run; CI covers those. No crash-injected restart mid-publish. The reading
  under risk 1 covers that case.
