# hunt-turnlog-docs: journal

State: ready for review at journal:ab094e6 (the lead's comment fix); evidence rerun 261229-124236-7d49fd
Quest: .campaign/detent/quests/hunt-turnlog-docs.md (the lead's; never edit it)

## Doing

- Docs written and committed on journal quest/detent/hunt-turnlog-docs (journal:1284cec). Probe (a copy of the
  review's readers.cc, regrow made parametric, run.sh) is in the journal worktree's .scratch/hunt-turnlog-docs
  (untracked, remove at landing).

## Next

1. Lead: land once CI on journal:1284cec is green (docs only; suite reused from 9c2563b). All of A1-A4 met in `campaign status`.

## Blocked on

Nothing. Two disagreements between the quest's words and the code at journal main (not blocking, docs say the code's):
1. D2 measured 2 allocations after an 80 -> 40 halving at 32dd4f3. Since journal:24e38a3 trims at a quarter, a drop to
   40 allocates 0 (no trim), and a drop to 20 allocates 3 on 2 turns (1 on a non-forwarding turn, 2 on the first
   forwarding turn). The docs state the 3, from job 261229-113354-7b3bfb.
2. `include/journal/journal.h:63` comment says "its turn log is the host's"; it is per loop. Code, outside this quest's file set; not changed.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/mechanisms/turn-log-pools.md`, new section "Descriptors": "it holds one open descriptor per data segment, not a fixed few" and "rounds 500 to 1,499 held 26 data segments and 26 log descriptors; the same run with `begin_segment` not keeping the writer (readers opened on demand) held 2 (job 261229-113354-7b3bfb, `lag`)". `docs/design/host-layout.md` ("What the host holds"): "each loop's turn log, one descriptor per data segment and per spare". Job log: `lag: retain 2, spares 1, 300 cold groups x 300 B: rounds 500-1499 most data segments 26, most log fds 26` (head) / `most log fds 2` (mutant). |
| A2 | `docs/mechanisms/turn-log-pools.md` item 5: "Regrowth after a trim, once per trim: ... Dropping from 80 groups to 20 (a quarter) with forwarding running (retain 2, 600 B slices) allocates 3 times on 2 turns, once per drop: 1 on a turn that forwards nothing and 2 on the first turn that forwards a slice". Job 261229-113354-7b3bfb log: `regrow to 20: cycle 1: turn 0 allocated 2, started or ran a forwarding slice` / `turn 7 allocated 1, forwarded nothing` / `after the halving, 3 allocations on 2 non-rotating turns` (cycles 2, 3 the same: turns 7 and 97, 1 and 7); `regrow to 40: ... 0 allocations` (no trim); `back at 80 groups, 0 allocations` each cycle. Reopen line: `reopen 1: 4 segments found, 212 allocations on 4 turns ... (last at round 14)`. |
| A3 | `docs/mechanisms/append.md`: "group's batches are in its loop's turn log" (it said "the host's turn log"); `docs/mechanisms/turn-log-pools.md`, "Descriptors": "A `TurnLog` is one per loop". A grep of docs, README.md and ARCHITECTURE.md for per-host turn log phrasing finds no other; the "One directory per host" hits name the directory. |
| A4 | suite 261229-110109-9de2f1, passed at 9c2563b2d1c5, reused: ignores docs-only docs/design/host-layout.md, docs/mechanisms/append.md, docs/mechanisms/turn-log-pools.md |

## Result

Pages changed: `docs/mechanisms/turn-log-pools.md` (new "Descriptors" section; item 5 on what "a steady turn allocates
nothing" leaves out: warm-up, a rotation, regrowth after a trim, a reopened log's found segments; the TurnDriver section is kept),
`docs/design/host-layout.md` (descriptor line), `docs/mechanisms/append.md` ("its loop's turn log"). Code unchanged.
Jobs: 261229-113354-7b3bfb (regrow, reopen, lag at head and lag at the no-retention mutant).

## Rulings I made

1. A2's "allocation test output": no repo test measures regrowth, so the job is the review's readers.cc copied to .scratch
   with regrow parametrized (drop to 40 and to 20); recorded as the job script, not committed.
2. A2 is [artifact]: the job carries no --for tag; this row cites it.
3. Left out the RLIMIT argument of D1 (code-read, not measured) and the reviewed `descriptors` case (it fails one assert at 32dd4f3).
