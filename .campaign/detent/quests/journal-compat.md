# journal-compat: The turn log carries a version field; an unknown version is refused as unsupported

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-compat`.

## Outcome

Every format the journal persists reads its family and version apart, and an unknown version is
refused as a named "unsupported" error (naming the version found and the window read) before anything
is truncated, replayed or rolled over; today each reads as `Corruption` or a gap. This is Xapiand's
R1 (Xapiand:c0ffd7d3e, docs/design/compatibility.md) per D210 (4): the turn log (`RFTW`), the
`Journal` (`KRNZJMC`, `KNZJDTA`, `KTB1`, `KRNZART` and the seal), the `Host` (`RJHL`, `RJGT`) and
the framing (`STRLOG01`). Each envelope R1 names is frozen for the major; writers follow R1 item 5
(the turn log's declared version is per block); every release-1 decoder is kept.

## Acceptance criteria

- A1 One fixture per format, each answering unsupported with the directory byte-identical after:
  `RFTW0003` with the count moved past the envelope; `KRNZJMC3` and `KNZJDTA3`; a `KTB2` batch past
  the frontier; `RJHL0002` and `RJGT0002`; a newer framing block mid-stream. Each fails without the
  change (--fails-without).
- A2 `Journal::recover` judges every version it meets before truncating past the frontier, and lets
  its caller refuse the frontier's identity before any truncation: tests by value.
- A3 Under a known version, an unknown fragment type or a nonzero reserved byte on a current sector
  is corrupt, not a gap; writers never append under a newer version and roll over at their own when
  the declared one is older (R1 item 5): tests by value, and mutants for each rule killed.
- A4 [artifact] The journal's docs state each format's family, version window and frozen envelope.
- A5 The suite, TSan and CI pass.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-14): the mechanism is Xapiand's request R1 in docs/design/compatibility.md, section 'Requests to Detent's lead' (Xapiand quest/xapiand/compat-rules at 83ba99668, msg-1210), per D210 (4). Approved at Xapiand:c0ffd7d3e (msg-1212); the contributor builds from that text, verbatim in docs/design/compatibility.md 'Requests to Detent's lead'.

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks
