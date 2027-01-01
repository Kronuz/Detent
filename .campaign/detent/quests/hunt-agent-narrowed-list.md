# hunt-agent-narrowed-list: An agent whose namespace list narrows stops serving the names it dropped

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-agent-narrowed-list`.

## Outcome

An agent restarted with a narrower `namespaces` list drops each stored namespace it no longer
follows, as the coordinator's `!options.all` drop (src/detent_delivery/coordinator.cc:730-734 at
Detent:f3be35a4) intends. Today `note_published()` (:174-181) writes `followed[entry.name]` for
every name in the store's selection, so a stored name the list no longer holds enters `followed`,
the drop never fires, and the agent serves that name's last generation forever (hunt row
"An agent whose namespace list narrows", rc4-restore-design review round 4 F32, probe e1c58a).
`followed` holds exactly the configured names (or every name with `all`); no test narrows a list
today.

## Acceptance criteria

- A1 A test starts an agent following two namespaces, lets both publish, restarts it following
  one, and checks by value that the dropped name leaves the store's selection (and the served
  map) while the kept name keeps its published position: the suite at the head, and a
  `--fails-without --commit` job at a mutant that restores `note_published`'s insertion for
  every selected name, failing on the dropped name still served.
- A2 Nothing else narrows (D152): a test shows a namespace in the list that the authority has not
  published yet is still followed and fetched, and `all` keeps every name; the existing
  coordinator tests pass unchanged.
- A3 [ci] CI is green at the head.

## Contracts

The agent's `namespaces` option: the served set is the configured set. No wire or storage format
changes.

## Decisions

Lead, 2027-01-01: the drop at :730-734 already exists and names this behavior; the fix makes it
reachable. It widens nothing and removes no configured behavior. One correctness review, whose
questions: can a followed name be dropped by the fix (a name not yet in the selection, a restart
mid-publish); does the D139 floor (`published`) survive for kept names; does `all` behave as
before.

## May land early

None.
