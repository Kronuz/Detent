# consensus-links-boot-tiebreak: journal

State: ready to land at consensus:f441e0b once jobs 261201-235550-c558ba 261201-235602-379e23 261201-235605-8b4202 pass (261201-235547-de1aa1 passed); main moved 9 files since the branch: the lead merges main at landing
Quest: .campaign/detent/quests/consensus-links-boot-tiebreak.md (the lead's; never edit it)

## Doing

Round 3: CI macos-x86_64 failed `consensus_transport_rpc_host_stalled-peer` 2 of 2 at 67c118e
(run 46809477108). Attribution so far:

- The same failure line ("the stopped calls NOT ok; pools freed: yes", 9.9-11.1 s against
  4.4-6.9 s when it passes) on main's own commits: run 45575862471 at consensus:6d710cb70 and
  run 45585508335 at consensus:217481b63 (both ancestors of main). macos-x86_64 attempts read
  whole across the last 60 runs: 4 failures of 46 that ran it, in two pairs (Nov 25, Dec 2).
- stalled-peer sets no `check_boot`: `lapsed_boot` returns null before any call, and `wins` with
  a null `lapsed` is the old rule; the boot path cannot end its calls.
- Local arm64 on efficiency cores (`taskpolicy -b`, 6-7 s a run), 10 alone and 20 four at a time:
  all pass. No local repro.
- consensus:f441e0b prints, on failure, host 2's stall times, each held call's outcome, code and
  end time, and both hosts' dead / stuck / failed counts (diagnostics; the check is unchanged).
  CI run 46831329280 at f441e0b (links.h as at 67c118e): every job success, macos-x86_64's
  stalled-peer passed in 4.45 s.

Verdict: not this change. stalled-peer is a pre-existing macos-x86_64 flake (same line at two
main commits, passes with this links.h), outside the boot path; the boot re-check needs
`check_boot`, which stalled-peer never sets. Its cause is not established (no failure since the
diagnostics landed); the next failure prints it. Likely suspect, unproven: host 2 silent 4 s
against `dead_after` 5 s, so a >1 s kernel send wait after it wakes (the `sosend` `M_WAIT` sleep,
3.5 s on this runner, host-transport.md) would end host 1's Bulk link dead. Reported to the lead
as pre-existing; no links.h change for it.

| macos-x86_64 stalled-peer | attempts | failed | failing durations |
|---|---|---|---|
| main commits and other branches, last 60 runs (3 attempts ended before it ran) | 43 | 2 (6d710cb70 run 45575862471, 217481b63 run 45585508335) | 11.14 s, 9.87 s |
| this branch at 67c118e (run 46809477108) | 2 | 2 | 10.12 s, 10.43 s |
| this branch at f441e0b (same links.h, run 46831329280) | 1 | 0 | passed 4.45 s |


Round 2 (correctness review F1, lead's ruling: fix in code) at consensus:67c118e. `adopt` now
calls `check_boot` once more on the newcomer's hello when the re-check refuses the held boot, so
the last call names the boot that links; if that call refuses, the newcomer is refused with its
code and the held link is aborted all the same (R7). hello.md states the contract;
host-connection.md's table has the third check. links_test asserts the call log and its last
call: `boot_lapsed` 'cbcb' (then 'cbcbc' on c's refused redial), `boot_crossed` row 1 'cbcb', new
`boot_both_refused` 'cbcb' (b refused, heard {7}, c's link ended, nothing held, boot_refused 2).
Local run under `quiet light` passed every boot case and `simultaneous`.

Round 1 jobs read whole: 752baf and a159a0 exit 134 at `simultaneous`'s `(*o1.value &&
!*o2.value)` (the right assert); TSan 3efa45 exit 0, 37 of 37, no ThreadSanitizer report; CI run
46803397863 at 3062ed3: every job success but macos-x86_64 still running (superseded by the push).

## Next

1. Round 3 jobs at consensus:f441e0b (the head; only rpc_host_test's diagnostics changed):
   - 261201-235547-de1aa1 A1,A2: links_test every case, rpc_host boot-replaced x3.
   - 261201-235550-c558ba A1 fails-without: `boot_lapsed` at consensus:6a31a26 (f441e0b with
     links.h at main 82cd14e, no branch).
   - 261201-235602-379e23 A3: TSan transport ctest, ctest's exit.
   - 261201-235605-8b4202 A3: campaign verify suite (F1's confirm).
2. The lead accepts F1 with the new suite job and lands.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261201-235547-de1aa1; fails without: 261201-235550-c558ba (round 2: 261201-202241-b21d3c) |
| A2 | 261201-235547-de1aa1; fails without: 261201-202239-19d139, 261201-202244-13d079, 261201-202245-fc2be2, 261201-202247-df31a7 (round 1: ddc3a1, e98296, 071b6e) |
| A3 | 261201-235605-8b4202 (suite), 261201-235602-379e23 (TSan), CI run 46831329280 at consensus:f441e0b (every job success) |
| F1 | 261201-235605-8b4202; test `boot_both_refused`, `boot_lapsed`, `boot_crossed` call-log asserts; fails without 261201-202239-19d139 |

### A2: every pairing at the tie-break

Node 1 holds the lane (or has its own dial out); a newcomer of node 2 dials it. Boots: c held,
b another. Each row's test checks values: which link node 1 holds after, the boots node 1's check
saw in order, `LinkStats` refused / boot_refused / established, the newcomer's `boot_refused`
reasons, frames.

| Held / offered | Newcomer | Second check | Outcome | Test (values) |
|---|---|---|---|---|
| link c | b, check refuses c now | refuses, then b checked again: admits | C's link aborted, B links; frames to/from B; C's redial hears code 7 | `links_test boot_lapsed` (A1): checked "cbcb" (last names the linked b) then "cbcbc", established 2, boot_refused 1 then 2, refused 0, C frames 0 |
| link c | b, check refuses c and then b | refuses, then b checked again: refuses | B refused with code 7; C's link aborted all the same; nothing held | `links_test boot_both_refused`: checked "cbcb", established 1, boot_refused 2, refused 0, B heard {7} |
| link c | c (same boot) | none | newcomer refused, reason 0; C kept | `links_test boot_kept` row 1: checked "cc", refused 1, boot_refused 0, newcomer heard nothing |
| link c | b, c still admitted | admits | B refused, reason 0; C kept | `boot_kept` row 2: checked "cbc", refused 1, boot_refused 0 |
| link c | b refused itself | none | B refused with code 7; C kept | `boot_kept` row 3: checked "cb", refused 0, boot_refused 1, B heard {7} |
| offered dial, C's hello read | b, c refused now | refuses, then b again: admits | B links; node 1's dial gives up on its own check; C's accepted link ends | `links_test boot_crossed` row 1: checked "cbcb" (last names b), refused 0, boot_refused 1, established 1 |
| offered dial, C's hello read | b, c admitted | admits | lower node's dial wins: B refused, node 1's dial links C | `boot_crossed` row 2: checked "cbc", refused 1 |
| offered dial, C's hello unread | b | none | lower node's dial wins: B refused | `boot_crossed` row 3: checked "bc" (no second check), refused 1 |
| offered dial, same boot (crossed dial of one process) | | none | lower node's dial wins | `links_test simultaneous` (both boots zero, equal) |
| replaced link's calls | | | the call on C's Bulk link ends connection_aborted on host 1's bulk loop; C's served call ends; host 1's next call to node 2 reaches B; boot_refused 1 | `rpc_host_test boot-replaced` (part of ctest `bulk-loops`) |
| replaced link's frames | | | frames from node 1 go to B, node 1's frames come from B's link, C gets none | `boot_lapsed` |

Mutant `skip-boot-recheck` (`test/transport/mutant_commit.py`): the second check never runs.

## Result

consensus `include/consensus/transport/links.h`: `adopt` asks `lapsed_boot` (the lane's undrained
link, else this host's offered dial once its peer's hello is read; when its boot differs from the
newcomer's, `check_boot` runs again on that held hello) and passes it to `wins`, which lets a
lapsed held or offered link lose. A lapsed established link is aborted (`boot_refused`++), and
the newcomer reserves the slot. Equal boots, an unread offered hello, and no `check_boot` keep
the old tie-break. Docs: consensus `docs/mechanisms/host-connection.md` (A held link of another
boot: table and per-peer contract), `docs/mechanisms/hello.md` (The boot check).

### Contract change for Xapiand (msg-577), to relay with the landed hash

No frame, field or API change. `check_boot` may now run a second time per accept, on the held
link's hello, when the newcomer passes its own check and carries another boot than the held link
(or this host's offered dial, once its peer's hello is read).

- A newcomer the tie-break refuses sees what it saw before: the acceptor's hello with `refused`
  set and `reason` 0; `LinkStats::refused`; no `boot_refused` callback. The tie-break never
  carries `duplicate` or any code: those come only from `check_boot` on the dialer's own hello,
  which runs first and is unchanged.
- A held peer whose boot the second check refuses sees its link end with no hello and no code,
  as any aborted link: calls on it end `connection_aborted` (`not_processed` if never sent),
  `on_ended` fires. Its next dial meets `check_boot` and hears the code via
  `boot_refused(peer, reason)`.
- B33 (cold restarts): the tie-break does not change the path that answers `duplicate` to a cold
  node's own boot; that is `check_boot` on its own hello. Two things do change: (1) a cold
  restart whose previous process still holds the lane now links as soon as the check refuses the
  previous boot, instead of being refused (reason 0) every redial until that link's `dead_after`;
  (2) if Xapiand's check wrongly refuses a node's admitted boot, that node's held link is now also
  dropped (no code) when any other boot of the node dials. So a B33 trace of a cold node losing
  its link without hearing a code would point at the second check's answer, not the tie-break.

## Rulings I made

- R1. The second check runs only after the newcomer's own check admits it, and only when the
  boots differ; equal boots (zero with zero included), an offered dial whose peer hello is unread
  (node 0 in its `remote`), and no `check_boot` keep the old rule with no extra call.
- R2. After the second check's await, the decision uses the slot as it is then: the lapsed link
  loses only if it is still the held or offered one; a link that took the slot meanwhile wins
  (the newcomer redials). Bounded: one extra check, no loop.
- R3. A lapsed established link is aborted, not drained: its boot is refused, like a refused
  offer. It is counted in `LinkStats::boot_refused` ("a check here refused"); a lapsed offered
  dial is counted by its own check's outcome, not twice. No new stat (no API change).
- R4. Files outside the quest's file set: `docs/mechanisms/host-connection.md` and `hello.md`,
  on the lead's instruction to write the contract in consensus docs/mechanisms.
- R5. `rpc_host_test boot-replaced` runs inside the existing ctest entry `bulk-loops` (also alone
  by name): a new ctest entry needs CMakeLists.txt, outside the file set.
- R7. F1 both-refused (the newcomer's last check refuses it after the re-check refused the held
  boot): the newcomer is refused with the code, and a still-held lapsed link is aborted anyway
  (boot_refused counts both); an offered dial is left to its own check. Keeping the held link
  would leave the last call naming the refused newcomer while a refused boot stays linked.
  Scope: the contract covers a hello that links; a refused newcomer's own call stays last while
  another boot stays linked (boot_kept row 3, a refused redial, as before), and concurrent hellos
  of one peer or other lanes interleave calls. hello.md says so and points at `on_established`.
- R6. Mutants `refuse-when-offered` and `accept-when-offered` follow `wins`'s new return line.
  Pre-existing and left alone: mutant `no-hand-off` searches `owner(peer)`, which links.h no longer
  has (`owner(peer, remote->lane)`), so it cannot be written at main either.

## Messages

- F1 (correctness review, consensus:3062ed3): fixed at consensus:67c118e, the lead's ruling (code,
  not only text). Relay addition for Xapiand: the order in hello.md "The boot check"; a refused
  hello still leaves its own boot last (membership_node.cc:331-335 keeps that one), so the robust
  source of the linked boot is `Link::remote.boot` at `on_established`.

- msg-577 (Xapiand lead, via the lead): answered above under "Contract change for Xapiand"; the
  same contract is in consensus docs/mechanisms/host-connection.md. The landed hash follows at
  landing (the lead relays).
