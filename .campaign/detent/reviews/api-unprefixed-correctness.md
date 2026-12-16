# api-unprefixed review: correctness

Commit: bc424f9849df7b8586c43042d0fbe566a3ef53dd
Verdict: APPROVE
Date: 2026-12-16

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- Native suite 261216-132333-cfc17d (exit 0, 239 of 239) and A2 tests 261216-132333-aa4572 (exit 0) at
  e444e0a2, the last commit touching code; bc424f98 changes only the journal after it.
- A2 mutant 261216-125404-64f54a (exit 8: `test_service.cc:419` fails when the authority strips a
  version prefix), A1 grep 261216-125359-cefeaa (0 matches) and its fails-without at main
  261216-125937-b5ce37 (exit 1).
- GitHub CI and Docs green at e444e0a2 (`gh run list`); the 5129c435 CI predates the 404 fix
  (3d7c6532) and is not relied on.

## What I checked myself

Scripts in `.scratch/detent/review-api-unprefixed-correctness/` (rerun with the same commands):

- `route_order.sh` + `route_order.py`, job **261216-142847-2c94e6** (exit 0): starts three voters and
  relay A with `test_relay_service.py`'s `Run`, then sends every known route (plain and with
  `?x=1`, POST with and without a credential, GET) and 13 non-route spellings (`/read/`, `/%72ead`,
  `/READ`, `//read`, `/readx`, `/history`, `/v2/read`, `/v1/health`, `/v2/distribution/session/open`,
  `/distribution/session/open/`, `/distribution/session/%6Fpen`, `/health/`, `/health?x=1`) plus
  HEAD/POST/PUT/DELETE `/health` to the leader and to the relay. Result: every known route, with or
  without a query string, is authenticated (authority 401 `unauthorized`, relay 403
  `scope_forbidden`) and never 404; every non-route spelling is 404 on both, credential or not;
  `GET /health?x=1` is 200 on both; other methods on `/health` are 404 on both.
- `grep_coverage.py`, job **261216-142845-0896fb** (exit 0): runs `tests/docs/check_unprefixed.py` on a
  scratch tree of 12 spellings, then greps the real tree with a wider net (a bare `"/v1"`/`"/v2"`
  literal, `/v{`, `"/v" +`). The A1 grep catches 2 of 12 (a `/v2/...` literal and the header, any
  case); it misses every assembled path (`"/v2"` + `"/read"`, f-string, `to_string`) and every
  `version` field not adjacent to `profile|session|wait_ms` in double-quoted JSON (single quotes,
  `version` after `coding`, `version` last, rapidjson `Key("version")`, `dict(version=2)`). The wider
  net finds only `test_service.cc:415` and `test_relay_service.py:719`, the A2 tests themselves.
- Read: routing is exact string equality everywhere (`src/detent_authority/service.cc:231,239-244,
  297-382`, `src/detent_distribution_http/session_request.cc:80-88`, `src/detent_relay/service.cc:34,
  127-131`); the http server (http_lib 2c2e6880, `http_request_parser.h:207-213`) splits the query off
  the path and does not percent-decode, so no prefix or fallback match exists and `/read` vs
  `/result`, `/open` vs `/distribution/session/open`, `/history/file` vs `/history/layouts` cannot
  cross. Client targets are the bare route (`namespace_session.cc:298`, `http_upstream.cc:103`,
  `https_client.hh:17`), with no configured base path to carry a prefix.
- Read: the session parser refuses `version` on open, next and close through the allowlists at
  `session_request.cc:115,128,143`, the one parser both the authority (`service.cc:448`) and the relay
  (`relay/service.cc:366`) use; `test_frames_service.cc:309-321` checks all three end to end (400
  `invalid_request`), `test_session_request.cc:38-40` the parser. No client sends it: the builder at
  `namespace_session.cc:52-60`, the relay's open decode (`http_upstream.cc:164-167`) and the agent's
  (`namespace_session.cc:229`) need no `version`; a tree-wide grep for any `"version"`/`'version'`
  key finds only the knob snapshot's `version` (schema, not session) and the two refusal tests.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| C1 | no | gap | this branch | The A1 grep cannot see an assembled old path or a `version` field outside its two adjacency patterns: 10 of 12 spellings pass it. The tree has none today (wider net: only the A2 tests), so A1 holds at this commit; the ctest is a weaker regression guard than its name says. | job 261216-142845-0896fb; `tests/docs/check_unprefixed.py:19-22` | Optional: also flag a bare `"/v[12]"`/`'/v[12]'` literal (allowlisting the two A2 test lines) and any `"version"`/`'version'` key inside a session body. | A1 grep covers every spelling | "" |
| C2 | no | nit | main | Method order differs from the relay: a non-POST to a known route is 401 at the authority (auth, then 400 `authority endpoints require POST`) but 404 before auth at the relay; the 404 bodies differ too (`unknown_endpoint` vs `not_found`). Paths match: the CHANGELOG line "404 before it authenticates, as the relay does" is true for paths only. | job 261216-142847-2c94e6 (`GET /read` rows); `service.cc:244,276`; `relay/service.cc:130-131` | Owner's call: keep, or 404/405 a wrong method before auth at the authority too. | unknown request 404 before auth | "" |
| C3 | no | nit | this branch | The authority's route set lives in three places: the 404 list (`service.cc:239-241`), `prepare`'s dispatch (`service.cc:297-382`) and the publish list (`service.cc:172`). `prepare`'s final `404 unknown_endpoint` (`service.cc:381-382`) is now unreachable: `create_extension` 404s first and session paths never reach `prepare`. | read | Optional: one route table both checks read, or make the dead branch a `logic_error`. | one route table | "" |
| C4 | no | nit | main | Routes no daemon serves now read as current unprefixed routes: `PUT/GET/PATCH /snapshot` in `benchmarks/logging_compare.py:156-168` and `tools/w5/http_replay.py:103-141`, `/knobs` in `diagrams/09_thirdparty_deps.d2:11,18` (were `/v1/snapshot`, `/v1/knobs` at main, already stale). | `git grep -nE "/(snapshot|knobs|agents|administer)"` | Hunt candidate: delete or mark the stale tools and diagram. | docs name served routes only | "" |

## Not run

- No relay-side end-to-end test of a body carrying `version` (the relay uses the same parser the
  authority's end-to-end test covers; I did not run one).
- The site build and the bindings jobs; CI's Docs run at e444e0a2 covers the site.
- Session title: I ran as a subagent, not a session of my own.
