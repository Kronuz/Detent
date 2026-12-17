# consensus-compat: Hellos carry a version range and the group a durable feature level

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-compat`.

## Outcome

Xapiand's R2 (Xapiand:c0ffd7d3e, docs/design/compatibility.md) per D210 (4): the cluster level is
the host's, so consensus carries no feature level. `DTHL0003` and its 180 bytes are permanent for
the major; `negotiate_wire` sits beside `negotiate_rpc` with its result on `Link`; `DTHL`, the
version digits, a longer hello and unknown flag bits are refused by name, never as bare
`Corruption`; `wire_min` and `rpc_min` never rise within the major; the entries consensus authors
(Configuration and membership) take their encoding version from a host knob, defaulting to current;
storage keeps every release-1 magic and refuses an unknown one before recovery changes a byte.
Peers' `DTHL0001` follows the same rule, and a refusal names the received magic and its own (X3).

## Acceptance criteria

- A1 A 1.0 node links to a peer with wire range 1-2 at version 1; a disjoint range, `DTHL0004`, a
  181-byte hello and an unknown flag bit are each refused by name (for `DTHL0003` and Peers'
  `DTHL0001`), each failing without the change (--fails-without).
- A2 A Configuration entry written at a host-set older version is applied identically by a build
  that reads both: a test by value.
- A3 An unknown storage magic is refused as unsupported with the directory byte-identical.
- A4 Mutants that accept a disjoint range, a longer hello or an unknown flag bit, or ignore the
  write-version knob, are killed.
- A5 [artifact] `docs/mechanisms/hello.md` states the permanent hello, wire negotiation, the floor
  rule and the knob; `docs/mechanisms/admission.md` takes review N1 and N4 of consensus-peers-spki.
- A6 The suite, TSan and CI pass.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-16, correctness review CHANGES at 1886e91): one class for F1/F2: a version this
  build does not know, received from a peer or read from storage, is a refusal by name at the
  receiving boundary, never a throw that escapes into a fence or a crash. F1: SnapshotChannel's
  Begin with an unknown RFTM is a refused frame (as codec.h:219-225 does), with a hostile-frame test
  and a mutant; sweep every peer-receive path that decodes a versioned record (snapshot Begin,
  appended Configuration entries, transfer chunks) and list each site with its test in the journal;
  the sweep table's "unchanged" rows are re-judged. F2 closes with the strengthened test at
  33107bd and its fails-without. F3 is split to journal-reopen-after-restore (the journal restores
  before it reopens; this quest lands after it, at a consensus whose journal pin includes it); here,
  the Worker judges a closed group's hard state through `admit` before recovery. F4: a Driver-level
  test of `Driver::write_version` with mutants driver-drops-write-version and
  driver-skips-open-groups. N4: hello.md states the shared-Host order and RFTSNP02's embedded RFTM.
  N1: `LinkOptions` refuses `wire_min`/`rpc_min` above the floor and `wire_max` above
  `wire_version` at construction, unless built for tests; N2 and N3 go to the hunt list.

- Lead (2026-12-16, msg-1344): RFTM is a stored magic too: retained_state.h joins the set and an
  unknown RFTM version is `Unsupported`, with a refusal test. test/lazy_noop_test.cc joins the set:
  its byte-flip check expects `Unsupported` for a version-digit flip and `Corruption` elsewhere,
  each asserted by value.

- Lead (2026-12-16, msg-1340): (1) the write-version knob reaches Core by a setter from Driver through Worker
  to Core, covering every Configuration writer (`propose_membership`, Core's removals, the Worker's); core.h,
  worker.h, driver.h join the file set. (2) fuzz/hello_fuzz.cc joins the set and treats every named
  refusal (`HelloRefused`, `Unsupported`) as an expected outcome; sweep every caller that catches only
  `Corruption` from a hello or stored-magic decode. (3) Every stored magic is checked, checkpoint.h's
  RFTBCKP and core.h's RFTCLOS1 included, each with a refusal test.

- Lead (2026-12-14): the mechanism is Xapiand's request R2 in docs/design/compatibility.md, section 'Requests to Detent's lead' (Xapiand quest/xapiand/compat-rules at 83ba99668, msg-1210), per D210 (4). Approved at Xapiand:c0ffd7d3e (msg-1212); the contributor builds from that text, verbatim in docs/design/compatibility.md 'Requests to Detent's lead'.

- Lead (2026-12-13): consensus-peers-spki review N1 ruled: keep hashing OpenSSL's re-encoding (fails closed on a re-encoded key); document it here.

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks
