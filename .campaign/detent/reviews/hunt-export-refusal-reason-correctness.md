# hunt-export-refusal-reason review: correctness

Commit: ec328e37ea0b41b8d65ced7ec842a4a8f1f33aa7
Verdict: CHANGES
Date: 2027-01-01

Code reviewed is 911e3375 (the commits after it to ec328e37 are journal only).

## Evidence I relied on

- 270101-070406-ea6ed0 and 270101-070719-154d88 (test_authority_frames_service and its wide-seal
  variant pass at the code) plus fails-without 270101-072016-8bc911 (mutant d0d9fce0 drops the
  L_WARNING; the test fails). The A1 test checks the 503 body by value and the whole line text by
  value (reason, byte bound, session hex, producer, answer), so a mutant that changes any of those
  values, inverts the `stream cut`/`answered 503` ternary or reverts frames_export.cc's "of N bytes"
  fails it as well.
- 270101-070637-449ff4 plus fails-without 270101-070639-d9ab46 (mutant 269c2d92 drops the refusal
  from the message). test_client_reset and test_namespace_session compare whole `what()` strings, so
  a mutant that keeps only the status or only the error also fails.
- 270101-070624-57dd0d: the whole suite at the code, which includes test_release_dumper_hermetic,
  test_release_config_effective and the existing frames and coordinator tests.

## What I checked myself

Scripts are in `.scratch/detent/review-hunt-export-refusal-reason-correctness/`.

- `refusal_bound.sh` was run as job 270101-072814-c35af9 at 911e3375 and passed. It feeds whole HTTP
  answers to FramesResponseDecoder and compares `what()` by value in four cases. 503
  distribution_unavailable gives `... unavailable (503 distribution_unavailable)`. A 401 with a
  300-byte error is cut to 64 `x`. A 503 error with `\u0001`, `\n`, `\u0000`, `é` and `\u007f` comes
  out as `a?b?c?d??e?`. A 429 with an empty error gives `(429 )`. The cut and the mapping are
  correct. The error reaches the log through this path: the 401, 403, 429, 400 and 503 fallbacks of
  `session_reset_reason` (client.cc:43-72) accept any error text, the coordinator's `fail()` stores the
  exception (coordinator.cc:249-252) and managed_host.cc:151-166 logs its `what()`.
- `link_lines.sh` was run as job 270101-072816-569fce, head 911e3375 against main 4d989449, and
  passed. The linked libraries of detent-authority (29), detent-relay (38), detent-agent (34) and
  release_config_dump (46) are identical in content and order. The `nm -u` import lists of
  detent-authority (550) and release_config_dump (367) are also identical, and the dumper still
  imports no fork, exec or getpw. Every image that links detent_authority_service already linked
  logger::logger, either directly or through detent_logging, so the PUBLIC edge adds no library, no
  import and no getenv to any release image.
- I read the lifecycle to check that the authority logs one line per export. The catch is inside
  `if (!slot.retiring)` (service_runtime.cc:1481). `terminate()` sets `retiring` (service_runtime.cc:1479),
  so a slot logs at most once. A retry is a new admitted request: the count is one line per refusal
  and never one per frame.
- Wire, metrics and retry are unchanged: `terminate()`, `export_limits.add()` and
  `session_reset_reason` are untouched. No source, test or doc matches the old `what()` texts.
  test_managed_process.sh greps the `distribution session reset` prefix, which is still present.
  `admission->credential` is non-null for every export task, because plan_frames already
  dereferences it (service_runtime.cc:1300).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| R1 | yes | gap | this branch | Nothing in the suite checks the agent-side bound: the 64-byte cut and the replacement of bytes outside 0x20..0x7e with `?` (namespace_session.cc:229-231). This bound is the quest's defense against a peer-controlled error text. Without it, a 4 KB control body (namespace_session.cc:187) containing `\n` would put forged lines into the agent log. Both A2 mutants leave the bound in place, so a regression that drops it would pass the suite. | Probe 270101-072814-c35af9 shows the code is correct today. No test covers a long or non-printable error. | Add a suite test that checks by value an error longer than 64 bytes and an error with control and non-ASCII bytes (the probe's cases 2 and 3 fit test_delivery_session_head_admission's decoder-only style). Add a `--fails-without` job at a mutant that drops `substr(0, 64)` and the mapping. | refusal text bounded and printable | |
| N1 | no | gap | this branch | A1 counts lines when the first one appears, because the wait loop ends once `found` is non-empty (test_frames_service.cc:321). A mutant that logs on every loop pass until the slot settles could still show one line. The one-line property holds by structure (see above), not by the test. | test_frames_service.cc:321-324 | Optional: recount after a later request, or after a short settle. | one line per stopped export | |
| N2 | no | nit | this branch | Only the delivery bound names its value (`of 512 bytes`). The other length_errors reachable on the export path name the limit but not its size, for example `history file above the fetch bound` (history.cc:219) and the MessagePack limits. The journal cites history.cc bounds, but history.cc:506 is the seal-write bound and is not on this path. The quest asks which limit, and each text does name it. | frames_export.cc:80, history.cc:219 | Optional: state the bound where it is known. | | |
| N3 | no | nit | main | Any std::length_error, including one from the standard library (`basic_string`/`vector` max_size), is logged as "stopped at a limit". It was already counted as `distribution_export_limits` on main. | service_runtime.cc:1518 | None needed. | | |
| N4 | no | nit | this branch | The `stream cut` branch is never exercised. The delivery bound throws in `count()` before `start_chunked`, and pass 2 re-runs the same frozen histories, so a length_error after the start looks unreachable for this bound. | frames_export.cc:73-90 | None needed. | | |
| N5 | no | nit | this branch | The line is logged before `terminate()`. If formatting threw (bad_alloc), the slot would not retire, and the exception would leave the handler. Logging after `terminate()` is the same line with no such window. | service_runtime.cc:1518-1524 | Optional: swap the two statements. | | |
| N6 | no | nit | this branch | An empty error renders as `(429 )`, with a trailing space. | probe case 4 | Cosmetic. | | |

## Not run

- CI at ec328e37 (A4), which was still running when I reviewed; it is the quest's A4 criterion and
  not a finding.
- No Linux or sanitizer build. The link and import comparison was done on macOS with clang only.
- I did not drive an export past an encoder limit other than the delivery bound, so only one limit
  was observed end to end.
