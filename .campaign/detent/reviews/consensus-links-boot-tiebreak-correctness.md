# consensus-links-boot-tiebreak review: correctness

Commit: consensus:3062ed3931cb2add724b3074943f4fe5cbca0a31 (fix consensus:ecc1e8f, docs consensus:3062ed3)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The code is right on every path I probed. The one blocking finding is in the contract, not the
code: the Xapiand relay misses that the replacement's last `check_boot` call is on the boot being
dropped, and Xapiand's check keeps that call's boot as the peer's.

## Evidence I relied on

- 261201-193211-04d63c (exit 0, at the fix): links_test with all 12 cases; values per A2 row
  (`boot_lapsed` checked 'cbc' then 'cbcc', `boot_kept` 'cc'/'cbc'/'cb', `boot_crossed`
  'cbc'/'cbc'/'bc', with the stats named in the journal); rpc_host `boot-replaced` passed 3 of 3:
  the held call ended 4 = `connection_aborted` on bulk loop 2, and boot_refused was 1.
- 261201-193225-b004c9 (A1 control: links.h at main, exit 134): `Assertion failed: (linked)`,
  "b's dial was REFUSED; node 1 checked boots 'cb'". It fails for the right reason.
- Mutant skip-boot-recheck (consensus:704b3c7 differs from the fix only at links.h's
  `|| !options_.check_boot)` → `|| true)`; I checked with `git diff`):
  - ddc3a1 exit 134: `boot_lapsed` `(linked)` fails, checked 'cb'.
  - e98296 exit 134: `boot_crossed` row 1 fails, checked 'cb'.
  - 071b6e exit 1: `boot-replaced`'s three checks FAILED, B's call 5, boot_refused 0.

  Each is killed by a value assert or a bounded `until` (10 s), never a hang or job timeout.
- 261201-193250-9285aa: the check suite at 3062ed3, exit 0.

## What I checked myself

Scripts are in `.scratch/detent/review-consensus-links-boot-tiebreak-correctness/` (home
checkout). `patch.py` adds `probes.cc` to links_test.cc as new cases, `build.sh` builds them
(asserts on, `-UNDEBUG`) and `run.sh CASE...` runs them. Job **261201-194415-d8bd3a**, at the fix,
exit 0, all five cases:

| Probe | Interleaving forced | Values |
|---|---|---|
| `probe_two_newcomers` | b's re-check of c held; d dials, replaces c; b released | d linked, b refused (reason 0); held 'd', ended 'c', checked 'cbcdc', established 2, refused 1, boot_refused 1. Then 5 redials each of c and b: held 'd', established 2, ended 'c'. No second link, no flap |
| `probe_held_closes` | b's re-check of c held; c retires its link; released | b links; nothing aborted: boot_refused 0, refused 0, established 2, checked 'cbc' |
| `probe_offered_becomes_held` | node 1's own check of c (index 0) and b's re-check (index 2) held; index 0 admits, so node 1's dial links; then c refused, index 2 released | node 1's dial linked with 'c' held; then `wins` sees held == lapsed, aborts it, b links; ended 'c', boot_refused 1, established 2 |
| `probe_refuses_both` | b's re-check held; the check then refuses b and c | b links (its own check passed earlier; a link outlives its answer, as before); c's redial hears 7; checked 'cbcc', boot_refused 2, held 'b' |
| `probe_lanes` | c holds Control and Bulk; b dials Control only | Control held 'b', Bulk held 'c' (N1) |

Answers to the lead's questions:

1. **Races.** In every probe the node ends with exactly one undrained link per lane and no flap
   loop. The re-check's answer is applied against the slot as it stands after the await:
   `wins` at links.h:466-471 and the `find(...) == lapsed` guard at :348. A link that took the
   slot meanwhile wins, and a held link that ended meanwhile is not aborted.
2. **In-flight calls.** Calls on the replaced link end `connection_aborted` (`not_processed` if
   never sent) whichever end comes first:
   - The replaced link's `on_ended` first: `ended` (host_transport.h:1136-1146) runs `close_rpc`.
   - The newcomer's `on_established` first: `open_rpc` (:1449-1451) runs `close_rpc` on the old
     lane; `ended`'s `lane.link != &link` guard then skips it.

   `rpc::Lane::close` (rpc.h:474-493) finishes every call. `boot-replaced` ran only the first
   order (3 of 3); I read the second from the code and did not run it.
3. **`duplicate`.** It is untouched on the wire. `link->local.reason` is the first check's
   result only (links.h:340). `lapsed_boot` uses the second result only as a boolean (:483) and
   sends nothing. The replaced peer gets an abort with no hello, and the dialer's checks send
   nothing. The B33 claim holds for codes, but see F1 for the check's side effect.
4. **A wrong refusal drops a held link with no code.** This is acceptable; see N2.
5. **Tests.** They check values, ordering and stats: logged boot order, refused and boot_refused
   counts, held boot, ended boots, frames, and `heard` codes. The mutant fails for the right
   reason: B is refused and the second check is missing ('cb').

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | gap | Xapiand's `check_boot` stores state: it writes `boots_[peer] = hello.boot` and recomputes the M7 root gate `opens(peer)` on every call (Xapiand cluster `src/cluster/membership_node.cc:331-335`, gate at :362-377 → `root_->pass`). On a replacement, the last call is now the re-check of the **dropped** boot ('cbc'), so the root gate for that node is computed from c (refused) and closes while b is the linked process. b's root frames are dropped until b's next hello. On the next lane, b's Bulk dial re-checks C's Bulk link and ends on c again. The contract relayed for Xapiand (journal "Contract change for Xapiand", host-connection.md "What each peer sees", hello.md "The boot check") says the check may run twice but not that the last call is the replaced boot, and B33's note does not cover it. Reordering in consensus would not fix it: c's refused redial also records c, which is the same flaw Xapiand already has with any refused hello. | 04d63c 'cbc'; d8bd3a 'cbcdc'; Xapiand file:line above | Contract text, no code change. Add to hello.md "The boot check" and to the msg-577 relay: `check_boot` also runs on hellos that never become or stay links, the replaced held one last, so a caller must not keep a check call's boot as the peer's current one; take it from `on_established`'s `Link::remote` instead. The lead relays this to Xapiand's lead before its pin move, naming membership_node.cc:331-335. Test: none in consensus (doc only); Xapiand owns the test for its gate. |
| N1 | no | nit | Lanes are replaced independently. After b links Control, c's Bulk link stays held until b dials Bulk or c ends, so node 1 briefly holds two boots of node 2 across lanes. This follows from one slot per lane (and per loop); the replaced Control link's `on_ended` reports the node gone (host_transport.h:1154), and c's redial hears the code. | d8bd3a `probe_lanes`: Control 'b', Bulk 'c' | Options: keep it (recommended; per-lane, and cheap), or abort the node's other lanes of a lapsed boot (crosses loops). The owner's call. |
| N2 | no | nit | Q4: a check that wrongly refuses an admitted boot's held link drops it with no code. Acceptable: no frame can carry one mid-link (the quest rules out frame and API changes), and the dropped peer hears the same check's code on its next dial. The acceptor sees the refusal in its own `check_boot` call on the held hello and in `LinkStats::boot_refused`. The `boot_refused` callback is dialer-side only, so Xapiand's B33 plan to "log every boot_refused with its boot" misses the acceptor's second-check refusals unless it logs inside `check_boot`. | links.h:348-351; Xapiand cluster.md B33 note | Keep. Add one line to the Xapiand relay: log inside `check_boot`. An acceptor-side callback would be an API change. |
| N3 | no | nit | `docs/mechanisms/hello.md` is outside the quest's file set (journal R4, on the lead's instruction). | `campaign status` warning | The lead accepts it at landing. |

## Not run

- The other end order for Q2 (the newcomer's `on_established` before the replaced link's
  `on_ended`): read from host_transport.h and rpc.h, not forced by a run.
- TSan 261201-193302-3efa45, the `refuse-when-offered`/`accept-when-offered` mutants (752baf,
  a159a0) and CI run 46803397863 were still queued or running when I wrote this. A3 depends on
  them.
- No Xapiand build or run with this pin: F1 is from Xapiand's source at its cluster worktree
  (d3607596c) and the consensus jobs' check order.
- Not under a session of my own: run as a subagent, so there is no `detent · reviewer ...` title.
