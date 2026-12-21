# A real first run in three commands

- Status: revision 1, 2026-12-21, for review (lens `design`, with the security questions). Nothing
  is built. Read at Detent `fc5fb2bd`, Xapiand `d440bd8a8` (master `43286a8cf`), consensus
  `514f0086` (Detent's pin) and pki `4fc07ef`.
- Owner input: D238 (no demo mode; two or three hands-free commands) and D239 (a must for v1.0.0;
  reuse what Xapiand ships for its first run, adding no second way).

## Abstract

`detent-authority` with no configuration and an empty state directory founds an authority of one,
as `xapiand` founds a cluster of one: it generates the identity, a P-256 CA, the voter's
certificate and two scoped credentials, writes the configuration a single-host operator would
write, and runs from it. `detent set` publishes with the producer credential; `detent get` starts
the agent, which finds its own credential in the configuration directory. The first run is the
real single-host deployment; a second host adds its own credentials and certificate names.

## Decisions

**D1. Founding is decided by directory state, never by a flag.** Xapiand's rule (its M1-M2: an
empty data directory founds without a token). The authority's table:

| Configuration file | Authority state directory | What `detent-authority` does |
|---|---|---|
| present (user, else system) | any | runs from it, exactly as release 1 |
| absent | absent or empty | founds (D2), warns `founded authority <cluster>`, runs |
| absent | holds anything | refused, naming the directory: restore the configuration or empty it |

Lost: a `--initialize` flag (a second step, and a second shape beside Xapiand's); founding on any
missing file (a lost configuration beside a live store would found a second authority over it).
Founding runs in user mode only in v1.0.0: `--system` without a file still refuses (Q1).

**D2. Founding writes the files an operator writes, then takes the release-1 path.** It writes
the configuration and secrets in the user configuration directory and the identity in the state
directory, then calls `load_service_options` on what it wrote, so a founded authority and a
hand-written one run one code path. Lost: running from the state directory alone, as Xapiand does
(Detent's configuration file is frozen as the source of role settings, D236; a second source
would be a second way).

**D3. The agent's credential comes through the configuration directory.** Founding writes
`managed.json` (0600) holding only the agent's read-only token, the cluster and the CA path. The
agent and `detent` read `<configuration directory>/managed.json` when nothing names a managed
file, the path the packaged services already use (`site/src/content/docs/operations/services.md:29`). Lost:
a token on argv or in the environment (other local users read argv; Xapiand's M4 prefers the
environment only for the join token, which Detent's first run does not need); the agent reading
the authority's secrets file (it would hold the writer's token); enrollment over the network
(a secret on the wire for a host that already shares the filesystem).

**D4. An empty or absent generation directory initializes.** The agent's store follows the same
rule as the authority's and Xapiand's: absent or empty founds a fresh store; a directory holding
anything without `owner.lock` is refused as today. `--initialize-managed` stays accepted and means
what it means (D236). Lost: `detent get` passing `--initialize-managed` when the directory is
absent (a rule only one caller knows).

**D5. `detent set NAME DEFINITION` is the producer command.** It pairs with `detent get`, reads
the producer credential from a private file (D3's shape: `producer.json` beside `managed.json`,
or `producer_path` in `detent-agent.json`, or `DETENT_PRODUCER_CONFIG`), and keeps the production
contract's retry rule itself (Contracts). Lost: curl (five fields of identity and session per
request, the state of today's page); `detent-authority set` (the producer is not the authority's
role, ACTORS.md); a new binary (one more moving piece). Its cost is the HTTPS client in the
`detent` binary; the quest measures `detent get` before and after (Changes, C4).

**D6. Every generated certificate and key comes from the shared components** ("Shared with
Xapiand"). Detent adds no certificate code of its own.

## First run

After `brew install Kronuz/tap/detent` (or the RPM), with `C` the user configuration directory
(`~/.config/detent`; macOS `~/Library/Application Support/Detent`) and `S` the state directory
(`~/.local/state/detent`; macOS `C/state`):

| Command | Creates, where | Defaults it takes | Why the default is a production default |
|---|---|---|---|
| `detent-authority --daemonize` | `S/identity/` (0700): `ca.key` and `node.key` (0600), `ca.pem` and `node.pem` (0644); `C/detent-authority.json`, `C/authority-secrets.json`, `C/managed.json`, `C/producer.json` (all 0600); `S/authority/` (0700) | 127.0.0.1:8317, HTTPS with `publisher_tls`; single voter; random `cluster`, `group`, `epoch` | Loopback is release 1's default bind; HTTPS on loopback is stronger than release 1 requires (`service_options.cc:319-320`); every secret is at the mode File Permissions demands and the daemons refuse any other |
| `detent set search:max_results '{"default":25}'` | `S/producer/<cluster>` (0600): session generation, next sequence, the request in flight | `C/producer.json`; the namespace before the colon | Bearer token over verified TLS (CA `S/identity/ca.pem`, name `localhost`), as every producer; the request persists until its outcome is known (PRODUCTION_CONTRACT.md, Writes and retries) |
| `detent get search:max_results` | starts `detent-agent --daemonize` (release 1 behavior, `src/detent_agent/main.cc:323`), which creates `S/agent/` (0700, D4) | `C/managed.json` (D3); generation directory `S/agent` (`main.cc:67-68`) | The agent verifies chain and hostname and holds a `publish: false` credential; generations are 0600 for a user agent |

The founded files, in full (identities elided):

```text
// C/detent-authority.json
{"cluster": "…", "group": "…", "epoch": "…", "directory": "S/authority",
 "publisher_tls": {"certificate": "S/identity/node.pem", "key": "S/identity/node.key", "ca": "S/identity/ca.pem"},
 "secrets": "authority-secrets.json"}
// C/authority-secrets.json
{"credentials": [
  {"token": "<64 hex>", "producer": "cli", "namespaces": ["*"]},
  {"token": "<64 hex>", "producer": "agent", "principal": "agent-<hostname>", "publish": false, "namespaces": ["*"]}]}
// C/managed.json
{"cluster": "…", "token": "<the agent's>", "ca": "S/identity/ca.pem"}
// C/producer.json
{"cluster": "…", "group": "…", "epoch": "…", "token": "<the producer's>", "ca": "S/identity/ca.pem"}
```

`producer.json` takes `managed.json`'s field names and defaults (`address` 127.0.0.1, `port` 8317,
`hostname` localhost, `src/detent_delivery/configuration.cc:119-142`) plus `group` and `epoch`:
one shape for both clients.

## Changes

Each is an invocation release 1 refuses or a name it does not have (D209). Rows C1-C2 are
library changes in their own repositories; C3-C6 are Detent's.

| | Change | Refusal it replaces | Quest, size, file set |
|---|---|---|---|
| C1 | consensus: `found_ca(cluster, common_name, valid)` and `found_node(io, ca, ca_key, prefix, node, sans)`, Xapiand's `make_ca`, `csr_der` and the founding issue (`Xapiand src/cluster/identity.cc:232-262,264-273,357-389`) moved beside `Issuer`; `Issuer` takes optional DNS and IP SANs for the leaf | none: Detent has no CA code, and the `Issuer` leaf carries a URI SAN only (`consensus admission_join.h:742-743`) | `consensus-founding` (consensus), M: `include/consensus/transport/admission_join.h` or a new `founding.h`, its tests and mechanism note |
| C2 | Xapiand calls C1 instead of its own copy | none | `xapiand-founding-adopt` (Xapiand lead's), S: `src/cluster/identity.cc` |
| C3 | `detent-authority` founds by D1 and D2; renews `node.pem` at start past 2/3 of its life (it holds `ca.key`) | `src/detent_authority/main.cc:128` "no configuration file" | `authority-founding`, M: `src/detent_authority/founding.{hh,cc}` (new), `main.cc`, `tests/detent_authority/test_founding*` |
| C4 | `detent set` (D5), the producer state file, `producer_path` and `DETENT_PRODUCER_CONFIG`; links `http::client_tls`; `detent get`'s wall time measured before and after, under `quiet exclusive` | `src/detent_agent/main.cc:425-426` "unknown command" | `cli-set`, M: `src/detent_agent/main.cc`, `src/detent_agent/producer.{hh,cc}` (new), `src/CMakeLists.txt:113-118`, `tests/detent_agent/test_set*` |
| C5 | default managed file `C/managed.json` (D3), read in the shared settings load so the agent and `detent` agree; empty or absent generation directory initializes (D4) | `src/detent_agent/main.cc:168` and `:303` "no source configured"; `src/detent_local/disk_store.cc:489-490` "managed store is missing" | `agent-default-source`, S: `src/detent_agent/main.cc:64-69`, `src/detent_agent/managed_host.cc:234-237`, `src/detent_local/disk_store.cc:487-490`, their tests |
| C6 | The page (Quick-start, below), Next Steps' stop block, File Permissions rows for `producer.json` and `S/identity/*`, the configuration reference's new defaults | none | `quickstart-page`, S: `site/src/content/docs/{quickstart,next}.md`, `reference/configuration.md`, the e2e blocks |

Order: C1, then C3 and C5 in parallel, C4 after C3 (its tests found an authority), C6 last. C2 is
the Xapiand lead's, at any time after C1.

Checks, one per criterion of each quest: C3, a fresh `HOME` founds, a second start runs without
founding, an absent configuration over a non-empty state directory exits `EX_CONFIG` naming it,
and every founded file has the mode in "First run" (`stat`); C4, `set` then `get` reads 25, a kill
after the request is persisted retries the same sequence and applies once; C5, `detent get` on a
fresh `HOME` with only `C/managed.json` starts the agent and reads; a non-empty directory without
`owner.lock` is still refused; C6, the page's e2e blocks pass on the package (`site` e2e job).

## Contracts

- **Founded identity.** `cluster`, `group`, `epoch`: 16 bytes each from `RAND_bytes`, nonzero.
  CA: P-256, ten years, `CN=Detent authority <cluster hex>`, `ca.pem` a PEM bundle of one.
  Voter leaf: P-256, `Issuer`'s default lifetime (one year), URI
  `spiffe://<cluster hex>/detent/node/1` (pki's identity form, `pki ARCHITECTURE.md`, Identities),
  DNS `localhost`, IP `127.0.0.1` and `::1`, EKU serverAuth and clientAuth. Files are written by
  consensus's crash-whole publish (`admission_join.h:426-430`), certificate last.
- **Tokens.** 32 bytes from `RAND_bytes`, hex (64 characters, within release 1's 32-128).
- **`detent set` retries.** Under an exclusive lock on its state file: a request left in flight is
  sent first, same generation, sequence and body, until a terminal outcome; with no session it
  opens with `expected_generation` the saved one and a nonce saved before sending; each new
  transaction is saved, then sent. Prints the reply's outcome and revision; exits 0 for `applied`
  and `no_change`, 1 for any other terminal outcome, `EX_TEMPFAIL` (75) when the outcome stays
  unknown at the deadline, the request kept for the next run. `null` as DEFINITION deletes, as on
  the wire.

## Security

**What is generated, and who reads it.** The CA key and the voter key are 0600 in a 0700
directory, owned by the user; the certificates are public. Two bearer tokens: the producer's, in
`authority-secrets.json` and `producer.json`; the agent's, in `authority-secrets.json` and
`managed.json`; each file 0600, refused by its reader at any group or other access (File
Permissions, `secret_file`). No secret reaches argv, the environment, a log or the network beyond
the TLS channel it authenticates.

**Scope.** The agent's credential is `publish: false` (403 on every write) under its own principal;
the producer's never reaches the agent's files. Both grant `*`: one operator owns every namespace
on a host of one (Q3). The publisher listens on loopback only, with TLS though release 1 would
allow plain HTTP there.

**The agent on the same host** reads `managed.json` from the configuration directory it already
trusts as the same account; nothing crosses a socket before TLS verifies the authority's chain
against `ca.pem` and the name `localhost`.

**Before a second host joins**, the operator:

1. Reissues the voter leaf with the host's routable name and sets `publisher_bind` to it (a
   non-loopback bind already requires TLS).
2. Adds one `publish: false` credential per agent host, each its own principal, and gives that host
   a `managed.json` with its token, `address` and `hostname`; never a copy of the first host's.
3. Copies `ca.pem` alone, never `ca.key`, and moves `ca.key` off the host (pki's offline authority
   directory) once no more leaves are issued.
4. Replaces the `*` producer grant with per-service credentials.
5. For three voters, provisions a new group (release 1's voters are fixed), its `peer_tls` leaves
   issued by C1 from the same CA and its pins their SPKI digests.

## Shared with Xapiand

| Detent's first-run piece | Shared component, pin | Xapiand's use |
|---|---|---|
| Founding by directory state | the rule, not code (D1) | `cluster::resolve_identity` (`src/cluster/identity.h`, Resolved) |
| Cluster id | 16 random bytes, nonzero (`found_cluster`, `identity.cc:360-362`) | the same; Detent adds `group` and `epoch`, frozen in its configuration |
| CA and voter certificate | consensus `found_ca`, `found_node` and `Issuer` (C1), consensus pin `514f0086`, which holds Xapiand's `f6bc2785` and `a02f17ee` (`consensus-peers-spki`) | `found_cluster` today, C1 after C2 |
| Identity files `node.key`, `ca.pem`, `node.pem` | consensus `Joined::save`, `joined_files` (`admission_join.h:784-806`) | the same files |
| SPIFFE identity | pki's form, `pki::Consumer::detent` (`pki/include/pki/pki.h:12`), pki `4fc07ef` | `spiffe://<cluster>/xapiand/node/<id>` |
| Expiry check | `pki check` (five sixths of life) | the same |
| Publisher and agent credentials | release 1's bearer tokens, not join tokens | none |
| Voter certificates of a fixed set | C1's `found_node` per voter, from one CA | joins with a token (M4) |

**Where Detent differs, in one line each.** Publishers and agents authenticate with release 1's
bearer credentials, which carry namespace scope and the publish bit a certificate does not, so
neither joins with a token. The agent is a host-local reader-side daemon, not a consensus member,
so it gets no node certificate; it only verifies the authority's chain. Voters are a fixed set
provisioned together (release 1), so they need no join exchange, only leaves from one CA.

**The CA file is a bundle from the start.** `ca.pem` is read as every certificate it holds
(`reactor/reactor_tls.h:315-320`), so one certificate is a bundle of one, and Xapiand's
`cert-ca-replace` (CA rotation by bundle) changes nothing Detent freezes. Founding never pins the CA
by a single certificate's digest; a pin, where one appears, is a voter's SPKI.

**Renewal.** Xapiand's `cert-renewal` renews leaves at 2/3 of their lifetime and accepts old and
new while both are valid, without changing the first-issue bytes. Detent's founder holds `ca.key`
and renews its own leaf at start past 2/3 through the same `Issuer` call (C3); agents trust the
CA, so a renewed leaf needs nothing from them. When consensus gains the renewal call, C3 calls it
instead.

## Quick-start

The page, block by block (e2e blocks as today's page has them):

1. Install: `brew install Kronuz/tap/detent`, the RPM, or the source build; `--version` for the
   three programs.
2. Start the authority:

   ```sh
   detent-authority --daemonize
   # detent-authority: founded authority 3f9a… in ~/.local/state/detent
   ```

   One paragraph: the first start found nothing, so it founded an authority of one on 127.0.0.1
   port 8317 with HTTPS, and wrote its configuration, credentials and certificates at the modes
   File Permissions gives; the next start runs from them.
3. Publish:

   ```sh
   detent set search:max_results '{"default":25}'
   # applied revision=1
   ```

4. Read, which starts the agent:

   ```sh
   detent get search:max_results
   # 25
   ```

5. Change it without restarting anything: `detent set search:max_results '{"default":100}'`,
   `sleep 1`, `detent get search:max_results` prints 100.
6. A hint, "Running it for real": the same files serve a single host in production; Security lists
   what a second host needs.

The following pages keep their order; Next Steps stops the daemons by their pid files in the
runtime directory and removes `C` and `S` only for a tutorial reset.

## Questions for the owner

- **Q1. Founding under `--system` in v1.0.0.** (a) Refuse, as today; the system services keep
  their provisioned files. (b) Found as the service account into `/var/lib/detent`, the
  configuration directory needing root. Recommendation: (a) for v1.0.0, (b) as an additive v1.x
  quest with the packaging; the Quick-start runs in user mode.
- **Q2. The producer command's name.** (a) `detent set`, pairing with `get`. (b) `detent publish`.
  Recommendation: (a).
- **Q3. The founded producer's grant.** (a) `*`, the operator's own credential. (b) None until
  `detent set` names a namespace (a refusal on the first run). Recommendation: (a), replaced per
  service before a second host (Security, step 4).
