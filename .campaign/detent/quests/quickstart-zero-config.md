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

Consumes the release 1 CLI and configuration surface (D3, D236): every change is additive on hosts release 1 can have.

## Decisions

1. D238 (owner): no demo subcommand; the Quick-start teaches the real way to use Detent in two or
   three hands-free commands.
2. Design only: no code in this quest. One design review (lens `design`, with the security
   questions) before any implementation quest starts.

Lead, 2026-12-21 (converge): ruling: The class (founding touching a name it does not own, and a reader reaching into a directory it cannot search) is ended by design, not by guards: founding stages S/.founding and publishes it by one rename onto an absent or empty S/founded, never writing C; every program reaches S through one helper that reads an unlocatable, unsearchable or foreign-owned S as absent; under --system get defaults to the agent's 0755 store. Revision 6 (98abcff0) holds it; model job 261221-211453-97cdfe: 33,697 runs, 0 failures, 76,762/76,762 operator states, 162/162 readers, all 14 ablations fail (b9, b10 included). The whole-mechanism re-review at max (0a516138) found the write protocol holds.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2026-12-21 (converge): ruling: D243, per the architecture review at Detent:cd66f8f0 (option b): delete ruling 5's ancestor-owner rule and root's rows; R1 no start founds as root in either mode and nothing creates the default S implicitly as root (release 1's refusal at authority main.cc:128 plus a remedy line); R2 every program uses S only when it opens as the caller's own (one helper, O_NOFOLLOW|O_DIRECTORY, fstat: owner is the effective user, no group or other write), and founding checks the descriptor provision_directory returns before its first write, with mkdir/rename/sync relative to it. Rulings 2 and 3 (one rename, founding in S never writing C), B9's default and B10's non-throwing read stay. Revision 8; model job 261221-224612-c955c2 holds (33,697 runs, 0 failures), root admitted fails (261221-225958-3517bb). C3 splits into state-door and authority-founding.; the count resets after a design-lens APPROVE reviewed after it.

## May land early

None.

## Tasks

None.
