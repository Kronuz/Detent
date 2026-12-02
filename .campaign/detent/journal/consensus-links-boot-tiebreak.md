# consensus-links-boot-tiebreak: journal

State: waiting on jobs 261201-193225-b004c9 261201-193226-ddc3a1 261201-193228-e98296 261201-193230-071b6e 261201-193232-752baf 261201-193234-a159a0 261201-193302-3efa45 261201-193250-9285aa
Quest: .campaign/detent/quests/consensus-links-boot-tiebreak.md (the lead's; never edit it)

## Doing

Round 1 code done at consensus:3062ed3 (fix consensus:ecc1e8f, docs consensus:3062ed3), on
current main consensus:82cd14e; branch pushed for CI. Jobs (all light):

- 261201-193211-04d63c A1,A2: links_test every case, rpc_host boot-replaced x3, at the fix:
  done, exit 0; links 12 cases passed, each boot row's values as in the A2 table; boot-replaced
  3 of 3 ok (held call outcome 4 connection_aborted on bulk loop 2, boot_refused 1).
- 261201-193225-b004c9 A1 fails-without: boot_lapsed at consensus:561dbf8 (the fix's tree with
  links.h at main 82cd14e; no branch).
- 261201-193226-ddc3a1, 261201-193228-e98296, 261201-193230-071b6e A2 fails-without at mutant
  skip-boot-recheck (consensus:704b3c7): boot_lapsed, boot_crossed, rpc_host boot-replaced.
- 261201-193232-752baf, 261201-193234-a159a0 A2 fails-without: simultaneous at the rewritten
  mutants refuse-when-offered (consensus:0897834), accept-when-offered (consensus:204d2f0).
- 261201-193302-3efa45 A3: TSan transport ctest (links, rpc_host, admission_nodes, hello,
  connection), ctest's own exit. 261201-193248-a00748 cancelled: its `| tail` hid ctest's exit.
- 261201-193250-9285aa A3: campaign verify suite.

## Next

1. Read the round's jobs whole (grep every round, not tail); fill Evidence; cite CI; correctness review.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending jobs |
| A2 | pending jobs |
| A3 | pending jobs |

### A2: every pairing at the tie-break

Node 1 holds the lane (or has its own dial out); a newcomer of node 2 dials it. Boots: c held,
b another. Each row's test checks values: which link node 1 holds after, the boots node 1's check
saw in order, `LinkStats` refused / boot_refused / established, the newcomer's `boot_refused`
reasons, frames.

| Held / offered | Newcomer | Second check | Outcome | Test (values) |
|---|---|---|---|---|
| link c | b, check refuses c now | refuses | C's link aborted, B links; frames to/from B; C's redial hears code 7 | `links_test boot_lapsed` (A1): checked "cbc" then "cbcc", established 2, boot_refused 1 then 2, refused 0, C frames 0 |
| link c | c (same boot) | none | newcomer refused, reason 0; C kept | `links_test boot_kept` row 1: checked "cc", refused 1, boot_refused 0, newcomer heard nothing |
| link c | b, c still admitted | admits | B refused, reason 0; C kept | `boot_kept` row 2: checked "cbc", refused 1, boot_refused 0 |
| link c | b refused itself | none | B refused with code 7; C kept | `boot_kept` row 3: checked "cb", refused 0, boot_refused 1, B heard {7} |
| offered dial, C's hello read | b, c refused now | refuses | B links; node 1's dial gives up on its own check; C's accepted link ends | `links_test boot_crossed` row 1: checked "cbc", refused 0, boot_refused 1, established 1 |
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
- R6. Mutants `refuse-when-offered` and `accept-when-offered` follow `wins`'s new return line.
  Pre-existing and left alone: mutant `no-hand-off` searches `owner(peer)`, which links.h no longer
  has (`owner(peer, remote->lane)`), so it cannot be written at main either.

## Messages

- msg-577 (Xapiand lead, via the lead): answered above under "Contract change for Xapiand"; the
  same contract is in consensus docs/mechanisms/host-connection.md. The landed hash follows at
  landing (the lead relays).
