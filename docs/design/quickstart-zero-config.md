# A real first run in three commands

- Status: revision 9, 2026-12-21, for review (lens `design`, with the security questions). Nothing
  is built. Read at Detent `fc5fb2bd`, Xapiand master `0bb3ca326` (cert-renewal at `7b442816a`),
  consensus `514f0086` (Detent's pin), completion `9289796`, reactor `f3775667`, http `2c2e6880`,
  pki `4fc07ef`.
- Owner input: D238, D239, D240, D241 ("Owner answers"). Lead rulings: founding publishes with one
  directory rename onto a target that is absent or empty, and has no resume (round 4); it founds in
  the state directory and never writes the configuration directory (round 5); D243, from the
  architecture review (Detent `cd66f8f0`): founding never runs as root (R1), and every program uses
  `S` only when it opens as the caller's own (R2); the ancestor-owner rule is gone. Revision 9
  applies R2 at D4's and D5's creations (B12): the door owns provisioning, one call for founding,
  the agent's store and the producer's state.
- Model: `docs/design/quickstart-zero-config-model.py`, the founding lifecycle against every kill,
  power loss, two starts, every operator-state host and crash state ("Founding lifecycle"), and
  every reader and creator of `S` by every caller against release 1 ("Readers and creators of the
  state directory").

## Abstract

`detent-authority` with no configuration founds an authority of one, as `xapiand` founds a
cluster of one: identity, CA, voter certificate and two scoped credentials, written as the files a
single-host operator writes, in user mode or as a system service. Founding writes them in a
staging directory of its own and publishes them with one rename onto `S/founded`, in the state
directory the service already owns; it never writes the configuration directory. `detent set`
publishes; `detent get` starts the agent, which finds its credential there. The first run is the
real single-host deployment.

## Decisions

**D1. Founding is decided by directory state, never by a flag**, in user mode and under `--system`
(D240), as Xapiand's M1-M2 (an empty data directory founds). `C` is the configuration directory: the
user one, or the system one under `--system` (`src/detent_cli/config.cc:17-29,68-76`); `S` the state
directory (`config.cc:47-66`): `~/.local/state/detent` (macOS, without `XDG_STATE_HOME`, `C/state`), or under `--system`
`/var/lib/detent` (`/var/db/detent` off Linux), the authority unit's `StateDirectory`, which the
service account owns. **Founding writes one name, `S/founded`, by one rename of its staging
directory `S/.founding`, and never writes `C`**; the target must be absent or an empty directory,
and every other name in `S` is never written, renamed or removed by founding ("Founding lifecycle"
lists every path). The main file is the lookup's (`config.cc:90-102`): in user mode the user's, else
the system's; under `--system` the system's. The authority's lookup gains one last candidate,
`S/founded/detent-authority.json`, read by every authority invocation that finds no main file in
either directory, `--status` included (`main.cc:128` refuses a start there; `--status` answers from
defaults, `main.cc:325-337`); the agent's and relay's lookups are unchanged, and the configuration
dumper names `--config` (`compat/config_dump.cc:82,179`).

**R1. No start founds as root, in either mode, and nothing creates the default `S` implicitly as
root.** Where a start would found, root gets release 1's refusal (`main.cc:128`, `no configuration
file`, exit 64) and one line naming the remedy: run as the user, or start the system service, which
founds as its account. `--initialize-managed` keeps its meaning (D4). Every caller R1 admits is one
the kernel stops: what it creates is its own and lies where it may write. Xapiand refuses root the
same way before it creates anything (Xapiand `src/main.cc:511-516`, per the architecture review).

**R2. `S` is used, by every program, only when it opens as the caller's own.** The door (C3a,
`config.cc`) is the one way to `S`. For a read it locates `S` without throwing, opens it
`O_NOFOLLOW | O_DIRECTORY`, and requires on that descriptor (`fstat`) the effective user as owner
and no group or other write: completion's `PosixIO` rule, which release 1's agent store already
opens through (`disk_store.cc:480`). For a write it has one provisioning call: in user mode
`provision_directory(S, 0700)`, which creates or opens `S` relative to its parent's descriptor and
opens the last component `O_NOFOLLOW | O_DIRECTORY` (`directory.cc:86-90`), under `--system` the
package's `S` opened as for a read; the same check runs on the descriptor it returns
(`directory.cc:131-134`) before any write beneath it. Founding (C3b), D4's store (C5) and D5's state
(C4) each reach `S` through that call and create, open and rename their names relative to its
descriptor, so a name changed after the check redirects nothing; nothing else in any program creates
`S` or enters it by path, which C5's census pins. Locating `S` throws today when user mode has
neither `XDG_STATE_HOME` nor `HOME` (`config.cc:55-65`), and release 1's presence test,
`std::filesystem::exists` (`config.cc:101,128`), throws on a directory the caller cannot search:
under an `S` at `0000`, the probe in the journal gets `exists(p)` throwing `EACCES`, while
`symlink_status(p, ec)` returns type `none` with `ec` 13 and throws nothing. Inside an `S` that
passes, presence is `symlink_status(p, ec)`, where only a `regular` or `directory` type with no
error is present. An `S` that cannot be located or searched, or that does not open as the caller's
own, is absent for every read: no candidate, no default, no error, so each such read gives release
1's answer; a start is the exception, refused by D1's row naming `S`. Root's `--status` or start
beside the account's `S` reads nothing there, which the private reader would refuse anyway
(`config_trust_internal.hh:154-156`). R2 checks the directory that is written, not a name, and
founding writes nowhere else (rulings 2 and 3): no ancestor enters the argument.

| Main file in `C` | `S` | `S/authority`, `S/authority.history` | `S/founded` | What a start does |
|---|---|---|---|---|
| found | any | any | any | runs from it, exactly as release 1 |
| named by `--config`, absent | any | any | any | refused as release 1 (`config.cc:126-138`): a mistyped path never founds |
| none, the effective user root | any | any | any | refused as release 1, `no configuration file` (`main.cc:128`), with R1's line, before any read in `S` |
| none | cannot be located or cannot be searched | | | refused as release 1, `no configuration file` (`main.cc:128`): it cannot found there |
| none | does not open as the caller's own: a link, a file, another user's, or group- or other-writable (R2) | | | refused `EX_CONFIG` naming `S` and the reason, before any read in it (N21, N25) |
| none | the caller's own | any | holds `detent-authority.json` | syncs `S`, runs from it |
| none | the caller's own | either holds an entry | anything else | refused `EX_CONFIG` naming the first that does: a lost configuration; restore it or remove both |
| none | the caller's own, or absent in user mode | both absent or empty | absent, or an empty directory | founds ("Founding lifecycle"), warns `founded authority <cluster> in S/founded`, runs |
| none | the caller's own | both absent or empty | anything else: a file, a link, a directory with entries but no main file | refused `EX_CONFIG` naming `S/founded` or its first entry |

Presence of `S/founded` is by `lstat`: a link there is an entry and refused, never followed. A main
file found, or named and absent, decides before any `S` row (rows 1 and 2). A refused start writes
nothing: the rows are read before any write. Under `--system` an absent `S` is refused, naming it
(the package's); `C` may be absent, since founding needs nothing there. In user mode an absent `S`
is created, by a caller R1 admits, by the door's provisioning call, release 1's
`provision_directory` (`directory.cc:65-134`), which creates each missing ancestor and syncs each
writable parent, existing ones included, and whose descriptor R2 then checks. On macOS release 1
puts `S` inside `C` (`config.cc:59-60`), so that creates `C` when absent and `C/state`; under
`--system` the two are disjoint on every platform.

`--status` never founds (`cli/detent-authority.exits` freezes `--status 1` under an empty `HOME`)
and finds a founded authority by the same lookup when `S` opens as the caller's own (R2): `sudo -u
detent detent-authority --status --system` reports the founded authority, and every other caller gets
release 1's answer from defaults. Founding runs in `run`, before
`load_service_options`, never in `process::parse`, which the configuration dumper links
(`src/detent_authority/main.cc:8-9`). Lost: a `--initialize` flag (a second step and a second shape
beside Xapiand's); founding on any missing file (a lost configuration beside a live store would
found a second authority over it); founding at a named absent path; founding into `C` (revision 4:
under `--system` the account would need write on `/etc/detent`, root's `0755`, so a compromised
authority could replace the root-owned `detent-agent.json` and samples other roles read, and the
unit would need `ReadWritePaths=/etc/detent` past `ProtectSystem=strict`); round 3's refusal beside
another role's files (`C/managed.json` and the rest): founding writes no name another role reads,
so a start by mistake on an agent, relay or producer host adds `S/founded` and a loopback
authority, touches none of that role's files, and `rm -r S/founded S/authority
S/authority.history` undoes it.

**D2. Founding writes the files an operator writes, then takes the release 1 path**
(`load_service_options` on `S/founded/detent-authority.json`), so a founded authority and a
hand-written one run one code path. The founded main file is a configuration file, the frozen
source of role settings (D236), that lives in `S` rather than `C`: the lookup reads it as it reads
`C`'s, the operator edits it in place, and a copy placed in `C` wins by D1's first row ("System
founding", D240). The founded layout is the RPM sample's (`tls/` beside the main file), named
relative to the main file, which release 1 resolves against the file's directory
(`service_options.cc:61,243-250,324`; `configuration.cc:145-146`): the staged bytes are final before
the rename. Lost: role settings outside a configuration file, read from the store as Xapiand reads
its data directory (D236 freezes the file as their source).

**D3. The agent's default managed file is `S/founded/managed.json`, strictly additive.** It applies
only when no managed file is named (`--managed`, `DETENT_MANAGED_CONFIG`, `managed_path`), no
generation directory is named (`--generation-dir`, `DETENT_GENERATION_DIR`, `generation_dir`), and
`S/founded/managed.json` is present in an `S` that opens as the caller's own (R2), where `S` is the
user state directory, or under `--system` the authority's (`/var/lib/detent`, not the agent's own
`/var/lib/detent-agent`, `config.cc:78-86`), with no user-to-system fallback. The system agent runs
as the same account (`detent-agent.service:7`), and `ProtectSystem=strict` leaves `/var/lib/detent`
readable. Each invocation it reaches is one release 1 refuses ("no source configured",
`src/detent_agent/main.cc:168,303`) or, for `--status`, answers `not running` with exit 1, which
keeps its exit and gains the generation line. `detent get NAME --generation-dir P` starts nothing
and answers at once, as today (probe 261221-174422-69d1d2, case B), and the frozen "no source" row
(empty `HOME`, no file) is unchanged.

**Under `--system`, with nothing named, the generation directory defaults to the system agent's
own, `default_agent_state_dir(true)`, with no gate in `S`** (B9). A `--system` read never starts an
agent (`main.cc:323`) and needs nothing but the store, which `detent-agent.service:15-16` and
`rc.d/detent_agent:19` make `0755` (`/var/lib/detent-agent`, `/var/db/detent-agent`; C7 has
launchd's `prepare-runtime` create it too). So `detent get NAME --system` and `detent-agent --status
--system` read the system agent's generation for every local user, as the RPM's public
`detent-agent.json` gives them in release 1 (its `managed_path` sets that default,
`main.cc:65-68`), and an absent agent answers `unavailable`, the documented "start it through its
manager" (`docs/SERVICES.md:52`). Release 1 refuses both invocations ("no source configured",
`main.cc:302-303`; no generation line, `main.cc:198`), so the default is additive. D3's managed
default stays the agent's run, read as the account. Lost: keeping the RPM's public file with
`managed_path` naming `/var/lib/detent/founded/managed.json` (a user-mode read inherits it through
the lookup's fallback, N9); restricting system reads to the account and root (an owner's decision,
and release 1 gives them to everyone).

Lost: a token on argv or in the environment; the agent reading the authority's secrets file (the
writer's token); enrollment over the network (a secret on the wire).

**D4. An empty or absent generation directory initializes**, the authority's and Xapiand's rule: a
directory holding anything without `owner.lock` is refused as today; `--initialize-managed` keeps
its meaning (D236). Release 1 refuses an absent store,
`managed store is missing: initialize it first` (`src/detent_local/disk_store.cc:490-491`); D4 turns
that into the store's provisioning (`src/detent_agent/managed_host.cc:235-237`). The default store
in user mode, `S/agent` (`src/detent_agent/main.cc:67-68`, `config.cc:78-80`), lies beneath `S` and
is reached only through the door (R2): its provisioning call creates or opens `S` and checks the
descriptor it returns; `agent` is created (`mkdirat`, `0700`) or opened (`openat`,
`O_NOFOLLOW | O_DIRECTORY`) relative to that descriptor; and the store keeps release 1's identity
check, for an existing store too (the directory the store opens must be that inode,
`managed_host.cc:238-241`, else `managed store differs from provisioned root`). An `S` that fails
the check is refused naming `S` and the reason, with nothing created in it. `--initialize-managed`
on the default store makes the same call, so release 1's provisioning of `S/agent` by full path,
which enters an existing `S` unchecked (`directory.cc:86-90`), is gone; a named `--generation-dir`
and the `--system` store (`/var/lib/detent-agent`, not beneath `S`) keep release 1's provisioning.
As root D4 initializes nothing implicitly, in either mode: with a managed file named and no store it
gives release 1's answer (R1), whoever owns the `HOME` it names, and `--initialize-managed` stays
root's way. Lost: `detent get` passing `--initialize-managed` (a rule one caller knows);
provisioning `S/agent` by path and checking `S` afterwards (another user can create `S` between the
read and the call, and the store would be written inside it).

**D5. `detent set NAME DEFINITION` is the producer command** (D241). It reads the producer
credential from a private file (`S/founded/producer.json`, or `producer_path` in
`detent-agent.json`, or `DETENT_PRODUCER_CONFIG`) and keeps the production contract's retry rule
itself. Its state, `S/producer/<cluster>`, lies beneath `S` whichever source names the credential,
and is reached only through the door, as D4's store is: the provisioning call creates or opens `S`
and checks the descriptor it returns, `producer` is created (`0700`) or opened relative to it, and
the state file is opened (`O_NOFOLLOW`, created `0600`) relative to `producer`'s descriptor. An `S`
that fails the check exits 1 naming `S` and the reason, nothing created in it. As root it creates
nothing and exits 1 with R1's line, a named credential included. With no credential, in an `S` that
does not open as the caller's own included, it exits 1 naming the three and, under `--system`,
`sudo -u` the account; it never reports a filesystem error. Lost: curl (five fields of identity and
session per request); `detent-authority set` (the producer is not the authority's role, ACTORS.md);
a local control socket as Xapiand's one-shot commands use (`control.sock`, `0600` in `0700`, peer
uid checked): the publisher API is the producer's production path, and its trust boundary is the
same account, through a `0600` file. Its cost is the HTTPS client in the `detent` binary, measured
(C4).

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
alike (C3b: one call after the context is built; reactor offers the helper and Detent calls it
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

Every path founding creates, renames or deletes, consensus's and completion's internals included;
each lies in `S` or beneath it, written relative to `S`'s descriptor once R2 has checked it.
Nothing in `C` is among them, except on macOS user mode, where `S` is `C/state` and
`provision_directory` creates `C` when absent and `C/state` (release 1's agent does the same); no
file in `C` is ever written (the model's invariant).

| Path | Operation | Lives in | Mode | Step |
|---|---|---|---|---|
| `S` | created if absent (user mode, never as root, R1) by the door's provisioning call, release 1's `provision_directory`: each missing ancestor, each writable parent synced either way; its returned descriptor checked by R2 | `~/.local/state`; macOS `C` (`C/state`) | `0700` | 2 |
| `S/.founding` | created, or a leftover reused; flocked; emptied; renamed; removed when the table answers otherwise under the lock or a write fails | `S` | `0700` | 3-8 |
| the lock | `flock` on `S/.founding`'s descriptor: completion's `lock_owner` in directory mode, no file (`completion/posix.h:429-445`) | (none) | | 3 |
| a leftover's entries | removed, deepest first: only a killed founding writes there | `S/.founding` | | 5 |
| `S/.founding/tls` | created | `S/.founding` | `0700` | 6 |
| `ca.key.new`, `node.key.new`, `ca.pem.new`, `node.pem.new` | consensus `stage`: removed, created exclusively, written, synced; renamed (`admission_join.h:405-456`); removed on a failure | `S/.founding/tls` | `0600`, the one `PosixIO`'s mode (`posix.h:78-89`), as Xapiand's identity (`admission_join.h:801-803`); `stage` refuses a key at any other (`:415-416`) | 6 |
| `ca.key`, `node.key`, `ca.pem`, `node.pem` | consensus `publish`'s renames | `S/.founding/tls` | as staged | 6 |
| `authority-secrets.json.new`, `managed.json.new`, `producer.json.new`, `detent-authority.json.new` | consensus `stage`, renamed; removed on a failure | `S/.founding` | `0600` | 7 |
| `authority-secrets.json`, `managed.json`, `producer.json`, `detent-authority.json` | consensus `publish`'s renames | `S/.founding` | `0600` | 7 |
| `S/.founding` onto `S/founded` | one `rename(2)`, then `S` synced | `S` | `0700` | 8 |
| `S/authority`, `S/authority.history` | created by the release 1 path (`service_runtime.cc:922-929`), after the commit | `S` | `0700` | 9 |

No other temporaries exist: completion's `PosixIO` creates no file when it opens a directory
(`posix.h:78-110`). Gone with round 3's design: `S/founding.lock`, `S/identity/` and the seed; with
round 4's: `C/.founding` and `C/founded`.

A start, in order:

1. With no lock and before any write, it reads D1's rows: the effective user (R1), `S` through R2's
   door (absent in user mode allowed), `S/authority` and `S/authority.history`, then the lookup's
   main file, then `S/founded` (`lstat`, then its entries), and refuses or runs on them. The lookup
   is made again here, never taken from `process::parse`'s (N17): only an authority serving from a
   durable `S/founded` writes `S/authority`, so a start that sees an entry there later sees the main
   file, and a start beside a completing founding never refuses.
2. It makes the door's provisioning call: in user mode `provision_directory(S, 0700)`, which creates
   `S` and its missing ancestors and syncs each writable parent either way (a killed start's mkdir may
   be unsynced); under `--system` it opens the package's `S`. Before any write the door checks R2 on
   the returned descriptor: a directory the effective user owns, with no group or other write;
   otherwise it refuses `EX_CONFIG` naming `S` and writes nothing in it. Every later step names its
   paths in `S` relative to this descriptor (`openat`, `mkdirat`, `renameat`, `fsync`), and the
   `PosixIO`s of steps 6 and 7 check their own directories' descriptors by completion's rule.
3. It opens `S/.founding` relative to `S`'s descriptor, creating it when absent, and takes the
   flock; a held lock is retried every 100 ms. Holding it, it checks that the name still names the
   locked inode (`fstat` against `lstat`); if not, another start has renamed that directory onto
   `S/founded`, and it starts again at step 3.
4. It reads the table again. `S/founded` founded meanwhile: it removes `S/.founding`, syncs `S`,
   runs. A refusal row (an operator's write since step 1): it removes `S/.founding` and refuses.
5. It empties `S/.founding`: a staging directory left by a killed founding is founding's own.
6. Identity: consensus `found_ca` and `found_node` (C1) and one `publish` through a `PosixIO` on
   `S/.founding/tls`.
7. Configuration: one `publish` of `authority-secrets.json`, `managed.json`, `producer.json` and
   `detent-authority.json` through a `PosixIO` on `S/.founding`, which syncs every file and the
   directory.
8. `rename(S/.founding, S/founded)`, then `S` synced (`F_FULLFSYNC` on macOS, `PosixIO`'s full
   flush), then the lock released. A failed write or rename removes `S/.founding` and exits
   `EX_CONFIG` naming the path and the error.
9. The release 1 path on `S/founded/detent-authority.json`.

| State a kill or power loss leaves | The next start |
|---|---|
| nothing, or `S` alone | founds |
| `S/.founding` holding any part, any `.new` included | empties it, founds |
| `S/founded` whole, its rename not yet synced | syncs `S`, runs |
| `S/founded`, with `S/authority` | runs |
| `S/authority` with an entry, no `S/founded` | refused: a configuration lost after commit, since only an authority serving from a durable `S/founded` writes there |

No reader sees a founded file before the rename, which shows them all at once. A power loss before
`S`'s sync can take the rename, but it takes every reader with it, and the authority serves only
after that sync (a start running from an unsynced `S/founded` syncs `S` first), so nothing a reader
kept names a founding that did not survive. Two starts serialize on the flock; the second finds
`S/founded` and runs from it.

**rename(2) onto a directory.** POSIX and Linux `rename(2)` replace an absent name or an empty
directory with a directory atomically ("no point at which another process attempting to access
newpath will find it missing"); a target with entries fails `ENOTEMPTY` (or `EEXIST`), a
non-directory target `ENOTDIR`, another mount `EXDEV` "even if the same filesystem is mounted on
both", a mount point `EBUSY`. macOS `rename(2)` gives the same results. ext4, XFS and APFS journal a
rename as one metadata transaction; it is durable once the parent is synced, which step 8 does.
Measured here on macOS 15.8.1, APFS (C3b repeats it on Linux CI): a directory renamed onto an empty
one, its flock held, the lock moving with the inode; onto a non-empty one, `ENOTEMPTY` with the
target unchanged. The staging directory sits beside the target, so both are on one mount by
construction: `EXDEV` cannot arise. Under systemd, `ProtectSystem=strict` leaves `/etc` read-only
and makes the unit's `StateDirectory` (`/var/lib/detent`, `detent-authority.service:15-16,21`) and
`RuntimeDirectory` mounts of their own; `S/founded` is never a mount point (the unit names `S`
only), and staging in the runtime directory would fail `EXDEV`, in `C` `EROFS` (the model's
`elsewhere` and `inconfig` ablations). Founding needs write permission on `S` only, which the
account owns; it needs none on `C`.

The model (`docs/design/quickstart-zero-config-model.py`, job in the journal) checks: every kill
point, then a killed restart, then a restart; power loss with any subset of each directory's
unsynced operations lost, `C`, `S` and the runtime directory on separate mounts; two first starts,
every choice of who moves for the first eight steps (alternating after), unkilled or the first
killed at every fourth step; a second start whose three unlocked reads fall at any three steps of a
first founding; 30 hosts (rounds 2 to 4's: the four `.new` names in `C` among them; `S/founded` as
an operator's file, a link, an empty directory, or holding each of six operator files; two leftover
staging directories; the RPM's samples; system mode without `C`, which founds, or without `S`; user
mode without `C`; `S/authority.history` without `S/authority`), system mode with `C` and the root
read-only to the account; `S` as a link or a file (N25); root's `--system` start beside the
account's `S`, then the unit's, and beside a root-owned `S`, and root's user-mode start with the
account's `HOME` and no `S`, in both layouts and on macOS with and without `C`, then the account's
(R1); another user creating `S`, as a directory or a link, between a start's unlocked reads and the
door's provisioning call, and on macOS creating `C` instead (R2); D4's and D5's creations through
the same call (`stores`); every crash state of a first founding plus an operator's file at each name
of `C`, `S` and `S/founded` it lacks; and the kill, power, host and operator scenarios again in
macOS's user layout (`S` = `C/state`, made by `provision_directory`). Every scenario ends running
from one founding's files, each `0600`, with no staging entry and no stale client, or refused naming
one entry with nothing written; no operator file changes, and no scenario writes anything under `C`
but macOS's `C` and `C/state`. Each choice removed fails: without the flock two foundings mix;
writing in place leaves a partial `S/founded` a restart refuses; staging in the runtime directory
fails `EXDEV`; founding in `C`, as revision 4, writes `C` in user mode and fails `EACCES` under
`--system`; admitting a non-empty `S/founded` fails `ENOTEMPTY` where a refusal belongs; without the
sync of `S`, or without a running start's sync, the authority serves a configuration a power loss
can lose; with the reads in another order a start beside a founding refuses; without emptying a
leftover its stray entry is published; reading `S/authority` alone founds beside an old history;
certificates at `0644` through the identity's one `PosixIO` make `stage` refuse the keys; admitting
root (ablation `root`), root's user-mode start founds a root-owned `S` in the account's `HOME` and
the account's own start is refused naming root, root's `--system` start beside a root-owned `S`
founds there, and root's D4 and D5 create a root-owned `S` in the account's `HOME`; without R2
(`owner`), or with R2 at the door's read but not on its provisioning call's descriptor
(`descriptor`), a start beside another user's planted `S` writes `S/.founding` inside it (`owner`
then founds there), D4 and D5 write the store or the state inside it, and a planted link fails
`ENOENT` where a refusal naming `S` belongs; D4 or D5 provisioning by full path (`storepath`,
`statepath`) writes inside the planted `S`. The model has no permission bits, so the kernel's part
(an unprivileged caller creates only where it may write) and the group and other write bits are
C3a's container tests. Its readers and stores scenarios are in "Readers and creators of the state
directory".

## System founding

| | Linux, RPM and systemd | macOS, launchd templates | FreeBSD, rc.d templates |
|---|---|---|---|
| Account | `detent`, the RPM's `%pre` | `_detent`, the operator (`operations/services.md`) | `detent`, the operator |
| `C`, unchanged: founding never writes it | `/etc/detent`: the RPM's `%dir`, `root` `0755` (`cpack.cmake:52`) | `/Library/Application Support/Detent`: the operator's | `/usr/local/etc/detent`: the operator's |
| `S`, the account's, `0700` | `/var/lib/detent`: `StateDirectory=detent`, `StateDirectoryMode=0700` (`detent-authority.service:15-16`) | `/var/db/detent`: `org.detent.prepare-runtime` (C7 adds it) | `/var/db/detent`: `start_precmd` (today, `rc.d/detent_authority:16`) |
| The agent's store, the account's, `0755`: D3's `--system` generation default | `/var/lib/detent-agent`: `StateDirectory=detent-agent`, `StateDirectoryMode=0755` (`detent-agent.service:15-16`) | `/var/db/detent-agent`: `org.detent.prepare-runtime` (C7 adds it) | `/var/db/detent-agent`: `start_precmd` (today, `rc.d/detent_agent:19`) |
| Unit change | drop `--config`; `RestartPreventExitStatus=78` | drop `--config` | drop `--config` |

What the packages put in `C` today: the RPM creates `/etc/detent` `root` `0755` and ships
`detent-agent.json` (`0644` root) and the samples `detent-authority.json.sample` and
`detent-relay.json.sample` (`0640` `root:detent`) there (`packaging/rpm/cpack.cmake:24-25,52-55`).
The formula creates Homebrew's `etc/detent` (`packaging/homebrew/detent.rb:53`), which is neither
lookup directory, and ships nothing in it; `org.detent.prepare-runtime` creates `/var/run/detent`
only (`packaging/launchd/org.detent.prepare-runtime.plist:14-22`); `start_precmd` creates
`/var/run/detent`, `/var/db/detent` and `/var/log/detent` (`packaging/rc.d/detent_authority:15-17`).

**Founding owns a subdirectory of `S`, `S/founded`.**

1. `S` is the account's on every platform, and the release 1 authority already writes there
   (`S/authority`): staging beside `S/founded` needs write on `S` alone.
2. `C` keeps the package's owner and modes, so no root-owned file there becomes replaceable by the
   account, and the unit needs no `ReadWritePaths`.
3. Not onto `S` itself: the rename would write `S`'s parent (`/var/lib`, root's), and `S` holds the
   store and the agent's and producer's state in user mode.
4. One shape in both modes: `S/founded` in user mode too, so every default names one place.

Its cost is the lookup's one extra candidate (D1) and two defaults naming `S/founded` (D3, D5).

**The owner's ask holds (D240): `--system` creates the files, and the operator modifies them
later.** Either in place, as the account (`sudo -u detent $EDITOR
/var/lib/detent/founded/detent-authority.json`) or as root keeping owner and mode; or by copying the
main file into `C` (`/etc/detent/detent-authority.json`, `0640` `root:detent` as the RPM's sample,
which File Permissions admits for a main file) with its relative names made absolute, since they
resolve against the file's directory (D2): the copy then wins by D1's first row, and the founded
secrets and certificates stay where they are, named by it.

C7 makes each change in the table and drops the RPM's `detent-agent.json` (`cpack.cmake:24,53`):
under `--system` the agent's run reads D3's `/var/lib/detent/founded/managed.json` as the account,
and every local reader gets the system agent's store as its generation directory with no file at
all (D3); kept, the file names `managed_path` and D3 never applies, and a user-mode read with no
user `detent-agent.json` inherits it through the lookup's fallback, which stays (release 1's, D236). The units' `--config`
names the file the `--system` lookup already finds (`config.cc:99`); kept, it is refused before
founding (D1). On launchd (`KeepAlive`) and rc.d (`daemon -r`) a refused start is restarted, so its
refusal repeats in the log until the operator acts; the page says so, while systemd stops on it
(`RestartPreventExitStatus=78`). The operator acts as the account: `sudo -u detent detent set
--system NAME DEF` (state in `S/producer`), `sudo -u detent detent-authority --status --system`, and
edits as it, or as root keeping owner and mode. Plain `sudo` runs as root: a start gets release 1's
refusal with R1's line, `detent set` exits 1 naming `sudo -u detent`, and `--status` finds `S` not
its own (R2) and answers as release 1, from defaults: on a founded host, whose authority serves HTTPS, that plain-HTTP probe
prints `not reachable` and exits 1 while it serves (`main.cc:335-336`), so C6's and C7's pages give
`sudo -u detent detent-authority --status --system` as the one status command (N26); the private reader would refuse the account's files anyway, since it
admits files owned by root or the effective user only (`config_trust_internal.hh:154-156`).

**File Permissions** (`site/src/content/docs/reference/configuration.md:167-180`), the rows C7
changes: `managed.json` and the secrets row gain `producer.json` (`0600`, the account's); the TLS
private key row gains `ca.key`; a new row gives `S/founded` and `S/founded/tls` (the account's or
the user's, `0700`) and the certificates `ca.pem` and `node.pem` (`0600`, as Xapiand's identity:
one `PosixIO` writes all four, N19); the macOS row gains `/var/db/detent-agent` (`0755`), which
C7's `prepare-runtime` creates with `/var/db/detent`. Unchanged: the main file row, which admits
the founded main file (`0600`, the account's) and an operator's copy in `C` (`0640`
`root:detent`); `detent-agent.json`'s, an operator's file still; and the authority state
directory's. No row names `/etc/detent` or changes its owner.

Security: `C` and every file in it keep the package's owner and mode, so the account can change
nothing there it could not change before; the founded files are the account's in `S`, beside the
store it already writes, and the authority holds `ca.key` and every token already. Lost: making `C`
the account's (revision 4, D1); a root `ExecStartPre=+` step (root code on every start, and a second
entry point); founding at install (a step outside the first start, and images built from the RPM
would share one identity).

## Readers and creators of the state directory

**No start founds as root, and nothing creates `S` implicitly as root (R1); `S` is used only when
it opens as the caller's own (R2); a reader outside `S`'s owner never needs `S`, and an unreachable
`S` is absence, never an error.** `S` is `0700` and its owner's, so another local user cannot search
it, and root reading it would meet the private reader's ownership rule. D1's door (C3a,
`config.cc`) is the one way any program reaches `S` or `S/founded`, to read or to create: an `S` it
cannot locate or search, or that does not open as the caller's own, reads as absent, and its
provisioning call refuses it before any write. Every read and every creation, by every program and
role:

| Read or creation | Program and caller | Where | When `S` is not the caller's own | Pinned by |
|---|---|---|---|---|
| The lookup's candidate, `S/founded/detent-authority.json` | `detent-authority` start, any caller | `config_path`, `config.cc:90-103` (C3a); D1 | release 1's refusal, `no configuration file` (exit 64); root gets it with R1's line; an `S` that is present and not the caller's own is refused `EX_CONFIG` naming it and the reason (N21, N25) | C3a: a start with the user `S` at `0000` (a non-root owner, standing in for another user, as probe 261221-202950-ca0465 does) and a start with `XDG_CONFIG_HOME` set and `HOME` and `XDG_STATE_HOME` unset each exit 64 with release 1's message and write nothing; in the RPM container, as root, a start with `HOME`, and separately `XDG_STATE_HOME`, a login user's and no `S`, and `--system` starts beside the account's `S` and beside a root-owned one, each exit as release 1 with R1's line, every directory entry for entry as before |
| The same candidate | `detent-authority --status`, any caller | `main.cc:128,325-337`; D1 | release 1's answer, from defaults | C3a: `--status` with the user `S` at `0000`, and with `XDG_CONFIG_HOME` set and `HOME` unset, each give release 1's output and exit (B10); in the RPM container `--status --system` as a login user and as root, each as release 1 |
| `S` itself, through the door: `O_NOFOLLOW \| O_DIRECTORY`, then `fstat` | every program below | `config.cc` (C3a) | absent for reads; a start refuses as in D1's rows | C3a, as a second login user in the container: `S` another user's at `0777`, `S` the caller's at `0770`, `S` a link, `S` a file: each refused naming `S` and the reason, nothing created inside (the first fails without the `fstat`) |
| `S` created or opened by the door's provisioning call, R2 on the descriptor it returns before any write beneath it | founding, D4 and D5, any caller R1 admits | `config.cc` (C3a); `directory.cc:65-134` | refused naming `S` and the reason, nothing created in it | C3a: the call as a second login user in the container, beside each of the four `S`s above, refused with nothing created inside; C5: the census, `tests/detent_agent/test_state_census.py`: no file under `src/` but `src/detent_cli/config.cc` calls `default_state_dir` or `default_agent_state_dir` or reads `XDG_STATE_HOME`, with no list of exceptions; it fails at C5's head with `main.cc:67-68` as release 1 has it, the one caller outside the door today |
| The found candidate and its `tls/ca.pem` | `--status` by `S`'s owner | `main.cc:328`; `service_options.cc:71-79` | never reached | C3b: `--status` finds a founded authority (the account, in the container) |
| D1's rows: R1, R2, `S/authority`, `S/authority.history`, `S/founded` | a start by `S`'s owner | "Founding lifecycle", step 1 (`founding.cc`, C3b) | never reached | C3b: a lost configuration with each of the two names exits `EX_CONFIG` naming it (N22); the `S/founded` rows |
| Founding's creations, `S/.founding` then `S/founded`, relative to the door's descriptor | a start in user mode, any caller R1 admits | "Founding lifecycle", steps 2-8 (`founding.cc`, C3b) | refused `EX_CONFIG` naming `S`, nothing written in it | C3b: with `XDG_STATE_HOME` naming a `1777` directory, a start held at a hook between steps 1 and 2 while a second login user creates `S` there (`0777`) exits `EX_CONFIG` naming `S` and its owner, `S` entry for entry as before |
| `S/.founding`, steps 3 to 8 | a start by `S`'s owner | "Founding lifecycle" | never reached | C3b: the two-start, kill and leftover checks |
| The release 1 path: the founded main, secrets and key files, and the store `S/authority` | the authority, as `S`'s owner | `service_options.cc:61,243-250,324`; `service_runtime.cc:922-944` | never reached | C3b: a fresh `HOME` founds and a second start runs from it; C7: the authority unit founds and serves |
| D3's gate, `S/founded/managed.json` | `process::load` of `detent-agent`, `detent get` and `detent-agent --status`, any caller | `src/detent_agent/main.cc:57-70` (C5); D3 | no managed default: release 1's answers | C5: `detent get NAME` with `XDG_CONFIG_HOME` set and `HOME` unset, and with the user `S` at `0000`, each print the frozen "no source" line and exit 1 |
| The system generation default, the agent's store (not `S`) | `detent get NAME --system` and `detent-agent --status --system`, every local user | `main.cc:65-68` (C5); D3 | `S` is never read | C5: with nothing named, `detent get NAME --system --default 7` prints `7` and exits 0 where release 1 exits 1 "no source configured", and `--status --system` prints the generation line, run by a CI user, for whom the system `S` is absent or another's; C7: the page's system blocks as an unprivileged login user in the RPM container read the agent's generation (B9) |
| The agent's managed file and its `tls/ca.pem` | the agent daemon, as `S`'s owner | `managed_host.cc:228-240`; `configuration.cc:145-146` | never reached | C5: neither named starts the agent from it; C7: the agent unit reads `/var/lib/detent/founded/managed.json` |
| D5's `S/founded/producer.json` | `detent set`, any caller | D5, `producer.cc` (C4) | exit 1 naming the three sources and, under `--system`, `sudo -u` the account; as root, R1's line; nothing written | C4: `detent set` with `HOME` unset and with the user `S` at `0000` each exit 1 naming them, with no filesystem error; in the RPM container `detent set --system` as a login user exits 1 naming `sudo -u detent`; as root, with a login user's `HOME`, no `S` and a credential named by `DETENT_PRODUCER_CONFIG`, it exits 1 with R1's line and creates nothing |
| D5's creation: the state `S/producer/<cluster>`, relative to the door's descriptor | `detent set` in user mode, a credential named, any caller R1 admits | D5, `producer.cc` (C4) | exit 1 naming `S` and the reason, nothing created in it; as root, R1's line, nothing created | C4, in the container: with `XDG_STATE_HOME` naming a `1777` directory and `DETENT_PRODUCER_CONFIG` a credential, `detent set` held at a hook between the door's read and its provisioning call while a second login user creates `S` there (`0777`) exits 1 naming `S` and its owner, `S` entry for entry as before (fails with the state provisioned by full path, as release 1 would); as root with a login user's `HOME` and no `S`, it exits 1 with R1's line and creates nothing |
| D4's creation: the user agent's store `S/agent`, relative to the door's descriptor | the agent and `detent get` in user mode, a managed file named, any caller R1 admits | `main.cc:67-68`; `managed_host.cc:235-241` (C5) | refused naming `S` and the reason, nothing created in it; as root, release 1's `managed store is missing`, nothing created | release 1's tests; C5, in the container: with `XDG_STATE_HOME` naming a `1777` directory, `detent get NAME --managed M` held at a hook between the door's read and its provisioning call while a second login user creates `S` there (`0777`) exits naming `S` and its owner, `S` entry for entry as before (fails with the store provisioned by full path, as release 1 does); the `--generation-dir` check; as root `detent get NAME --managed M` with a login user's `HOME` and no `S` creates nothing and gives release 1's answer, `managed store is missing` |
| The brew service's `S` | `detent-agent` under `brew services`, the user | `packaging/homebrew/detent.rb:57-62` (C7) | launchd passes the service no `XDG_*` variable, so its `S` is `~/Library/Application Support/Detent/state` whatever the shell sets (N24) | C7: the caveats say so; the bottle e2e runs the page's blocks with `XDG_STATE_HOME` unset |

The configuration dumper names `--config` (`compat/config_dump.cc:82,179`) and reads no `S`. The
model's `stores` scenario runs D4's and D5's creations in user mode, both layouts: fresh, as root,
beside another user's `S`, and with another user's directory or link planted at `S` (on macOS also
at `C`) after every step before `S` exists (32 cases); each creates beneath an `S` that is the
caller's own, or is refused naming `S` with nothing written beneath it, and root creates nothing.
Provisioning either by full path, as release 1 does (ablations `storepath`, `statepath`), writes the
store or the state inside the planted `S`. Its readers scenario runs each program above by `S`'s
owner, another local user and root, in system mode and in user mode with `HOME` set or unset, on a
founded, a fresh and a hand-written host (162 cases), and checks its authority start against the
lifecycle's `found()` for `S`'s owner and root on a fresh and a founded host, under `--system` and
in both user layouts (12 cases): no answer is an error, the oracle and the lifecycle agree, every
answer release 1 gives on a host it can have is kept, only `S`'s owner founds or reads the founded
files, the owner's founded host runs, publishes and reads, and under `--system` every caller's
`detent get` and `detent-agent --status` equal the account's. Removed, each choice fails: without
the `--system` generation default another user's `detent get NAME --system` refuses "no source"
where the account's reads (B9); with release 1's throwing idiom a `HOME`-less `--status` and a read
in another user's `HOME` exit with a filesystem error (B10); admitting root, root's
`--status --system` meets the private reader's refusal and root's start founds (ablation `root`).
The readers scenario is an oracle of this table for callers the model's filesystem cannot express
(another user's start); C3a's and C5's container tests carry those.

## First run

With `S` the user state directory (`~/.local/state/detent`; macOS, without `XDG_STATE_HOME`,
`~/Library/Application Support/Detent/state`) and `F` its `founded` subdirectory; the user
configuration directory `C` is read by the lookup and never written:

| Command | Creates, where | Defaults | Why each is a production default |
|---|---|---|---|
| `detent-authority --daemonize` | `F` (`0700`): its four files (`0600`) and `tls/`; `S/authority/` and `S/authority.history/` (`0700`) | 127.0.0.1:8317, HTTPS with `publisher_tls`; single voter; random `cluster`, `group`, `epoch` | Loopback is release 1's default bind; HTTPS where release 1 allows plain (`service_options.cc:319-320`); every secret at the mode File Permissions demands, which the daemons refuse otherwise |
| `detent set search:max_results '{"default":25}'` | `S/producer/<cluster>` (`0600`): session, next sequence, request in flight | `F/producer.json`; the namespace before the colon | Bearer token over verified TLS (CA `F/tls/ca.pem`, name `localhost`); the request persists until its outcome is known |
| `detent get search:max_results` | starts `detent-agent --daemonize` (`main.cc:323`), which creates `S/agent/` (D4) | `F/managed.json` (D3); `S/agent` (`main.cc:67-68`) | The agent verifies chain and name and holds a `publish: false` credential |

```text
// F/detent-authority.json
{"cluster": "…", "group": "…", "epoch": "…", "directory": "S/authority",
 "publisher_tls": {"certificate": "tls/node.pem", "key": "tls/node.key", "ca": "tls/ca.pem"},
 "secrets": "authority-secrets.json"}
// F/authority-secrets.json
{"credentials": [
  {"token": "<64 hex>", "producer": "cli", "namespaces": ["*"]},
  {"token": "<64 hex>", "producer": "agent", "principal": "agent", "publish": false, "namespaces": ["*"]}]}
// F/managed.json
{"cluster": "…", "token": "<the agent's>", "ca": "tls/ca.pem"}
// F/producer.json
{"cluster": "…", "group": "…", "epoch": "…", "token": "<the producer's>", "ca": "tls/ca.pem"}
```

`directory` is written as an absolute path; every other name is relative to its file (D2).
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
| C1 | consensus: `found_ca(cluster, common_name, valid)`, `found_node(ca, ca_key, prefix, node, sans, valid)`, the SPIFFE prefix builder (Xapiand `identity.h:59`) and `publish` made public, moved from Xapiand `identity.cc:232-273,357-389`; `Issuer` takes optional DNS and IP SANs. `publish` and `Joined::save` already write through an IO bound to one directory (`admission_join.h:427-430`): founding hands them `S/.founding/tls` and `S/.founding`, so the rulings add nothing here, and completion's `lock_owner` (directory mode) is the flock, unchanged | none: Detent has no CA code; the `Issuer` leaf has a URI SAN only (`admission_join.h:742-743`) | `consensus-founding` (consensus), M: `include/consensus/transport/founding.h` (new), `admission_join.h`, tests, mechanism note |
| C2 | Xapiand calls C1; its pin bumped | none | `xapiand-founding-adopt` (Xapiand lead), S: `src/cluster/identity.{h,cc}`, `cmake` pin |
| C3a | The door (R1, R2) in `config.cc`, the one way to `S`: a read locates `S` without throwing, opens it `O_NOFOLLOW | O_DIRECTORY` and requires on the descriptor the effective user as owner and no group or other write, `symlink_status(p, ec)` inside, an `S` that fails any of it absent for reads; one provisioning call, `provision_directory(S, 0700)` in user mode or the package's `S` opened under `--system`, the same check on the descriptor it returns, which it hands to its caller ("Readers and creators of the state directory"); `ProvisionedDirectory` gains a `descriptor()` accessor; R1's refusal of root where a start would found, as release 1's with the remedy line | `src/detent_authority/main.cc:128` "no configuration file" (kept, with one line for root) | `state-door`, S, high risk (security lens): `src/detent_cli/config.{hh,cc}`, `include/detent_local/directory.hh`, `src/detent_authority/main.cc`, `tests/detent_cli/test_state_door*`, `tests/detent_cli/CMakeLists.txt`, `.github/workflows/rpm.yml` (the door's principal job in the rockylinux 8 container) |
| C3b | founding (D1, D2, lifecycle, system founding) through C3a's door, every write relative to the descriptor its provisioning call returns; the lookup's `S/founded` candidate; the expiry warning (D7, a log line); consensus pin bumped to C1 (`cmake/dependencies.json:189-191`) | `src/detent_authority/main.cc:128` "no configuration file" | `authority-founding`, L, high risk: `src/detent_authority/founding.{hh,cc}` (new), `main.cc`, `src/detent_authority/CMakeLists.txt`, `src/detent_cli/config.cc` (the candidate), `cmake/dependencies.json`, `tests/detent_authority/test_founding*`, `tests/detent_authority/CMakeLists.txt`, `.github/workflows/rpm.yml` (the founding job in the rockylinux 8 container) |
| C4 | `detent set` (D5), its state file reached through C3a's provisioning call and created relative to its descriptor, `producer_path`, `DETENT_PRODUCER_CONFIG`; links `http::client_tls` | `src/detent_agent/main.cc:425-426` "unknown command" | `cli-set`, M: `main.cc`, `src/detent_agent/producer.{hh,cc}` (new), `src/CMakeLists.txt:113-118`, `tests/detent_agent/test_set*`, `tests/detent_agent/CMakeLists.txt`, `.github/workflows/rpm.yml` (its container checks) |
| C5 | D3's default in the shared load, through C3a's door; under `--system` the generation directory's default, the system agent's store (D3, B9); D4: the default user store created or opened relative to C3a's provisioning call's descriptor, its identity checked for an existing store too, never as root; the census | `main.cc:168,302-303` "no source configured"; `src/detent_local/disk_store.cc:490-491` "managed store is missing" | `agent-default-source`, S: `main.cc:57-70`, `src/detent_agent/managed_host.cc:228-241`, `disk_store.cc:487-491`, tests, `tests/detent_agent/test_state_census.py` (new), `tests/detent_agent/CMakeLists.txt`, `.github/workflows/rpm.yml` (its container checks) |
| C6 | The page (its status command is `sudo -u detent detent-authority --status --system` under `--system`, N26), Next Steps' stop block, configuration and CLI references, root `QUICKSTART.md` and `README.md`, `docs/SERVICES.md`, `docs/PRODUCTION_CONTRACT.md` | none | `quickstart-page`, M: those files, the e2e blocks |
| C7 | Packaging: the system founding table (`C` and its files unchanged, `cpack.cmake:52-55`; no `ReadWritePaths`; `prepare-runtime` creates `/var/db/detent`, `0700`, and `/var/db/detent-agent`, `0755`); the RPM without `detent-agent.json`, its samples kept; the formula's service runs `detent-agent` with no `--config` (D3 finds `S/founded/managed.json`) and its caveats give the three commands and say that the service's state directory is `~/Library/Application Support/Detent/state` whatever `XDG_STATE_HOME` the shell sets (launchd passes it none, N24); File Permissions' rows ("System founding"); a package e2e | none | `packaging-first-run`, M: `packaging/**`, `site/src/content/docs/reference/configuration.md` (File Permissions), `tests/docs/run_e2e.py` (`--installed PREFIX`), `.github/workflows/rpm.yml` (the package e2e job), `.github/workflows/bottles.yml` (the bottle's) |

Order: C1 when this design lands, C2 after C1; C3a after rc5-operator-values, which holds
`src/detent_cli/config.{hh,cc}`, `src/CMakeLists.txt` and the tests' lists now; C3b after C1 and
C3a; C5 after C3a (it uses the door), beside C3b, and in `rpm.yml` after C3b's container job lands
or rebased onto it (both add a job there); C4 after C5 (it edits C5's load and founds in its
tests); C7 after C3b and C5; C6 last (it edits `configuration.md` after C7). All eight land before
the tag (D239).

| Quest | Its checks |
|---|---|
| C1 | a founded CA and leaf verify; each SAN and the backdate present; `found_node` given the CA's notAfter gives the leaf the same notAfter |
| C2 | Xapiand's founding tests unchanged; the CA's and leaf's fields equal before and after |
| C3a | as root in `rpm.yml`'s rockylinux 8 container: a start with `HOME`, and separately `XDG_STATE_HOME`, a login user's and no `S`, and `--system` starts beside the account's `S` and beside a root-owned one, each exit as release 1 (64, `no configuration file`) with R1's line, every directory entry for entry as before; as a second login user there: `S` another user's at `0777`, `S` the caller's at `0770`, `S` a link, `S` a file, each refused naming `S` and the reason with nothing created inside, by a read and by the provisioning call, the first failing without R2's `fstat`; B10's cases: a start and `--status` with the user `S` at `0000` and with `HOME` unset each give release 1's exit and output, and `--status --system` as a login user and as root gives release 1's answer |
| C3b | a fresh `HOME` founds, a second start runs from it; two starts held at a hook between the table read and the lock found once, every client token accepted; a kill at each write (`DETENT_AUTHORITY_STOP_AT`), then a restart, ends running with no `S/.founding` entry; a leftover `S/.founding` holding a stray file and a partial `.new` is emptied and `S/founded` holds exactly the founded names; a `C` holding each of `managed.json`, `producer.json`, `authority-secrets.json`, `detent-agent.json`, `detent-relay.json` and the four `.new` names founds, and `C` is entry for entry and byte for byte as before, nothing added; a fresh `HOME` founds with no `C` created (Linux), or with `C` and `C/state` alone created through `provision_directory` (macOS); a read-only `C` (`0555`) founds; `S/founded` as a file, a dangling link, or holding one operator file exits `EX_CONFIG` naming it, byte-identical, with no `S/.founding` left; an empty `S/founded` founds; a lost configuration exits `EX_CONFIG` naming `S/authority`, and with only `S/authority.history` holding files naming it (N22); the read order (N17): a start held at a hook after `process::parse`'s lookup while a first start founds and serves, then released, runs from `S/founded`; `S/agent` and `S/producer` alone do not block; a user-mode start with only a system main file runs from it, as release 1; a main file copied into `C` with absolute names wins over `S/founded`'s; `--status` never founds and finds a founded authority; an explicit absent `--config` stays refused; the founded `node.pem`'s notAfter equals `ca.pem`'s; a configuration whose certificate expires within 14 days logs the warning; every mode by `stat`; the rename onto an empty `S/founded` with the staging descriptor flocked, and `ENOTEMPTY` onto a non-empty one, on Linux and macOS; system founding as an unprivileged account in an RPM container beside the samples, `/etc/detent` root-owned, every owner and mode, the certificates `0600`; R2 on `provision_directory`'s descriptor: with `XDG_STATE_HOME` naming a `1777` directory, a start held at a hook between steps 1 and 2 while a second login user creates `S` there exits `EX_CONFIG` naming `S` and its owner, `S` entry for entry as before |
| C4 | `set` then `get` reads 25; a kill after the request persists retries the same sequence, applied once; a removed `S/producer` exits 1 naming the remedy; `detent set` with `HOME` unset and with the user `S` at `0000` exits 1 naming the three sources, no filesystem error, nothing written; in the container `detent set --system` as a login user exits 1 naming `sudo -u detent`, and as root, with a login user's `HOME`, no `S` and a credential named by `DETENT_PRODUCER_CONFIG`, it exits 1 with R1's line and creates nothing; C3b's planted-`S` check at D5's creation: with `XDG_STATE_HOME` naming a `1777` directory and a credential named, `detent set` held at a hook between the door's read and its provisioning call while a second login user creates `S` there (`0777`) exits 1 naming `S` and its owner, `S` entry for entry as before, failing with the state provisioned by full path; `detent get`'s wall time before and after, `quiet exclusive` |
| C5 | `--generation-dir P` with `S/founded/managed.json` present starts nothing and answers at once; neither named starts the agent; the "no source" golden unchanged; `--status` with and without the file; `detent get NAME` with `HOME` unset and with the user `S` at `0000` print the "no source" line and exit 1; under `--system` with nothing named, `detent get NAME --system --default 7` prints `7` and `detent-agent --status --system` prints the generation line, where release 1 refuses (B9); as root in the container, `detent get NAME --managed M` with a login user's `HOME` and no `S` creates nothing and gives release 1's answer, `managed store is missing` (R1, D4); C3b's planted-`S` check at D4's creation: with `XDG_STATE_HOME` naming a `1777` directory, `detent get NAME --managed M` held at a hook between the door's read and its provisioning call while a second login user creates `S` there (`0777`) exits naming `S` and its owner, `S` entry for entry as before, failing with the store provisioned by full path (`managed_host.cc:237` as release 1 has it); an existing store whose name is swapped after the door's check is refused, `managed store differs from provisioned root`; the census, `tests/detent_agent/test_state_census.py`, passing with no list of exceptions and failing with `main.cc:67-68` as release 1 has it |
| C6 | the page's e2e blocks; the page says in one line that founding does not run as root, with the remedy |
| C7 | the page's blocks against the installed RPM (rockylinux 8 container, user and system mode, no `/etc/detent/detent-agent.json`; the authority unit with `ProtectSystem=strict` and no `ReadWritePaths`; `/etc/detent` and its files byte-identical, `root` `0755`, after founding; the agent unit reads `/var/lib/detent/founded/managed.json`; the system-mode blocks, `detent get NAME --system` and `detent-agent --status --system`, run as an unprivileged login user and read the agent's generation, B9) and the formula's bottle on macOS, its blocks run with `XDG_STATE_HOME` unset |

## Contracts

- **Founded identity.** `cluster`, `group`, `epoch`: 16 bytes each from `RAND_bytes`, nonzero.
  CA: P-256, `CN=Detent authority <cluster hex>`, `ca.pem` a bundle of one. Leaf: P-256,
  backdated as `Issuer` does (min(1 h, L/12)), URI
  `spiffe://<cluster hex>/detent/node/1` from C1's builder, DNS `localhost`, IP `127.0.0.1` and
  `::1`, EKU serverAuth and clientAuth. Validity is not frozen: founding's default is ten years
  for the CA and the leaf to the CA's `notAfter` (D7), which a release may shorten or a renewal
  replace through the same files.
- **Tokens.** 32 bytes from `RAND_bytes`, hex (64 characters, within release 1's 32-128).
- **Founded layout.** `S/founded` and the names in it (First run) are the lookup's and the defaults'
  (D1, D3, D5). `S/.founding` is internal to founding; not a format. Founding writes nothing in
  `C`.
- **`detent set`.** Under an exclusive lock on its state file: a request left in flight is sent
  first, same generation, sequence and body, until a terminal outcome; with no session it opens with
  the saved `expected_generation` and a nonce saved before sending; each transaction is saved, then
  sent. Exits 0 for `applied` and `no_change`, 1 for any other terminal outcome, `EX_TEMPFAIL` (75)
  when the outcome stays unknown at the deadline, the request kept. A lost state file meets
  `fenced_session`, which carries no current generation (`state_application.cc:154-163`): exit 1,
  naming the remedy, a new `producer` name for the credential and an authority restart. `null`
  deletes, as on the wire.

## Security

**What is generated, and who reads it.** `ca.key` and `node.key` are `0600` in `S/founded/tls`
(`0700`), owned by the user or the service account, and so are the certificates, `0600` as
Xapiand's: one `PosixIO` writes all four at one mode (N19), and `ca.pem` is copied out by the
operator when a second host joins. Two bearer tokens:
the producer's, in `authority-secrets.json` and `producer.json`; the agent's, in
`authority-secrets.json` and `managed.json`; each file `0600` in `S/founded` (`0700`), refused at
any group or other access (`secret_file`). No secret reaches argv, the environment, a log or the
network outside TLS. Until the rename they sit in `S/.founding`, same modes; a failed founding
removes it, and a killed one's is emptied by the next start. `S/founded` holds secrets (on macOS
inside `C`, at `C/state/founded`): keep it out of a dotfile repository. Founding writes nothing in
`C`: under `--system` `/etc/detent` and its files stay root's, so the service account gains no
write on a file another role or root reads.

**Who founds.** Founding runs only as the user or the service account, never as root (R1), and
writes only in an `S` that opens as its own, checked on the descriptor it writes relative to (R2);
D4's store and D5's state are created through the same door call, and nothing creates `S` implicitly
as root. Every caller R1 admits is one the kernel stops, so what it creates is its own. Costs: a
root shell (`sudo detent-authority`, a container with no user) gets release 1's refusal and R1's
remedy line. Outside the invariant, and stated: a caller whose `HOME` or `XDG_STATE_HOME` has an
ancestor another user may write lets that user move `S` away, so the next start refuses or founds
anew, or put an older copy of it back, a rollback of the store (step 9's release 1 path opens
`S/authority` by the name the founded file gives); that user cannot read or change a founded file,
and a planted `S` is refused on its descriptor (R2), a planted main file by the private reader
(`config_trust_internal.hh:154-156`). An unprivileged caller's `XDG_STATE_HOME` under `/tmp` founds.

**Scope.** The agent's credential is `publish: false` (403 on every write) under its own
principal. Both grant `*` (D241): one operator owns every namespace on a host of one. The
publisher listens on loopback only.

**The agent on the same host** reads `managed.json` as the account that owns it; nothing crosses
a socket before TLS verifies the authority's chain against `ca.pem` and the name `localhost`. Every
other local user reads the system agent's `0755` store (D3) and never `S`, which stays `0700`.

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
| Identity files, crash-whole | consensus `publish` inside the staging directory, committed by one rename | `Joined::save`'s files and `publish` in place |
| Founding's lock | completion's `lock_owner`, directory mode | the journal's directory lock |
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
2. `detent-authority --daemonize`, printing `founded authority 3f9a… in
   ~/.local/state/detent/founded`. One paragraph: it found nothing, so it founded an authority of
   one on 127.0.0.1 port 8317 with HTTPS and wrote its configuration, credentials and certificates
   at File Permissions' modes; that directory holds secrets; the next start runs from them, and a
   main file the operator writes in `~/.config/detent` takes over. As root it refuses, naming the
   remedy: run as the user, or start the system service.
3. `detent set search:max_results '{"default":25}'`, printing `applied revision=1`.
4. `detent get search:max_results`, which starts the agent, printing `25`.
5. `detent set search:max_results '{"default":100}'`, `sleep 1`, `detent get search:max_results`
   prints `100`.
6. "Running it for real": the same files serve one host in production under a service manager:
   one mode per platform for both daemons: system mode by `sudo systemctl enable --now
   detent-authority detent-agent` (RPM, founding as `detent` into `/var/lib/detent/founded`) or both
   launchd templates (founding as `_detent`), after which any local user reads with `detent get
   search:max_results --system` and publishes as the account, `sudo -u detent detent set --system`; or user mode on macOS, `brew services start detent`
   for the agent and `detent-authority --daemonize` for the authority, which a reboot stops. On
   launchd and rc.d a refused start repeats its refusal in the log until the operator acts.
   Unsupervised, an agent stopped by a reboot is not restarted by reads: `detent get` answers from
   its last generation (release 1, `main.cc:321-323`). Security lists what a second host needs.

Next Steps stops the daemons by their pid files and removes `S`, the founded files and the store,
only for a tutorial reset.

## Owner answers

| Question | Answer | Row |
|---|---|---|
| Lands before v1.0.0? (A5) | Yes, a must, reusing Xapiand's mechanism through the shared libraries, no second way | D239 |
| Founding under `--system`? | Yes: the service account founds, writing ordinary files the operator edits later | D240 |
| The producer command's name | `detent set` | D241 |
| The founded producer's grant | `*`, replaced per service before a second host | D241 |

Making `detent get` restart a stopped agent would change release 1's read rule; it is not
proposed.

**Q1 (owner): may founding refuse root outright, as `xapiand` does without `--uid`?** The lead's
D243 adopts option 1; the owner may overturn it.

1. Yes (recommended, D243). One rule in both modes; a refusal can become an acceptance after the
   tag as an addition (D209), while admitting root now could not be withdrawn.
2. Root founds only in an `S` that already opens as root's own (one `mkdir -m 0700` first), in user
   mode only. It holds by R2, adds a root row to D1's table, and can be added later.
3. Founding as root as revision 7 had it: it needs a checked walk inside `provision_directory`, a
   new mechanism in a function release 1's store shares, and the same rule in D4 and D5.
