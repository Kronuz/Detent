# release-compat-sketch: journal

State: ready for review
Quest: .campaign/detent/quests/release-compat-sketch.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Nothing: the sketch is written, committed and pushed.

## Next

1. Lead: record A2 (a Decisions row) from the doc's "For the lead (A2)" section.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/design/post-release-compat.md` |
| A2 | [decision] the lead's Decisions row (pending) |

No jobs: a docs-only design quest. No messages to answer.

## Result

ready. `docs/design/post-release-compat.md`; no stage needs a before-tag piece.

- S9: None. The trigger at layout 4 is "no `owner.lock`", which release 1 refuses unchanged.
- S10: Minor. Release-1 producers keep working on their group (`group` is in every request); a namespace moves only after all producers run S10's release.
- rc4: Minor. `epoch` already means the restore epoch; the new keys and route are voter-only; rc4 decides whether a restore keeps `cluster` (recommend a new one).
- Voter replacement: Minor. The consensus pin already applies membership changes; K accepts the join/address-book keys, K+1 replaces.
- Ingestion tier: None; policy identity: Minor (listed credentials stay until every agent and relay runs K). Optional: raise the 128-byte token cap before the tag.
- Two relay tiers: None. Relays already chain (`test_relay_chain`).

## Rulings I made

- Each Minor rests on one named assumption about the unspecified stage (in its section); a stage design that breaks it reopens the question.
- The audit's "agent configuration carries group and epoch" is stale: agents and relays name only `cluster` (`src/detent_delivery/configuration.cc:72-104`), so rc4's agent authorization reduces to the `cluster` choice.
