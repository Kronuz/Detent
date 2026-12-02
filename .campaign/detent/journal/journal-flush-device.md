# journal-flush-device: journal

State: waiting on jobs 261201-184620-502a12 261201-184622-aeadf0 261201-184624-c176bc
Quest: .campaign/detent/quests/journal-flush-device.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Code done in the journal worktree (commit "Add Host::flush_device"): `Host::flush_device()` and `PrefixIO::flush_device()` forward to the IO; RecordingIO counts flushes and arms a failure; `host_test flush_device` (A1); sync-mode.md section and CHANGELOG line (A2); completion pinned at 9dc82d7. Test doubles (MemoryIO, CensusIO, CountingIO, MeteredIO) got `flush_device`.
Verified locally only: with a scratch copy of faultlab given a stub `flush_device`, `journal_host_test flush_device` passes (7 checks). No job submitted: at the repo's faultlab pin (0b7a0b0) nothing compiles.

## Next

1. When faultlab has `flush_device` (and the lead gives the hash), re-pin faultlab, and completion to main once landed; submit A1 (`journal_host_test flush_device`, `--fails-without` a mutant of `Host::flush_device` doing nothing) and `campaign verify` the suite.

## Blocked on

Nothing (resolved: faultlab 0d1d33d and completion 9ca83cc pinned in journal:eac0105). Was: Lead: `faultlab::io` (`faultlab/faultfs/io.h`, `final`, used by every journal test) and `faultlab::recorder` (`recorder.h`) implement `journal::IO` and now need `flush_device()`, which completion:9dc82d7 made pure virtual; faultlab main (83fbde7) has none, so the journal suite does not compile at the new completion pin. Not in my file set.
Options: 1. A faultlab quest adding `io::flush_device` and `recorder::flush_device`: a recorded op that makes the shadow's cached writes durable (a crash-model flush); journal then re-pins faultlab (recommended; the crash model should know the call). 2. A stub `flush_device() override {}` in faultlab, as in my local test. Either way the journal repin follows. Also needed by every other completion consumer that uses faultlab.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-184620-502a12 (`journal_host_test flush_device` at journal:eac0105); fails-without 261201-184622-aeadf0 at refs/mutants/journal-flush-device-noop (journal:420d246, `Host::flush_device` does nothing) |
| A2 | `docs/mechanisms/sync-mode.md` ("Flushing the device on demand"), `CHANGELOG.md` 2026-12-01 Added |
| A3 | suite 261201-184624-c176bc; CI after the push |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. `PrefixIO` (the group and loop views) forwards `flush_device` too: it is an IO, and a view that threw would break callers holding one.
2. The test checks the host performs no other name operation around a flush, and that a failed flush leaves the next call working.
