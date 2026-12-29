# hunt-rotate-stream-both review: correctness

Commit: 9bbe4424d72a7c18b350764d967f4980869c8038
Verdict: APPROVE
Date: 2026-12-27

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- 261227-093625-ef15cd (9bbe442): crossed_rotation 0 of 10 failed; links_test 15 cases pass.
- 261227-093629-aa1421 (8cdbbb5, the test with main's links.h): crossed_rotation fails 10 of 10,
  "established 2 and 1, refused 0 and 1, node 1's links failed 1". 8cdbbb5 and 9bbe442 differ in
  code only by the 5-line fix, so this is a real fails-without. The tool counts it stale because
  links.h changed: the lead still needs a mutant job at 9bbe442 for A1 and A2 (F4).
- 261227-093633-f17440: suite at 9bbe442, exit 0 (A3).
- Branch CI at 9bbe442 was still running when I wrote this. I did not read its result.

## What I checked myself

Scripts: `.scratch/detent/review-hunt-rotate-stream-both-correctness/` (`probe.sh` patches
`probes.cc` into links_test, builds it and restores the file). Two probes, each run 5 times, built
the same way as crossed_rotation. Node 2's dial offers its hello, node 1 holds its accept of it, and
node 1's dial crosses it and links at node 2:

- `review_after_adopt`: node 1's link counts at node 2's adopt. Node 2 then rotates and moves it
  (`reload(..., true)`, then close, as `rotate_links` does) before node 1 answers node 2's hello.
- `review_lower_moved`: node 1's own dial began before node 1's rotating reload. It counts at
  node 2 and moves at once at node 1 (the journal's "residual").

Jobs 261227-105223-f89325 (9bbe442) and 261227-105224-6106f9 (c3d8383, main): 10 of 10 runs fail at
both commits, each with the quest's signature: "node 2's lost; established 2 and 1, refused 0 and
1, failed 1 and 0". The fix neither causes nor fixes these failures.

Risks, as named:

1. An `offered` hello is never stranded. It is set only in `offer()` (links.h:227) and cleared on
   success (:245) and unconditionally when `offer()` ends (:257-258). `offer()` always ends: the
   hello deadline (:232), `stop()` aborting `live_` (:471-472), `unroute` and an unverified
   `reload` aborting every link in `links_of` (:150-151, :160-164), which includes `offered`
   (:499). A dial left out by the new branch only waits up to its handshake deadline. While it
   waits, `connect()` dials nothing new on the lane (:193); the dial itself is the replacement.
2. The tie-break outside a rotation is unchanged. `since.rotation != rotations_` holds only when a
   rotating reload ran after the accept began, and `rotations_` only grows. The new check is the
   same predicate `established()` uses to move a link (host_transport_links.h:70, via
   `reserve`'s `link->rotation`, links.h:574). Between them, `write_hello` does not suspend on a
   fresh connection: `flush` returns after one `SSL_write` (connection.h:255-273). The two cannot
   disagree within one adopt. The fix adds no double link and no outcome with no link. The moved
   row ends with 2 links at both ends, one of them moving, which is the documented "at most three
   per rotation pair". A rotation that arrives after the adopt still loses the link, at main and
   at the fix (F1).
3. crossed_rotation is deterministic. Node 1's check holds only its first check of boot 'b', and
   the test waits for `holding` before node 1 offers. It passed and failed 10 of 10 the expected
   way. Values: it asserts both dials' outcomes, established at both ends, node 1's failed count
   and `same_link`. It does not count node 2's failed links or assert the refused counts (F3).
4. The same class has two more sites, both on main (F1, F2). host_transport.h and
   host_transport_links.h have no other flag a peer's answer should decide. `established()`
   resetting `lost_since`/`confirm_until` on a moved link is local state.
5. The docs match the code and are in present tense. The new text is scoped to "such a moved
   link", which is accurate. Rule 3's older sentence "Both ends reach the same answer from the
   same two facts" is false in F1 and F2 (F5).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | main | A rotation at the higher node after its adopt moves the link that cleared its own dial's `offered`. The lower node, whose link then stops counting, accepts the higher node's dial, and the higher node refuses that accept and aborts it (links.h:398-399, then :242). The result: no link at the higher node and a failed link at the lower one. This is the lead's "third rotation mid-settle". | probe `review_after_adopt`, jobs 261227-105223-f89325 and 261227-105224-6106f9, 5 of 5 at each | Hunt candidate. One option is a dialer-side rule at links.h:242: take an accepting reply when this host holds no lane link that counts, waiting like D3 for a held one to stop. That would close F1, F2 and the fixed site with one mechanism. The other is the hello change the journal names. The owner decides. | both ends of a hello exchange reach the same answer; no end aborts a link the other started | "" |
| F2 | no | defect | main | The journal's residual, now shown by a run. The lower node's own dial began before its rotating reload, counts at the higher node (which clears `offered`) and moves at once at the lower node. The lower node then accepts the higher node's dial, which is refused and aborted. | probe `review_lower_moved`, same jobs, 5 of 5 at each | same as F1 | same | "" |
| F3 | no | nit | this branch | crossed_rotation counts failed links only at node 1 and only prints the refused counts. Asserting node 2's failed count is 0 and the refused counts (0/0 when moved, 1/1 when it counts) would check both ends by value. | links_test.cc:756, :785-786 | add `two.links->on_ended` and assert `s1.refused`, `s2.refused` | values, not counts | "" |
| F4 | no | gap | this branch | The A1/A2 fails-without (261227-093629-aa1421, 8cdbbb5) no longer counts at 9bbe442 because links.h changed. Its result is sound, but `land` will want it re-run. | `campaign status hunt-rotate-stream-both` | submit a mutant of 9bbe442 that reverts links.h:398's condition, `--for A1,A2 --fails-without` | evidence at head | "" |
| F5 | no | nit | main | host-connection.md rule 3, "Both ends reach the same answer from the same two facts", is false when a link stops counting between the two answers (F1, F2). | docs/mechanisms/host-connection.md:126-127 | state the limit, or drop it once F1/F2 are fixed | same as F1 | "" |

Hunt candidates for the lead: F1 and F2 (one row, one mechanism), with the probes as their
fails-without tests.

## Not run

- Branch CI at 9bbe442: still running at this write; I did not read it.
- F1 and F2 through HostTransport (rotate_test): the probes stand in for `rotate_links` with
  `close()`, as crossed_rotation does. I did not check whether `start_drain`'s Drain path gives the
  same result.
- Under a sanitizer: the probes ran in RelWithDebInfo only.
- Session title: I ran as a subagent, not as my own session.
