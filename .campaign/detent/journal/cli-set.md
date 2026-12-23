# cli-set: journal

State: working
Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1, code: `src/detent_agent/producer.{hh,cc}` (credential loader inline in the header for
  A4's dumper; StateFile; Publisher over `http::client::run`), `main.cc` `detent set` (process
  namespace: `check_set_args`, `load_set`, `no_credential`, `founded_file`), `config.hh`
  `kFoundedProducer`, `src/CMakeLists.txt` (producer.cc and client_tls into detent where the build
  has it), twin `test_set` + `tests/detent_agent/test_set.py`, container
  `tests/detent_agent/test_set_container.sh TWIN RPM`, rpm.yml job `producer` (D251).

## Next

1. Build, run test_set.py under quiet light, fix.
2. Mutants: set-retry-dropped (pending request dropped, its sequence reused), set-state-by-path
   (S/producer provisioned by full path, planted S).
3. A4: dumper `set` role and `producer FILE` role, inputs.txt rows, goldens (config-effective,
   cli, operator), freeze doc rows (door census: producer.cc openat/mkdirat/flock/renameat,
   DETENT_PRODUCER_CONFIG getenv in main.cc, DETENT_SET_* hooks twin-only), census job vs main.
4. A2: `detent get` wall time, main vs head, exclusive, with A/A.
5. producer_path once src/detent_agent/config.cc is in the set (msg-1488); doc
   docs/mechanisms/producer-state.md likewise.

## Blocked on

msg-1488 to the lead: add `src/detent_agent/config.cc` (one schema row `producer_path`, Path) and
`docs/mechanisms/producer-state.md` (new) to the file set. Everything else proceeds.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |
| A5 | CI green at 3619946ab874 (carried) |

## Result

<pending>

## Rulings I made

1. State file protocol: lock-follows-rename. `S/producer/<cluster>` is opened `O_RDWR|O_CREAT|
   O_NOFOLLOW` relative to `producer`'s descriptor and flocked; a save writes `<cluster>.new`,
   flocks it, syncs it, renames it over the name, syncs `producer`, and keeps the new descriptor;
   a waiter that locked the replaced inode sees the name moved and reopens. Crash-whole for kills
   and power loss, and keeps the design's "exclusive lock on its state file".
2. `umask(077)` for the whole command instead of fchmodat (N3): what set creates is private, and
   no EACCES path exists, so no `fchmodat(AT_SYMLINK_NOFOLLOW)` on glibc 2.28.
3. Answers: a reply with a `status` is terminal and consumes the sequence; 400 (body refused
   before proposal, deterministic) clears the request, sequence unchanged; 5xx, 429 without a
   status and transport errors are unknown, resent byte for byte until the 30 s deadline (exit
   75, kept); TLS trust failure and other 4xx end the run with exit 1, the request kept.
4. A request left in flight is sent first; then the new one is sent as the next sequence. Its
   outcome goes to stderr (`detent: the request left in flight (sequence N): applied revision=R`).
5. Root is refused with R1's line (`kRootRemedy`) before any read, flag check aside.
6. Credential precedence: DETENT_PRODUCER_CONFIG, then producer_path, then the founded file in an
   own S (flags over environment over file, as every input). No flag names the credential.
7. producer.json fields: cluster, group, epoch, token, ca, address, port, hostname; `address` must
   be an IP (no name resolution, as the door census lists `getaddrinfo` unopened).
8. D251: rpm.yml's `producer` job builds the twin `test_set` static (as the founding job builds
   its twin) and runs `test_set_container.sh TWIN RPM`; tests/release/services is left alone.
