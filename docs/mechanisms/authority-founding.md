# Founding an authority of one

A `detent-authority` start that finds no main file founds an authority of one in the state
directory `S` and runs from it (design `docs/design/quickstart-zero-config.md`, D1, D2, D7 and
"Founding lifecycle"; C3b). Founding writes one name in `S`, `S/founded`, by one rename of its
staging directory `S/.founding`; it never writes the configuration directory `C`. It reaches `S`
only through the state door (`docs/mechanisms/state-door.md`). The code is
`src/detent_authority/founding.{hh,cc}`; `main.cc` calls it from `run`, never from
`process::parse`, which the configuration dumper links.

## Who decides what

| Step | Where | Answers |
|---|---|---|
| The lookup's last candidate, `S/founded/detent-authority.json` | `config_path`, `src/detent_cli/config.cc` | the authority's file only; never for root; through `read_state_dir`; a regular file in a directory `S/founded`, neither a link |
| Root, an `S` that cannot be located or searched, a foreign `S` | `process::parse` (`main.cc`) | release 1's 64 with R1's line for root; 64 for the unreachable `S`; 78 naming the foreign `S` |
| Every other row of D1's table, and founding | `founding::start` (`founding.cc`) | run from a main file, found, or 78 naming the entry |
| A start whose parse found `S/founded`'s main file | `founding::settle` | syncs `S`, since the rename that published it may not be durable |

## The table, read in N17's order

`read_table` reads, with no lock and no write: `S/authority` and `S/authority.history` (absent or
an empty directory, else an entry), then the lookup made again (`process::parse`'s own), then
`S/founded` by `lstat` and its sorted entries. A main file found runs. Else an entry in either
store refuses as a lost configuration naming it. Else `S/founded` absent or empty founds; a link
or a non-directory refuses naming it; a main file there that is a link or not a regular file
refuses naming it, and a regular one (published after the lookup) runs; else the first entry
refuses naming it. Only an authority serving from a durable
`S/founded` writes `S/authority`, so a start that saw a store entry sees the main file after it,
and a start beside a completing founding never refuses.

## The lifecycle

1. The table, beside the door's read of `S`. An `S` absent by `ENOENT` may found; one that exists
   and cannot be opened gives release 1's 64.
2. `provision_state_dir`: user mode creates `S` private to the caller, `--system` opens the
   package's; R2 holds on the descriptor every later step names `S` by. From here every name
   founding creates is private to its owner whatever the caller's creation mask
   (`configuration.md`, File Permissions, gives each entry's).
3. `mkdirat` of `S/.founding` relative to that descriptor, a `PosixIO` on it (full flush), and its
   directory owner lock, retried every 100 ms. Holding it, the locked inode must be the one `S`
   names `.founding`; else another start renamed or removed it, and the step starts again, 100 ms
   later, at most 50 times. A path that no longer reaches the descriptor's `S` (an ancestor link
   retargeted, which R2 leaves out) refuses 78 naming `S/.founding` after those tries.
4. The table again, under the lock: a main file or a refusal empties and removes `S/.founding`,
   syncs `S`, and runs or refuses.
5. The leftover's entries are removed, deepest first, following no link, and the directory is
   made private to its owner again.
6. `tls`, a `PosixIO` tied to that entry by inode (`io_at`), and one consensus
   `publish` of `ca.key`, `node.key`, `ca.pem`, `node.pem`: `found_ca(cluster, "Detent authority",
   kCaLifetime)`, `found_node(..., node_prefix(cluster, "detent"), 1, {localhost; 127.0.0.1, ::1},
   until)`, `until` the CA's notAfter when `kLeafLifetime` is the CA's, else now plus it.
7. One `publish` of `authority-secrets.json`, `managed.json`, `producer.json` and
   `detent-authority.json` (First run's shapes; `directory` absolute, every other name relative).
8. `renameat(S, ".founding", S, "founded")`, then `S` synced (`F_FULLFSYNC` on macOS), then the
   lock released. A failure or refusal after step 3 empties and removes `S/.founding`, while that
   name is still the locked inode, syncs `S`, and only then releases the lock, so no start takes
   the lock on an inode being emptied. It exits 78 naming `S/.founding` and the error. A start
   that never held the lock (a planted link or file, a leftover not private to its owner) changes
   nothing there.

Only the lock's holder empties, renames or removes `S/.founding`; another start only creates it
when it is absent.

The leaf lives as long as the CA, ten years (D7, D249; `kLeafLifetime` in `founding.hh`). Apple's
native verifier (SecTrust: Safari, URLSession, curl built on Secure Transport) refuses a TLS server
leaf over 825 days, so a macOS tool on that verifier cannot reach a founded authority even with
`ca.pem` trusted. No Detent client uses it: the agent, `detent get`, `detent set`, the relay and
`--status` verify through OpenSSL, as do Linux curl and macOS's default `/usr/bin/curl` (LibreSSL).

The start then parses again and runs the release 1 path on the main file the lookup answers. It
warns `founded authority <cluster> in <S>/founded` (stderr before `--daemonize`'s fork, and the
log). Every start whose publisher has TLS warns `certificate <path> expires in <days> days` when
`reactor::tls::seconds_to_expiry` is under `expiry_warning` (14 days).

## Tests

`tests/detent_authority/test_founding.py` (ctest `test_founding`) runs the binary and its
stop-hooked twin with a fresh `HOME` per case: a fresh start, under a creation mask that clears the owner's write too; two starts
held between the table read and the lock; the lock held at `founding-locked`, with a second start
waiting on it; a failure held between the failure and the removal, the lock still held; a start
that opened `S/.founding` before its holder refused and removed it; a retargeted ancestor of `S`;
a SIGKILL at each phase, then a restart; a leftover;
`C` byte for byte and read-only; each refusal by its reason, a planted `S/.founding` included;
an own `S` with a deny entry (macOS); the read order held after parse's
lookup and between the stores and the lookup; a copy in `C` winning; the expiry warning; a planted
group-writable `S` between the table and the provisioning call, refused before any write; `rename(2)` onto empty and
non-empty directories. The twin's hooks (`main.cc`): `DETENT_AUTHORITY_STOP_AT` with
`DETENT_AUTHORITY_STOP_SIGNAL=KILL`, and `DETENT_AUTHORITY_HOLD_AT` with
`DETENT_AUTHORITY_HOLD_FILE`, at the phases `parsed`, `founding-stores`, `founding-read`,
`founding-staging`, `founding-opened`, `founding-locked`, `founding-emptied`, `founding-tls`,
`founding-identity`, `founding-configuration`, `founding-renamed`, `founding-synced` and
`founding-failed` (a failure or refusal after step 3, before the cleanup). A test that needs a
failure at the first write runs the twin with `RLIMIT_FSIZE` at one byte and `SIGXFSZ` ignored. Its
mutants (`test_founding_mutant_*.patch`, run by `tests/ctest_mutant.sh`) drop one decision each:
the rename's target, the descriptor check, the refusal rows, the read order, the flock, the inode
recheck, the leftover's emptying, the removal before the lock's release, a removal without the
lock, and step 3's bound. The sync of `S` has none: no test observes a missing sync without power
loss. `test_founding_container.sh`, in `rpm.yml`'s founding job, refuses the `detent` account's
`--system` start with `S` absent, founds as that account beside the RPM's samples, and plants
another login user's `S` while the twin holds a start.
