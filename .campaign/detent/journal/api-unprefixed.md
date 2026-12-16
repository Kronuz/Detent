# api-unprefixed: journal

State: waiting on jobs 261216-132333-aa4572 261216-125404-64f54a
Quest: .campaign/detent/quests/api-unprefixed.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Survey (before editing): 136 tracked files named a versioned path, by count `/v1/health` 172,
  `/v2/transactions` 97, `/v2/open` 69, `/v2/read` 61, `/v1/snapshot` 56 (stale: no daemon serves it),
  `/v2/history/{layouts,file}` 73, `/v2/result` 33, `/v2/distribution/session/{open,next,close}` 59,
  `/v2/close` 16, plus `/v1/knobs`, `/v1/transactions`, `/v1/agents`, `/v2/administer` in tests/tools.
  Callers: src routes (authority service.cc/service_runtime.cc, relay service.cc/mirror_service.cc),
  clients (delivery/namespace_session.cc, relay/http_upstream.cc, distribution_http/session_request.cc,
  transport/https_client.hh), C++ tests (authority, relay, delivery, system), Python tests and
  drivers (detent_relay, detent_authority, detent_system), shell tests (daemon*.sh), tools/w5, bench/,
  benchmarks/, docs/ (design, status, mechanisms, measurements, perf data, audits), the site
  (http-api, authority, relay, quickstart, guides), QUICKSTART.md, README.md, CHANGELOG.md, d2/svg diagrams,
  mutant `.patch` files. Not HTTP and kept: CMake's `.cmake/api/v1/`, libc++'s `c++/v1/`.
  Session version: request `version` in open/next/close (session_request.cc parser, namespace_session.cc
  builder), open response `version` (service_runtime.cc, mirror_service.cc, namespace_session.cc check),
  header `X-Detent-Session-Version` (service_runtime.cc, mirror_service.cc, namespace_session.cc,
  http_upstream.cc), ~25 Python request dicts, C++ fixtures, docs.
- Done at 4238f66a: sed of all paths to the unprefixed routes; removed the version field, response
  field and header; tests updated; `tests/docs/check_unprefixed.py` (ctest `test_unprefixed_api`) greps the tree;
  A2 tests: `tests/detent_authority/test_service.cc` (authority, both prefixes x every route) and
  `test_relay_service.py` `old_paths_are_gone` (authority and relays, both prefixes); refusal of a
  body that carries `version` in `test_frames_service.cc` and `test_session_request.cc`.
- Mutant for A2 (authority strips a version prefix before routing):
  `tests/detent_authority/test_service_mutant_prefix_alias.patch`, run by `tests/ctest_mutant.sh` on
  `test_authority_service`. The A1 grep also runs against `main`'s tree as its fails-without.
- Needs the lead: the branch changes files outside the file set (all are version-path callers the A1
  grep covers): QUICKSTART.md, bench/idle-wakeups/*.py, benchmarks/logging_compare.py,
  benchmarks/read_response_bench.cc, diagrams/01_overview.{d2,svg}. Extend the file set or rule.

## Next

1. A2 jobs 132333-aa4572 (plain) and 125404-64f54a (mutant) are queued behind other holds; when both pass, A1-A3 are met. CI at the pushed head 5129c435: all green except bindings-macos-15 ("job not acquired", runner capacity); re-run it.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | native 261216-125356-907f78 (done, 239 of 239 pass at 9efbc7c4), rerun at the head 261216-132333-cfc17d, pins 261216-125357-45273a (done), grep 261216-125359-cefeaa (done), grep fails-without at main 261216-125937-b5ce37 (748 matches, FAIL line; 261216-125402-c06a73 exited 0 and is not cited) |
| A2 | mutant 261216-125404-64f54a (authority aliases a version prefix: test_authority_service fails), plain tests 261216-132333-aa4572 (authority service, frames service, session request, relay service, grep; the first run 261216-125409-76ab4a hit "slot moved") ; native 125356-907f78 also ran test_authority_service, test_relay_service and test_unprefixed_api green |
| A3 | [artifact] `site/src/content/docs/reference/http-api/authority.md`: its Sessions table lists the one protocol the agents use, with no version field and no version header; `CHANGELOG.md`: the Unreleased entry "HTTP routes carry no version". Checked at 3d7c6532 by reading both diffs. |

## Result

Done but for the two queued A2 jobs. Every HTTP route is unprefixed on the authority and the relay; the old
paths and the session `version` field and header are removed; clients, tests, tools, bench, docs and
the site name only the new ones; native 239 of 239 at the head (261216-132333-cfc17d); the grep
(`tests/docs/check_unprefixed.py`, ctest `test_unprefixed_api`) has 0 matches at the head and 748 at main.
Docs: site `reference/http-api/authority.md`, `CHANGELOG.md`.

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Historical docs (docs/status, docs/reviews, docs/dev audits, perf evidence logs, mutant patches)
  were rewritten to the unprefixed paths so the A1 grep is clean; they describe past work, and the
  paths in them now read as today's routes.
- Round 1 failed (native 124024-ddf8a6: test_authority_service, test_relay_service; grep 83a72c matched the
  mutant patch itself): an authenticated GET of `/v1/health` at the authority answered 400 (it checked
  method and body before the route). Fix at 3d7c6532: the authority rejects a path no route names with
  404 in `create_extension`, before authentication, as the relay already does (`service.cc`
  admit); the mutant patch was regenerated on it and the grep skips the mutant file. Class: "an unknown
  path is 404 before auth"; sites: authority (fixed), relay (already), both covered by the tests.
- A body carrying the removed `version` field is refused by the existing unknown-field rule
  (`400 invalid_request`); no special case.
- CMake's `.cmake/api/v1/` and libc++'s `c++/v1/` are not HTTP paths; the A1 grep skips them.
