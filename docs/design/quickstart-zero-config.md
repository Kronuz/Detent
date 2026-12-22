# A real first run in three commands

- Status: revision 3, 2026-12-21, for review (lens `design`, with the security questions). Nothing
  is built. Read at Detent `fc5fb2bd`, Xapiand master `0bb3ca326` (cert-renewal at `7b442816a`),
  consensus `514f0086` (Detent's pin), reactor `f3775667`, http `2c2e6880`, pki `4fc07ef`.
- Owner input: D238, D239, D240, D241 ("Owner answers").
- Model: `docs/design/quickstart-zero-config-model.py`, the founding lifecycle against every kill,
  power loss, two starts and every host it refuses ("Founding lifecycle").

## Abstract

`detent-authority` with no configuration founds an authority of one, as `xapiand` founds a
cluster of one: identity, CA, voter certificate and two scoped credentials, written as the files a
single-host operator writes, in user mode or as a system service. `detent set` publishes; `detent
get` starts the agent, which finds its credential beside the configuration. The first run is the
real single-host deployment.

## Decisions

**D1. Founding is decided by directory state, never by a flag**, in user mode and under
`--system` (D240), as Xapiand's M1-M2 (an empty data directory founds), and **founding never
replaces a file it did not write.** `C` is the directory founding writes: the user configuration
directory, or the system one under `--system`; `S` the state directory (`config.cc:47-66`), and
the authority directory `S/authority`. The main file is the one the lookup finds
(`src/detent_cli/config.cc:90-102`): in user mode the user's, else the system's; under `--system`
the system's. Release 1 runs from a system main file a user-mode start finds, so founding runs only
where it refuses today (`main.cc:128`): no main file in either directory. `C`'s other files are
every name founding writes or release 1 reads there: `authority-secrets.json`, `managed.json`,
`producer.json`, `detent-agent.json`, `detent-relay.json`. The seed is founding's own
(`S/identity/founding.json`, "Founding lifecycle").

| Main file | Seed | `S/authority` | `C`'s other files | What a start does |
|---|---|---|---|---|
| found | any | any | any | runs from it, exactly as release 1 |
| none, not named | present | absent or empty | any | resumes founding from the seed ("Founding lifecycle"), runs |
| none, not named | absent | absent or empty | none | founds, warns `founded authority <cluster>`, runs |
| none, not named | absent | absent or empty | one or more | refused `EX_CONFIG`, naming the first: founding did not write it; write `detent-authority.json`, or move the file |
| none, not named | any | holds an entry | any | refused `EX_CONFIG`, naming it: restore the configuration or empty the directory |
| none, named by `--config` | any | any | any | refused as release 1 (`config.cc:126-138`): a mistyped path never founds |

A refused start writes nothing, `S` and the lock included: it reads the refusal rows before step 1
("Founding lifecycle"). On an agent, relay or producer host whose `C` holds that role's files, an
authority unit started by mistake exits `EX_CONFIG` naming the file, which keeps every byte.

`--status` never founds (`cli/detent-authority.exits` freezes `--status 1` under an empty `HOME`).
Founding runs in `run`, before `load_service_options`, never in `process::parse`, which the
configuration dumper links (`src/detent_authority/main.cc:8-9`). Lost: a `--initialize` flag (a
second step and a second shape beside Xapiand's); founding on any missing file (a lost
configuration beside a live store would found a second authority over it); founding at a named
absent path.

**D2. Founding writes the files an operator writes, then takes the release 1 path**
(`load_service_options` on what it wrote), so a founded authority and a hand-written one run one
code path. Lost: running from the state directory alone, as Xapiand does (the configuration file is
frozen as the source of role settings, D236).

**D3. The agent's default managed file is `C/managed.json`, strictly additive.** It applies only
when no managed file is named (`--managed`, `DETENT_MANAGED_CONFIG`, `managed_path`), no
generation directory is named (`--generation-dir`, `DETENT_GENERATION_DIR`, `generation_dir`),
and `C/managed.json` exists, where `C` is the user directory, or the system one under `--system`,
with no user-to-system fallback. Each invocation it reaches is one release 1 refuses ("no source
configured", `src/detent_agent/main.cc:168,303`) or, for `--status`, answers `not running` with
exit 1, which keeps its exit and gains the generation line. `detent get NAME --generation-dir P`
starts nothing and answers at once, as today (probe 261221-174422-69d1d2, case B), and the
frozen "no source" row (empty `HOME`, no file) is unchanged. Lost: a token on argv or in the
environment; the agent reading the authority's secrets file (the writer's token); enrollment over
the network (a secret on the wire).

**D4. An empty or absent generation directory initializes**, the authority's and Xapiand's rule:
a directory holding anything without `owner.lock` is refused as today; `--initialize-managed`
keeps its meaning (D236). Lost: `detent get` passing `--initialize-managed` (a rule one caller
knows).

**D5. `detent set NAME DEFINITION` is the producer command** (D241). It reads the producer
credential from a private file (`C/producer.json`, or `producer_path` in `detent-agent.json`, or
`DETENT_PRODUCER_CONFIG`, by D3's rule) and keeps the production contract's retry rule itself.
Lost: curl (five fields of identity and session per request); `detent-authority set` (the producer
is not the authority's role, ACTORS.md); a local control socket as Xapiand's one-shot commands use
(`control.sock`, `0600` in `0700`, peer uid checked): the publisher API is the producer's
production path, and its trust boundary is the same account, through a `0600` file. Its cost is
the HTTPS client in the `detent` binary, measured (C4).

**D6. Certificates come from consensus**, not pki as D239's words say: pki is offline by design
(the serving process never runs issuance code, pki `ARCHITECTURE.md`, Layers) and signs nothing at
`4fc07ef`, while `Issuer`, `Joined::save` and the crash-whole publish live in consensus
(`admission_join.h:405-440,670-806`). Detent adds no certificate code and no pki dependency.

**D7. The founded leaf lives as long as its CA, ten years, and nothing renews while running.** Its
key sits beside `ca.key`, same owner and mode, so a longer leaf adds no exposure the CA key lacks,
and every verifier (the local agents, `detent set`) trusts the CA, not the leaf. CA and leaf expire
together, so the authority warns: at start, when its `publisher_tls` certificate's
`reactor::tls::seconds_to_expiry` is under `expiry_warning` (14 days, `reactor_tls.h:344-385`), it
logs `certificate <path> expires in <days> days`, for a founded certificate and a hand-written one
alike (C3: one call after the context is built; reactor offers the helper and Detent calls it
nowhere today). A warning while running needs a timer, which M8's 5/6 rule brings with renewal.
Nothing in Detent reads `ca.key` after founding. The ten years are founding's default, not a
contract: a release may found shorter leaves, and a later renewal (Xapiand's M8, which reads the
lifetime from the certificate) renews this one at 2/3 of its life through the same files and names.
Lost: renewing at 2/3 while running, which needs an http context reload (`http_asio/response.h:88`
holds one context), a timer, and Xapiand's M8 rule moved from its blocked `cert-renewal` branch into
consensus: three libraries before the tag for a leaf the CA key already outranks. Online renewal
arrives with issued leaves for routable names (Security, step 1), as a consensus quest lifting
`cluster::renewal_times` (Xapiand cert-renewal `identity.h:124-127`) for both; M8 renews with the CA
key online, so that quest keeps the leaf of a host without `ca.key` (Security, step 3) and warns as
above.

## Founding lifecycle

First, with no lock and before any write, a start reads the refusal rows in a fixed order: `C`'s
other files, `S/authority`, the seed, then the main file, and refuses on D1's rows. Founding writes
the seed, then `C`'s files, then the main file, then unlinks the seed, and only a committed
authority writes `S/authority`; read in that order, a founding's own file is never seen without its
seed or its main file, so a concurrent founding never makes a start refuse.

Founding then holds an exclusive `flock` on `S/founding.lock` (`0600`) from its read of the table to
its last write; a second start blocks there, then reads the whole table again. Writes, in order:

1. Before the lock: `S` and, in user mode, `C`, each `0700` when created, synced into its parent. Under
   `--system` founding creates neither: an absent one is refused, naming it (the package's).
2. Identity: `S/identity/` (`0700`), one consensus publish of `ca.key`, `node.key` (`0600`),
   `ca.pem`, `node.pem` (`0644`) and the seed `founding.json` (`0600`: cluster, group, epoch, both
   tokens), the seed last, so the seed exists only with the identity whole.
3. Configuration: one publish in `C` of `authority-secrets.json`, `managed.json`, `producer.json`
   and `detent-authority.json`, every one `0600`, the main file last: the commit point.
4. The seed unlinked and `S/identity` synced; the lock released; the release 1 path.

| State a kill or power loss leaves | The next start |
|---|---|
| nothing, or part of the identity without the seed | founds from step 2; no reader has seen any of it |
| seed, configuration absent or partial | resumes at step 3 from the seed: every client file a reader saw holds the committed values |
| main file and seed | unlinks the seed, runs |
| main file | runs (release 1) |
| no main file, `S/authority` holds an entry | refused: a configuration lost after commit, since only a committed authority writes there |

No crash leaves one of `C`'s files without the seed or the main file: `C`'s files are written only
once the seed is durable, and the seed is unlinked only once the main file is. So the refusal of a
file founding did not write never meets founding's own. `S/agent` and `S/producer` never block
founding: the table keys on `S/authority`, and the other rows on `C`.

The model (job 261221-190421-f4bed3) checks: every kill point, then a killed restart, then a restart; power
loss with any subset of each directory's unsynced operations lost; two first starts, every choice
of who moves for the first eight steps (alternating after), unkilled or the first killed at every
fourth step, the exhaustive kill scenario and the lock covering the rest; a second start whose four
unlocked reads fall at any four steps of a first founding; and eight hosts the table refuses (a
lost configuration; `C` holding an operator's `managed.json`, with and without `S/agent`; a system
agent host's `managed.json` beside root's `detent-agent.json`; `producer.json`;
`detent-agent.json` alone; `detent-relay.json`; `authority-secrets.json`). Every scenario ends
running, with one founding's files, no seed and no stale client value; every host is refused
naming its file, every entry as it was. Without the lock two foundings mix; without the seed a
resumed founding hands readers new tokens; with the main file not last, or without the directory
sync before it, a start loads a partial set; without the unlink a secret copy stays; without the
row for `C`'s files founding replaces an operator's file; with the reads in another order a start
beside a founding refuses.

## System founding

| | Linux, RPM and systemd | macOS, launchd templates | FreeBSD, rc.d templates |
|---|---|---|---|
| Account | `detent`, the RPM's `%pre` | `_detent`, the operator (`operations/services.md`) | `detent`, the operator |
| `C`, `detent` (`_detent`) `0755` | `/etc/detent`: the RPM's `%dir %attr(0755,detent,detent)` | `/Library/Application Support/Detent`: `org.detent.prepare-runtime` | `/usr/local/etc/detent`: `start_precmd` |
| `S`, `0700` | `/var/lib/detent`: `StateDirectory` | `/var/db/detent`: `org.detent.prepare-runtime` | `/var/db/detent`: `start_precmd` (today) |
| Unit change | drop `--config`; `ReadWritePaths=/etc/detent` (authority only); `RestartPreventExitStatus=78` | drop `--config` | drop `--config` |

C7 makes each change; today prepare-runtime creates `/var/run/detent` only. The units' `--config`
names the file the `--system` lookup already finds (`config.cc:99`); kept, it is refused before
founding (D1). Founded files are the account's, at the user-mode modes, which File Permissions
already admits (main file `0600` owned by the service account). C7 drops the RPM's
`detent-agent.json` (`packaging/rpm/config/`, `cpack.cmake:24-25,53`): under `--system` D3's default
reads `/etc/detent/managed.json` without it; kept, D1 would refuse to found beside it, and a
user-mode read with no user `detent-agent.json` would inherit its `managed_path` through the
lookup's fallback, which stays (release 1's, D236). On launchd (`KeepAlive`) and rc.d (`daemon -r`)
a refused start is restarted, so its refusal repeats in the log until the operator acts; the page
says so, while systemd stops on it (`RestartPreventExitStatus=78`). The operator acts as the
account: `sudo -u detent detent set --system NAME DEF` (state in `S/producer`), `sudo -u detent
detent-authority --status --system`, and edits as it, or as root keeping owner and mode. Plain
`sudo` is refused: the private reader admits files owned by root or the effective user only
(`config_trust_internal.hh:154-156`).

Security delta: the account can now replace the root-owned `detent-agent.json` in its directory;
the system agent runs as that account, so it gains no privilege. Lost: a root `ExecStartPre=+`
step (root code on every start, and a second entry point); founding at install (a step outside
the first start, and images built from the RPM would share one identity); a writable
subdirectory (`--status` and the lookup would then need `--config`).

## First run

With `C` the user configuration directory (`~/.config/detent`; macOS
`~/Library/Application Support/Detent`) and `S` the state directory (`~/.local/state/detent`;
macOS `C/state`):

| Command | Creates, where | Defaults | Why each is a production default |
|---|---|---|---|
| `detent-authority --daemonize` | `S/identity/`, `S/authority/` (`0700`); `C`'s four files (`0600`) | 127.0.0.1:8317, HTTPS with `publisher_tls`; single voter; random `cluster`, `group`, `epoch` | Loopback is release 1's default bind; HTTPS where release 1 allows plain (`service_options.cc:319-320`); every secret at the mode File Permissions demands, which the daemons refuse otherwise |
| `detent set search:max_results '{"default":25}'` | `S/producer/<cluster>` (`0600`): session, next sequence, request in flight | `C/producer.json`; the namespace before the colon | Bearer token over verified TLS (CA `S/identity/ca.pem`, name `localhost`); the request persists until its outcome is known |
| `detent get search:max_results` | starts `detent-agent --daemonize` (`main.cc:323`), which creates `S/agent/` (D4) | `C/managed.json` (D3); `S/agent` (`main.cc:67-68`) | The agent verifies chain and name and holds a `publish: false` credential |

```text
// C/detent-authority.json
{"cluster": "…", "group": "…", "epoch": "…", "directory": "S/authority",
 "publisher_tls": {"certificate": "S/identity/node.pem", "key": "S/identity/node.key", "ca": "S/identity/ca.pem"},
 "secrets": "authority-secrets.json"}
// C/authority-secrets.json
{"credentials": [
  {"token": "<64 hex>", "producer": "cli", "namespaces": ["*"]},
  {"token": "<64 hex>", "producer": "agent", "principal": "agent", "publish": false, "namespaces": ["*"]}]}
// C/managed.json
{"cluster": "…", "token": "<the agent's>", "ca": "S/identity/ca.pem"}
// C/producer.json
{"cluster": "…", "group": "…", "epoch": "…", "token": "<the producer's>", "ca": "S/identity/ca.pem"}
```

`producer.json` takes `managed.json`'s fields and defaults (`address` 127.0.0.1, `port` 8317,
`hostname` localhost, `src/detent_delivery/configuration.cc:119-142`) plus `group` and `epoch`.
The principal is fixed, within release 1's 128 bytes (`service_options.cc:342`). Release 1's
read-started agent, unchanged (probe 261221-174422-69d1d2): two first reads start one agent and
both answer; a read with no authority waits `managed_startup_timeout`, 180 s (`config.hh:9`), then
prints its `--default` or fails, the agent's error on stderr; `--system` reads start nothing.

## Changes

Each is an invocation release 1 refuses or a name it lacks (D209). Every Detent quest adds its
inputs and exits to rc5-operator-values' by-value table and the candidate goldens.

| | Change | Refusal it replaces | Quest, size, file set |
|---|---|---|---|
| C1 | consensus: `found_ca(cluster, common_name, valid)`, `found_node(ca, ca_key, prefix, node, sans, valid)`, the SPIFFE prefix builder (Xapiand `identity.h:59`) and `publish` made public, moved from Xapiand `identity.cc:232-273,357-389`; `Issuer` takes optional DNS and IP SANs | none: Detent has no CA code; the `Issuer` leaf has a URI SAN only (`admission_join.h:742-743`) | `consensus-founding` (consensus), M: `include/consensus/transport/founding.h` (new), `admission_join.h`, tests, mechanism note |
| C2 | Xapiand calls C1; its pin bumped | none | `xapiand-founding-adopt` (Xapiand lead), S: `src/cluster/identity.{h,cc}`, `cmake` pin |
| C3 | founding (D1, D2, lifecycle, system founding); the expiry warning (D7, a log line); consensus pin bumped to C1 (`cmake/dependencies.json:189-191`) | `src/detent_authority/main.cc:128` "no configuration file" | `authority-founding`, L: `src/detent_authority/founding.{hh,cc}` (new), `main.cc`, `cmake/dependencies.json`, `tests/detent_authority/test_founding*` |
| C4 | `detent set` (D5), its state file, `producer_path`, `DETENT_PRODUCER_CONFIG`; links `http::client_tls` | `src/detent_agent/main.cc:425-426` "unknown command" | `cli-set`, M: `main.cc`, `src/detent_agent/producer.{hh,cc}` (new), `src/CMakeLists.txt:113-118`, `tests/detent_agent/test_set*` |
| C5 | D3's default in the shared load; D4 | `main.cc:168,303` "no source configured"; `src/detent_local/disk_store.cc:489-490` "managed store is missing" | `agent-default-source`, S: `main.cc:57-70`, `src/detent_agent/managed_host.cc:234-237`, `disk_store.cc:487-490`, tests |
| C6 | The page, Next Steps' stop block, File Permissions rows (`producer.json`, `S/identity/*`, founded owners), configuration and CLI references, root `QUICKSTART.md` and `README.md`, `docs/SERVICES.md`, `docs/PRODUCTION_CONTRACT.md` | none | `quickstart-page`, M: those files, the e2e blocks |
| C7 | Packaging: the system founding table; the RPM without `detent-agent.json`; the formula's service runs `detent-agent` with no `--config` (D3 finds `C/managed.json`) and its caveats give the three commands; a package e2e | none | `packaging-first-run`, M: `packaging/**`, `tests/docs/run_e2e.py` (`--installed PREFIX`), a CI job |

Order: C1; C3 and C5 in parallel; C4 after C3 and C5 (it edits C5's load and founds in its
tests); C7 after C3 and C5; C6 last. C2 after C1. All seven land before the tag (D239).

| Quest | Its checks |
|---|---|
| C1 | a founded CA and leaf verify; each SAN and the backdate present; `found_node` given the CA's notAfter gives the leaf the same notAfter |
| C2 | Xapiand's founding tests unchanged; the CA's and leaf's fields equal before and after |
| C3 | a fresh `HOME` founds, a second start runs from it; two starts held at a hook between the table read and the first write found once, every client token accepted; a kill at each write (`DETENT_AUTHORITY_STOP_AT`), then a restart, ends running; `S/agent` alone does not block; a lost configuration exits `EX_CONFIG` naming `S/authority`; a `C` holding only an operator's `managed.json` (and each other name of D1's list in turn) exits `EX_CONFIG` naming it, in user mode and as the account in the RPM container, the file byte-identical and `S` not created; a user-mode start with only a system main file runs from it, as release 1; `--status` never founds; an explicit absent `--config` stays refused; the founded `node.pem`'s notAfter equals `ca.pem`'s; a configuration whose certificate expires within 14 days logs the warning; every mode by `stat`; system founding as an unprivileged account in an RPM container, every owner and mode |
| C4 | `set` then `get` reads 25; a kill after the request persists retries the same sequence, applied once; a removed `S/producer` exits 1 naming the remedy; `detent get`'s wall time before and after, `quiet exclusive` |
| C5 | `--generation-dir P` with `C/managed.json` present starts nothing and answers at once; neither named starts the agent; the "no source" golden unchanged; `--status` with and without the file |
| C6 | the page's e2e blocks |
| C7 | the page's blocks against the installed RPM (rockylinux 8 container, user and system mode, no `/etc/detent/detent-agent.json`) and the formula's bottle on macOS |

## Contracts

- **Founded identity.** `cluster`, `group`, `epoch`: 16 bytes each from `RAND_bytes`, nonzero.
  CA: P-256, `CN=Detent authority <cluster hex>`, `ca.pem` a bundle of one. Leaf: P-256,
  backdated as `Issuer` does (min(1 h, L/12)), URI
  `spiffe://<cluster hex>/detent/node/1` from C1's builder, DNS `localhost`, IP `127.0.0.1` and
  `::1`, EKU serverAuth and clientAuth. Validity is not frozen: founding's default is ten years
  for the CA and the leaf to the CA's `notAfter` (D7), which a release may shorten or a renewal
  replace through the same files.
- **Tokens.** 32 bytes from `RAND_bytes`, hex (64 characters, within release 1's 32-128).
- **Seed.** `S/identity/founding.json`, internal to founding and removed at its end; not a format.
- **`detent set`.** Under an exclusive lock on its state file: a request left in flight is sent
  first, same generation, sequence and body, until a terminal outcome; with no session it opens with
  the saved `expected_generation` and a nonce saved before sending; each transaction is saved, then
  sent. Exits 0 for `applied` and `no_change`, 1 for any other terminal outcome, `EX_TEMPFAIL` (75)
  when the outcome stays unknown at the deadline, the request kept. A lost state file meets
  `fenced_session`, which carries no current generation (`state_application.cc:154-163`): exit 1,
  naming the remedy, a new `producer` name for the credential and an authority restart. `null`
  deletes, as on the wire.

## Security

**What is generated, and who reads it.** `ca.key` and `node.key` are `0600` in a `0700`
directory, owned by the user or the service account; the certificates are public. Two bearer
tokens: the producer's, in `authority-secrets.json` and `producer.json`; the agent's, in
`authority-secrets.json` and `managed.json`; each file `0600`, refused at any group or other
access (`secret_file`). No secret reaches argv, the environment, a log or the network outside TLS.
`C` holds secrets: keep it out of a dotfile repository.

**Scope.** The agent's credential is `publish: false` (403 on every write) under its own
principal. Both grant `*` (D241): one operator owns every namespace on a host of one. The
publisher listens on loopback only.

**The agent on the same host** reads `managed.json` as the account that owns it; nothing crosses
a socket before TLS verifies the authority's chain against `ca.pem` and the name `localhost`.

**Before a second host joins**, the operator:

1. Issues the voter a leaf with the host's routable name from `ca.key` and sets
   `publisher_bind` to it (a non-loopback bind already requires TLS).
2. Adds one `publish: false` credential per agent host, each its own principal, and gives that
   host a `managed.json` with its token, `address` and `hostname`; never a copy of the first's.
3. Copies `ca.pem` alone, never `ca.key`, and keeps `ca.key` off the host once no more leaves are
   issued; nothing on the host reads it (D7).
4. Replaces the `*` producer grant with per-service credentials.
5. For three voters, provisions a new group (release 1's voters are fixed), its `peer_tls` leaves
   from the same CA and its pins their SPKI digests.

## Shared with Xapiand

| Detent's piece | Shared component | Xapiand's use |
|---|---|---|
| Founding by directory state | the rule (D1) | `cluster::resolve_identity` |
| Cluster id | 16 random bytes, nonzero | `found_cluster`, `identity.cc:360-362` |
| CA, leaf, SPIFFE prefix | consensus `found_ca`, `found_node`, prefix builder (C1) | the same after C2 |
| Identity files, crash-whole | consensus `Joined::save`'s files and `publish` | the same files |
| Expiry warning | reactor's `seconds_to_expiry` against `expiry_warning`, 14 days, called by the authority (D7) | the same constant, plus M8's 5/6 warning |
| Credentials | release 1's bearer tokens | join tokens (M4) |
| Local commands | the publisher API (D5) | `control.sock` one-shot commands |

Detent differs where release 1 decides: bearer credentials carry namespace scope and the publish
bit; the agent is a reader, not a member; voters are a fixed set. `ca.pem` is read as every
certificate it holds (`reactor_tls.h:315-320`), so Xapiand's `cert-ca-replace` changes nothing
Detent freezes.

## Quick-start

The page, block by block:

1. Install: `brew install Kronuz/tap/detent`, the RPM, or the source build; `--version` for the
   three programs.
2. `detent-authority --daemonize`, printing `founded authority 3f9a… in ~/.local/state/detent`.
   One paragraph: it found nothing, so it founded an authority of one on 127.0.0.1 port 8317 with
   HTTPS and wrote its configuration, credentials and certificates at File Permissions' modes;
   `~/.config/detent` holds secrets; the next start runs from them.
3. `detent set search:max_results '{"default":25}'`, printing `applied revision=1`.
4. `detent get search:max_results`, which starts the agent, printing `25`.
5. `detent set search:max_results '{"default":100}'`, `sleep 1`, `detent get search:max_results`
   prints `100`.
6. "Running it for real": the same files serve one host in production under a service manager:
   one mode per platform for both daemons: system mode by `sudo systemctl enable --now
   detent-authority detent-agent` (RPM, founding as `detent`) or both launchd templates (founding
   as `_detent`); or user mode on macOS, `brew services start detent` for the agent and
   `detent-authority --daemonize` for the authority, which a reboot stops. On launchd and rc.d a
   refused start repeats its refusal in the log until the operator acts. Unsupervised, an agent
   stopped by a reboot is not restarted by reads: `detent get`
   answers from its last generation (release 1, `main.cc:321-323`). Security lists what a second
   host needs.

Next Steps stops the daemons by their pid files and removes `C` and `S` only for a tutorial reset.

## Owner answers

| Question | Answer | Row |
|---|---|---|
| Lands before v1.0.0? (A5) | Yes, a must, reusing Xapiand's mechanism through the shared libraries, no second way | D239 |
| Founding under `--system`? | Yes: the service account founds, writing ordinary files the operator edits later | D240 |
| The producer command's name | `detent set` | D241 |
| The founded producer's grant | `*`, replaced per service before a second host | D241 |

Making `detent get` restart a stopped agent would change release 1's read rule; it is not
proposed.
