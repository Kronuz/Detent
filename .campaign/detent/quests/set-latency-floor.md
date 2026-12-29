# set-latency-floor: detent set's ~150 ms fixed cost per transaction is found and removed

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status set-latency-floor`.

## Outcome

`detent set` end to end to a durable commit costs about what its parts cost. benchmarks-user-paths'
exclusive runs at Detent:1514a971 measure a p50 of 175.2 ms at 100,000 knobs (job
261226-115549-e60edd) and 172.3 ms at 500,000 (261226-115558-ed6e85): flat in the store's size,
against a 5.0 ms process spawn and a 20.2 ms full flush. One HTTP producer reaches 16
transactions/s, 64 producers 86-97. About 150 ms per transaction is unaccounted for and does not
grow with the store, which points at a fixed wait (a timer, a poll interval, a batching window, a
socket option) rather than work. The cause is named, and removed or made to scale with work.

## Acceptance criteria

- A1 [artifact] `docs/mechanisms/set-latency.md` tables one set's time by phase (CLI start, agent
  hand-off, HTTP request, authority admit, consensus commit, durable flush, answer) from an
  exclusive probe at 100k knobs, and names the phase holding the fixed cost and the code line.
- A2 The fix: the same probe's p50 falls by at least the named phase's share, measured before and
  after at named commits, exclusive, at least 5 repetitions, medians with ranges; a
  `--fails-without` job at main.
- A3 A suite test bounds the mechanism by value (the wait it removed), failing without the fix.
- A4 The suite passes and CI is green at the landed commit.

## Contracts

None changed. A fix that changes the wire protocol, the journal format or a durability guarantee
(what is durable when `detent set` answers) stops and asks the lead: durability is never traded
for latency.

## Decisions

Lead, 2026-12-26: opened from benchmarks-user-paths' set rows (the owner asked for set at scale).

Lead, 2026-12-26: the fix is the producer's StateFile::save ordering (F_BARRIERFSYNC on the file before the rename, F_FULLFSYNC on the directory on macOS; Linux unchanged), which keeps each save durable at return. The settle save after the answer stays fully flushed: relaxing it changes the state file's durability rule, which this quest does not trade for latency. The authority's second flush per commit (the HardState turn) is a consensus durability change and gets its own quest in the consensus repository. The A3 test is a new `tests/detent_agent/test_producer_sync*`; its registration in `tests/detent_agent/CMakeLists.txt` follows operator-input-doors' landing (that quest holds the file), hence `after=operator-input-doors`.

## May land early

The probe and the mechanism note (A1).

## Tasks

T1 performance (profile first, then the fix; strong tier, high effort). Its file set widens to the
code the cause names, by the lead.
