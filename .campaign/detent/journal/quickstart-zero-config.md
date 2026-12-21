# quickstart-zero-config: journal

State: ready for review
Quest: .campaign/detent/quests/quickstart-zero-config.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 design written: docs/design/quickstart-zero-config.md (D1-D6, First run, Changes C1-C6,
  Contracts, Security, Shared with Xapiand, Quick-start, Q1-Q3). Read at Detent fc5fb2bd, Xapiand
  d440bd8a8, consensus 514f0086, pki 4fc07ef. No probes run: every claim is a cited line.

## Next

1. Design review (lens `design`, with the security questions); fold findings by id.

## Blocked on

The owner: Q1 (founding under --system), Q2 (`detent set` name), Q3 (founded producer grant `*`),
in the design's "Questions for the owner". Each has a recommendation; none blocks the review.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/quickstart-zero-config.md`: "## First run" |
| A2 | `docs/design/quickstart-zero-config.md`: "## Changes" |
| A3 | `docs/design/quickstart-zero-config.md`: "## Security" |
| A4 | `docs/design/quickstart-zero-config.md`: "## Quick-start" |
| A5 | D239 (owner): a must for v1.0.0, before the tag |

No jobs examined or run this round.

Messages: D239 relay (owner input): done, "## Shared with Xapiand" maps every first-run piece onto
consensus (Issuer, Joined::save, pin 514f0086 containing Xapiand's f6bc2785 and a02f17ee) and pki
(Consumer::detent, identity form, check); Xapiand's CA creation is local (identity.cc:232), so C1
moves it into consensus with C2 for Xapiand, no Detent copy. msg-1453 (Xapiand lead): done, ca.pem
is a one-entry bundle from the start (reactor_tls.h:315-320 loads every certificate), so
cert-ca-replace changes nothing frozen; renewal at 2/3 named, C3 inherits consensus's call.

## Result

Design only: `docs/design/quickstart-zero-config.md`. First run: `detent-authority --daemonize`,
`detent set NAME DEFINITION`, `detent get NAME`. Implementation quests C1-C6 in its Changes.

## Rulings I made

- Founding by directory state, user mode only in v1.0.0 (D1; Q1 asks about --system).
- Founding writes the operator's configuration files, then takes release 1's load path (D2).
- Agent credential via `C/managed.json` default path; empty or absent generation dir initializes
  (D3, D4), one rule with the authority and Xapiand.
- Producer command in the `detent` binary, gated on a measured `detent get` wall time (D5, C4).
- CA creation goes to consensus beside Issuer (C1), not pki: pki is the offline toolkit and signs
  nothing at 4fc07ef; consensus already signs online.
- Session title: this run is a subagent, not a `claude -n` session.
