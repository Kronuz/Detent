# consensus-compat: Hellos carry a version range and the group a durable feature level

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-compat`.

## Outcome

D210 (4), Xapiand audit F6, F7 and Detent's post-release audit X3: Peers' `DTHL0001` and the node
hello `DTHL0003` carry a version range, accept a longer hello and unknown flag bits, and refuse a
disjoint range naming both ranges; a refusal of a foreign magic names the received magic and its own
(X3). The group records a durable feature level, `active_level = 1`, and a member whose highest
level is lower refuses it, naming both. The mechanism follows Xapiand's
`docs/design/compatibility.md` once it lands; until then the audit rows state it.

## Acceptance criteria

- A1 Hellos by value: an overlapping range connects at the highest common version; a longer hello and unknown flag bits are accepted; a disjoint range is refused naming both ranges; a foreign magic is refused naming both magics; each failing without the change (--fails-without).
- A2 The feature level is durable across restart and snapshot install; a member whose highest level is below `active_level` refuses to join or start, naming both: tests by value.
- A3 Mutants that accept a disjoint range or ignore the level are killed.
- A4 [artifact] `docs/mechanisms/hello.md` and `docs/mechanisms/feature-level.md` state the range, the level and the refusals.
- A5 [artifact] `docs/mechanisms/admission.md` says the pin is the SHA-256 of OpenSSL's DER encoding of the public key (i2d_PUBKEY, as curl's pinnedpubkey), so one EC key in compressed and uncompressed form pins twice and a renewal must keep the encoding; and that Peers has no reload, so a renewal or a rolling key rotation restarts each voter in turn (consensus-peers-spki review N1, N4).
- A6 The suite, TSan and CI pass.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-14): the mechanism is Xapiand's request R2 in docs/design/compatibility.md, section 'Requests to Detent's lead' (Xapiand quest/xapiand/compat-rules at 83ba99668, msg-1210), per D210 (4). It is a draft until Xapiand's review approves; the contributor reads the approved text before building.

- Lead (2026-12-13): consensus-peers-spki review N1 ruled: keep hashing OpenSSL's re-encoding (fails closed on a re-encoded key); document it here.

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks
