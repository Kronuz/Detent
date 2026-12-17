# json-field-errors: journal

State: waiting on jobs 261216-164710-e5ffa3 261216-164717-753db1 261216-164740-0d25e6
Quest: .campaign/detent/quests/json-field-errors.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Code committed (e1412a8c): include/detent/json_fields_internal.hh (`fields`, `field`, `quoted_field`); the four
  loaders plus the authority request check (service.cc `request_fields`, a fifth copy) call it through
  one-line forwarders that bind the prefix. Tests: tests/detent/test_json_fields.cc (A3 and helper),
  test_voter_hosts.cc, test_service.cc, test_relay_config.cc, test_managed_config.cc, test_session_request.cc.
- Targeted jobs 261216-154151 (compile error in the test), 261216-162128 (authority `unique_members` also refused duplicates, now names the field; two test expectations), 261216-163415 (7 of 7 pass), 261216-163955 (session) all before the round; their fixes are in the head.

## Next

1. Read the targeted job; fix; commit State "ready for review"; `campaign verify json-field-errors --for A1`,
   submit A2/A3 fails-without jobs at main's helper-less tests; paste Evidence; Result.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | suite 261216-164710-e5ffa3 at cd26b550; `grep -rnE "std::set<std::string_view> seen|void fields\(|Value &field\(" src` shows only the four one-line forwarders that bind the prefix and call `detent::internal::fields`/`field` (json_fields_internal.hh) |
| A2 | head run 261216-164740-0d25e6 (voter_hosts, service, relay_config, managed_config, session_request); fails-without 261216-164717-753db1 at mutant 205002a4 (branch jfe-mutant-old-helpers, local: src and include/detent at main, tests at head) |
| A3 | tests/detent/test_json_fields.cc and test_session_request.cc (hostile key), same two jobs as A2 |
| A4 | artifact, `docs/USAGE.md` and `site/src/content/docs/guides/managed-delivery.md` (the only pages on the refusal; they say "Unknown or duplicate fields are rejected", still true, no quoted message): `grep -rn "unknown or duplicate" docs site` returns nothing (rc 1) at e1412a8c; `grep -rn "unknown or duplicate" src include tests` also returns nothing |

## Result

(pending the jobs)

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
- `unique_members` (authority document pre-check, any depth) is a sixth message site: it now names the field too, so an authority duplicate always reads `duplicate field "x"`.
