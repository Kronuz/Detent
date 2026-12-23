# cli-set review: design

Commit: 749e7580
Verdict: APPROVE pending 261223-102719-fbf604 261223-102723-3d82cf 261223-102725-d65318 261223-102728-ca06ed 261223-102711-c3adcc 261223-102714-1c5dba 261223-102717-9f6d6a 261223-102656-aa28bd 261223-102706-7e6cf8
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This reviews the producer's whole request mechanism as built at Detent:749e7580 against D255 and
section 3 of the architecture review: send, the answer, the `/result` query, keep or clear, the next
set's resend and `/open`'s nonce. It also reviews fix round 4 (Detent:a0efe676..Detent:749e7580),
the fix for F1 of the review at Detent:a0efe676, and replaces that review. The code is at
Detent:2c74fbaf; Detent:749e7580 and the branch's later Detent:7e46a1e0 change only the journal.

The round changes no producer logic: one comment in `producer.cc` is reworded. It bumps `http_lib`
to http:a0f833aa8bf3, replaces test_set's 413-then-reset row with a lingering-close row and adds
`lowered`. F1 is closed. The new row and `lowered` each have one expectation, and all five Linux
CI jobs and macos-x86_64 pass them at the new pin. No finding blocks. The verdict waits only on the queued mutants
behind the class table's sites and D255's three.

## Evidence I relied on

- test_set 261223-102201-7b9c12 at Detent:2c74fbaf, passed (70.6 s, macOS x86_64). It runs every
  case, `lowered` and the lingering-close row included. ctest keeps only the result line, and any
  FAIL line or setup error fails the run.
- CI run 51381823259 at Detent:749e7580. Each job checks out 749e7580 and FetchContent clones
  `http_lib` at the revision in `cmake/dependencies.json` (http:a0f833aa8bf3). `cmake.yml` caches
  only ccache, so http is built at the pin. test_set passed on all five Linux jobs, with no
  sanitizer report:

  | Job | test_set | Suite |
  |---|---|---|
  | linux-x86_64-gcc | 43.8 s | 267 of 267 |
  | linux-x86_64-clang | 44.6 s | 267 of 267 |
  | linux-arm64-gcc | 43.7 s | 267 of 267 |
  | linux-asan-ubsan | 51.1 s | 267 of 267 |
  | linux-tsan | 52.0 s | 265 of 265 |

  macos-x86_64 passed 268 of 268. In it, test_set took 58.9 s, and test_release_operator passed in
  43.2 s under the runner's `bash`; at Detent:3b2d4300 that test was killed at 312.6 s (run
  51367897979). macos-arm64 was cancelled after 20 minutes queued, with no step run, along with
  every other macOS arm64 job of the push (bindings-macos-15, install-macos-arm64). That is a
  runner shortage, not this code, and A5 needs the job rerun.
- http CI 51377286257 at http:a0f833aa8bf3, on http's main. `limits` passed on linux-x86_64-gcc and
  on freebsd-x86_64. Its [L] section sends a 1 MiB body against a 256 KiB cap and reads the 413 in
  every round, plain and TLS. Together with http-early-reply-drain's fails-without ec7f3d (with the
  linger removed, [L] fails), this proves the lingering close itself on Linux and FreeBSD.
- test_set_bound 261223-102654-63a72e and test_set_linkage 261223-102731-4c9ca6 at
  Detent:749e7580, passed.
- Pending, named in the verdict. Each is a mutant job, and each passes when its mutant is killed:

  | Job | Mutant |
  |---|---|
  | fbf604 | lowered_kept, run by `lowered` |
  | 3d82cf | lowered_kept, run by `answers` |
  | d65318 | result_order |
  | ca06ed | result_retry_kept |
  | c3adcc | fate_skipped |
  | 1c5dba | fate_kept |
  | 9f6d6a | open_cleared |
  | aa28bd | bound_dropped |
  | 7e6cf8 | transport_cleared |

  The suite 7aa720 and A4's goldens under `/bin/bash` 3.2 (e7195a) are the quest's own gates and
  are not in the verdict.

## What I checked myself

The scripts are in `.scratch/detent/review-cli-set-design-3/` in the home checkout:

| Script | What it does |
|---|---|
| `bash32_pad.sh` | the job below |
| `ci_wait.sh`, `ci_wait_job.sh` | poll CI every 240 s |
| `ci/` | the CI logs I read |

- 261223-104111-7744fe (`bash32_pad.sh` at Detent:749e7580, passed, 6.7 s). Under macOS
  `/bin/bash` 3.2.57, `${pad// /v}` takes 0.09 s at 1000 bytes, 0.59 s at 2000 bytes and 3.61 s at
  4000 bytes. That growth is about n^2.6, so 131040 bytes would take hours. The new line, read from
  the job's own `operator.sh`, builds the 131040 v's in 0.05 s, and at 3000 bytes the old and new
  lines give the same bytes. The `bash` on PATH here is 5.3.20, which is why the local jobs passed.
- Read at Detent:749e7580, every state and event of the mechanism:
  1. `producer.cc`: `attempt` (`:356-398`), `without_status` (`:304-307`), `transport`
     (`:311-315`), `publish` (`:492-507`), the in-flight resend (`:510-523`), `/open`
     (`:526-545`) and the new transaction (`:548-561`). I compared them with section 3's table and
     producer-state.md's Answers and Lifecycle tables.
  2. `test_set.py`: `Endpoint` (`:337-407`), `answers` (`:509-599`), `refusals` (`:667-769`),
     `bound` (`:772-795`), `lowered` (`:798-851`), `main` (`:881-900`), and every `APPLE` branch.
  3. http at a0f833aa8bf3:
     - `http_request_parser.h:242-259`: the headers callback (`:249`) runs before the
       Content-Length cap (`:255`, `cl > body_limit_`), so `has_body` is set (`connection.h:222`)
       before the 413 is thrown (`:277`).
     - `connection.h:510-512`: any `RequestRejected` whose headers announced a body lingers.
     - `connection_io.h:360-405`: the linger sends close_notify and a FIN, then discards up to
       max(`max_body`, 16 MiB), bounded by the request's deadline.
     - `src/detent_authority/main.cc:443-452`: the authority passes `request_bytes` as `max_body`.
  4. The authority's refusals:
     - At headers, `admit` (`service.cc:144-222`) refuses with 401, 403 and 503, and
       `create_extension` (`:244`) with 404.
     - After the body, `prepare` (`:274-381`) gives 400 for a foreign authority, the grants, the
       definition bound (`encode`, `:378`) and malformed fields.
     - `service_internal.hh:44` takes only 32-hex identities, so `/open`'s body (199 bytes) and
       `/result`'s (at most 198) stay under the smallest `request_bytes` a founding accepts (256,
       `state.cc:23`).
  5. CI:
     - `ci.yml:16-25` sets `freebsd: false`.
     - `release-platforms.yml:4-12` runs the freebsd-suite only on dispatch or on a change to its
       own paths.
     - Run 49656462647 of the freebsd-suite found Python 3.12.16, so test_set is defined there.
- The lifecycle at this code:
  - Each of the four states meets each event (consumed, diverged, refused, retry and kept) as the
    Lifecycle table says. The four states are no session, `open` in flight, an idle session and
    `request` in flight.
  - A 4xx without a status is not an event. Nothing is saved between it and `/result`'s answer.
  - `/result` is asked with `saved.generation`. That is the request's own generation, because
    `/open` runs only once the in-flight request has settled.
  - A refused in-flight request is cleared and the run goes on. Its sequence goes to the new set:
    `lowered`'s kept resend checks this by value (`case.saved() == session | {"sequence": ahead}`).
  - `/open` maps a 4xx without a status to kept, so the nonce stays (`:536`).
  - A request is cleared on a status alone. Consumed and diverged come from `kStatuses`, and
    refused comes only from `/result`'s `out_of_order` (`:499-502`).

## Answers

1. **Does the class table cover every site?** Yes, by value. No site is checked by count only.
   Every check compares the exit, the exact stdout, the whole state file and the stderr text, and
   `answers` also compares the paths the stand-in was asked.
   - Body size against the cap:
     - Over the cap and inside the socket buffers (5 and 30 KB) or past them (100, 200 and
       250 KB), against `request_bytes` 4096, three times each, the request is refused through
       `/result` and the next set publishes.
     - A kept request over the cap is resent and refused the same way.
     - Over the producer's own bound, nothing is sent.
     - At the edge the two bounds agree: http refuses `cl > max_body`, and the producer refuses
       only above 262144.
   - Headers-time against body-time:
     - At headers: the real 413 (`lowered`) and the stand-in's 413 followed by the lingering
       close.
     - After the whole body: the stand-in grid's read-mode 4xx rows and the founded authority's
       `ungranted` 400.
     - The producer sends a Content-Length, so http's body-time 413 (a chunked body past the cap)
       cannot reach it.
   - Plain against TLS: the producer speaks TLS only (`attempt` always runs the handshake,
     `producer.cc:371-373`), and http's [L] covers its own server both ways.
   - Platforms: the five Linux CI flavors, macos-x86_64 in CI, and macOS x86_64 in local jobs
     pass. macos-arm64 has no run: no runner took it.
   - Three items are missing or unproven, and none of them blocks:
     - FreeBSD: no test_set run (N8).
     - The other headers-time refusals at a large body (N10).
     - The Linux kill of the old pin (N9, ruling 28).
2. **Is F1 closed?** Yes.
   - The 413-then-reset row is gone.
   - Its replacement (`test_set.py:573-582`) has one expectation on every platform: exit 1, the
     request cleared, `endpoint.asked[:2] == ["/transactions", "/result"]`, and stderr containing
     `refused (larger than the authority's request_bytes): HTTP 413 Payload Too Large`.
   - `lowered` has no platform branch either.
   - test_set's three `APPLE` branches choose the state path (`:73`), the service account
     (`:255`) and the bound's macOS-only 600 KB word (`:782`). None of them accepts two outcomes.
   - Linux CI runs the row and `lowered` at http:a0f833aa8bf3, and all five flavors pass. That
     includes TSan, under the row's 400 ms deadline with a 200 KB body.
3. **Rulings 25-28.**
   - 25 is right. The cause is measured above, and the fix is linear and gives the same bytes. In
     CI, macos-x86_64's test_release_operator now passes in 43.2 s; before the fix it was killed
     at 312.6 s. `operator.sh` runs as `bash operator.sh` (`tests/CMakeLists.txt:80`), so the
     `bash` on PATH decides which shell runs it. That is 5.3 here, and on the macOS runners a shell
     slow enough to be killed on the old line. A4's job e7195a puts `/bin/bash` first on PATH,
     which is the right check. No other `${x//}` in `operator.sh` works on a long string.
   - 26 is right. Each half of the old row's outcome is still pinned by value elsewhere:
     - Linux's half (reply lost, exit 75, kept) is the no-answer reset row (`:583-595`).
     - macOS's half (the 413 read) is the read-mode and lingering rows.
     - At the pin, the authority's http does not reset an unread body that stays under the 16 MiB
       linger cap and within the request's deadline, and the producer's bound keeps every body
       under 256 KiB. So the row modelled a server that is no longer on this path, and dropping it
       loses no producer path.
   - 27 is right. `request_bytes` is fixed at the store's creation. The first small set's
     `applied revision=1`, then a 413 for a 5 KB body, shows the founding took the lowered limit:
     a default authority's http cap does not refuse 5 KB.
   - 28 is accurate. macOS delivers the 413 at both pins at 250 KB or less (correctness probes
     28037b and 9272e5), so only a Linux run can kill the old pin there. The test would still
     catch a lost reply. A lost 413 is exit 75 with "the outcome is unknown at the deadline", as
     the no-answer reset row and run 51356113574's Linux jobs show. `lowered` needs exit 1 and
     `refused`, so it fails on a lost 413 on any platform. The mechanism's own fails-without is
     ec7f3d. Running CI on a branch at the old pin is optional and the lead's call (N9).
4. **Is producer-state.md exact, with one mechanism?** Yes, except for one nit.
   - The Answers and Lifecycle tables match the code row for row.
   - "The bound" now names the 413 and http's lingering close (N3 closed).
   - The diverged "then" row names `identity_conflict` (N1 closed).
   - The Checks paragraph lists the 15 mutants that fail test_set, which with `reader_tls` and
     `bound_raised` are the 17 patch files.
   - One mechanism decides every answer. `publish` handles both the resend and the new
     transaction. `/open` maps `ask` to kept, and refused comes only from `/result`.
   - The nit (N7): the Answers section's opening sentence says more than its table does.
   - N2's dead `case Outcome::ask:` is still in the code.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | gap | this branch | Closed. The 413-then-reset row that accepted either outcome on Linux is gone (ruling 26). Its replacement, a 413 at the head with the 200 KB body unread and then the lingering close, has one expectation on every platform (`test_set.py:573-582`). The real server's half, `lowered` (`:798-851`), has one expectation too. No `APPLE` branch accepts two outcomes. | CI 51381823259 at 749e7580, test_set passed on all five Linux jobs and on macos-x86_64 at http:a0f833aa8bf3; 7b9c12 locally on macOS | none | test strength (D152) | fix round 3 (f9133bcd) |
| N1 | no | nit | this branch | Closed. The diverged "then" row names `identity_conflict` (producer-state.md:73). | Read | none | doc exactness | |
| N2 | no | nit | this branch | Unchanged. `case Outcome::ask:` in `refusal` (`producer.cc:416`) is dead: `publish` and `/open` map `ask` away first. | Read | Optional; the journal leaves it to the lead | one mechanism | |
| N3 | no | nit | this branch | Closed. "The bound" names the 413 and http's lingering close (producer-state.md:55-57, `producer.cc:474-475`). | Read | none | doc exactness | |
| N4 | no | nit | main | Unchanged. An authority restored from an older backup answers `out_of_order` for a sequence it forgot, and the producer agrees with it. | `state.cc:420-421` | None, or one sentence if the owner wants restores named | terminal-outcome classification | |
| N5 | no | nit | main | Unchanged. `/result`'s lookup compares no digest. It is already a hunt row. | `state.cc:422-426` | Hunt row | terminal-outcome classification | |
| N6 | no | nit | this branch | Unchanged. `publish` asks `/result` with `saved.generation` (`producer.cc:496`). It equals the request's own generation, but `State::Request` does not record it. | Read | Optional | one mechanism | |
| N7 | no | nit | this branch | producer-state.md:61-62 says a request is "kept only when `/result` gives none". Its own table keeps a request without asking `/result`: a retry at the deadline (exit 75, `:69`), and TLS trust, framing, the reply bound, a non-4xx code without a status or a status no row names (`:75`). The table matches the code (`producer.cc:304-315`). The sentence repeats D255's shorthand. | producer-state.md:61-75 | "...from its own resend or from `/result`; after a 4xx without a status, it is kept only when `/result` gives none." | doc exactness | |
| N8 | no | gap | this branch | No test_set run on FreeBSD backs the class table's platforms row, or producer-state.md:57 ("on every platform"). `ci.yml:25` sets `freebsd: false`, and the freebsd-suite runs only on dispatch or on a change to its own paths. The lingering close itself passed [L] on FreeBSD at the pin, and the producer's side is the same code on every platform. | `release-platforms.yml:4-12`; http CI 51377286257, freebsd-x86_64 | Name FreeBSD in the platforms row, citing that run. test_set on FreeBSD comes with the release candidate's freebsd-suite, or sooner if the lead dispatches `release-platforms.yml` at the head. | platform coverage | |
| N9 | no | gap | this branch | Ruling 28: no run shows `lowered` failing on Linux at the old pin. Its checks (exit 1, `refused` from `/result`) fail by construction on a lost 413 (exit 75), and ec7f3d is the drain's own fails-without. | journal ruling 28; `answers` no-answer reset row; run 51356113574's Linux jobs | Optional, the lead's call: CI of a branch at http:2c2e688 (`ci.yml` has `workflow_dispatch`) | test strength | |
| N10 | no | nit | this branch | Headers-time refusals other than the 413 take the same lingering path and are untested at a large body: `admit`'s 401, 403 and 503 (`service.cc:144-222`) and `create_extension`'s 404 (`:244`), through http `connection.h:510-512`. At the pin they reach `/result` as the 413 does. A 401, or another service's 404, keeps the request, because `/result` gets the same answer. A 403 is settled by `/result`'s status, since `admit` checks publish only for `/open`, `/close` and `/transactions`. A 503 retries. | Read | None, or a line in the class table naming them | every refused request answered by /result | |

## Not run

- Linux at the old pin (N9). There is no Linux host here, Docker's daemon is down, and I may not
  push a branch.
- test_set on FreeBSD (N8).
- macos-arm64 CI at Detent:749e7580. It was cancelled without a runner, and A5 needs it rerun.
- The pending mutants named in the verdict, the suite 7aa720, A4's e7195a, and the other three
  mutants of the Answers table (conflict_cleared 98e71f, unlisted_consumed 4311f1,
  framing_retried 053558). All were queued.
- A multi-voter or quarantined authority behind `/result`. This is unchanged from the last review,
  which relies on consensus's ReadIndex and lease tests.

I am a subagent, not a session of my own, so the session-title rule does not apply.
