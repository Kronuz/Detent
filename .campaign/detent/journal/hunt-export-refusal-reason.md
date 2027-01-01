# hunt-export-refusal-reason: journal

State: blocked on lead: file set lacks the paths both logs need (see Blocked on)
Quest: .campaign/detent/quests/hunt-export-refusal-reason.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Read the paths: authority catch at service_runtime.cc:1517 (`length_error` -> export_limits.add(); terminate()), the limit throw at frames_export.cc:80 (`delivery bound`, other length_errors from history.cc:219/506 carry their own text), agent side `SessionResetError(reason)` (client.cc:74) built from namespace_session.cc:225 where status and error are known, logged by the agent's managed_host.cc:163 as `error.what()`.
- Probed the build (jobs 270101-064548-59754d, 270101-065029-2aa6c0): `ninja -t commands test_authority_frames_service` lists 111 commands and none names logger: detent_authority_service does not link logger::logger, so no `L_*` line can be written from service_runtime.cc and a test cannot install a `Logging::add_handler` sink.
- No code written: each side needs a path outside the set.

## Next

1. Lead rules on Blocked on; then: authority `L_WARNING` at the catch naming `e.what()`, the session (hex) and whether the stream had started (503 or cut); `FramesExport` throw gains the bound in bytes; test in test_frames_service.cc with a second Service at `delivery.bytes` small and a capturing `Logger` handler (poll the LOG thread by value).
2. Agent side: `SessionResetError(reason, status, error)` message `distribution session reset: unavailable (503 distribution_unavailable)`; test_namespace_coordinator.cc checks `diagnostic.error` text by value; test_client_reset.cc checks the message for each case.

## Blocked on

The file set cannot reach either log. Paths needed (I touch none until ruled):
- A1: `src/detent_authority/CMakeLists.txt` (link `logger::logger` PUBLIC to `detent_authority_service`; tests then get the logger transitively, no tests CMake edit). Alternative without logger in the library: a `ServiceOptions` hook `export_refused(std::string_view)` in `src/detent_authority/service.hh`, set in `src/detent_authority/main.cc` (held by operator-input-doors): worse, it needs the held file.
- A2: `include/detent_delivery/client.hh` (the set names `src/detent_delivery/client.hh`, which does not exist; the header is under include/), `src/detent_delivery/namespace_session.cc` (the only place status and error are known, line 225; its Impl keeps only the reason) and `src/detent_delivery/session_control_internal.hh` if `session_reset_reason` changes. The set's client.cc/coordinator.cc alone cannot carry status and error.
- Wire, metrics and retry policy unchanged either way (D152). Recommendation: widen the set by `src/detent_authority/CMakeLists.txt`, `include/detent_delivery/client.hh`, `src/detent_delivery/namespace_session.cc`, `src/detent_delivery/session_control_internal.hh`, `tests/detent_delivery/test_namespace_session.cc`; none is held by another active quest that I found (namespace_session.cc was freed in set-docs-site-start's unlock list).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1-A3 | none yet: blocked on the file set |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>
