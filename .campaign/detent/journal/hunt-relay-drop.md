# hunt-relay-drop: journal

State: evidence round at efc5ccca3af8
Quest: .campaign/detent/quests/hunt-relay-drop.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Probe written: tests/detent_relay/test_relay_drop.cc (+ .sh; it includes test_relay_chain.cc with main renamed, so the chain's voters, oracle and relay fixtures are reused unedited). Iteration job 270101-182711-794059 printed the verdict (below). Evidence round submitted: A1 probe, A2 test failing at main.

## Next

1. Lead: rule on the verdict (Result). The fix is its own quest.

## Blocked on

Nothing for A1-A2. For the lead, outside this file set: the test is not registered in tests/detent_relay/CMakeLists.txt (it would fail the suite at main). The hunk, when the fix quest lands: `add_executable(test_relay_drop test_relay_drop.cc)` with test_relay_chain's include directory and libraries (detent::relay_mirror detent_authority_service faultlab::faultlab), `add_test(NAME test_relay_drop COMMAND test_relay_drop ${CMAKE_CURRENT_BINARY_DIR}/relay-drop)`. Until then tests/detent_relay/test_relay_drop.sh BUILD test|probe builds it beside test_relay_chain with that target's own flags.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 270101-182711-794059 (probe at main's relay: authority 1 frame `c Dropped at 10`, relay 0 frames, changes() nothing) |
| A2 | [artifact] `tests/detent_relay/test_relay_drop.cc`: "the relay does not tell an agent following the dropped namespace" (fails at main by design; the job is in Result; not registered in ctest until the fix quest) |

## Result

Job 270101-183946-c26697 ran the test at main and failed by design (exit 1): "the relay does not tell an agent following the dropped namespace c that it is dropped: 0 frames".

Verdict: CONFIRMED. An agent behind a relay is never told of a namespace drop. Probe at main (job
270101-182711-794059; three voters, one relay, the agent's store of `c` at the relay's head, 9; `c`
dropped at the authority, at 10, the next seal taken, the relay synced):

```
authority answer to the next: 1 frames [c Dropped at 10]
relay answer to the next:     0 frames (body 4 bytes)
relay changes(): nothing: the next parks to its 204
relay table holds c: no, head: none
```

The relay adopts the drop (its table and ring lose `c`; a downstream relay follows, test_relay_chain),
but `NamespaceRelay::Impl::answer` skips a followed name with no layout (namespace_relay.cc:388-389,
`continue`), so the W6 body has no frame for it and the mirror service's next finds no answer and
parks (mirror_service.cc `answer`). The relay sends no directory either (`SessionFramesEncoder(
std::nullopt, ...)`), so neither a followed nor an all-namespaces agent learns. The agent drops an
entry only on a Dropped frame or when it stops following (coordinator.cc:725-734): it keeps `c`,
serving its last generation, until it restarts onto another source.

Test: tests/detent_relay/test_relay_drop.cc, default mode, fails at main with "the relay does not tell
an agent following the dropped namespace c that it is dropped: 0 frames". Not registered in CMake
(Blocked on). `--probe` prints the answers.

Fix shape, for the lead's quest (owner decisions, not made here): the relay cannot tell a dropped
name from one not created yet (the layouts export has no tombstone; "a name it does not hold yet gets
no frame until it is created", relay-mirror-wait.md), and it lacks the drop's position for the
frame's cursor (`to` is the dropped incarnation's cursor at the drop). Options: (1) carry a
tombstone (name, incarnation, drop position) in the `/history/layouts` table: a wire change, and
v1.0.0 relays refuse it (rc4-restore-design F26); (2) answer Dropped from the relay's own memory of
a name it held and dropped at sync (restart loses it; the agent's store cursor supplies the
incarnation, the position is the relay's last head): no wire change, covers a drop seen while running.
Recommendation: (2) first, with the restart gap named, unless the design review wants (1).

## Rulings I made

- The probe reuses the chain test by `#include "test_relay_chain.cc"` with `main` renamed, so no fixture is copied or edited; the build script takes test_relay_chain's compile and link commands from ninja because CMakeLists.txt is outside the file set.
- The relay-level W6 answer stands for "what the agent serves": the agent's table keeps an entry only a Dropped frame or unfollowing removes (coordinator.cc:725-734); not run as a process, because no process route drops a namespace (AdministrativeKind::DropNamespace is reached only in-process).
