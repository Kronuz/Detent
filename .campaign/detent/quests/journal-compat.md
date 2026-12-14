# journal-compat: The turn log carries a version field; an unknown version is refused as unsupported

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-compat`.

## Outcome

The journal's turn log carries a version field (D210 (4), Xapiand audit F2; today
`turn_log_format.h:448-452` has none): a reader refuses an unknown version as "unsupported", naming
both versions, never reading it as a gap, so a later minor release can add a format under D5. The
mechanism follows Xapiand's `docs/design/compatibility.md` (quest xapiand:compat-rules) once it
lands; until then the audit's F2 row states it.

## Acceptance criteria

- A1 A turn log written by this release records its version; a reader given a higher version refuses it as unsupported naming both, and a log is never read as a gap: tests by value, failing without the field (--fails-without).
- A2 A mutant that reads an unknown version as current is killed.
- A3 [artifact] The journal's mechanism doc states the field, its place and the refusal.
- A4 The suite, TSan and CI pass.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-14): the mechanism is Xapiand's request R1 in docs/design/compatibility.md, section 'Requests to Detent's lead' (Xapiand quest/xapiand/compat-rules at 83ba99668, msg-1210), per D210 (4). It is a draft until Xapiand's review approves; the contributor reads the approved text before building.

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks
