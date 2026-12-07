# multi-voter-idle-wake: journal

State: waiting on jobs 261202-100608-7a040e 261202-100613-633f6b 261202-100618-1131d1 261202-100623-7276f6 261202-100628-60d7d2 261202-100632-40e062 261202-100637-b81a27 261202-100641-aa32b9 261202-100658-e1ba02 261202-100703-33a994, and CI (ready for review at Detent:7d9cfa92, code Detent:df9473b4); pushed.
Quest: .campaign/detent/quests/multi-voter-idle-wake.md (the lead's; never edit it)

## Doing

Session 3 (2026-12-01): merged main at Detent:24e58ef5 (consensus pin 00207af carries
`PeerOptions::wake` and `Worker::next_deadline`: no pin bump is left). Build and suite at the
merge: job 261201-014655-a6a438. Test tests/detent_authority/test_multi_voter_idle.py written:
three daemons idle 10 s; per voter, owner turns <= 2 x (admitted frames + health and heartbeat
deadlines) + 50 (A1), and <= 5% of admitted frames wait above 16 ms (A2).

Session 4 (2026-12-01): the suite at head (261201-015723-6e2089, ctest -j4 under load 48 on 16
CPUs) failed the new test: follower node 1 took 367 turns against a bound of 328, while follower
node 0 took 162 with the same frames (96/97) and deadlines (42). Lead's ruling: the bound stays
(D152); find what spins. Probe commit Detent:857f1731 on branch probe/multi-voter-idle-wake-turns
(not for landing) counts turns by the branch that ended each one and the deadline each idle
sleep chose, in `/v1/health` `probe`; job 261201-025630-35473e runs the test 5x alone and 5x
beside 6 CPU hogs. Hypothesis H1: while the Worker's storage job is in flight, run_one returns
IOPending without taking a due Tick, so `next_deadline()` stays in the past and the idle sleep
ends at once until the I/O settles: a spin whose length is the fsync's, which contention stretches.

Probe 1 (261201-025630-35473e, Detent:857f1731, 10 runs, 5 beside 6 hogs): every run passed; no
follower spun (followers 153-166 turns: one turn per Peers wake plus 42 health deadlines, ~12
1 ms sleeps on Worker::runnable). The leader is the one near its bound: 429-612 turns of 705-745,
and its excess is 1 ms sleeps on a retained input admit() refused (t_retained 85-289 per 10 s,
2-3 per heartbeat round under hogs against ~1 alone). Probe 2 (Detent:ed0ae8f0) splits those by
the Worker's state (runnable, Core persisting, storage or history I/O in flight) and counts
streaks; job 261201-030203-32b63d runs two tests at once, 4 rounds, beside 8 hogs.

Session 5 (2026-12-01): probe 2 (261201-030203-32b63d) reproduced the follower case: the job exits
0 by design, but 2 of its 8 runs failed, both in round 2: b2 node 1 (follower) 425 turns of 328
and a2 node 0 (follower) 448 of 328. Their excess is t_retained 267/292, of which rt_core_busy
265/290 in one streak of 20 or more: a retained input polled at 1 ms through one slow persistence
(Worker::busy(), Core waiting for Persisted). Healthy followers: t_retained 0-5, rt_core_busy 0.
Leaders: rt_core_busy 73-139 in 6 of 8 runs (0 in b3, a4), rt_other 76-89 (one input per admit()
call: a frame's own turn), rt_runnable 3-56 (Worker runnable: transient anyway). H1 (a past
next_deadline) does not hold: s_idle_past 0-1 in every run; a busy Worker's run_one steps the
Tick into the Core while its write is in flight.
Cause: admit() refuses every input while Core::busy() (Worker::submit_retained), and the write in
flight (`active`) wakes the owner on completion, so the 1 ms poll buys nothing. Fix
Detent:91d95f86: a retained input is transient only when not `worker().busy() && active`; polls
taken with one waiting on a persisting Worker count in /v1/health `peer_retained_io_polls`. The
idle test adds a burst (48 producers, 16 concurrent, open + one write each) and requires each
follower's count to be 0; mutant test_multi_voter_idle_mutant_retained_poll.patch restores the
poll and must fail.
Jobs at Detent:91d95f86: idle test 261201-041326-ff4916 (A1, A2); mutant --fails-without
261201-041301-0a6a24 (A1); contention 261201-041334-f10439 (2 concurrent x4 beside 8 hogs, all 8
must pass, A1). Superseded: 261201-041253-d05506 (named a target that does not exist), cancelled.

Session 6 (2026-12-01): results at Detent:91d95f86: idle test 261201-041326-ff4916 passed;
mutant 261201-041301-0a6a24 failed on the counter (node 0: 102 polls, node 2: 17); contention
261201-041334-f10439: turns in bound and 0 polls in all 8 runs, but a4 failed the old burst rule
(16 x 200, 14 x transport failure, 18 x 503) and b3 passed with 39 of 48. Burst rewritten at
Detent:b00d8581: every 503 and every failed connection is retried with the same nonce or contents
until 25 s (a same-nonce open and a same-content transaction return the original outcome), outcomes
named ("503 admission_full", "timeout", the exception's class), no 0; rounds of 48 writes repeat
(<= 8) until each follower's new /v1/health `peer_retained_io_turns` (turns that ended with a
retained input while the Worker persists) is nonzero, which proves the state was exercised;
`peer_retained_io_polls` must be 0. Turn bounds unchanged (D152).
test_daemon_stop (CI run 46644208266, all 7 platform jobs; main green): the lone voter's leader
wait ends before the test's SIGSTOP lands. Probe 261201-050028-69d3a4 (this Mac): launch to
ready 344-415 ms at the head vs 909-1586 ms with next_deadline() removed from the idle sleep;
the test passes 5/5 both ways here (slow F_FULLFSYNC), fails 3/3 attempts on CI's fast disks.
Cause: the idle sleep now ends at the Worker's next deadline, and X5 makes a lone voter's
election due at once, so it elects as soon as its vote is durable. Fix is outside the file set: B5.

Session 7 (2026-12-01): results at Detent:b00d8581: A1/A2 1d85ee passed; mutant 53e14d and
contention 850dea (3 of 8 runs) failed for the wrong reason, "no input waited on a persisting
Worker in 8 burst rounds"; CI 46653061885: linux-x86_64-clang and -gcc fail
test_authority_daemon_stop (B5) and test_authority_multi_voter_idle (both followers 0 turns, 0
polls after 8 rounds). Why the burst cannot do it: consensus core.h sends a peer with a flight in
flight nothing until rpc_timeout (500 ms), so an input reaches a persisting follower only when its
write outlasts rpc_timeout. Lead's ruling: create the condition by construction.
Detent:667cd753: new test_authority_multi_voter_persist (tests/detent_authority/
test_multi_voter_idle_persist.cc): three Services in one process from the idle test's
configurations (`test_multi_voter_idle.py --persist TEST` leases the ports and writes them), the
journal's default sync seam (sync_seams.entries[0], as authority-restart-wake's test) holds every
sync of one follower's state files (matched by device and inode under its directory) until
release; rpc_timeout 200, elections 2-4 s in-process. Per follower: a transaction commits on the
other two, the follower's sync is held, the hold lasts until its /v1/health counts a retained turn
(cap 1.5 s), then 300 ms more; checks: a sync held, peer_retained_io_turns grew, polls == 0.
Linux runs it on storage_backend "fallback": the native ring syncs past the seam. The idle test
drops its burst (turn and admission checks unchanged, D152). Mutant job requires all 3 runs to fail
on the polls message.

Session 8 (2026-12-01): jobs 977958 (mutant) and 22de63 (contention) passed at Detent:667cd753
(3 of 3 mutant runs failed on the polls; contention 8 of 8). CI 46657473504 at dc9308ae: only
test_authority_daemon_stop failed (7 platforms), so the new idle and persist tests pass on Linux,
macOS and the sanitizers. server-composition-adoption landed: merged main at Detent:18ae8eb1
(clean). B5 option 1 (msg-4) at Detent:5c142ab2: the leader wait is
detent::authority::wait_for_leader (src/detent_authority/leader_wait.hh); its leader, stop and
failure exits and the other-voters case are checked by test_authority_leader_wait; main.cc builds
its stop signals before taking the pidfile and test_daemon_stop signals as soon as the pidfile has
the pid (5 attempts), keeping the process end to end. The failure half of the shell test is
unchanged (chmod after listening; its exit is the unit test's). Jobs rerun at the merge.

Session 9 (2026-12-02): merged main (Detent:59060dd8, authority-restart-wake landed) at
Detent:1d6ad9f6. service_runtime.cc conflicts resolved keeping both: restart-wake's StorageWait,
sync slots, sliced sleep, idle() start loops and publish_health moved ahead of the try; this
quest's in_flight() (fetches, not peers), no wake_by (start loops sleep to storage_wait on
idle()), the Peers and fetch wakes beside the timed history PosixIO, and the two retained-I/O
counters added to the moved health snapshot. The no-wake mutant patch regenerated at
Detent:fba92f76 (its context moved). Build first, then the chain below.

Session 10 (2026-12-02): review r1 CHANGES at Detent:daf8e7e2
(.campaign/detent/reviews/multi-voter-idle-wake-correctness.md; runtime approved). Fixes at
Detent:3b99efbf: F1, test_authority_leader_wait links task::asio (the build failed on every
platform, 2e9c85). F2, the idle test writes credentials to a private secrets file (D175) and starts
the daemon with --config (main removed --authority); the persist test loads the same files. F3,
tests/detent_authority/test_multi_voter_idle_mutant.sh runs either mutant and exits 1 only when every
run failed on the mutant's own check (no_wake: "frames waited above 16 ms"; retained_poll: "polls for
an input retained by a persisting Worker") with no startup failure; both mutant jobs run it. N4: the
retained-poll patch regenerated. Then main merged again at Detent:4256250e (main was rewritten:
restart-wake's landing merge restored at b555c576); MAP.md and state.json are main's, so the branch
differs from main only in the file set and this journal (lead's msg on docs/AUTHORITY_READINESS.md and
test_restart_wake.cc: both identical to main's, they came from the old merge base).
Not done (non-blocking): N1 (persist does not bound the post-release wait), N5 (no multi-voter stop
timing test).

Session 11 (2026-12-02): the r1 evidence failed. 1. CI 46889802424 at Detent:5167932c failed
test_authority_daemon_stop on all 7 platforms: "a runtime failure did not reach the parent (status
0)", with an empty stderr. Not a product defect: the parent reports ready only after
wait_for_leader returns with a leader, so the lone voter had elected itself before the shell's
chmod 000 (after "listening") could fail anything; this Mac's slower fsync keeps the old test
passing (3 of 3 with the head binary). Fix Detent:be6a8d4b: the failure half restarts the node on
its own journal with the data directory read-only (500). The journal opens and the worker fences on
its first write there (the manifest is renamed at every restart: its inode changes), so the leader
wait ends with "authority stopped before a leader was elected: authority worker fenced", 15 of 15
runs here; the checks are unchanged. Fails without: a mutant whose leader wait ignores failure()
must fail on "STARTUP: restart: the parent was still waiting after 20 s".
2. The no_wake mutant job 4b6d83: both runs (slot build of 60109f89, the job's own commit) died on
`assert leader() == chief` ("leadership moved during the idle window"), which preceded the
per-voter checks, so the late admissions were never reported. The leadership check is now one more
failure after the per-voter checks (Detent:be6a8d4b), so the mutant reports its admissions.
3. Main merged at Detent:7c05769a (relay-service-test-flake-2; no file of this quest). Evidence
resubmitted with --build and --force, each building its own commit in the slot.

Session 12 (2026-12-02), round 3: `--daemonize` startup and stop (owner rule V5: table, class sweep,
whole-mechanism re-review). Failure: suite 261202-060825-e5d291 and CI linux-tsan 46899240211, "STARTUP:
--daemonize reported ready after a SIGTERM (status 1): daemon exited without reporting readiness". Cause,
from the crash report ~/Library/Logs/DiagnosticReports/detent-authority-2026-12-02-071021.ips: SIGABRT,
std::terminate in `Service::Runtime::~Runtime` under `Service::run (.destroy)` under
`asio_scheduler::destroy_roots` in main.cc's teardown. A stop that arrives before the lifecycle starts
its first component starts none, so none is drained; teardown then destroys the authority runtime's frame
while it is still suspended. The child aborts before it writes the cause, and the parent sees only EOF.
The handler was installed (R6 puts it ahead of the pidfile); R6's signal at the pidfile lands in this row
almost every time, which is why it now fails.

### Table: where a `--daemonize` startup can end (lone voter unless noted)

Child steps in order (main.cc's run_daemon lambda; task process.hh run_daemon; task lifecycle.hh):
fork, setsid and log (task) -> stop_signals (handlers) -> ProcessLock (pidfile) -> Service constructed
(journal open or recover, runtime ready) -> HttpAsioService constructed -> lifecycle: authority start
(no-op) -> http start (bind, "listening") -> leader start (wait_for_leader) -> ready() -> serving.
The parent (task run_daemon) prints "R" as status 0; "E<what>" as status 1 with <what>; EOF as status
1 "daemon exited without reporting readiness".

| Row | Event | Daemon today (branch) | Parent today | Should print | Main |
|---|---|---|---|---|---|
| T1 fork to handlers | SIGTERM/SIGINT | default action: killed, pid not yet published | 1, "daemon exited without reporting readiness" | 1, "stopped before startup completed" | same, and the window runs past the pidfile (T2) |
| T2 pidfile to handlers | SIGTERM | empty on the branch: handlers precede the pidfile (R6) | - | - | main: default action with the pid published; 1, "exited without reporting readiness" |
| T3 handlers/pidfile to first component start (Service and http constructed) | SIGTERM | stop requested; lifecycle starts and drains nothing; teardown destroys the suspended runtime: std::terminate, SIGABRT | 1, "daemon exited without reporting readiness" | 1, "stopped before startup completed" | right: the same teardown order, but its runtime has no storage I/O in flight that early (b73425, 36 of 36 stops); this branch's prompt election makes the abort reachable (review F4) |
| T4 authority started, http not | SIGTERM | lifecycle drains authority only; http never started | 1, "stopped before startup completed" (to verify) | same | same |
| T5 listening to the leader wait | SIGTERM | authority and http drained, leader not started | 1, "stopped before startup completed" | same | same (main's old signal point) |
| T6 leader wait | SIGTERM | wait_for_leader returns at the stop; all drained | 1, "stopped before startup completed" | same | same |
| T7 leader wait | runtime failure (Service::failure()) | wait throws "authority stopped before a leader was elected: <reason>" | 1, that line | same | same |
| T8 leader wait | fenced worker (restart on a read-only directory) | failure "authority worker fenced": as T7 | 1, "...before a leader was elected: authority worker fenced" | same | same |
| T9 leader known to ready() | SIGTERM after the lifecycle's ready check | ready() writes "R", then stops | 0 | 0, and the daemon stops cleanly | same |
| T10 before T6, any phase | startup failure (Service ctor throws: storage init or recovery fenced, config) | "E<cause>" | 1, the cause | same | same |
| T11 any phase | SIGKILL, or a third stop signal (flush then SIG_DFL, by design) | killed | 1, "daemon exited without reporting readiness" | the same: the daemon cannot speak; the wait status is discarded by task's run_daemon (outside Detent) | same |
| T12 fork to leader; ready | a second stop signal | stop at fork through leader; at ready 0, then a clean stop; before the handlers several merge into one pending stop | as head | same | - |
| T13 any phase | SIGHUP, or another signal with no handler (SIGQUIT, SIGUSR1/2, SIGALRM) | default action; after ready dies without teardown | EOF | owner's call (review N7) | same |
| T14 fork, handlers, pidfile; service on | SIGPIPE | default action before main.cc's SIG_IGN; ignored from service on (ready, serves, a later SIGTERM stops cleanly) | EOF; then 0 | same | same |
| T15 listening | http bind fails (port in use) | teardown, no abort | 1, "bind: Address already in use" | same | same |
| T16 pidfile | pidfile held by a running daemon | "already running" to the shared log; the first daemon serves on | 0, nothing printed | owner's call (review N8) | same |
| T17 any phase | the parent is killed | goes on to ready; the "R" write fails (EPIPE), logs "report daemon readiness: Broken pipe", tears down, exits | parent 143 | same: nobody is left to serve | same |
| T18 any phase | startup over 30 s | killed: SIGTERM, then SIGKILL 1 s later | 1, "daemon startup timed out" | same (task's) | same |
| T19 Service constructor (journal open, recovery) | a stop signal | taken once the constructor returns, then T3; past 30 s, T18 | as T3 or T18 | same | same |

Wrong rows: T1 (pre-existing), T2 (main only, fixed by R6), T3 (introduced by this branch: the
quest's runtime puts storage I/O in flight within ms of the constructor, on main's latent teardown
order; main is right in 36 of 36 runs, b73425, and the head without the drain aborts 32 of 36,
9f511f; round 3's drain fixes it). T12-T19 from the review (F3) are right at the head. T11 is not a Detent defect (follow-up for task: report the child's wait status).
Fixes: T3, teardown drains the authority before it stops its owner, whether or not the lifecycle started
the authority component (its runtime runs from construction; drain is idempotent). T1, run_daemon's
child starts with SIGINT and SIGTERM blocked (a pthread_atfork child handler armed only around
run_daemon's fork; the parent's mask is unchanged), unblocked once stop_signals is installed: a stop
before the handlers stays pending and is taken by them.
Sweep: a test-only twin of main.cc (DETENT_AUTHORITY_STOP_HOOK, built in tests/detent_authority, never
installed) sends itself SIGTERM at a named phase (DETENT_AUTHORITY_STOP_AT: fork, handlers, pidfile,
service, authority, listening, leader, ready) and, once handlers exist, waits until the stop is
requested, so each row is exact. test_daemon_stop.sh drives every phase and checks status and message
by value, and that the hook's log line shows the phase ran. T7 is test_authority_leader_wait's; T8 is
test_daemon_stop's restart half; T10 stays with the existing startup tests.

Round 3 code, Detent:15848aae: teardown drains the authority (T3); the fork's child starts with
SIGINT/SIGTERM blocked until stop_signals (T1); test_daemon_stop.sh sweeps fork, handlers, pidfile,
service, authority, listening, leader and ready through the hooked twin, every phase checked by status
and exact message, plus the hook's log line proving the phase ran. Local, quiet light: built; the test
passed 3 of 3. The teardown-drain mutant locally: phase service aborts ("daemon exited without
reporting readiness", status 1); fork, handlers and pidfile passed without the drain: whether the
destroyed runtime frame terminates depends on its state (the service phase's hook waits, so the runtime
is serving); the earlier rows reach the same transition (the lifecycle starts no component) with the
runtime just started. The class is that one transition, so its mutant requires service and allows the
earlier three. Main probe: 261202-072923-1f5eae (probe branch probe/multi-voter-idle-wake-stop-main,
Detent:ee83c989 = main cfd2dc87 + the hooks, twin and sweep, no fixes).

Session 13 (2026-12-02), review r3 (CHANGES, .campaign/detent/reviews/multi-voter-idle-wake-correctness.md)
at code Detent:df9473b4; no product code changed (only the twin's hook):
- F1: the sweep waited for nothing before grepping the hook's line, so e8d884 (ready at listening) also
  failed the ready row. Class: every row's hook check after a parent that returns early. Fix: one
  bounded wait (20 s, ends once no process of the row is alive) before every row's check.
  Fails-without: ready-at-listening, rerun, must fail on exactly listening and leader.
- F2: no SIGINT row. Fix: hook signal from DETENT_AUTHORITY_STOP_SIGNAL; every row starts the twin
  through Python with SIGINT at SIG_DFL; row fork:INT ("phase fork (SIGINT)"). Fails-without:
  sigint-block (327c95's mutation), must fail on exactly that row. Class: the stop_set's two signals
  at the one window before the handlers; SIGTERM's is fork-block's row, SIGINT's this one.
- F3: T12-T19 in the table above and in docs/mechanisms/server-composition.md (with N6).
- F4: T3 attribution corrected above and in R8/R9; the doc states the drain's reason, no history.
- Local, quiet light: the sweep passed 3 of 3; sigint-block and ready-at-listening each failed on
  exactly their rows.
Every daemon-stop mutant asserts its exact set of STARTUP lines, so all five are rerun with the
new SIGINT row, plus sigint-block.

## Next

0. Read the jobs at Detent:5c142ab2 whole (Evidence); push; CI must be green incl.
   test_authority_daemon_stop and test_authority_leader_wait.
1. Lands after authority-restart-wake (`after`); then merge main and rerun what the merge changes.

Messages: msg-4 (lead, B5 ruling: option 1 after server-composition-adoption lands; R3
accepted): acknowledged; main.cc and src/detent_cli/** untouched until the lead says it landed;
the jobs at b00d8581 ran as they were (results above). msg-1, msg-2 (lead): answered, B1-B3 resolved as ruled; main merged at Detent:24e58ef5
and built first (261201-014655-a6a438). msg-3 (lead, B4): done as ruled: the owner-loop change and
the add_test are committed on the branch although both files are held; correctness is proved with
light jobs; exclusive runs wait for the widened set and the merge.

## Blocked on

B5 (test_daemon_stop, files outside the set): both halves of tests/detent_authority/test_daemon_stop.sh
(SIGTERM during the leader wait; chmod 000 during the leader wait) need a lone voter's leader wait to
stay open after "listening" long enough for the shell to act; on main it lasted ~1 s because the
idle sleep ignored the election deadline. No configuration holds a lone voter's election (X5).
Options:
1. Recommended: extract main.cc's leader wait (loop + "stopped before startup completed" +
   failure cause) into one detent_cli function over has_leader/failure/stop predicates, unit-test
   its three exits deterministically, and keep the shell test for the signal path with the
   handlers installed before the pidfile is written and the signal sent at the pidfile. Files:
   src/detent_authority/main.cc, src/detent_cli/daemon.{hh,cc} or a new detent_cli file, a unit
   test, tests/detent_authority/test_daemon_stop.sh, its CMakeLists entry.
2. Shell only plus main.cc: handlers before the pidfile, signal at the pidfile, more attempts.
   Still a race (pidfile to ready is tens of ms on fast disks); weaker than main's.
3. Exclude lone voters from next_deadline(): rejected, it restores a ~1 s startup delay
   (probe above) to keep a test window open.
Earlier: B4 (file set, msg-492) ruled in msg-3: commit now, the set widens as the holders land.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261202-100608-7a040e, 261202-075416-d3c8a3 (contention, r3); fails without: 261202-100658-e1ba02 (retained_poll) |
| A2 | 261202-100608-7a040e; fails without: 261202-100703-33a994 (no_wake) |
| A3 | 261202-100641-aa32b9 (suite), CI after the push; fails without: 60d7d2 (teardown-drain, T3), 7276f6 (fork-block, T1 both signals), 1131d1 (sigint-block, T1 SIGINT), 40e062 (stop-message, T1 and T3-T6), 633f6b (ready-at-listening, T5, T6), b81a27 (leader-failure, T7, T8) |

Round 4 at Detent:7d9cfa92 (code df9473b4), each job building its own commit (--build, --force).
Confirming job per review r3 finding: F1 633f6b (ready-at-listening fails on exactly listening and
leader) and 7a040e; F2 1131d1 (sigint-block fails on exactly "phase fork (SIGINT)") and 7a040e;
F3, F4 (journal and docs only) aa32b9. Superseded at r3: 36cd66, 564e8e, b7ee4f, b6636d, e8d884,
170448, 20dbfb, adf7c9, 20c0df.

Round 3 at Detent:3be06438 (code 15848aae), each job building its own commit (--build, --force):
tests 36cd66 (the phase sweep is in test_authority_daemon_stop); mutants per row, each asserting its
rows' exact lines and no other phase's: 564e8e teardown-drain (service aborts; fork, handlers, pidfile
may), b7ee4f fork-block (fork dies by the default action), b6636d stop-message (fork..leader report
ready, status 0), e8d884 ready-at-listening (listening and leader report ready), 170448 leader-failure
(the restart half's parent waits 20 s); contention d3c8a3; suite 20dbfb. T9 (a stop after the ready
decision) is checked by value in 36cd66 (status 0, the daemon exits, "shutting down"); no main.cc
mutation separates it from a correct stop, since run_daemon reports ready whenever run returns 0.
Probe at main 1f5eae: which rows fail at main (expected T1 fork, T2 pidfile by the default action, T3).
Superseded at Detent:1ad99ae7 (r2): f5caad, b94dac (one-argument test), b16df7, e5d291 (failed: T3).

Round 2 at Detent:1ad99ae7, each job building its own commit (--build, --force; one slot, serial):
tests f5caad (idle, persist, leader wait, daemon stop/ready/sigterm, restart wake); mutants 20c0df
(no_wake, must fail on "frames waited above 16 ms") and adf7c9 (retained_poll); daemon stop
mutant b94dac (leader wait ignores failure(): must fail on "STARTUP: restart: the parent was still
waiting after 20 s"); F3 probe 59e1fd (startup failure not counted, runner exits 0); contention
b16df7; suite e5d291. Confirming job per finding: F1 f5caad (build, test_authority_leader_wait);
F2 f5caad (idle and persist start and pass); F3 20c0df and 59e1fd. Lead's r1 items: 1 (daemon
stop) f5caad, b94dac and CI; 2 (no_wake reason) 20c0df; 3 resubmitted as above.
Superseded at Detent:60109f89 (r1): 5b5ea6, d40abf (passed), 4b6d83 (failed: leadership assert),
993d68, 2864ed, 3f380c, 41453f (skipped).

Chain at Detent:60109f89 (r1 fixes), each after the one before: build 5b5ea6, tests d40abf,
mutants 4b6d83 (no_wake) and 993d68 (retained_poll), F3 probe 2864ed, contention 3f380c, suite 41453f.
Confirming job per finding: F1 5b5ea6 (build) and d40abf (test_authority_leader_wait); F2 d40abf
(idle and persist start and pass); F3 4b6d83 (asserts the admission reason) and probe 2864ed (a
startup failure is not counted: the runner exits 0 with --authority restored).
Superseded at Detent:daf8e7e2/449aaa12 (build failed, F1; the rest skipped or failed on F2): 2e9c85,
70b30b, acc30c, a90d00, 3391b5, d7e6d7, ce5627, ef8d17, 42a73e.

Reruns at Detent:449aaa12 (status asked for them): ce5627 (of ff4916), ef8d17 (of 1d85ee),
42a73e (of e65c50), all A1/A2 idle-test runs.
Superseded chain at Detent:8c738e47: b33890, a34f6f, 55f3f6, 00c702, 33eb40, e46890.

Queued at Detent:f64123ed (head) and Detent:2bdbc4b3 (test only, main's owner loop), all after
the merge build 261201-014655-a6a438:
- A1 base, --fails-without: 261201-015147-3ecf0c (2bdbc4b3; must fail on turns).
- A1/A2 head: 261201-015718-6c39c7.
- A2 mutant (no Peers wake), --fails-without: 261201-015721-8d609b.
- A3 suite at head: 261201-015723-6e2089; CI after the push.
Cancelled (superseded by the commit): probe 261201-015551-147f45.

Probe jobs (not evidence): 261121-131854-a90774 (build, consensus a73c6e3 cascade),
261121-131855-852b66 (check_pins at the same commit): failed, 3 mismatches, as B2 predicts:
completion d8b538c declares task 18eb516, http_lib c813531 and reactor ab69cf2 declare bdafa5f,
the manifest pins 95798a0. The build job failed at configure: `completion::asio` not built (B2).

## Result

None yet.

## Rulings I made

- R9 (review r3): F1, the sweep waits up to 20 s for the hook's log line (ending early once no
  process of the row is alive) before calling it missing, so a wrong early ready cannot also fail
  a later row. F2, the hook takes DETENT_AUTHORITY_STOP_SIGNAL=INT, every row launches the twin
  through Python with SIGINT at SIG_DFL (bash's `&` starts it ignored; Python is the test
  dependency CMake already finds), and row fork:INT pins T1's SIGINT half. Nits N1-N10 not taken:
  N3, N7, N8 are follow-ups or owner calls named in the review.

- R8: the round-3 table lives in this journal and, since main 9a3e3916 put it in the file set, in
  docs/mechanisms/server-composition.md ("Where a `--daemonize` startup ends", T1-T19).
  T11 (SIGKILL or a third signal: the parent cannot name a cause) is a task follow-up: run_daemon
  discards the child's wait status; not edited (another repository).

- R7: the phase sweep uses a test-only twin of main.cc, `detent-authority-stop-hooked`, defined in
  tests/detent_authority/CMakeLists.txt with DETENT_AUTHORITY_STOP_HOOK (precedent:
  detent_reader_hooked); the shipped binary's `stop_at` is an empty function and reads no
  environment. T1's fix is a pthread_atfork child handler armed only for run_daemon's fork (the fork
  is task's), so the parent's mask, and so its ^C, are unchanged.

- R6: test_daemon_stop's stop half keeps 5 attempts at the pidfile (main: 3 at "listening"): the
  window now opens at the pidfile, earlier than main's, and each attempt still requires "stopped
  before startup completed". Its failure half needs no attempts: it fails by construction.

- R5: the idle test's leadership check moves after the per-voter checks and becomes a failure
  entry, not an assert: it still fails the run, and a run that loses its leader reports why.

- R4: the retained-input check moves from the process test's burst to an in-process test that holds
  one follower's syncs through the journal's sync seam (lead's ruling: by construction; no
  production switch). Files: tests/detent_authority/test_multi_voter_idle_persist.cc (in the set),
  tests/detent_authority/CMakeLists.txt (outside the set, named here before the edit: one
  add_executable and add_test, beside msg-3's add_test). In-process timing: rpc_timeout 200,
  election 2000-4000, so the hold (< 1.5 s) never starts an election.

- R3: the burst's proof of exercise is a counter, not a write count: /v1/health gains
  `peer_retained_io_turns` beside `peer_retained_io_polls` (same file as R2). All writes must
  still be acknowledged within 25 s.

- R2: the fix and its counter edit src/detent_authority/service_runtime.cc, held, under msg-3's
  ruling (owner-loop change committed although held). The condition is `busy() && active`, not
  any I/O in flight: only a busy Core refuses every input until a completion that wakes the owner;
  other refusals (output, maintenance, pressure) can clear within a turn and keep the poll.

- R1: the probe commit Detent:eab1d2d9 edits cmake/dependencies.json, outside the file set, because
  the assignment names the pin bump; it moves journal, completion and task with consensus because no
  consensus main commit past 0acfaff pins the journal Detent pins. Reverted at Detent:810d2d31.
