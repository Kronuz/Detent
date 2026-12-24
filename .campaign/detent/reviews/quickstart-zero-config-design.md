# quickstart-zero-config review: design

Commit: 987e06bf44ba53ef66855bdc72026b046f5c5062
Verdict: APPROVE
Date: 2026-12-21

Round 8 of the design lens is the B12 fix check of revision 9 (Detent:b7e484a6; the head
adds only journal lines). It covers the diff Detent:a0aaa5b6..987e06bf under D243 and the lead's
B12 ruling: the C3a door owns provisioning. Rounds 1-7 (B1-B12, N19-N34) are in this file's git
history. Round 7's other conclusions (the deletions, R1 at every site, the planted window, the
ablations, the split order, D238-D241) are not re-derived here.

## Evidence I relied on

- Model job 261221-235715-a7913e at Detent:b7e484a6. The model and design are byte-identical at
  987e06bf. It exited 0 with `RESULT pass`.
  - `none`: 33,697 runs, 0 failures, hosts 102/102, operator states 76,762/76,762, readers 174/174.
  - All 18 ablations fail.
  - `storepath` and `statepath` fail at hosts 96/102 each.
  - `root` fails at hosts 95/102 and readers 168/174.
  - `owner` and `descriptor` fail at hosts 89/102 each.

## What I checked myself

Probe job 261222-000125-55a71b ran at Detent:987e06bf and exited 0 with `RESULT pass`. Its script is
`.scratch/detent/review-quickstart-zero-config-design-r8/stores_probe.py MODEL`. It prints every
`stores` failure line for each ablation, and every `root` failure line in every scenario.

1. **Every creator and reader goes through the door.** Yes, at every site where release 1 creates
   `S` today.
   - The census of release 1 (`grep` over `src/`, `include/`, `compat/`) finds one locator call
     outside `config.cc`: `src/detent_agent/main.cc:68`. That call feeds the one creator,
     `managed_host.cc:237`. `provision_directory` has no other caller.
   - Revision 9 routes that path through the door (D4, design 157-176). Founding (step 2, 253-259)
     and D5's state (178-185) take the same provisioning call. Each names its paths relative to the
     returned descriptor.
   - The Readers and creators table gains the provisioning row (434) and both creation rows
     (444-445). Each names a planted-`S` container test that fails with full-path provisioning (C4
     and C5, 533-534).
   - Under `--system`, the door opens the package's `S` and runs the same `fstat` check on that
     descriptor (60, 255). The package's `S` passes that check on every platform:
     `StateDirectoryMode=0700` (`packaging/systemd/detent-authority.service:16`) and `install -d -o
     detent -m 0700` (`packaging/rc.d/detent_authority:16`). That branch's refusal has no named test
     (N36).
   - Two overstatements, both non-blocking. First, "enters it by path" is stronger than the census
     can pin (N37). Second, the door now also refuses an existing store that release 1 serves (N35).
2. **The census in C5 is sound.**
   - It cannot sit in C3a with no exceptions. `main.cc:67-68` is in neither C3a's file set nor its
     scope (D4's change is C5's), so at C3a's head the census would have to fail or list an
     exception.
   - The landed interval from C3a to C5 keeps release 1's own creator and adds none. C3b creates
     only through the door and has its own planted check (532). C4 lands after C5 (523), so the
     census binds it.
   - All eight quests land before the tag (D239). No release has a creator outside the door, and
     no new creator lands outside it.
3. **The `stores` scenario and the ablations fail for the reasons they name.** Part A of the probe
   shows each one.
   - `none` passes all 32 `stores` runs.
   - `storepath` gives 14 lines, all D4. `statepath` gives 14, all D5.
   - The directory lines are the store or state written inside the planted `S`, the named reason.
     Under each ablation, the "beside another's `S`" case writes `S/agent` or `S/producer/c1` there.
     The link lines end `ENOENT`, which is the model's unresolved link (stated, model 47-51).
   - `root` now removes R1 alone, so N29 is closed. Part B shows 18 lines.
     - The principal lines: root founds, or is refused on R2.
     - The `stores` lines: D4 and D5 create as root.
     - Six reader lines, all of one kind: under the ablation the lifecycle runs or is refused on R2,
       where the oracle refuses root.
     - No line has root reading the account's founded files.
   - `descriptor` in `stores` is identical to `owner` (N38).
4. **N34.** The design states the refusal. A linked `S` is refused `EX_CONFIG` naming `S` (row
   83), and D4 and D5 refuse an `S` that fails the check (167-168, 184-185). It does not state that
   C6's page names the remedy: C6's row and checks name only root's remedy (517, 535). The journal
   records N34 as "not taken". Revision 9 also falsifies N34's premise that "release 1's own
   `S/agent` path keeps following the link" (N35).

Round 7's notes, checked:

| Note | Status | Where |
|---|---|---|
| N29 | closed | model 1232-1237; probe Part B |
| N30 | closed | model 47-51 |
| N31 | closed | design 515-516, 522-523 |
| N32 | closed | design 71-72 |
| N33 | closed | design 580-583 |

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| B12 | no | gap | this branch | Closed. One door call creates or opens `S` and checks the returned descriptor. Founding, D4 and D5 create their names relative to it. Each site has a planted-`S` container test that fails with full-path provisioning. The model's `stores` scenario and its `storepath` and `statepath` ablations show each site is load-bearing. | Design 53-64, 157-185, 253-259, 434, 444-445, 513-516, 532-534; jobs 261221-235715-a7913e and 261222-000125-55a71b | | `S` used only as the caller's own | |
| N35 | no | gap | this branch | D4 now opens an existing default store through the door (163-168, "for an existing store too"). So an `S` that is a link, or the caller's own but group- or other-writable, refuses an agent start or `detent get --managed M` over an existing `S/agent`. Release 1 serves these: `PosixIO` opens only the final component `O_NOFOLLOW`, and "trusted ancestors are a caller precondition" (completion `posix.h:73-96`, used at `disk_store.cc:480`). C5 then refuses an invocation release 1 accepts, which contradicts "Each is an invocation release 1 refuses" (506). This narrows user-visible behavior, so it is the owner's call. | Design 163-171, 445, 506; completion `include/completion/posix.h:73-96`; `src/detent_local/disk_store.cc:480` | Options. 1: keep it, and state it in D4 as a Lost line with C6's page remedy (`XDG_STATE_HOME` at the link's target), or rely on D243's greenfield ruling. 2: the door's check applies only when `S/agent` is created; an existing store opens as release 1 does, by `PosixIO`'s rule on `S/agent` plus the identity check. This keeps release 1 behavior and leaves B12's window closed: that window needs an absent `S`. | additive on release 1 hosts | revision 9 (B12's fix) |
| N36 | no | gap | this branch | The door's `--system` branch (open the package's `S`, then the same `fstat` check, 60 and 255) has no refusal test. C3a's root starts are refused by R1 first. C3b's system founding is the pass path. C4's `--system` login-user case exits at the credential read first (533). | Design 60, 255, 531-534 | One container check in C4 or C3a: a login user runs `detent set --system` with `DETENT_PRODUCER_CONFIG` naming their own credential. It exits 1 naming `S` with nothing created. | every branch has a check | |
| N37 | no | nit | this branch | "Nothing else in any program creates `S` or enters it by path, which C5's census pins" (63-64) claims more than the census checks. The census pins the locators (`default_state_dir`, `default_agent_state_dir`, `XDG_STATE_HOME`). Opens by path after the check remain: step 9's `S/authority` (`service_runtime.cc:922-929`), the store's open before its identity check (`disk_store.cc:480`), and the generation readers (`src/detent_agent/main.cc:198-203,310`). Each lies within the residual Security states (580-583). | Design 63-64, 434; the files cited | Write "nothing else locates `S`". The planted tests pin the creations, and Security's residual covers the opens by path. | census matches its claim | revision 9 |
| N38 | no | nit | this branch | In `stores`, `descriptor` fails exactly as `owner` does (probe Part A, 28 identical lines, "beside another's `S`" included). `create_beneath`'s door read is only a marker (model 558), so in this scenario the ablation also removes R2 at the read, which its comment says it keeps (model 104). | Probe 261222-000125-55a71b Part A; model 104, 558 | Check R2 at the read in `create_beneath`, so that `descriptor` fails only on plants after the read. Or say in the comment that `stores` has no separate read check. | ablation names its removal | revision 9 |
| N34 | no | nit | this branch | Owner's call, as the lead ruled. The refusal is stated (row 83; D4 and D5). The remedy on C6's page is not (517, 535). | Design 83, 517, 535 | One line in C6's row and checks, together with N35 if option 1 is taken. | | |
| N8 | no | defect | main | Hunt candidate, unchanged: the lookup's fallback to the system file. The lead also has the architecture review's hunt row for `provision_directory`'s unchecked walk (`directory.cc:86-90`). D4 now removes that walk for the default user store; a named `--generation-dir` and `--initialize-managed` on it keep it. | Journal "Hunt candidates", "For the lead" | Hunt rows for the lead | system configuration fallback; unchecked walk | |

## Not run

- Nothing was built and no C++ ran. The door's tests and the planted-`S` tests are container tests
  for C3a, C3b, C4 and C5.
- N35 stands on `file:line`; no run backs it. Neither the model nor any probe runs an existing
  store under a linked or group-writable `S`. Its test, under either option, belongs in C5.
- The model has no permission bits and does not resolve links, as it states.
- Session note: this reviewer runs as a subagent, not as a titled session.
