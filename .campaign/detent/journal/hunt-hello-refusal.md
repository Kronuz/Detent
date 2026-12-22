# hunt-hello-refusal: journal

State: waiting on jobs 261222-164601-15169b 261222-164603-ebaf04 261222-164605-715302 261222-153109-330629 (consensus:bc89f1a)
Quest: .campaign/detent/quests/hunt-hello-refusal.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Read 40833e6 and 45d84b6: neither closes either row. Peers (session.h:131) reads exactly 120 bytes and Connection::read_hello (connection.h:136) waits for 180 before judging the magic, so a later major's shorter hello waits out the deadline (row 1, N2). Row 2 (N3): adopt() (links.h:~345) throws WireVersionRefused from check_node_hello before replying, so the acceptor counts version_refused but the dialer only sees a closed connection (catch(...), no count); hello_test version() checks only the acceptor's counter.
- Experiment 1 (confirm at main): tests added at 9686d30 (Peers listener and dialer, a 100-byte DTHL0002 hello; probe print of the wire 2-2 end's version_refused). Job 261222-145004-338d45 (probe at main): ROW 1 CONFIRMED (refused-hellos listener CHECK failed at peers_test.cc:1489: the 100-byte DTHL0002 hello was not refused in 3 s); ROW 2 CONFIRMED (probe: the wire 2-2 end counted version_refused 0 while the acceptor counted).
- Fix row 1 at consensus:7ff94c1 (judge_hello_magic in Peers' session and Connection::read_hello; no byte change). Row 2 not fixed: the acceptor would have to reply a refusing DTHL0003 (refused flag, its own wire range) before closing so the dialer's check_node_hello names WireVersionRefused; that is a new reply on the wire, so to the lead (Blocked on).
- Lead: suite 261222-150641-acd752 failed to build at 14d4682 (links.h:350 co_await inside a catch handler). Fixed at consensus:210b9d4: the refusal is held as an exception_ptr, the reply written after the handler, then rethrown; a failed reply leaves the refusal as the error. Fails-without 261222-150627-c3dfc9 (exit 8, hello_version: the wire 2-2 end named 0 refusals with the reply reverted) still holds.

- Fix round (review CHANGES at 210b9d4): F1 test added at bc89f1a (connection_test short_later_major; hello_test version holds a 100-byte DTHL0004 hello open on a Links acceptor with a 30 s handshake and expects version_refused == 1); F6 hello.md; F7 host 1's count printed on its own. F5's difference check skipped (the fixture resends and redials, so a stop-time difference is timing-dependent). F8 left to the lead. Scripts: Detent/.scratch/detent/hunt-hello-refusal-fixes/f1-f3.sh.

## Next

1. Round jobs (A2 F1/F2/F3 fails-without, A3 suite) at bc89f1a; then review. Earlier: A3 suite job (campaign verify --for A3); then the (row 1) and the suite after the lead rules on row 2.

## Blocked on

Nothing. Row 2 ruled D247 (implement the reply). Peers (DTHL0001) has no wire ranges, so its dialer cannot raise this refusal; the test is hello_test version() (Links dialer, value check version_refused >= 1) and node_hello_test (WireVersionRefused message by value).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | suite 261222-153109-330629 at bc89f1a (running); earlier 261222-145004-338d45 (probe at main) |
| A2 | F1 261222-164601-15169b (scripts now exit with the mutant's status; resubmitted; drop connection.h:138; hello_version and connection short_later_major fail); F2 261222-164603-ebaf04 (Peers judge reverted, only refused-hellos and refused-dials, fails at the short-hello checks; supersedes 261222-145727-67ae03, which stopped at peers_test.cc:1355, a timing check); F3 261222-164605-715302 (links.h at main, hello_version; supersedes 261222-150627-c3dfc9) |
| A3 | suite 261222-153109-330629 (running); 261222-151832-073656 superseded |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

- Row 2 fix at consensus:14d4682 (links.h adopt writes a refusing reply on WireVersionRefused; hello.md Refusals updated).

Row 2 jobs at consensus:14d4682: A2 fails-without 261222-150627-c3dfc9 (links.h reply reverted); A3 suite 261222-150641-acd752. Earlier suite 261222-150221-779841 is superseded.
