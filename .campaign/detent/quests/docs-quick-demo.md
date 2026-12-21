# docs-quick-demo: Docs site Quick-start in Xapiand's quick-demo style: install, run, publish, read

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status docs-quick-demo`.

## Outcome

The docs site's Quick-start (`site/src/content/docs/quickstart.md`) reads like Xapiand's
(`~/code/Kronuz/Xapiand/site/src/content/docs/quickstart.md`, the model): a reader installs a
package, starts Detent, publishes a knob and reads it back in a few minutes, each section one short
command block followed by what it did. The package path needs no clone, no source build and no
repository file: certificates and tokens come from plain `openssl`, and the authority and agent run
from the installed programs. Building from source stays as the alternative, pointing at
Installation. The pages that continue the Quick-start's shell (its helpers `api` and `publish`, its
variables and its working directory) keep working unchanged, and every block stays checked by the
docs e2e runner (D237).

## Acceptance criteria

- A1 [artifact] The page opens with installing and running from the Homebrew and RPM packages, then a source build as the alternative: `site/src/content/docs/quickstart.md`: "## Installing and Running"
- A2 Certificates, identity and tokens come from plain `openssl` commands, no repository script, and every Quick-start block runs in the docs e2e runner against the build: the `e2e` check (`tests/docs/run_e2e.py --fresh-build`) at the landed code, which also runs every later page that continues the Quick-start's shell.
- A3 The site builds and its links resolve: the `docs` check at the landed code.
- A4 [ci] The Docs workflow is green at the landed commit.

## Contracts

None. The helpers (`api`, `publish`), variables (`IDENTITY`, `WRITER_TOKEN`, `READER_TOKEN`,
`CLUSTER`, `DETENT_GENERATION_DIR`) and working directory the later pages use keep their names and
meaning.

## Decisions

1. D237 (owner): the docs site keeps Xapiand's quick-demo style.
2. Lead: no new program, flag or command; a one-command demo mode would be new CLI surface that
   v1.0.0 freezes (D3, D236), and is the owner's call (asked with D237).
3. A package-install block that CI cannot run (`brew install`, `dnf install`) is listed in
   `tests/docs/e2e_exceptions.txt` with its reason; the runner uses its own build, as for
   `quickstart#1` today.

## May land early

None.

## Tasks

None: one documentation contributor.
