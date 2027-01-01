# rc4-restore-design: Design of a fresh three-voter restore on today's code (RC-4)

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc4-restore-design`.

## Outcome

A design for a fresh three-voter restore on today's code. It covers the host that replaces the removed admin tool, the validated export artifact, bounded bootstrap transactions into a quarantined group, activation after semantic comparison and per-voter checkpoints, old-epoch fencing, and a separately authorized agent reset. It makes the one choice post-release-compat leaves to rc4: whether a restore keeps `cluster`. It names its build steps, each landable alone, with RC-4's gate rows. No code changes.

## Acceptance criteria

- A1 [artifact] `docs/design/restore.md`, in the design-doc skill's structure. It cites RESTORE_ARCHITECTURE.md and STAGE6 component 3, and says what changed since them.
- A2 Gate rows for the quest's A1 to A4: restore under a new epoch, fixed-voter failures, conservation under pressure with an independent census, and complete-state recovery. Each row names its procedure and the job that will run it: [artifact] the same file.
- A3 A model of activation and fencing that crashes at every primitive and shows no old-epoch request accepted after activation: a job running `docs/design/restore-model.py`.
- A4 A design-lens review returns APPROVE: `.campaign/detent/reviews/rc4-restore-design-design.md`.
- A5 [decision] The owner approves the design and the choices flagged below, recorded as PLAN.md rows.

## Contracts

None.

## Decisions

Lead, 2026-12-29: first step of rc4-restoration. RESTORE_ARCHITECTURE.md is stale (its admin tool is gone). The owner rules on the flagged choices before any build step.

Owner decisions this step flags, not decided here:
1. Whether a restore keeps `cluster` or takes a new one. This is user-visible for release-1 agents and relays: they reset, or they refuse until their key changes (post-release-compat.md rc4).
2. The restore credential kind and the `RestorePolicy` configuration stanza, which are public configuration.
3. The restore command, a new public CLI. Building it also waits for operator-input-doors, because a new program or subcommand needs its `Args` table and import list.
4. The semantics of agent reset authorization, which are user-visible.

Lead, 2026-12-29 (converge): ruling: Class: state an agent, relay or producer holds across a restore that the new group renumbers or never names (round 1 F2, round 2 F8, round 3 F17, F18). It ends by one rule, not one row per identifier: every stored client state (agent store table and DirectoryCursor, relay mirror table and layouts, producer session state) carries the cluster it came from, and a client discards all state whose cluster differs from its configured cluster before it serves or follows anything, at load and on reconfiguration. D9 is rederived from the stored and wire formats (include/detent/cursor.hh, include/detent_local/store_table.hh:24-60, src/detent_relay/layout.cc:122-200, src/detent_agent/producer.cc:156), one row per stored field with file:line, each refused by that rule or by R1, and the model's client state is generated from the same list (a field the list names and the model lacks fails a check). The design is written for Q1 (a); Q1 (b) is offered to the owner with its cost named (the rule cannot fire, so (b) needs per-field floors the model does not cover), never as covered by the model. Main's F21 and F22 go to the hunt list as prerequisites the design names.; the count resets after a design-lens APPROVE reviewed after it.

Lead, 2027-01-01 (converge): ruling: D283: one holistic round on the architect's shape (reviews/rc4-restore-design-architecture.md): revert D8 to round 3's reset by the new group's answer and complete it (a voter or rc4 relay answers another cluster's cursor of a name it lacks with a full copy of the empty namespace); replace Q6's mirror-table cluster with a stamp beside the mirror; O1-O3 accepted as owner choices.; the count resets after a design-lens APPROVE reviewed after it.

Owner, 2027-01-01 (D283): a fifth round on the architect's shape in `.campaign/detent/reviews/rc4-restore-design-architecture.md` (revert D8 to round 3's reset by the new group's answer and complete it; a stamp beside the mirror replaces Q6's mirror-table cluster). O1, O2 and O3 are accepted. It is one holistic design round: the contributor tables every open finding of the four design rounds and the architecture review, and shows which rule closes each, before editing restore.md and the model. Contributor and design reviewer on the strongest model tier, review at max effort. Q1-Q6 stay the owner's after the review.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>
