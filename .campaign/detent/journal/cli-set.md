# cli-set: journal

State: waiting on jobs 261223-045835-8c87b9 261223-045839-10345e 261223-045843-cc651f 261223-045847-882e3e 261223-045850-9b3e74 261223-045854-6de61c 261223-045858-249609 261223-045902-a52a1a 261223-045906-3d39ad 261223-045918-418eeb 261223-045923-4e75e4 261223-045927-d26a4a 261223-045930-55be3e

Lead, at 4191a094: round 2's jobs passed; CI red (Linux golden, RPM argument order, Docs), A2 +87.5%
(get loads OpenSSL). Fix round 1 folds in review F1-F4 (.campaign/detent/reviews/cli-set-correctness.md)
and D252.

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 code (cli-set:5dcee0be, cli-set:673194e8, cli-set:079dd28b): `detent set`, its twin and
  test_set.py, the container check and rpm.yml `producer` job, A4 rows and goldens, A2 harness.
- Fix round 1 (cli-set:2456e0a1 and later): F1-F4 of the correctness review, D252.
  - F2/D252: producer.cc and its TLS move to detent-agent (src/CMakeLists.txt); `detent set` resolves
    its own executable (`_NSGetExecutablePath`, `/proc/self/exe`, `KERN_PROC_PATHNAME`; canonical)
    and execs the sibling `detent-agent set ARGS`; no sibling: exit 1 "set runs in the detent-agent
    beside detent: cannot execute PATH: ERR". The twin test_set is detent-agent's (run `test_set set`).
  - F1/N1: `split_args` takes positionals (words starting no flag) and flags in any order; set's
    flags alone reach `load_set`; get takes the same shape and is reordered name first.
  - F4/N2: 413 is `invalid` like 400 (refusal names request_bytes); `consumed()` (applied,
    no_change, conflict, capacity, exhausted) alone advances `sequence`; the diverged five name the
    remedy (session_fenced's message).
  - F3: `@SYSTEM_STATE@` in config_dump.sh and the golden; READS gains producer.json; producer-state
    lines reworded; `producer_path` keyed by its own name (no `--producer`), check_docs' key scan
    reads such entries, configuration.md documents it, DETENT_PRODUCER_CONFIG and the permissions.

## Next

1. Read each job whole when it ends (fails-without "failed" = survived); paste `campaign brief`'s
   Evidence table; CI at the pushed head, rpm.yml's `producer` job included (the container runs the
   printed `sudo -u detent` line). Probes: 261223-034849-e8b2f0, 261223-041354-d14334.

## Blocked on

Nothing.

## Messages

- msg-1488 (file set: config.cc, producer-state.md): answered by the lead; both done in
  cli-set:079dd28b.

## Evidence

Fix round 1, all at cli-set:fc1a861c (code at cli-set:64145bd4); main baseline at main's head (no
code change since the merge base Detent:1abaca5a).

| Criterion | Evidence |
|---|---|
| A1 | test_set 261223-045835-8c87b9; fails-without: 261223-045839-10345e (retry_dropped), 261223-045843-cc651f (state_by_path), 261223-045847-882e3e (name_first, F1), 261223-045850-9b3e74 (413_kept, F4), 261223-045854-6de61c (any_status_consumes, N2); container: rpm.yml `producer` job in CI |
| A2 | 261223-045927-d26a4a (exclusive: get wall main, head, main again); test_set_linkage 261223-045858-249609, fails-without 261223-045902-a52a1a (reader_tls, F2) |
| A3 | suite 261223-045930-55be3e |
| A4 | release goldens 261223-045923-4e75e4; door census 261223-045918-418eeb after baseline 261223-045906-3d39ad at main |
| A5 | CI at the pushed head (pending) |

Round 2's evidence (at cli-set:4191a094) stands in `campaign job list --quest cli-set`.

## Class sweeps (fix round 1)

| Finding | Invariant | Sites, each with its value test |
|---|---|---|
| F1, N1 (CLI argument order) | a command's words are those that start no flag and are no flag's value; flags are read from the flag words alone, in any position | set's parse (`--system` after, `--config` first and between: test_set set_then_get, planted_state, no_credential); the printed remedy run as printed (test_set no_credential; the container, as root through `sudo -u detent`); DEFINITION's position never a flag (`set NAME --system`, `--config --system`); get's parse (`get --runtime-dir R NAME` reads 25); launch_plan, fed name-first (that get is the one that starts the agent); config_dump's set role (release goldens); detent-agent's `set` mode (every twin case) |
| F2 (get's startup cost) | detent links nothing get does not run: no TLS | detent's link (test_set_linkage, otool -L / readelf NEEDED, and OpenSSL entry points); the sibling exec (test_set sibling: a copy alone exits 1 naming the path, a link beside a decoy, a PATH decoy); get's wall (A2, exclusive) |
| F3 (CI green) | each CI job passes at the head | Linux state_dir golden (`@SYSTEM_STATE@`); RPM rows (F1's parse, flags first and last); check_docs exits 0 (READS, two lines, producer_path, no `--producer`) |
| F4, N2 (terminal-outcome classification) | the state file mirrors the authority: a request is cleared only when it can never apply, and `sequence` advances only when the authority took it | 400 (set_then_get) and 413 (outcomes: cleared, next set publishes); consuming: applied/no_change (set_then_get), capacity (outcomes: sequence the request's); conflict (set sends no expectation) and exhausted (revision 2^64-1) unreachable, by reading; diverged: unknown_session, out_of_order, identity_conflict, result_unavailable, session_fenced (outcomes: sequence unchanged); the in-flight resend path (outcomes: out_of_order resend cleared, sequence unchanged) |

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
11. F1's shape for get too (the review's option 1): one `split_args` for both commands, get's words
    reordered name first so `launch_plan` and `cmd_get` are unchanged. Only additive: every order
    accepted before is accepted with the same result.
12. `producer_path` is keyed by its own name in the agent schema (`{"producer_path",
    {"producer_path", Path}}`) rather than a flag no command accepts; check_docs' config-key scan now
    reads entries keyed so (else the key would vanish from the check).
13. The five diverged statuses print session_fenced's remedy; the request is cleared (it never
    applied) and `sequence` stays. 413's refusal names `request_bytes`; detail lines lose a trailing
    newline.
14. detent-agent's `set` is a first-word mode (`detent-agent set ...`), before --help/--version.
    get's own agent launch (`launch_plan`, argv[0] then PATH) is unchanged: unifying it with
    `exec_set`'s own-executable lookup changes get's behavior and is the lead's call.
15. Container: alice's row keeps `--system` first (the remedy's order), root's --system row puts it
    last; root then runs the printed `sudo -u detent ...` line literally (sudo added to the dnf list).
16. test_set's 413, capacity and result_unavailable come from a stand-in endpoint (`Endpoint`, the
    founded authority's certificate, same cluster so the same state file): a founded authority's
    request_bytes and results cannot change after founding, keys only rise, and a real 413 on a body
    over 256 KiB races the client's write against the server's close. out_of_order,
    identity_conflict, session_fenced and unknown_session are the founded authority's own answers.
