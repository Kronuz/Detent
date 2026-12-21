# quickstart-zero-config: Design: a real first run in two or three commands (authority, agent, publish, read)

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status quickstart-zero-config`.

## Outcome

A design (`docs/design/quickstart-zero-config.md`) for the shortest real first run of Detent: after
installing a package, a reader starts an authority and an agent, publishes a knob and reads it in
two or three commands, hands-free, using the same programs, files and defaults a real single-host
deployment uses (D238). No demo mode and no fake path: whatever the first run does is what
production does, with production then adding voters, real certificates and its own credentials.
Today the same run takes about five steps (docs-quick-demo, Detent:dc1d8c45): a CA and leaf via
openssl, an identity, two tokens, `detent-authority.json`, `authority-secrets.json` and
`managed.json`, then curl with a bearer token and the identity in every body.

## Acceptance criteria

- A1 [artifact] The design names the commands of the first run and, for each, what it creates and where, the defaults it takes, and why each default is safe for production (file modes, TLS, credential scope, listen address): `docs/design/quickstart-zero-config.md`: "## First run"
- A2 [artifact] What changes in each program, as additive behavior under D209 (an invocation release 1 refuses or that has no flag yet), with the current refusal it replaces at `file:line` (for example `src/detent_authority/main.cc:128`), and the implementation quests it splits into, each with its file set: `docs/design/quickstart-zero-config.md`: "## Changes"
- A3 [artifact] The security case: what the first run generates (identity, TLS key and certificate, credentials), who can read it, how an agent on the same host obtains its credential without a network secret, and what an operator must replace before a second host joins: `docs/design/quickstart-zero-config.md`: "## Security"
- A4 [artifact] The resulting Quick-start, block by block, as the site page would show it: `docs/design/quickstart-zero-config.md`: "## Quick-start"
- A5 [decision] Whether it lands before the v1.0.0 tag or as v1.1: a Decisions row (the owner's).

## Contracts

Consumes the release 1 CLI and configuration surface (D3, D236): every change is an addition.

## Decisions

1. D238 (owner): no demo subcommand; the Quick-start teaches the real way to use Detent in two or
   three hands-free commands.
2. Design only: no code in this quest. One design review (lens `design`, with the security
   questions) before any implementation quest starts.

## May land early

None.

## Tasks

None.
