# agent-start-at-scale: detent-agent starts in bounded time against a 5M-knob store

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status agent-start-at-scale`.

## Outcome

`detent-agent --daemonize` against an authority holding 5,000,000 knobs returns ready in a bounded
time that grows no faster than the store. benchmarks-user-paths' prepare (job
261226-115605-369d9f, at Detent:1514a971) loads 5M knobs in 500 s, then the agent's `--daemonize`
does not return within 120 s; at 100,000 knobs it returns in 1.56 s and at 500,000 in 2.50 s
(jobs 261226-115545-464a79, 261226-115555-2dd5a4). The cause is named and fixed at its mechanism.

## Acceptance criteria

- A1 [artifact] The cause: `docs/mechanisms/agent-start-at-scale.md` tables the agent's start
  phases (connect, first image fetch, verify, map, publish ready) at 100k, 500k and 5M knobs, from
  a probe job, and names the phase that breaks the scaling and why.
- A2 The fix: the agent at 5M knobs returns ready within 4x the 500k time per knob scaled
  linearly (at most 25 s on this host), shown by an exclusive probe job at 100k, 500k and 5M; a
  `--fails-without` job at main.
- A3 A test in the suite checks the mechanism by value at a size the suite can afford (the
  phase's cost per knob or the bound that broke), and fails without the fix.
- A4 The suite passes and CI is green at the landed commit.

## Contracts

None changed: the image format and the delivery protocol stay as they are. A fix that would change
either stops and asks the lead.

## Decisions

Lead, 2026-12-26: opened from benchmarks-user-paths' 5M prepare failure. The benchmarks page
reports 100k and 500k until this lands; the 5M row follows it.

Lead, 2026-12-26: the fix is the two-pass frames export (journal option 1): FramesExport counts the body in a first encode, then streams each chunk to the fragment encoder, so one answer's delivery heap is O(chunk), not O(store). No protocol or image change. The A3 test goes in tests/detent_authority/test_frames_export_buffers.cc (a namespace whose body exceeds the delivery heap answers; it fails without the fix). Raising the capacity profile's heap_bytes is not the fix. The agent retrying a deterministic export refusal with only "unavailable" logged, and the authority's journal replay outlasting `--daemonize`'s 30 s, are hunt rows.

## May land early

The probe and the mechanism note (A1).

## Tasks

T1 investigation then fix (files above; implementation, strong tier, high effort). Reuse
benchmarks/user_paths' prepare to build the stores; machine work only through jobs.
