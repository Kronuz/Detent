# cli-set review: correctness

Commit: a0efe676
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside it is
a new quest or a hunt row, not a CHANGES.

Re-review of fix rounds 2 and 3, Detent:fc1a861c..Detent:a0efe676 (code at Detent:7585748d,
Detent:03318c36, Detent:f71b3772 and Detent:f9133bcd; the commits after Detent:f9133bcd change the
journal only), for F4 of the review at Detent:fc1a861c. D255 changes the request lifecycle, so I
reviewed the whole mechanism: send, the answer, the `/result` query, keep or clear, the next set's
resend, and `/open`'s nonce.

## Evidence I relied on

All at this code, every log read whole (FAIL lines grepped).

- test_set 261223-091716-9d44ef (passed, macOS): the Answers matrix (each 4xx without a status
  with each of `/result`'s five answers, every non-asking row with `/result` answering a receipt to
  catch a stray ask), `refusals()` on the founded authority (narrowed grants, rotated token,
  ungranted namespace, another service's 404, the applied open with the epoch wrong), and the macOS
  413-then-reset row, which requires the request cleared.
- test_set_bound 1603f5 passed; its mutant bound_raised bb5921 killed ("bound 524288 is not the
  authority's default request_bytes 262144").
- test_set_linkage 299f07 passed; reader_tls 597ef8 killed (2 FAIL). F2 still holds.
- retry_dropped 5f4ca0 killed (14 FAIL).
- Suite 261223-092251-99c8e8: 267 of 267.
- CI at Detent:9b16d641 (run 51356113574), for the Linux behavior of the reset row. I read the logs
  of linux-x86_64-gcc and linux-tsan.

## What I checked myself

Scripts under `.scratch/detent/review-cli-set-correctness-3/` in the home checkout. `run.sh build
ARM` then `run.sh probe ARM [CASE...]`. ARM is `head`, or `drain`, which builds http from
`$JOB_REF_HTTP` through `FETCHCONTENT_SOURCE_DIR_HTTP_LIB`. The interposer is `powerloss.c`, copied
from round 2's directory.

- Probe 261223-093328-28037b, head, all four cases, 178 PASS and 0 FAIL, macOS x86_64:
  1. `pl_ungranted`: a set in a namespace the credential lacks (the real authority's 400, then
     `/result`'s out_of_order), crashed before each of its 37 durability and network events. Event
     34, the second connect, is the kill between the 4xx and the `/result` query. Events 35-37 are
     the save after `/result`'s answer. After each crash the state file is put back to what the
     last directory sync made durable. Every rerun refuses and clears with no diverged status, and
     the next granted set publishes exactly the next revision (2 through 38, none skipped or
     repeated).
  2. `pl_narrowed`: sequence 2 applied with its answer lost, then the grants narrowed, so the resend
     gets a 400 and `/result` gives the receipt. Each of the next set's 41 events got its own crash
     point on a fresh authority. Event 31 is between the 4xx and `/result`; events 32-41 come after
     `/result`'s answer, including the save, the new transaction's connect and its save. In every
     case the crashed run and its rerun together report each revision once ([2, 3], or [2, 3, 4]
     once the new transaction applied before the crash). The rerun publishes, a repeat is
     `no_change` at the same revision, other:x reads 30, and nothing is refused or diverged.
  3. `killstorm`: 200 `detent set`s on one authority, each SIGKILLed at a random point in a
     0.286 s window. 40% are in `other`, and the grants flip between `["svc"]` and
     `["svc","other"]` every 40 sets, so killed requests meet a 400 and then `/result` gives
     either a receipt or out_of_order. Outcomes: 165 killed, 24 exit 0, 11 exit 1. Afterwards no key
     reported applied is absent (69 such keys), no key reported refused is present (19), no key is
     reported both ways, nothing diverged, and the 84 present keys plus the warm-up and final sets
     add up to the final revision, 93. Exactly once holds.
  4. `lowered`: an authority founded with `request_bytes` 4096 (store removed and the main file's
     `application_limits` set before its first start). Definitions of 5, 30, 100, 200 and 250 KB,
     all under the producer's 256 KiB bound, were sent 5 times each: 25 of 25 got the real 413, were
     cleared through `/result` with `request_bytes` named, and the next set published. A 600 KB
     definition gets the producer's bound, with nothing saved or sent.
- Probe 261223-093330-9272e5, drain arm (http:a0f833a, the http-early-reply-drain branch), `lowered`:
  the same 25 of 25, and the bound. On macOS the drain changes nothing at these sizes. The
  difference only shows on Linux.
- By reading, `producer.cc` `publish` and its callers:
  1. `/result` is asked only after `Outcome::ask`.
  2. It uses `saved.generation`, which is the in-flight request's own generation, because a request
     exists only after `/open` set it, and the resend runs before any open.
  3. `out_of_order` is checked before the diverged rows.
  4. A receipt returns `/result`'s answer, so the receipt's revision is what gets printed.
  5. When `/result` gives no status, the request is kept, with exit 75 when `/result`'s own answer
     retried and exit 1 otherwise.
  6. Nothing is saved between the 4xx and `/result`'s answer, which the crash points above confirm.
  7. `/open` maps `ask` to kept, so the nonce stays (test_set `refusals` "open"; mutant
     open_cleared).
  8. `State::lookup` (`state.cc:408-429`) answers out_of_order for any sequence above the high-water
     mark, a receipt at or below it while one is kept, and result_unavailable otherwise, so a
     cleared `out_of_order` request's sequence has never been consumed.
- Ruling 21, what each platform does with a 413 at the head followed by a reset (SO_LINGER 0):
  1. macOS reads the 413 before the reset, and the request is cleared through `/result`: test_set
     9d44ef's row; with the real authority, `lowered` above, 25 of 25.
  2. Linux loses the reply. At Detent:9b16d641 the row failed with exit 75, the request kept and
     "http response truncated: Connection reset by peer" (linux-x86_64-gcc and linux-tsan logs of
     run 51356113574). The row now accepts that outcome on Linux (`test_set.py:575-584`), so no Linux
     check pins the 413 being read. The design reviewer rules on the check itself.
- F1-F3, kept closed: this range does not touch `main.cc` (`split_args`, `own_executable`), and the
  linkage checks pass with their mutant killed. The CI runs at Detent:3b2d4300 (same code) were still
  queued when I wrote this, except Docs, which is green.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed, and nothing in this range reopens it: `split_args` and its tests are unchanged. | test_set 9d44ef; name_first 40c03c queued | none | CLI argument order | |
| F2 | no | defect | this branch | Closed: `detent` still links no TLS. | 299f07, 597ef8 killed | none | get's startup cost | |
| F3 | no | gap | this branch | Closed at its sites. A5 is CI's at the pushed head: Docs is green, and CI and RPM at Detent:3b2d4300 are queued. | run 51367896896 | none | CI green (A5) | |
| F4 | yes | defect | this branch | D255 closes the lifecycle half. A request is cleared only on a status from its own resend or from `/result`, kept only when `/result` gives none, and exactly once holds across 78 crash points and a 200-set kill storm on the 4xx path. On macOS the real 413 arrives at every size up to the producer's 256 KiB bound, even with `request_bytes` lowered to 4096. Still open on Linux: when the server answers 413 at its headers and resets, the reply is lost, the request is kept at exit 75, and every later set sends it first and exits 75 again. That is the original wedge, and it happens for any body over a `request_bytes` lowered below 256 KiB. The fix is http-early-reply-drain's, and this head does not carry it: `http_lib` is still pinned at http:2c2e688. The Linux row accepts the wedge as one of its two passing outcomes. | CI 51356113574, linux-x86_64-gcc and linux-tsan logs; `test_set.py:569-584`; `cmake/dependencies.json` `http_lib`; probes 28037b and 9272e5 (`lowered`) | Bump `http_lib` to the drain's landed commit (journal Next 2). Add the lowered-`request_bytes` test on the founded authority (probe.py `lowered`'s shape: 5 KB to 250 KB, each refused naming `request_bytes` and cleared, the next set publishing), run in CI on Linux. Once the pin carries the drain, make the Linux 413-then-reset row expect the reply read. Fails-without: the Linux CI result of that row at the old pin, as run 51356113574 shows. | a request cleared or kept from an HTTP code (D255) | |
| N6 | no | gap | this branch | Unchanged: the owner's call (keep it and document it, or read `producer_path` only from `--config`, `--system`'s file or the user file). | probe 261223-051946-5ad7b2 (round 2) | Owner's call | credential sources | |
| N7 | no | nit | this branch | Closed: producer-state.md says result_unavailable and identity_conflict leave the file behind a mark at or past the request's. | producer-state.md, Answers | none | terminal-outcome classification | |
| N8 | no | nit | this branch | Closed: the reset with no answer runs through `detent`, exit 75. | test_set 9d44ef | none | exec lifecycle | |
| N9 | no | nit | this branch | `publish`'s own branches (out_of_order before the diverged rows, a retry kept at 75) have value tests in the Answers matrix but no mutant of their own. | `producer.cc` `publish` | Optional | a request cleared or kept from an HTTP code | |

F4 is the only blocking row. The other mechanism checks I ran found no new site: macOS at a lowered
bound, kills between the 4xx and `/result`, and kills between `/result`'s answer and the save. F4's
remaining site is the Linux transport, which http-early-reply-drain's pin bump carries. The quest's
to-land list already requires that quest to land first.

## Not run

- Linux with the real authority. I have no Linux host, and Docker here is not usable. The Linux
  facts come from CI's runs of the stand-in reset row. The lowered-`request_bytes` test at the
  bumped pin is the check that settles F4 there.
- The round's other fails-without jobs were still queued when I wrote this: state_by_path,
  name_first, any_status_consumes, bound_dropped, conflict_cleared, unlisted_consumed,
  transport_cleared, framing_retried, fate_skipped, fate_kept and open_cleared. Also queued: the
  release goldens 4a95d0 and the door census 2d6392 and 62664b, as well as CI at Detent:3b2d4300.
- The kill storm's window was short: 165 of its 200 sets were killed, many before any network
  exchange. The deterministic crash points cover each event once.
- A quarantined or multi-voter authority behind `/result`.
- I am a subagent, not a session of my own, so the session-title rule does not apply.
