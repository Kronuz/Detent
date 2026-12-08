# agent-no-tree-builds: R1: detent-agent builds no trees; each build that remains has its reason

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status agent-no-tree-builds`.

## Outcome

Release item R1 (D193): detent-agent builds no trees. On the release workload the agent fetches,
verifies and serves what its sources publish; it never builds a page tree, an index, a root or any
other derived structure that a source could have built once and shipped. Each build that remains is
listed in `docs/design/agent-no-tree-builds.md` with the reason it cannot be avoided, and a counter
shows the agent performs only those.

## Acceptance criteria

- A1 [artifact] The inventory: every place detent-agent builds a tree (pages, roots, indexes, maps, sorted or hashed structures derived from fetched data) on the release workload, each with what it builds, when, its cost (CPU, memory, I/O, measured), and either the change that removes it or the reason it cannot be avoided: `docs/design/agent-no-tree-builds.md`.
- A2 Each build the inventory marks avoidable is gone: a build counter (or allocation probe) on the release workload reads 0 for each, and a test fails if one comes back (a `--fails-without` job at the base).
- A3 The remaining builds are exactly A1's listed ones, checked by the same counter by value.
- A4 Reads, bytes on disk and on the wire are unchanged or better: the suite passes, and an exclusive A/B against main on the release workload records CPU, memory and latency with an A/A.

## Contracts

Consumes the publication format as shipped. If removing a build needs a source to publish more
(a format or wire change), that is a design decision recorded here before code, and the format
review applies.

## Decisions

- Lead: the first step is the inventory (A1) as a design assignment, writing only the design doc;
  the file set widens to the code it names once the design is accepted. A change to bytes on disk
  or on the wire goes to a design review before code.
- The release workload is the one last-mile-reads defines; the two quests use the same one.

## May land early

The inventory doc (A1) and counters that change no behaviour.

## Tasks

T1 The inventory and the design (docs/design/agent-no-tree-builds.md; design, strong, high).
