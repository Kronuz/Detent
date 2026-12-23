# cli-set review: correctness

Commit: fc1a861c
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Re-review of fix round 1, Detent:4191a094..Detent:fc1a861c (code at Detent:2456e0a1 and
Detent:64145bd4; branch head Detent:daa6a47a adds journal lines only), for F1-F4 of the review at
Detent:4191a094, with D252's exec as one mechanism.

## Evidence I relied on

All at Detent:fc1a861c, every log read whole.

- test_set 261223-045835-8c87b9 (all 47 checks PASS). Its fails-without jobs each kill the test:
  retry_dropped 10345e, state_by_path cc651f, name_first 882e3e (F1), 413_kept 9b3e74 (F4),
  any_status_consumes 6de61c (N2).
- test_set_linkage 261223-045858-249609 and its mutant reader_tls a52a1a (killed): F2's link check
  holds and the check is load-bearing.
- Suite 261223-045930-55be3e (266 of 266), release goldens 4e75e4 (15 of 15), door census 418eeb
  against main's 3d39ad (PASS: every differing file is this quest's).
- A2, exclusive: 261223-045927-d26a4a, head median 8364.6 us between main's 8951.5 and main-again's
  7009.6 (A/A -21.7%, head -6.6%); the rerun 261223-062826-6383d0, head 8189.7 us against main's
  8226.6 (A/A -12.9%, head -0.4%). Head stays inside the spread in both runs.
- CI at Detent:daa6a47a: RPM 51315499731 green, the `producer` job included (5 PASS, the printed
  `sudo -u detent` line among them); Docs 51315499762 green; Release install 51315499730 green; CI
  51315500272 green on linux-tsan, linux-asan-ubsan, linux x86_64 and arm64 gcc, linux clang and
  macos-x86_64, with test_set and test_set_linkage passing on each. CI is red only because
  macos-arm64 and bindings-macos-15 were never picked up by a runner ("not acquired by Runner of
  type hosted").

## What I checked myself

Scripts under `.scratch/detent/review-cli-set-correctness-2/` in the home checkout: `run.sh probe`
(probe.py and the interposer powerloss.c), `run.sh system` (system.py with host_root.patch, which is
reverted on exit).

- Exec lifecycle, probe 261223-051945-437498, `exec_lifecycle` (every check PASS):
  1. Exit codes pass through the exec: 0 (applied), 1 (a 400), and 75 with the authority down after
     the real 30 s deadline (29.8 s); the kept request is then applied. A decoy agent's exit 42 passes
     through too.
  2. It is an exec, not a child: the agent's pid, held at `door` beside a copied detent, equals the
     pid Popen started. A sibling that is a link to the agent is followed.
  3. Arguments arrive byte for byte: `set`, `a b`, the empty word, `--`, `x\ny`, UTF-8, `--system`,
     `--config -` and JSON, with argv[0] the canonical sibling path.
  4. A sibling with mode 0644 and a sibling that is a directory each exit 1 with "cannot execute
     PATH: Permission denied". A dangling link exits 1 with "No such file or directory".
  5. The path comes from the executable, never argv[0] or PATH: argv[0] naming a decoy's directory, `./detent`
     run from its own directory, and a chain of two links whose directories hold decoys all run the
     real agent.
  6. `detent set` with no words prints the usage and exits 2 before any exec.
  The sibling lookup's three sites (`main.cc` `own_executable`) were read; Linux `/proc/self/exe` is
  exercised by CI's test_set on four Linux jobs.
- Oversized request, real founded authority, same probe, `race413`: 30 attempts at three sizes.
  270 000 bytes: 413, cleared, and the next set publishes, 10 of 10. At 600 000 bytes the first
  attempt gets `http write: Connection reset by peer` and exits 75 with the request kept. Every
  later run (59 of them, oversized and ordinary) first resends it, gets `Broken pipe` or `Connection
  reset by peer`, and exits 75. At 1 000 000 bytes it is the same, 10 of 10. The producer stays
  wedged (finding F4).
- Power loss, same probe, `powerloss`: `powerloss.c` exits the set before each durability or network
  event: F_FULLFSYNC or fsync of a file or a directory, renameat, connect. After each directory sync
  it snapshots what a power loss that drops everything after the last fsync leaves at the state
  file's name, and the harness puts that snapshot back before a rerun with another definition. Three
  starts were each crashed at every event: no session, an idle session, and a request in flight left
  by the twin at `persisted`. Every rerun exited 0, applied, with no diverged status, and a last set
  was `no_change` at the rerun's revision. That is 219 crash points with 0 failures, and the state
  ended at `sequence` 425 with nothing in flight. No applied value repeats or is lost. The probe's
  "crashed" FAIL lines are the harness's own: its event list also counted the interposer's
  `snapshot` log lines, so crash indices past the real event count ran to completion uncrashed.
- `--system` against a running system authority, probe 261223-051946-5ad7b2, without root.
  `host_root.patch` makes `Host::live`'s root `DETENT_PROBE_ROOT`, so `/var/db/detent` and
  `/Library/Application Support/Detent` sit under a scratch root this user owns, as the account owns
  them. `detent-authority --system` founds there in the foreground. Then `detent set --system NAME
  DEFINITION` gives `applied revision=1`, `NAME DEFINITION --system` gives `applied revision=2`, and
  `--system` between the words gives `no_change revision=2`. The state is
  `ROOT/var/db/detent/producer/<cluster>` (0700/0600), and nothing is written in HOME. A second login
  user and `sudo` are not reachable without root; rpm.yml's `producer` job covers those refusals.
  The same probe found N6.
- Linux linkage of the shipped binary: the RPM artifact `rpm-x86_64` of run 51315499731, extracted
  and read with llvm `objdump -p` and `nm`. `/usr/bin/detent` (1 208 712 bytes) has NEEDED libpthread,
  libstdc++, libm, libgcc_s, libc and ld-linux, no libssl or libcrypto, no OpenSSL entry point, and
  two `.init_array` entries. `/usr/bin/detent-agent` (11 730 504 bytes) carries the four OpenSSL entry
  points, statically linked.
- Ruling 16 (test_set's 413, capacity and result_unavailable from a stand-in endpoint): the stand-in
  tests the classification of an answer that arrives. For capacity and result_unavailable that is
  the whole question: the real authority answers 429 and 409 with those statuses
  (`service_runtime.cc:321-322`), and the classifier reads only the HTTP status and the `status`
  member. For 413 it also sends the real bytes, `413 Payload Too Large` and "Payload Too Large\n"
  (http `connection.h:266`). It does not model the real transport, though. The real server answers
  at headers-complete without reading the body (http `docs/TRANSPORT.md:22`) and closes, while
  `Endpoint.serve` reads the whole body before answering (`test_set.py:368-371`). The case the
  stand-in cannot reach is the one that fails (F4). Ruling 14 is the lead's; I do not rule on it.
- By reading, N2's class: `consumed()` matches `state.cc`. applied, no_change, conflict, capacity
  and exhausted all reach `high_water = c.sequence` (`state.cc:386-388`). result_unavailable and
  identity_conflict arise only for `c.sequence <= high_water` (`:293-301`). SequenceGap arises when
  the sequence is ahead. Receipts of a live producer are kept up to `results` (at least 1,
  `state.cc:21`, `:389`); `collect`'s lane 4 trims only retired copies. So the newest sequence's
  receipt survives, and a resend of this producer's own request never meets result_unavailable
  while its state is intact.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed. `split_args` takes the positionals and the flags in any order for set and get. The printed remedy runs as printed, as a login user on macOS and as root through `sudo -u detent` in the container. DEFINITION's position is never read as a flag. | test_set 8c87b9 (no_credential, set_then_get, planted_state); name_first 882e3e killed; RPM `producer` job; system probe 5ad7b2 (three orders) | none | CLI argument order | |
| F2 | no | defect | this branch | Closed. `detent` links no TLS: macOS by test_set_linkage, Linux by the shipped RPM's NEEDED and symbols, both with two initializers. get's wall stays inside the A/A spread. The exec mechanism holds in every state I probed: resolution from the executable never PATH or argv[0], exec and its arguments, exit codes, and no, unrunnable or linked siblings. | 249609, a52a1a killed; d26a4a, 6383d0; exec probe 437498; RPM artifact of 51315499731 | none | get's startup cost | |
| F3 | no | gap | this branch | Closed at its sites: Linux goldens, the RPM rows and check_docs are green. CI's macos-arm64 and bindings-macos-15 never got a runner, so A5 needs those two jobs rerun at the head. | CI 51315500272, RPM 51315499731, Docs 51315499762 | Rerun the two macOS jobs | CI green (A5) | |
| F4 | yes | defect | this branch | Not closed. A 413 that arrives is cleared, but on macOS a body well over `request_bytes` never gets its 413. The authority answers at headers-complete without reading the body and closes (http `connection.h:264-266`, `TRANSPORT.md:22`), and the producer's write fails with `Connection reset by peer` or `Broken pipe`. That is `unknown` (`producer.cc:336-337`, `:340`): resent until the 30 s deadline, exit 75, kept, and sent first by every later set. The producer is wedged exactly as before, now at exit 75. On Linux one argv word is at most 128 KiB, so this needs a `request_bytes` lowered below the definition's size. | Probe 437498, `race413`: 270 KB 10 of 10 413 and cleared; 600 KB and 1 MB 20 of 20 kept, then 59 later runs each exit 75 | Options: (1) fix the cause in Kronuz/http: after an early 413, close with a lingering drain so the client reads the reply (outside cli-set's files; the lead routes it). (2) In the producer, refuse a body over the default 256 KiB `request_bytes` before saving it; this does not cover a lowered bound. (3) In the producer, read the response after a write error (curl's early-response handling); a reset can still discard it. Recommended: (1), with (2) as the producer's own bound. Test: a test_set case with a 600 KB definition against the founded authority, deterministic on macOS, plus an `Endpoint` mode that reads only the head, answers 413 and resets (SO_LINGER 0), for Linux. Each expects exit 1 naming `request_bytes` and the next set publishing with nothing in flight, with a fails-without job at this commit. | terminal-outcome classification | |
| N6 | no | gap | this branch | Without `--system` and with no user detent-agent.json, `load_set` reads `producer_path` from the system detent-agent.json (`config.cc` `config_path` falls back to `system_config_dir`). The account's 0600 credential named there then refuses every login user's `detent set`, naming that file, with no fall-through to the user's own `S/founded/producer.json`. producer-state.md says the file is "`--config`, `--system`'s, or the user file". The configuration reference's general rule ("User configuration takes precedence over system configuration") says the system file is the fallback. | Probe 5ad7b2: "a user's set reads no producer_path from the system detent-agent.json" FAIL, exit 1 naming the system file's credential | Owner's call. Options: (1) keep it and say so in producer-state.md; (2) read `producer_path` only from `--config`, `--system`'s file or the user file. | credential sources | |
| N7 | no | nit | this branch | producer-state.md says a diverged status "leaves that mark where it was, so the state file's `sequence` stays too". For result_unavailable and identity_conflict the mark is already at or past the request's sequence (`state.cc:293-301`), so the file then lags the authority and the next set meets the same status. The printed remedy, a new producer name, is the way out, and the code's choice holds. Only the reason given is wrong. | `state.cc:293-301` | Say that those two leave the file behind a mark already at or past it, so only a new producer name continues. | terminal-outcome classification | |
| N8 | no | nit | this branch | Exit 75 reaches `detent` through the exec only by construction. test_set's deadline cases run the twin directly. | probe 437498 (75 through detent, 29.8 s) | Optional: one 75 case through `detent`. | exec lifecycle | |

F4 is blocking for the second round on the lens, in the class an earlier round had, so the converge
item opens.

## Not run

- Linux timing of `detent get` (no Linux host for an exclusive run). The shipped binary's linkage and
  initializer count were read instead.
- A real second login user and `sudo -u _detent` on macOS against a system authority (needs root).
- Where the probe saw about 29 plain `fsync` calls on directories before the producer's own syncs in
  each `detent set` (macOS): I did not identify their source. The crash model covered them all.
- I am a subagent, not a session of my own, so the session-title rule does not apply.
