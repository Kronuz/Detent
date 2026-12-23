# cli-set: journal

State: waiting on jobs 261223-022758-13a658 261223-022800-1b6c09 261223-022802-82cec9 261223-022804-a22257 261223-022815-c8ad6e 261223-022817-81acfe 261223-022819-e058d1 261223-022821-104b77

Lead, at 4191a094: every round-2 job passed. The suite (104b77) ran 265 of 265, both mutants were killed, and the goldens and census passed. Branch CI at a305652e is red; fix it in the next round:
1. CI on Linux, all five jobs: test_release_config_effective, config_selftest and harness_selftest fail. The golden for row set/--system's process.state_dir was written on macOS: it expected @ROOT@/system/var/db/detent and Linux gives @ROOT@/system/var/lib/detent. Normalize it per platform, as the other rows do.
2. RPM, the producer job: the `alice --system` and `root --system` rows exit 1 with "set requires a knob name and a definition"; the script's set arguments are wrong.
3. Docs: check_docs reports producer-state.md:27 ('0700') and :29 ('077') outside the file-permissions table, and "src: 9 reads of a private file's rule, READS names 8". Add the new read to READS (tests/docs/check_docs.py, which the lead grants on request), and list or reword the two lines.
4. A2, job e058d1: `detent get`'s median went from 7121.9 µs at main to 13351.6 µs at head, +87.5% against an A/A spread of -0.1%; user time went from 4.0 to 9.6 ms, and the binary from 837 KB to 1.6 MB. get must stay at main's cost while `detent set` stays the command (D241).

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 code done (cli-set:5dcee0be, cli-set:673194e8, cli-set:079dd28b): `detent set`
  (producer.{hh,cc}, main.cc), twin `test_set` + test_set.py, container check + rpm.yml `producer`
  job (D251), A4 freeze rows and goldens, A2 harness test_set_get_wall.sh; `producer_path` in
  detent-agent.json (config.cc) with its inputs row, corpus key and goldens, and test_set checks of
  the key and its order; docs/mechanisms/producer-state.md (sources, state file, lifecycle table).
- Probe 261223-021815-6d2b9b at cli-set:079dd28b: test_release_* 15/15 and test_set pass.

## Next

1. Read each job whole when it ends; paste `campaign brief`'s Evidence table; CI at the pushed head
   (rpm.yml's `producer` job).

## Blocked on

Nothing.

## Messages

- msg-1488 (file set: config.cc, producer-state.md): answered by the lead; both done in
  cli-set:079dd28b.

## Evidence

All at cli-set:4191a094 (code at cli-set:079dd28b); main baseline at Detent:1d2a820a (no code change
since the merge base Detent:1abaca5a).

| Criterion | Evidence |
|---|---|
| A1 | test_set 261223-022758-13a658; fails-without 261223-022800-1b6c09 (mutant set-retry-dropped) and 261223-022802-82cec9 (mutant set-state-by-path); container checks: rpm.yml `producer` job in CI (pending) |
| A2 | 261223-022819-e058d1 (exclusive, detent get wall main, head, main again; pending) |
| A3 | suite 261223-022821-104b77 (pending) |
| A4 | release goldens 261223-022817-81acfe; door census vs main 261223-022815-c8ad6e after baseline 261223-022804-a22257 at Detent:1d2a820a (pending) |
| A5 | CI at the pushed head (pending) |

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
8. D251 (lead's message, answered here): rpm.yml's `producer` job builds the twin `test_set` static (as the founding job builds
   its twin) and runs `test_set_container.sh TWIN RPM`; tests/release/services is left alone.
9. HOME and XDG_CONFIG_HOME unset: `load_set` skips detent-agent.json (it cannot be located) unless
   `--system` or `--config` names it, so the refusal names the three credential sources.
10. operator.sh's set cases run against a founded authority on the relay port lease (operator.sh
    runs no relay); the golden masks S, identities and the transport detail of exit 75.
