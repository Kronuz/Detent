# multi-voter-idle-wake review: correctness

Commit: Detent:6f988acd967358e13bfaeba98e9c10fc6830da7a (code Detent:15848aae; 3be06438 and 6f988acd add only the journal)
Verdict: CHANGES
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Round 3, whole mechanism (owner rule V5): `--daemonize` startup and stop end to end, from the fork
through the signal handling, the pidfile, the lifecycle's components, the leader wait and the
parent's status and message, to teardown.

The round 3 code is right. Every row I drove at the head ends as it should, both the table's rows
and the rows it lacks: 86 probe runs, at the 8 phases and outside them, with 0 mismatches (39ed1d,
da11d5, dee052, 9f511f's head arm). CHANGES for two reasons:
1. A cited fails-without failed (F1). The cause is a race in the test's hook check that only that
   mutant can reach.
2. SIGINT, half of T1's fix, has no test, and a mutant without it passes (F2).
Two findings do not block:
- The table lacks eight rows, all right at the head and recorded here (F3).
- The journal's "T3 is pre-existing on main" is contradicted by runs at main (F4).

The six questions:
1. Table complete: no. It lacks T12-T19, listed below, and each of them behaves right at the head
   (F3, not blocking).
2. Rows right, sweep exact: every row is right. The sweep is exact:
   - The hook kills at the phase, and once handlers exist it holds the phase until the stop is
     requested.
   - At fork, the block keeps the signal pending.
   - Each row is checked by status and exact line, except ready (N4) and T8 (N5).
   - Its gaps are SIGINT (F2) and e8d884 (F1).
3. The fork block: run_daemon's fork is the only one that arms it (main.cc:287-290), and the flag is
   cleared before any other thread or fork in the child (main.cc:294). The parent's mask is never
   touched, because the handler runs in the child only. The main thread unblocks right after
   stop_signals (main.cc:296); every path that skips that ends the child with "E<cause>". The signal
   thread keeps the block (N1).
4. The teardown drain:
   - It is idempotent (service.cc:131-140). After the first drain, the next ones (the
     lifecycle's, the teardown's, ~Service's) return at once.
   - It cannot hang: the runtime checks `stopping_` every turn (service_runtime.cc:1127-1132), and
     the drain waits only on its storage settle (2478-2494). A third signal still exits, because
     stop_signals lives through the teardown.
   - It holds under in-flight I/O (9f511f) and in every phase (39ed1d).
5. The twin cannot ship:
   - It is defined only under DETENT_BUILD_TESTS (CMakeLists.txt:142-143;
     tests/detent_authority/CMakeLists.txt:126-131), and has no install rule; only detent-authority
     is installed (src/CMakeLists.txt:132).
   - The shipped binary has no hook strings (dee052).
6. The idle-wake runtime: intact. service*.cc and .hh are byte-identical since round 1 (fba92f76),
   and 36cd66, d3c8a3, 20dbfb and CI pass at r3. The A1 and A2 mutants need a rerun at the head
   (N9).

## Evidence I relied on

- 261202-075345-36cd66, at 3be06438 (code 15848aae): 8 of 8 passed. Those are the idle, persist,
  leader-wait, daemon stop (14.64 s), daemon ready, daemon SIGTERM, restart-wake and TLS tests.
- 261202-075416-d3c8a3, at 3be06438: 4 contention rounds, 0 failed runs. Followers took 159-165
  turns in 10.52-10.56 s against bounds of 322-334. Leaders took 423-433 turns against bounds of
  733-749. At most 1 frame per voter waited above 16 ms, and the persist half held 1 sync with 0 polls.
- The round 3 mutants, at 3be06438, read whole:
  - 564e8e (no teardown drain): only phase service fails, with the EOF line.
  - b7ee4f (no fork block): only phase fork fails, with the EOF line.
  - b6636d (no stop message): fork through leader report status 0.
  - 170448 (the leader wait ignores failure()): "restart: the parent was still waiting after 20 s".
  - Each failed on exactly its rows, as it must.
- 261202-075400-e8d884 (ready() at listening): failed. See F1.
- 261202-072923-1f5eae, the main probe (ee83c989 = main cfd2dc87 plus the hooks, the twin and the
  sweep): 3 of 3 runs. Phase fork (T1) and phase pidfile (T2; main takes the pidfile before its
  handlers) end with "daemon exited without reporting readiness". Handlers and service report the
  stop correctly, 3 of 3. See F4.
- CI 46920362931 at 6f988acd is green on every job; freebsd-x86_64 and headers are skipped by the
  plan. From the job logs, test_authority_daemon_stop ran and passed on every platform:
  - Linux: 0.74-0.79 s on clang, tsan and asan-ubsan.
  - macOS: 2.41 s on arm64 and 3.05 s on x86_64.
  - The idle, persist and leader-wait tests also passed on every platform.
- 261202-075423-20dbfb, the suite at 3be06438: 100% passed out of 240, with test_authority_daemon_stop
  at 11.81 s. test_local_trusted_paths was skipped on this host; it is unrelated and passes in CI's
  macos-arm64.

## What I checked myself

The scripts are in `.scratch/detent/review-multi-voter-idle-wake-correctness/`, under the `r3_*`
names. `r3_common.sh` holds the phase runner and the checks every row is held to. Its probe twin
generalizes the test hook: it sends PROBE_SIGNAL, PROBE_COUNT times, to itself or (with
PROBE_PARENT) to its parent. Unless jobs say otherwise, they ran at 6f988acd, light, in slot
review-mvi-correctness.

- 261202-082204-dee052 (r3_shipped.sh, the shipped binary): 0 mismatches.
  - Hook strings: 0 in detent-authority, 1 in the twin.
  - Port in use: 1, "bind: Address already in use"; "shutting down" in the log, no abort (T15).
  - `storage_backend: native` on macOS: 1, "explicit storage backend policy currently requires
    Linux" (T10).
  - A data directory under a regular file: 1, "filesystem error: in create_directory: Not a
    directory" (T10).
  - A second daemon on a held pidfile: 0, nothing printed; "already running" goes to the shared
    log, and the first daemon is still alive (T16).
  - SIGHUP after ready: the daemon dies within 5 s with no "shutting down" (T13).
- 261202-082153-39ed1d (r3_signals.sh, the probe twin): 35 rows, 0 mismatches.
  - SIGINT (launched with SIGINT at its default, since bash's `&` starts a job with it ignored) and
    two SIGTERMs: each reports the stop at fork through leader. At ready each gives 0, and then
    the daemon stops cleanly within 20 s with no abort.
  - SIGHUP: EOF at all 8 phases.
  - SIGPIPE: EOF at fork, handlers and pidfile. From service on it is ignored: ready, still
    serving 1 s later, and a SIGTERM then stops it cleanly.
  - Three SIGTERMs: at fork they are one pending signal, a reported stop. At handlers and leader,
    EOF.
- 261202-082159-da11d5 (r3_parent.sh): 0 mismatches.
  - The hook sends SIGTERM to the parent at each of the 8 phases and waits until it is reparented.
    The parent exits 143. The daemon logs "report daemon readiness: Broken pipe" and "shutting
    down", then exits, with no abort (T17).
  - SIGSTOP in the leader wait: the parent returns after 32 s with 1, "daemon startup timed out",
    and the child is gone (T18).
- 261202-082210-327c95 (r3_sigint_gap.sh): the mutant drops `sigaddset(&set, SIGINT)` from
  stop_set (main.cc:53). On it, the shipped test_daemon_stop.sh passes (exit 0), and a SIGINT at fork
  then ends the child by the default action: 1, "daemon exited without reporting readiness". At the
  head, 39ed1d's int-fork reports the stop (F2).
- 261202-084418-b73425 (r3_attrib.sh at ee83c989 = main plus the hooks, slot detent-mvi-stop-main):
  the twin's "service" stop is timed 0-50 ms after the lone voter's own election (12 delays x 3
  runs). Result: 36 stops, 0 aborts; every run had its leader at the stop.
- 261202-084422-9f511f (r3_attrib.sh at 6f988acd, the same timing as b73425), in two arms:
  - Without the drain (the head with main.cc:366 removed): 32 of 36 runs abort ("libc++abi:
    terminating", EOF at the parent). Every delay from 0 to 20 ms aborted 3 of 3, and 30 ms 2 of 3.
    Only 50 ms stopped cleanly, 3 of 3.
  - As is: 36 stops, 0 aborts.
  - So the drain holds while the leader's first storage I/O is in flight (F4).
- 261202-084457-fb09ae (r3_e8d884.sh): e8d884's mutation, phase ready, 3 runs. In 3 of 3, status
  is 0 and the hook line is missing when the parent returns. It is present within 10 s, and the
  daemon then stops cleanly (F1).

Read whole:
- main.cc at 15848aae.
- From task 477a7d3:
  - `run_daemon` (process.hh:152-229).
  - `stop_signals` (lifecycle.hh:321-422).
- From the authority service:
  - `Service`'s constructor, destructor and `drain` (service.cc:96-140).
  - The runtime's stop check (service_runtime.cc:1127-1132).
  - The runtime's post-loop settle (service_runtime.cc:2478-2494).
- leader_wait.hh.
- test_daemon_stop.sh and test_daemon_sigterm.sh.
- The twin's CMake.

## The table, completed

The journal's T1-T11, with my verdict, and the rows it lacks, T12-T19. Phases are the sweep's:
fork, handlers, pidfile, service, authority, listening, leader, ready. "EOF" is the parent's 1,
"daemon exited without reporting readiness". "Stop" is the parent's 1, "stopped before startup
completed" (main.cc:375).

| Row | Event | Head | Right | Pinned by |
|---|---|---|---|---|
| T1 | SIGTERM, fork to handlers | stop: the atfork block holds it until the handlers (main.cc:289, 294-296) | yes | sweep fork; mutant b7ee4f |
| T1 | SIGINT, fork to handlers | stop at every phase before ready; at ready, 0, then a clean stop (39ed1d int-*) | yes | nothing (F2) |
| T2 | SIGTERM, pidfile before handlers | empty: the handlers come first (main.cc:293-298) | yes | sweep handlers and pidfile |
| T3 | SIGTERM, handlers to the lifecycle | stop: teardown drains the runtime (main.cc:366) | yes | sweep pidfile and service; mutant 564e8e |
| T4 | SIGTERM, authority started, http not | stop | yes | sweep authority |
| T5 | SIGTERM, listening to the leader wait | stop | yes | sweep listening; b6636d; e8d884 failed (F1) |
| T6 | SIGTERM in the leader wait | stop | yes | sweep leader; b6636d; e8d884 failed (F1) |
| T7 | runtime failure in the leader wait | 1, "authority stopped before a leader was elected: <reason>" | yes | test_authority_leader_wait |
| T8 | worker fenced on restart (read-only directory) | as T7 | yes | test_daemon_stop's restart half (a prefix grep, N5); mutant 170448 |
| T9 | SIGTERM after the ready check | 0, then a clean stop | yes | sweep ready (N4) |
| T10 | a startup failure before the lifecycle | 1, the cause | yes | dee052 |
| T11 | SIGKILL, or a third stop signal after the handlers | EOF | yes, by design (task's run_daemon drops the wait status) | 39ed1d term3-handlers and term3-leader (EOF); before the handlers, three merge into one pending stop (term3-fork) |
| T12 | a second stop signal | stop at fork through leader; at ready, 0, then a clean stop | yes | 39ed1d term2-*; no test |
| T13 | SIGHUP, or any other signal with no handler (SIGQUIT, SIGUSR1, SIGUSR2, SIGALRM) | EOF at all 8 phases (39ed1d hup-*); after ready, the daemon dies without its teardown or "shutting down" (dee052) | pre-existing; the owner's call (N7) | no test |
| T14 | SIGPIPE | EOF at fork, handlers and pidfile, the default action before main.cc:303's SIG_IGN; from service on it is ignored, the daemon reports ready, serves, and a later SIGTERM stops it cleanly | yes | 39ed1d pipe-*; no test |
| T15 | http start failure (port in use) | 1, "bind: Address already in use"; the log shows the teardown, no abort | yes | dee052 |
| T16 | the pidfile is held by a running daemon | 0, nothing on the terminal; "already running" goes to the shared log; the first daemon keeps serving | pre-existing; the owner's call (N8) | dee052 |
| T17 | the parent is killed during startup | parent 143 at all 8 phases; the daemon goes on to ready, where the write fails (EPIPE, SIGPIPE ignored), logs "report daemon readiness: Broken pipe", tears down and exits | yes: no one is left to serve the start | da11d5 parent-*; no test |
| T18 | startup takes over 30 s (here the child is stopped in the leader wait) | after 32 s: 1, "daemon startup timed out"; the child is killed (SIGTERM, then SIGKILL 1 s later) | yes (task's) | da11d5 stopped-leader; task's process_test |
| T19 | a stop during the Service constructor (journal open or recovery) | the stop is taken only once the constructor returns (main.cc:319), then T3; past 30 s, T18 | yes | read only |

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | gap | The fails-without job for T5 and T6 failed: e8d884 (ready() also at listening) printed "phase ready: the hook never ran (status 0)" besides its own rows, so it did not fail on exactly listening and leader. Under that mutant the parent returns at listening, before the daemon reaches the ready hook, and the test greps the log at once (test_daemon_stop.sh:61). At the head the hook line is written before ready() writes "R" (main.cc:350-351), so the head is not affected. | e8d884 log; fb09ae: 3 of 3 runs, the line is missing when the parent returns and present within 10 s, and the daemon then stops cleanly | Make "never ran" mean never: wait for the hook line, bounded like `finish`, before reporting it (test_daemon_stop.sh:61), or let e8d884 allow the ready row. The first is better, because it removes the race for any future mutant. Rerun e8d884 at the fix; it must fail on exactly listening and leader. |
| F2 | yes | gap | Half of T1's fix has no test. stop_set blocks SIGINT and SIGTERM (main.cc:53-54), but the sweep sends only SIGTERM. A mutant without SIGINT in the block passes test_daemon_stop.sh, while a SIGINT at fork then kills the child (EOF). The head is right: SIGINT is reported as a stop at every phase before ready. | 327c95; 39ed1d int-* | Add a SIGINT row, at fork at least, to the sweep. The twin's hook would take the signal from the environment, and the launch must reset SIGINT to its default, because bash's `&` starts the job with SIGINT ignored. r3_common.sh's `default-int` is one way. Keep 327c95's mutation as its fails-without, asserting the fork row. |
| F3 | no | gap | The table (journal, round 3) lacks rows the mechanism has: T12-T19 above. None of them shows a wrong behavior at the head. They are a second stop signal, SIGHUP and the other signals with no handler, SIGPIPE before and after its SIG_IGN, an http start failure, a held pidfile, the parent killed, the 30 s timeout, and a stop during the Service constructor. V5 asks for the whole table. This is not blocking, because each missing row is shown right by a run and is recorded here. | 39ed1d, da11d5, dee052; main.cc:303, 319 | Carry T12-T19 into the journal's table, or into docs/mechanisms/server-composition.md, which is now in the file set (main 9a3e3916), with F4's correction. No code change. A test for T12 is optional (N10). |
| F4 | no | gap | The journal calls T3 pre-existing on main, and the runs contradict it. In every state I drove at main, a stop that leaves the authority undrained is reported correctly. The same timing aborts the head once its drain is removed. The teardown order that stops the owner before the runtime settles is main's (main.cc:366's drain is new). What makes it reachable is this branch's prompt election (service_runtime.cc:2339-2341, next_deadline), which puts storage I/O in flight within milliseconds of the constructor. The drain is the right fix either way: it is the order ~Service already keeps (service.cc:110-117). | 1f5eae (main: handlers and service right, 3 of 3); b73425 (main, 0-50 ms after the election: 36 of 36 stops); 9f511f (the head without the drain: 32 of 36 abort; as is: 36 of 36 stops) | Correct T3's attribution in the journal's table and in the landing text: it is introduced by this branch's runtime, on main's latent teardown order. This goes with F3's edit. |
| N1 | no | nit | The stop_signals thread is created before the unblock and keeps SIGINT and SIGTERM blocked (lifecycle.hh:337; main.cc:296 unblocks only the main thread). A third signal's raise() therefore stays pending on that thread, and the process ends by `_Exit(128+sig)` (lifecycle.hh:410-411) rather than by the signal. No one waits on the daemon's status, so this cannot be observed. | lifecycle.hh:337, 405-411; 39ed1d term3-* | Optional: unblock in the signal thread too (task), or block before constructing stop_signals' thread and unblock after it. |
| N2 | no | nit | The block is set by the atfork child handler, so a signal that lands between the child's creation and that handler still takes the default action. Only a group or name signal (`kill 0`, `pkill`) can reach a child whose pid nobody knows yet, and that signal also kills the parent. | main.cc:57-61, 289 | Optional: block in a prepare handler and restore in a parent handler; the child inherits the mask atomically. |
| N3 | no | gap | detent-relay (main.cc:134-139) and detent-agent (main.cc:114-117) take the pidfile before stop_signals and have no block, so T1 and T2 are live in both. One shape would put the block in run_daemon itself (task, or detent_cli's re-export) rather than in each binary's main.cc. `stop_set()` also repeats stop_signals' default {SIGINT, SIGTERM} (lifecycle.hh:323). | file:line as cited | A follow-up quest outside this file set. |
| N4 | no | gap | T9's daemonized row passes on "shutting down" in the log, which main.cc:363 writes before the teardown, so an abort later in the teardown would still pass it. The same teardown's exit 0 is checked by value only in the foreground test_daemon_sigterm.sh. | test_daemon_stop.sh:77; main.cc:363-376 | Optional: also require no `libc++abi`/terminate line in the log (r3_common.sh `no_abort`), or log a last line after destroy_roots and require it. |
| N5 | no | nit | T8 greps the prefix "authority stopped before a leader was elected", not the full line with its reason "authority worker fenced". | test_daemon_stop.sh:114 | Optional: `grep -qx` the full line. |
| N6 | no | nit | docs/mechanisms/server-composition.md:17 and :21 describe neither the fork's block nor the teardown's drain. | doc lines as cited | Fold into F3's doc edit. |
| N7 | no | gap | SIGHUP (and any other signal with no handler) kills the daemon at any time without its teardown (T13). This is pre-existing, and it is the owner's call. The options are to keep it, to make SIGHUP a stop (one more signal in stop_signals' list), or to ignore it once setsid has run. | 39ed1d hup-*; dee052 hup | Owner's call. |
| N8 | no | gap | A second `--daemonize` on a held pidfile exits 0 and prints nothing; "already running" goes only to the shared log (T16, main.cc:299, as on main). It is the owner's call. The options are to keep it, or to print the line to the terminal and exit with a distinct status. | dee052 second | Owner's call. |
| N9 | no | gap | The A1 and A2 fails-without jobs (A1's adf7c9 and A2's 20c0df, at 1ad99ae7) are stale in `campaign status` because main.cc changed. The runtime they mutate is byte-identical since round 1: `git diff fba92f76 15848aae` touches no service*.cc or .hh. | `campaign status multi-voter-idle-wake` | Rerun both at the head for the land gate. |
| N10 | no | gap | Nothing pins T12: a second stop signal hurries the stop, and before the handlers several signals merge into one pending stop. 39ed1d shows both right. | 39ed1d term2-*, term3-fork | Optional: one row with two SIGTERMs at a phase after the handlers. |

## Not run

- Linux and FreeBSD for my probes. All of them ran on this macOS host. CI's Linux jobs ran the
  shipped sweep, which sends only SIGTERM; FreeBSD is skipped by CI's plan.
- A SIGINT inherited as ignored, as a script's `&` launch leaves it: not probed. After the handlers,
  stop_signals installs over SIG_IGN (lifecycle.hh:378-386).
- SIGQUIT, SIGUSR1, SIGUSR2 and SIGALRM: not sent. main.cc installs no handler for them, the same
  mechanism as SIGHUP's.
- A drain or flush failure during a stop before ready: not driven. The lifecycle would report that
  cause in place of the stop message.
- A stop during a long journal open or recovery (T19): read, not driven.
- A multi-voter `--daemonize` start: not driven. With peers, LeaderComponent returns at once
  (main.cc:182-197), so its rows end at listening.
- The relay and the agent (N3): read only.
