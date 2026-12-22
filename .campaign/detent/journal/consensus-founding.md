# consensus-founding: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-founding.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 2 (correctness F1) at consensus:e2f9550: `join_detail::host_name` checks each DNS name
  label by label (RFC 1123: 1-63 LDH, no `-` at either end, no empty label or final dot, 253 in
  all); the class sweep adds `join_detail::uri_text` (prefix) and `ca_name` (found_ca's CN);
  founding_test value-checks every site; mutants `dns-characters-only`, `prefix-any-text`,
  `ca-name-unchecked`; CHANGELOG entry for the founding API, public `publish`/`IdentityFile`, the
  name rules. Docs: founding.md "Names" table (also N4, N5, N6 as doc lines).

## Next

1. Submit round 2 evidence (founding_test, three fails-without, `campaign verify`), then wait.

## F1 class sweep

Invariant: every caller text signed into a certificate (SAN or CN) is a well-formed host name, a
valid IP, URI text or a bounded printable name, or the call throws `std::invalid_argument` before
signing. Sites (founding_test check, mutant):

| Site | Caller input -> field | Check | Test (value) | Mutant |
|---|---|---|---|---|
| `Issuer` ctor | `SubjectAltNames::dns` -> dNSName | `host_name` | "Issuer: refuses each malformed host name"; "takes a 253-character name and a 63-character label" (SAN by value) | `dns-characters-only` |
| `found_node` | `SubjectAltNames::dns` -> dNSName | `host_name` | "found_node: refuses each malformed host name"; "takes a 63-character label and a 253-character name" (SAN by value) | `dns-characters-only` |
| `Issuer`, `found_node` | `SubjectAltNames::ip` -> iPAddress | `a2i_IPADDRESS`, no NUL (unchanged, sound per review) | existing refusals (300.0.0.1, localhost, NUL, 1.2.3); SAN octets by value | (existing) |
| `Issuer` ctor | `prefix` -> URI `<prefix><node>` | `uri_text` (was: nonempty) | "Issuer: refuses a prefix that is not URI text" (space, tab, NUL, UTF-8, empty) | `prefix-any-text` |
| `found_node` | `prefix` -> URI | `uri_text` (was: nonempty) | "found_node: refuses a prefix that is not URI text" | `prefix-any-text` |
| `found_ca` | `common_name` -> CA CN | `ca_name`: 1-31 printable ASCII (was: none; 32+ threw runtime_error at signing, NUL truncated, UTF-8 re-encoded as Latin-1) | "found_ca: refuses an empty name, one of 32, a control, a NUL, non-ASCII"; "a 31-character name, its CN 64 characters" (CN by value) | `ca-name-unchecked` |
| `sign_leaf` | leaf CN `node <id>` | a number, no caller text | "not a CA, CN node 1" | n/a |

Local probe (`.scratch/consensus-founding/mutants/probe.sh`): each mutant fails exactly its two
(DNS, prefix) or one (CA name) checks; the fixed build passes all.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261222-005054-d39989 (founding_test at 7f580f5, passed, 43 ok); fails-without 261222-005059-4b56d8 (mutant `alt-names-uri-only`, consensus:ba2e6dd: 2 FAIL lines), 261222-005104-bf7d2a (mutant `founded-leaf-a-year`, consensus:cb685d0: 3 FAIL lines) |
| A2 | 261222-013233-d21119 (every `consensus_transport_*`, admission and TLS test at 7f580f5: 97/97 passed, admission_nodes issue/save/short included) |
| A3 | [artifact] `docs/mechanisms/founding.md` (consensus:7f580f5): the API table and its callers (Xapiand C2, Detent C3b, Issuer) |

Examined: suite 261222-005108-069642 timed out at its 30-minute cap (quiet exit 124) at 106/212 tests,
none failed; the `consensus_mutant_*` simulation tests take 240-450 s each at -j4, so the
`suite:light:30` check cannot finish in 30 minutes at any commit. The check's size is the lead's;
A2 is proven by the transport half instead.

## Result

Founding is public in consensus (`include/consensus/transport/founding.h`, consensus:7f580f5):
`fresh_identity`, `identity_hex`, `node_prefix(cluster, application)`, `found_ca`, `found_node`,
`not_after`, `certificate_pem`/`key_pem`; `IdentityFile`/`publish` public; `Issuer` takes optional
`SubjectAltNames`, its leaf signed by `join_detail::sign_leaf`, shared with `found_node`. Xapiand's
`make_ca` and the Issuer's node 1 leaf match `found_ca`/`found_node` field for field (founding_test
`xapiand`). How it works: `docs/mechanisms/founding.md`. Open: the suite check cannot fit 30 minutes
(see Evidence); the `join_detail` using-declarations wait on Xapiand's membership_root.cc.

## Rulings I made

- `found_ca`'s CN is `<common_name> <cluster hex>` (Xapiand `"Xapiand cluster"`, Detent `"Detent authority"`):
  the only use of `cluster` in Xapiand's `make_ca`, so the signature keeps it.
- `found_node`'s last parameter is an absolute `system_clock::time_point until`, not a duration: the
  criterion asks the leaf's notAfter to equal the CA's, which a relative lifetime cannot promise across a
  clock second. `not_after(X509*)` gives the CA's. Xapiand (C2) passes `now + 1 year` for today's leaf.
- The CA backdates min(1 h, valid / 12), the Issuer's rule; at Xapiand's ten years that is its fixed 1 h.
- The leaf is signed directly (`sign_leaf`), not through a CSR and `Issuer::issue` on a loop as Xapiand
  did: the CSR adds nothing to the certificate (the founding test compares the two leaves' fields).
- SANs are built from a list with `a2i_GENERAL_NAME` (the function `X509V3_EXT_conf_nid` uses), not a
  `"URI:...,DNS:..."` string: no name can split into two at a comma. The URI-only extension is byte for
  byte the configured one (founding_test, "Issuer: the URI-only extension...").
- `IdentityFile` and `publish` moved to `kronuz::consensus::transport`; `join_detail` keeps two
  using-declarations because Xapiand's `src/cluster/membership_root.cc:1030-1031` spells them
  `cjd::IdentityFile`/`cjd::publish` and lies outside C2's file set. Lead: once C2 (or its lead) renames
  those two lines, delete the declarations.
- `fresh_identity()` added (Xapiand's `cluster[0] |= 1` draw, identity.cc:359-362): Detent needs the same
  nonzero 16-byte draw for cluster, group and epoch.
- Tests live in `test/transport/` (the repo has no `tests/`): read the file set's `tests/**` as `test/**`.
  `test/transport/admission_mutants.py` gained two mutants and its `backdate-300` text moved to
  `sign_leaf`'s line.
- Not written, outside the file set: a `CHANGELOG.md` entry, and Detent's `docs/LIBRARY_BOUNDARIES.md`
  record (AGENTS.md asks for both on landing). Lead's call.
