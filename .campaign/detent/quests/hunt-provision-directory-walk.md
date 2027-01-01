# hunt-provision-directory-walk: provision_directory refuses a foreign-owned or linked existing component

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-provision-directory-walk`.

## Outcome

`provision_directory` (src/detent_local/directory.cc:86-90) refuses an existing component it would enter when that component is a link (at any position, the last included) or is not owned by the caller or root, the same rule the trust check applies to the leaf; `--initialize-managed` (src/detent_agent/managed_host.cc:235-237) inherits it (hunt.md row: unchecked walk, quickstart-zero-config architecture review section 4).

## Acceptance criteria

- A1 Each refusal has a test by value (the error names the component and the reason) and a fails-without job: a link at the first, a middle and the last component; a middle component owned by another user (or a writable-by-others one, if the platform test cannot chown); an existing compliant tree still provisions: jobs tagged `--for A1`.
- A2 The walk opens each component with O_NOFOLLOW|O_DIRECTORY relative to its parent (no path re-resolution between check and use): a test that swaps a component for a link between two walks is refused (a job tagged `--for A2`).
- A3 [artifact] `docs/mechanisms/` holds the walk's rule (which components are checked, the owner rule, why openat), and the agent-store or operations page that names `--initialize-managed` states it.
- A4 The suite check passes at the landed code, and CI on every leg.

## Contracts

None.

## Decisions

Lead, 2026-12-30: high risk, security lens; the rule matches the leaf's trust check so there is one ownership rule (no new user-visible refusal beyond paths an attacker controls: removal or narrowing of behavior for an honest operator is the owner's, so stop and ask if a legitimate layout is refused).

Lead, 2026-12-30 (D280): option a, every link on S's path but root-owned system aliases is refused; check_retargeted expects the earlier refusal naming the link. File set adds the two door tests (their refusals move to the ancestor; operator-input-doors hands them over), test_founding.py, docs/mechanisms/directory-provisioning.md, docs/mechanisms/agent-store.md and tests/docs/rule_exceptions.txt. test_state_door_container.sh: expect the refusal for alice's other-writable parent and keep the mask check on a bob-owned parent.

Owner, 2027-01-01 (D282, supersedes D280): the rule is OpenSSH StrictModes, option b. Follow the caller's own links (a symlinked HOME or ~/.local keeps founding) and refuse any ancestor that group or others can write (a 0775 ancestor is refused, the refusal naming it); root-owned system aliases stay followed. One rule for provisioning and the reader core's trust check, so a store provisioning accepts is one the reader opens. The security review runs again on the changed code.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>
