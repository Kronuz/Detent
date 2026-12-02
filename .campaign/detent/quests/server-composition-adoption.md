# server-composition-adoption: detentd and detent-relay adopt the server composition note (task::lifecycle)

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status server-composition-adoption`.

## Outcome

detent-authority (formerly detentd), detent-relay and detent-agent are composed the way cpp-libraries' docs/server-composition.md states once the Xapiand lead marks it CURRENT at a named commit: --upstream-ca, one limits struct, raise_open_files(max_clients + reserve) at start, the readiness pipe and pid flock (already in detent_cli), lifecycle/component services and stop handling, no fixed-interval polling (loop-idle-waits). Start only after the note is CURRENT and Xapiand's adoption has landed, so the shapes match.

## Acceptance criteria

- A1 [artifact] Each main follows the note's steps in order, deviations listed with reasons in the note's Mains table: `docs/` mechanism note for Detent's mains.
- A2 detent-authority, detent-relay and detent-agent start, serve and stop through the shared lifecycle; a test stops each with SIGTERM under load and sees in-flight requests finish within the shutdown bound: jobs.
- A3 The suite and CI pass: jobs.
- A4 One config shape (D125): each daemon reads detent-<role>.json holding process and role settings, with secrets in one private file named by path; authority.json and relay.json and agent.json are gone, and a test starts each daemon from its single file plus secrets file and refuses a secrets file with group or other access: jobs.
- A5 D175 (owner): every main file (detent-authority.json, detent-relay.json, detent-agent.json) is read through `read_private_configuration` and refused with group or other write, two links or an ACL, for every field; secrets files and TLS private keys refused with any group or other access. A test per file kind checks each refusal and an accepted 0644 main file.
- A6 D179, D180: the configuration reference holds the one table of file kinds and rules, checked file-by-file against the readers (which file follows which rule); `check_docs.py` refuses D180's documented spellings (octal with or without `0`/`0o` and before punctuation, symbolic modes, `ls` strings, `chmod`, `setfacl`, `getfacl`, ACL words) on every scanned line including headings, outside the table page and an explicit exceptions list; RULE_CASES holds the r4 F6 and r5 F11-F12 sentence sets plus a case per spelling (each refused outside the table, accepted inside); listed command lines take their rules from the rows their file names match; `docs.yml` triggers on every page the check scans.
- A7 D179: `--status` of authority and relay succeeds as an operator who cannot read the secrets file or the TLS key (a test runs it with both at 0600 owned by another uid, or unreadable), and fails without the fix.
- A8 D179: any extended access ACL on a main file, secrets file or TLS key is refused on Linux and macOS, a deny-only one included; a test per platform (Linux `setfacl` in CI) checks it.

## Notes

Filed 2026-11-19 (Xapiand lead's audit, msg-98). Waits on the note's CURRENT commit and the owner's lifecycle/component rename ruling.
Audit 2026-11-19 (J10): the cpp-libraries README links `docs/server-composition.md` (server-composition journal:14); a one-line cpp-libraries commit beside this quest.
- The note is CURRENT at cpp-libraries:0579a1a (2026-11-19, msg-102). Adopt against that commit.
- D125's secrets rule goes into cpp-libraries docs/server-composition.md's Options step for all five daemons, Xapiand included (agreed with the Xapiand lead, 2026-11-19): draft it as a follow-up commit on cpp-libraries, and the lead sends the diff to the Xapiand lead to confirm before it lands.
- task::lifecycle landed at task:4b6a096; its R1 (post_call starvation) and R2 (flush skipped when off_loop can't start) fixes landed at task:b7e2449 (msg-111, msg-114). Adopt at or after task:3ce0f0c, which also ports daemon.cc as task/process.hh (run_daemon, ProcessLock, locked_pid) with its FD_CLOEXEC and timeout-reap fixes (msg-121). Before that: both NDEBUG layout fixes landed (task-driver-layout task:63b43bd, task-asio-layout task:fb32493), and a whole-repo sweep found no other conditional member (msg-117, msg-118).
- Detent's daemon.cc has two startup defects (msg-119): its startup pipe fds lack FD_CLOEXEC, so a subprocess exec'd before ready() keeps the write end and a failed start reports 'timed out' instead of its error; the timeout path never waitpid()s. Adoption replaces daemon.cc with task's process.hh, which carries both fixes; a test here shows a pre-ready exec then failure reports the real error.

D174 (owner, 2026-12-01): review F5 is its own quest, history-batch-descriptors; this quest lands without it. D175 (owner): one mode rule per file kind (A5).
