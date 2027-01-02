# docs-e2e-mdx: the docs e2e runs the index page's quick start

Risk: low. The lead writes this quest; contributors read it and never edit it.

## Outcome

Hunt row "tests/docs/run_e2e.py reads only .md pages" (docs-site-start, 2026-12-26): run_e2e.py
also reads `.mdx` pages, so site/src/content/docs/index.mdx's quick-start snippet runs and its
values are asserted like the .md pages'.

## Acceptance criteria

- A1 run_e2e.py at the quest's head runs index.mdx's quick-start blocks and they pass: jobs.
- A2 A changed value in index.mdx's quick start (a mutant) fails the e2e: jobs.

## Decisions

Lead, 2027-01-02: exploration batch while operator-input-doors holds Detent's CLI files.

## May land early

None.
