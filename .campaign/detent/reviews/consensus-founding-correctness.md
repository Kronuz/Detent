# consensus-founding review: correctness

Commit: consensus:7f580f5565b5942c28953aa0638616ebe46db1c8
Verdict: CHANGES
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- 261222-005054-d39989 (founding_test at 7f580f5, exit 0, every check `ok`): the CA's CN, key,
  version, self-signature, key usage, SKI, 1 h backdate at ten years and L/12 at 20 min; the leaf's
  chain for server and client, SANs by value and order (URI, `localhost`, `7f000001`, `::1` as 16
  octets), EKU, CN, `ClusterCa` admission, notAfter equal to the CA's (two ways), backdates at ten
  years and ten minutes; the Issuer's URI-only SAN extension DER-equal to the `X509V3_EXT_conf_nid`
  one, its six-extension order, its year leaf; `publish`'s files and mode; and the oracle cases: a
  frozen copy of Xapiand's `make_ca` (identical to Xapiand `src/cluster/identity.cc:232-265`, which I
  diffed by hand: only `hex` renamed to `identity_hex`) DER-equal in every field but key, serial,
  signature and validity, with equal life; and `found_node(..., now + 1 year)` DER-equal to the
  Issuer's node 1 leaf, the path Xapiand's `found_cluster` (`identity.cc:357-389`) takes.
- 261222-005059-4b56d8 (mutant `alt-names-uri-only`, exit 1): fails exactly the two SAN-value checks.
  261222-005104-bf7d2a (mutant `founded-leaf-a-year`, exit 1): fails the two notAfter-equality checks
  and the 10-minute backdate. Both target A1's "each SAN" and "same notAfter" claims; the backdate is
  moved code, kept by the existing `backdate-300` mutant, whose text now names `sign_leaf`'s line.
- A2 (261222-013233-d21119) is still queued; it is the suite gate, not mine to settle.

## What I checked myself

Scripts in `.scratch/detent/review-consensus-founding-correctness/` (rerun on a fix):

- Diff against Xapiand, line by line. `found_ca` = `make_ca` plus checked return values; backdate
  min(3600, valid/12) is 3600 at ten years; CN `"<common_name> <hex>"` equals `"Xapiand cluster " +
  hex(cluster)`; `node_prefix(c, "xapiand")` = `uri_scheme + hex + uri_node` (`identity.cc:65,291`).
  `sign_leaf` = the old `Issuer::sign` with `X509_gmtime_adj` replaced by `X509_time_adj_ex` from one
  `now` (same encoding rule) and the SAN built by `a2i_GENERAL_NAME` + `X509V3_EXT_i2d`, the calls
  `X509V3_EXT_conf_nid` makes. Serial 16 bytes, top bit cleared; RAND_bytes checked in
  `fresh_identity`, `found_ca` and `sign_leaf`; `id[0] |= 1`; P-256 for CA (`EVP_EC_gen`) and node
  (`fresh_join_key`). No key material is logged; PEM private keys live in `std::string`s as they did
  in Xapiand (`f.record.ca_key`, `Joined::key`). Every OpenSSL object is owned or freed on each path.
- 261222-013724-5eb9f3 (`probe.sh`, `names_probe.cc` built in place of founding_test): which SAN
  texts are accepted and how they encode; OpenSSL host/IP matching; `publish` edges. Exit 1 came from
  its Swift step only (host toolchain: SDK built by Swift 6.2, compiler 6.2.4, "this SDK is not
  supported by the compiler"); the C++ part ran whole. Results: IP validation is sound (`a2i_IPADDRESS`
  refuses `" 127.0.0.1"`, `"127.0.0.1 junk"`, `"+127.0.0.1"`, `"0127.0.0.1"`, `"fe80::1%en0"`,
  `"1.2.3"`; IPv4 is 4 octets, IPv6 16); `X509_check_host(localhost)=1`, `X509_check_ip_asc` 1 for
  `127.0.0.1`, `::1`, `0:0:0:0:0:0:0:1`, 0 for `127.0.0.2`. DNS validation is not (F1). `publish`
  stays bound to its directory: `"../escape"` and `"a/b"` are refused by completion's `PosixName`
  and nothing appears outside (`escape outside the directory: 0 0`).
- 261222-024224-b987a6 (`sectrust.sh`, Apple's SecTrust via `security verify-cert`, replacing the
  Swift probe): a founded one-year leaf is trusted as an SSL server at `localhost`, `127.0.0.1` and
  `::1`, refused at `example.com`, trusted as a client: the IP SANs encode as Apple expects. The
  ten-year leaf (`until = not_after(ca)`, the design's D7 default) is refused for every name and as a
  client: "Certificate exceeds maximum temporal validity period" (N1).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | `leaf_names` checks only the DNS alphabet, so `.`, `-`, `a..b`, `.a`, `a.`, `-a.example` and a 69-character label are accepted and signed into the leaf's dNSName, none a preferred-name-syntax host name (RFC 5280 4.2.1.6), while the Issuer and `found_node` document refusing "a name that is no DNS name". The contract Detent and Xapiand rely on is that a malformed name throws before signing. | `admission_join.h:690-696`; job 261222-013724-5eb9f3 ("accepted ." ... "accepted aaaa...") | Check each label: 1-63 characters of letters, digits and `-`, no leading or trailing `-`, labels joined by single dots, at most 253 characters in all (decide and document whether a trailing dot is refused). Test: add `"."`, `"-"`, `"a..b"`, `".a"`, `"-a.example"` and a 64-character label to `founding_test.cc:270`'s refused list, with a fails-without mutant reverting the label check | SAN input validation | |
| N1 | no | gap | this branch | The design's founded leaf (D7: ten years, to the CA's notAfter) is refused by Apple's verifier, server and client, "exceeds maximum temporal validity period" (Apple caps TLS leaves at 825 days even under a private anchor); a one-year leaf passes. `found_node` honours `until` correctly: this is D7's and C3b's choice, for the lead or owner, not a code change here. Options: keep (if no Apple-Security-framework client, e.g. URLSession or Safari, ever verifies the authority), or found leaves of at most 825 days with renewal | job 261222-024224-b987a6 | lead: rule on D7 before C3b | leaf lifetime vs verifiers | |
| N2 | no | defect | main | `publish` with an empty span dereferences `files.front()`: SIGSEGV. Unchanged body, but now public API; a hunt candidate (throw `std::invalid_argument` on empty) | `admission_join.h:448`; job 261222-013724-5eb9f3 ("publish(empty): child signal 11") | | publish preconditions | |
| N3 | no | defect | main | A name `PosixName` refuses makes `publish` throw `std::invalid_argument`, not the documented `std::system_error` naming the file, and the cleanup's `catch (const std::system_error &)` lets the second throw escape the handler. No write leaves the directory. Hunt candidate | `admission_join.h:461`; job 261222-013724-5eb9f3 | | publish preconditions | |
| N4 | no | nit | this branch | `docs/mechanisms/founding.md:48` names C2's quest `xapiand-founding-adopt`; it is `consensus-founding-adopt` | `founding.md:48` | | docs | |
| N5 | no | nit | this branch | `"::"`, `"0.0.0.0"` and IPv4-mapped `"::ffff:127.0.0.1"` (16 octets, which an IPv4 peer address never matches) are accepted as IP SANs; harmless, worth a line in founding.md | job 261222-013724-5eb9f3 | | SAN input validation | |
| N6 | no | nit | this branch | `found_node` accepts an `until` past the CA's notAfter; the leaf then outlives its chain. A check, or a line in the header, would make it explicit | `founding.h:113-118` | | leaf lifetime vs verifiers | |

## Not run

- The suite gate (A2, 261222-013233-d21119, queued): the lead's.
- No sanitizer run: CI's.
- Apple's verifier was probed on macOS (`security verify-cert`) only, not on an iOS device; iOS
  applies the same 825-day rule by Apple's published requirements, not by a run here.
- Linux OpenSSL builds of the name probe: CI's platform matrix covers founding_test, not the probe.
- Session note: I am a subagent of the lead's session, not a session of my own, so no
  `detent · reviewer consensus-founding correctness` title applies.
