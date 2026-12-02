# consensus-snapshot-first-flight review: correctness

Commit: consensus:61185113d55d66f5e781d5a5bbac37133f5cd3d7 (merge of main; fix consensus:4cd5f91, ctest block consensus:179e777, first approved at consensus:179e777)
Verdict: APPROVE
Date: 2026-12-02 (merge re-review; earlier review 2026-12-01)

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-220902-a60e4f (done, exit 0): `first` installs on its first flight at the default
  snapshot_timeout, on a loop clock an hour past zero.
- 261201-220907-3590be (fails-without, exit 8 at main 82cd14e's snapshot_channel.h): its log reads
  `first: 1 flight(s), Begin 1, Accepted 0, Result 0, installed 0 after 30000 ms`, 7 failures.
  That is the cause the journal names: the Begin gets no Accepted, because the session closes
  before the Accepted leaves (see question 3).
- Still pending when I wrote this, and not relied on: 261201-220904-df5221 (gone, corrupt at the
  fix), 261201-220909-75f1ca (suite), 261201-220920-4352b4 (TSan), and CI run 46822434185.
  `land` waits for them. My probes ran `corrupt` and the rest of the suite's install tests on
  mutants of this head, not `gone` at the unmutated head.

## What I checked myself

Probe script: `.scratch/detent/review-consensus-snapshot-first-flight-correctness/mutant.sh`
(`build|run NAME`). Each job passes only if the mutant is killed.

- 261201-221442-ad4696, mutant `keepalive`: `heard` is never cleared, so every tick re-stamps the
  transfer and it never goes idle. **Killed** by `consensus_snapshot_first_flight_gone`: the second
  flight never installs (`gone: the second flight installs` fails, 0 activations). Also killed by
  `consensus_driver_install_orphan` ("drops the orphaned image ... within its snapshot_timeout:
  4000 ms"). `first`, `corrupt`, the other driver_install cases and `consensus_worker` pass.
- 261201-221447-7e11b8, mutant `chunk-silent`: a Chunk does not mark its transfer heard. **Killed**
  by `consensus_worker` (`binary_transfer_integration(4 MiB, ..., receiver_timeout 4)`: "trusted
  partial binary delivery stays open", 98,859 failures). The Chunk half of the fix is pinned by
  the existing worker_test, and the Begin half by `first` and 3590be.
- Code reading at 179e777: snapshot_channel.h (all of it), driver.h `transfer`, `installing`,
  `install_step`, `arm`, `close_step`, `tick`; Xapiand 04fd08497 (membership_root.cc,
  groups.cc:224-267, test_root_grow_reopened).

### Question 1: is that the whole cause? Can another path stamp a stale time?

Yes, it is the whole cause. `Receiving::active` is read in exactly one place, the timeout check at
snapshot_channel.h:137. It is written in two places: at creation (:244, the stale `now_`) and at
:136, which runs on the same tick just before the check. A heard transfer therefore always has
`active == now_` when it is checked, whatever `now_` was when the frame was received.

- A fresh channel (now_ 0): `first` covers it, and 3590be fails without the fix.
- A channel reused after a long idle, or a resting group: the same line covers it, because the
  stamp does not depend on the channel's previous clock.
- A frame arriving between ticks: the next `run_one` stamps it at its own tick. On a Driver the
  next tick is in the same `install_step` (driver.h:1256), right after `receive`.
- A Begin answered Busy and taken later inside `run_one` (:126-133): it creates `receiving_` with
  `heard` true, and :136 stamps it on that same tick.
- A backward tick returns at :125 before the stamp, and `heard` stays set for the next tick.
- Clock wrap: the clock is u64 milliseconds (`scheduler_.now() / 1e6`), and `active <= now_` holds
  on every path, so `now_ - active` never underflows.
- The sender side has no receive-timeout clock, so it has no stale stamp.

The frames that do not mark the transfer heard are a duplicate Begin (:238-241) and a Chunk of a
canceling transfer (:252). Neither stamped on main either. A canceling transfer timing out is
harmless.

### Question 2: does a dead transfer still time out on schedule?

Yes, for any host that keeps ticking the channel. `heard` is cleared at the first tick after the
last frame, so the timeout counts from that tick.

`gone` proves this by value: the `keepalive` mutant fails it. The Driver keeps one session
identity per incarnation (driver.h `session_identity`), so the second flight's Begin is Busy until
the receiver's first transfer times out. `gone` also bounds the delay: the second flight must
install within flight/2 of its start. `driver_install_orphan` pins the receiver timeout at 4 s.

`corrupt` does not test the receiver timeout. It closes the session on the bad frame and passes
under `keepalive`. It proves its own path, the corrupt frame closing the session, by value.

### Question 3: does the fails-without fail for the right reason?

Yes. 3590be checks out main's snapshot_channel.h, which is exactly the fix's file. On main,
:244 stamps `active = now_ = 0`, the same `install_step`'s `run_one` sees
`3,600,000 - 0 >= 60000`, and `session_closed` resets the channel's control output, which drops
the queued Accepted. The log shows `Begin 1, Accepted 0`, with no install within 30 s.

### Question 4: does Xapiand's default flight install on the first flight?

Yes, by reasoning from the code; I did not run it. Xapiand delivers transfer frames through
`Driver::transfer` (groups.cc:266-267). A joining learner has no snapshot source, so its `Install`
and channel are created at its first frame (driver.h:239, `installing`). That is the
fresh-channel path `first` stages. Xapiand's loop clock is a monotonic clock well past 60 s, so on
main the Begin is stamped 0 and closed at once, which matches B39's commit text ("fails on
consensus's fresh channel"). With the fix, the Begin is stamped on its own tick.

Xapiand's 3 s flight only shortened the leader's wait for the second flight. At the default
60000, the first flight installs, so cluster_server_root_grow_reopened's 20 s window holds without
the workaround.

Two things I did not establish. Nothing else in Xapiand's path can fail a first flight: a learner
receives a Begin only after its group is live and has answered the leader, so the drop in
`transfer` (no group, closing, or no policy) should not apply. And the end-to-end run is
Xapiand's to make (see Not run).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | gap | `campaign status` lists A1 as "names no job". The cause's probe log is a local run, but 3590be's log shows the same line (`Accepted 0 ... installed 0 after 30000 ms`). | `campaign status consensus-snapshot-first-flight`; job 261201-220907-3590be | Cite 3590be in A1's evidence row, or tag A1 [manual]. |
| N2 | no | nit | `Driver::arm` wakes a resting group at `in.active + timeout`, where `in.active` is the receive time (driver.h:899, :1249). The channel's stamp is the `run_one` tick in the same step, so the two agree. They can differ only when a Busy frame is taken on a later tick. Then the first wake is early and the fallback re-arms a whole timeout later, so the close can be up to one timeout late. This behavior is unchanged from main, and I did not probe it. | driver.h:893-900 | None for this quest. If it matters, arm from the channel's own deadline. |
| N3 | no | nit | The CHANGELOG line runs to about 120 words: cause, mechanism and tests in one bullet. | CHANGELOG.md at 4cd5f91 | Optional: keep the fix and its effect in the bullet and leave the mechanism to docs/mechanisms/snapshot-channel.md. |
| M1 | no | merge | Merge consensus:61185113 of main (c4d1833) resolved a CMakeLists.txt conflict. Verified: the quest's diff against its base (82cd14e..179e777) and against the new main (c4d1833..61185113) have identical changed lines, except the faultlab `foreach` line, which now reads `... driver_leave driver_found driver_pressure ... worker snapshot_first_flight`: both quest and main entries kept, in main's order. The main-side hunks (completion, journal, faultlab pins; driver_found target and ctest cases; mutant-list text) match 82cd14e..c4d1833 hunk for hunk. The 5 quest files have the same stat (+452/-3), and snapshot_channel.h and the test are unchanged 179e777..61185113 (0 diff lines). `snapshot_first_flight` still has its executable, test entries (CMakeLists.txt:143-147) and faultlab link (:337); `driver_found` has its executable and link (:337). Nothing else changed. | `git diff 179e777 61185113 -- CMakeLists.txt` vs `git diff 82cd14e c4d1833 -- CMakeLists.txt`; `.scratch/detent/review-consensus-snapshot-first-flight-merge/`; job 261202-002644-2bc78a (done, exit 0: build, then ctest `snapshot_first_flight\|driver_found\|driver_install`) | None. |

## Not run

- Xapiand cluster_server_root_grow_reopened against consensus:179e777 at a 60 s flight. Building
  Xapiand's branch mutant/xapiand/cluster-root-install-60s with consensus pinned here would prove
  question 4 end to end. That is Xapiand's evidence to produce when it drops the workaround.
- A resting-group variant staged through the Driver. The journal says a Driver cannot stage it.
  Question 1's argument covers it by code reading, not by a run.
- `gone` and `corrupt` at the unmutated head, the suite, TSan and CI: their jobs were still
  queued or running (df5221, 75f1ca, 4352b4, CI 46822434185), and land waits for them.
- Hosts other than the Driver (transport/peers.h's `channel()` host). The fix is in the channel,
  so it covers any host that ticks it. I did not check how often such hosts tick.
- At 61185113: CI (reported passed by the lead) was not rerun by me; the build job above covers build, link and the three test groups. The full suite at the merge is not re-run here.
- Session title: I ran as a subagent, not a named session.
