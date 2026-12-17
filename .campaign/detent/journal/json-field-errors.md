# json-field-errors: journal

State: ready for review
Quest: .campaign/detent/quests/json-field-errors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Code committed (e1412a8c): include/detent/json_fields_internal.hh (`fields`, `field`, `quoted_field`); the four
  loaders plus the authority request check (service.cc `request_fields`, a fifth copy) call it through
  one-line forwarders that bind the prefix. Tests: tests/detent/test_json_fields.cc (A3 and helper),
  test_voter_hosts.cc, test_service.cc, test_relay_config.cc, test_managed_config.cc, test_session_request.cc.
- Targeted build+test job 261216-154151-936b34 (no --for) queued to catch typos before the gate.

## Next

1. Read the targeted job; fix; commit State "ready for review"; `campaign verify json-field-errors --for A1`,
   submit A2/A3 fails-without jobs at main's helper-less tests; paste Evidence; Result.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending |
| A2 | pending |
| A3 | pending |
| A4 | artifact: `grep -rn "unknown or duplicate" docs site` returns nothing (rc 1) at e1412a8c; `grep -rn "unknown or duplicate" src include tests` also returns nothing |

## Result

(pending)

## Rulings I made

- Message shape: `[prefix: ]unknown field "x"` / `duplicate field "x"` / `missing field "x"` / `expected object`;
  prefixes `relay configuration`, `managed configuration`, `session`; authority has none (as before).
  Non-object refusals unify to `expected object` (were four different texts, none tested).
- Echo: name escaped (`"` `\` backslash-escaped, control bytes and 0x7f as `\xNN`), capped at 64 bytes (cut
  never inside a UTF-8 character) then `...`.
- The authority request check (`request_fields`, service.cc) is a fifth copy of the same check with a
  `cluster/group/epoch` allowance: it uses the helper's second allowance list, same as the relay's process fields.
- Duplicate detection is a bitset over the allowed list (linear, no allocation): the session parser's
  member-count bound ("session request object bound") is gone since it only existed to bound the quadratic
  scan; the same inputs are refused, now with the offending field named.
