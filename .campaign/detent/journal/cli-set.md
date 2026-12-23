# cli-set: journal

State: waiting on jobs 261223-021106-1a2ea7 261223-021109-092a82 261223-021111-c320aa 261223-021113-2987c5 261223-021123-b47891 261223-021125-15e770 261223-021127-bd16a6 261223-021130-a382a5
Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 code done (cli-set:5dcee0be, cli-set:673194e8): `detent set` (producer.{hh,cc}, main.cc),
  twin `test_set` + test_set.py (23 PASS locally), container check + rpm.yml `producer` job (D251),
  A4 freeze (dumper set/producer roles, inputs.txt rows, config-effective, operator
  detent-set.txt, config_strict producer.json, freeze doc rows), A2 harness
  test_set_get_wall.sh. Local: test_release_* 15/15 pass.

## Next

1. Submit A1 (suite job, two fails-without mutants), A2 (build then exclusive timing), A3
   (verify), A4 (release goldens, census at main then vs main); push.
2. producer_path once src/detent_agent/config.cc is in the set (msg-1488); doc
   docs/mechanisms/producer-state.md likewise.

## Blocked on

msg-1488 to the lead: add `src/detent_agent/config.cc` (one schema row `producer_path`, Path) and
`docs/mechanisms/producer-state.md` (new) to the file set. Everything else proceeds.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | job 261223-021106-1a2ea7 (test_set, the C4 checks; pending); fails-without 261223-021109-092a82 (mutant set-retry-dropped) and 261223-021111-c320aa (mutant set-state-by-path) (pending); container checks: rpm.yml `producer` job in CI |
| A2 | job 261223-021127-bd16a6 (exclusive, detent get wall main vs head with main-again A/A; pending) |
| A3 | suite 261223-021130-a382a5 (pending) |
| A4 | release goldens 261223-021125-15e770; door census vs main 261223-021123-b47891 after baseline 261223-021113-2987c5 at main 4f99b995 (pending) |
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
