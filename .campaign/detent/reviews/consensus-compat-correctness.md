# consensus-compat review: correctness

Commit: consensus:1886e9153edab2a83f00cc966b8acf7179eeb293
Verdict: CHANGES
Date: 2026-12-16

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- A1 261216-173821-9f83ec (node_hello, hello_* at 1886e91, exit kept): passed. With the diff, it
  settles risk 1 at the decoders: `DTHL0004`/`DTHL0002`/`DTHL0001`/`DTHL9999` are `Unsupported`
  naming both magics, 181 and 244 bytes and each of the 31 reserved bits are `HelloRefused`, Peers'
  `DTHL0001` the same; risk 2's `negotiate_wire` both ways and the 1-1/1-2 link at wire 1 on both ends.
- A2,A3 261216-174305-9e970b (compat, lazy_noop): passed. Suite 261216-174417-1113fe at 1886e91:
  passed. CI run 49939808696 at 1886e91, attempt 2: success (checked with `gh run view`).
- A4 mutants (exit kept), each read: 12 of 13 killed (exit 8). `core-throws-unknown-membership`
  261216-174402-aaa1ce **survived**: exit 0, both tests passed (F2).

## What I checked myself

Scripts in `.scratch/detent/review-consensus-compat-correctness/` (`probe.sh` patches the checkout
with `patch_probes.py`, builds two test targets, runs both probes, restores the files). Probe job
261216-190032-4eb3e5 at 1886e91, slot `review-consensus-compat-correctness`:

- P1 (`consensus_worker_test --review-rftm-begin`): a snapshot `Begin` whose `RFTSNP02` descriptor
  carries an RFTM1 membership is `Accepted`; the same with RFTM version 3 **throws
  `kronuz::journal::Unsupported` out of `SnapshotChannel::receive`** instead of closing the session (F1).
- P2 (`consensus_driver_close_test review_newer_closed`): a group checkpointed and closed into the
  Host's table, then recovered by a Driver whose build reads only `RFTBCKP4` (the probe narrows the
  window at run time, so the stored bundle is a newer build's). The recover is refused by name
  (`unsupported RFTBCKP1: this build reads RFTBCKP4 through RFTBCKP4`; my probe expected `RFTBCKP3`
  there, a check of mine that failed and is no finding). The host's files are byte-identical just
  after the refusal, but **the group is no longer closed in the Host's table**. After another
  group's close commits the table, a restart finds it **not closed** (F3).

I read the whole diff `main..1886e91` and the code around it for each named risk:

1. Hellos: `judge_hello` judges the family and version first, so an unknown version is never a
   size or flag error. Neither decoder can reach a bare `Corruption` for a version, a longer hello
   or a flag bit. `links.h` counts each refusal in `version_refused` before the link reserves
   anything, and the dialer's `offered` slot is cleared on every path. A shorter hello is
   `Corruption("truncated")`, which R2 allows: it names only 181 bytes. See N2 for the wire.
2. Negotiation: `negotiate` is symmetric, so both ends settle on the same version. The floor
   constants are 1, the defaults use them, and `negotiate_wire` lands on `Link::wire` at
   `reserve()`. The floor cannot rise in the build. A host option can raise it (N1).
3. Stored versions: RFTINIT, RFTJOIN, RFTBTCH, RFTHARD, RFTBCKP, RFTCLOS and RFTM are judged
   first in their decoders. On an owned Journal, `restore` and `replay` run before any write
   (journal fa01cde `journal.h:326-347`, writes at `:363-366`), and the compat test shows the
   directory byte-identical. On the shared Host (the Driver's path), a closed group is reopened
   before the checkpoint or closed state is judged (F3).
4. The knob: `open_core` is the only Core construction (`worker.h:887`), so a reopen cannot lose
   the knob. `removal()` requires `committed == membership()`, so its entry always fits
   `configuration_version()`. `ChangeMembership` is checked before `propose_membership`, and
   `core.h:439` encodes only for size, which does not depend on the version. The Driver's two
   setter lines have no test (F4).
5. Sweep: one site is missed. `snapshot_channel.h:102,130` decodes `RFTSNP02`'s embedded RFTM
   through `decode_snapshot` (`snapshot.h:93`), and that call now throws `Unsupported` (F1). The
   journal's sweep table lists the site as "unchanged". Every other non-test catch was rechecked
   (`git grep 'catch *([^)]*Corruption'` over include and fuzz).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | A received snapshot `Begin` whose `RFTSNP02` descriptor holds an unknown RFTM version throws `Unsupported` out of `SnapshotChannel::receive`/`run_one`. These catch only `Corruption` and `invalid_argument` (`snapshot_channel.h:102,130`). Through the Driver (`driver.h:1342` → `install_step` → the catch at `driver.h:926`), a peer's frame **fences the local group**. On main, `decode_membership` threw `Corruption("membership version")`, and the session closed. | P1, job 261216-190032-4eb3e5 | A frame carrying an unknown RFTM is a refused frame, as `codec.h:219-225` makes it: `decode_snapshot` (or the channel) turns `Unsupported` into `Corruption` naming it. Test: `worker_test` `hostile_transfer_frames` gets "a Begin whose RFTSNP02 descriptor holds RFTM3 closes the session" (P1's shape), with a mutant as fails-without. snapshot.h and snapshot_channel.h join the file set. Fix the journal's sweep row and hello.md "Stored versions". | a received unknown RFTM is a refused frame, never a throw or fence | |
| F2 | yes | gap | this branch | Mutant `core-throws-unknown-membership` survived at 1886e91: `received_membership_versions` read a follower that fenced itself as "refused". | 261216-174402-aaa1ce: exit 0, `consensus_compat` passed | Already in consensus:33107bd (each outcome names a fence, and the next RFTM1 frame must persist). It closes when fails-without 261216-185219-a39d06 at 33107bd's mutant fails the test. Plain 261216-185212-dd873b passed. | a received unknown RFTM is a refused frame, never a throw or fence | |
| F3 | yes | defect | this branch | On the shared Host, a closed group's stored version is judged only after recovery reopened it in the table. journal fa01cde `journal.h:704-711` reopens (`reopen_group`) and stages a checkpoint record before calling `restore` (`:708`), where `decode_checkpoint` judges RFTBCKP. The Worker passes no `admit` (`worker.h:236`). For a closed group with no checkpoint, it decodes `frontier.closed` (RFTHARD) only after `store_.recover` returns (`worker.h:243-247`). The refused recover's reopen reaches disk at the next table commit: R2 item 6 and A3 ("before recovery changes a byte", "byte-identical") do not hold on the path the Driver uses. A3's test covers only an owned Journal. | P2, job 261216-190032-4eb3e5 (closed after refusal: no; closed after a table commit and restart: no) | Judge before the reopen. RFTHARD can be judged in an `admit` over `frontier.closed`. The checkpoint bundle's magic needs the journal to restore (or hand the artifact) before `reopen_group`, so it is a journal change, the lead's call. Test: P2's shape in `driver_close_test` for RFTBCKP and for a bare closed RFTHARD; the group stays closed across a table commit and restart. P2 at 1886e91 is the fails-without. | refuse an unknown stored version before recovery changes any state | |
| F4 | yes | gap | this branch | `Driver::write_version`, the knob's host entry (hello.md:135; msg-1340 (1)), has no test. No test calls it (`git grep write_version -- test` finds only `compat_test.cc`'s Core and Worker calls). A mutant dropping `driver.h:220` (groups opened later) or the loop at `driver.h:287` (open groups) survives the suite. A4 requires the mutants that ignore the knob to be killed. | `driver.h:220`, `driver.h:284-288`; `test/compat_test.cc:191-207,318` | A Driver-level test: set the knob to 1 before one group opens and after another is open, propose a membership with limits in each, and expect `InvalidMembership`. Each Configuration entry is RFTM1. Add mutants `driver-drops-write-version` (open path) and `driver-skips-open-groups` as fails-without. | the knob reaches every Configuration writer | |
| N1 | no | gap | main | `LinkOptions` accepts `wire_min`/`rpc_min` above the floors and `wire_max` above `wire_version` (`links.h:29-30`). `node_hello_fault` checks only nonzero and order (`node_hello.h:68-71`). A host can raise its own floor or advertise a version the build does not speak, and `Link::wire` records it. Options: (a) refuse at `HostTransport` construction, as `host_transport.h:424` refuses a small frame, letting tests spoof through a test-only path; (b) keep it (hello_test.cc:205,231 rely on it). | file:line | owner's call | the floor never rises | |
| N2 | no | gap | main | On the wire, a later major's shorter hello waits for 180 bytes until the handshake deadline (`connection.h:137`) instead of being refused by name. `read_hello` could judge the magic once 8 bytes arrive. | file:line | optional | hellos refused by name | |
| N3 | no | nit | main | A disjoint range is refused at the acceptor before it replies (`adopt`: `check_node_hello` precedes `write_hello`), so the dialer sees a closed connection and counts no `version_refused`. | links.h adopt | optional | hellos refused by name | |
| N4 | no | nit | this branch | hello.md "Stored versions" says the refusal leaves the directory byte-identical, which holds only for an owned Journal (F3). It also omits RFTSNP02's embedded RFTM (F1). The journal's sweep row for snapshot_channel.h is wrong. | hello.md, journal | update with F1 and F3 | docs match code | |

F1 and F2 share a class: "a received unknown RFTM is a refused frame, never a throw or fence".
Its sites are `codec.h` (tested), `Core::valid_entry` (tested at 33107bd) and `snapshot_channel.h`
through `decode_snapshot` (F1). The fix closes it with a test per site.

## Not run

- Peers' snapshot path (`peers.h:761`, `node_->channel().receive`) with an RFTM3 Begin: by
  reading, `Unsupported` leaves the bulk coroutine, which likely closes the connection. F1's fix
  covers it, so its test should drive one Peers frame too.
- The bare-closed RFTHARD variant of F3 (a closed group with no checkpoint) was not probed. The
  code order (`worker.h:243-247` after `journal.h:705-713`) is the same, and its test is part of
  F3's fix.
- TSan and other platforms: CI's (green at 1886e91, attempt 2).
- I did not rerun the suite or the mutants; the jobs above stand.
