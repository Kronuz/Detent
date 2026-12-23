# The producer's state

`detent set NAME DEFINITION` publishes one knob definition (or `null`, a delete) through the
authority's publisher API with the production contract's retry rule: a request whose outcome is
unknown is sent again byte for byte, under the same sequence, until the authority answers it. The
session and that request live in `S/producer/<cluster>`, reached through the state directory's door
(`state-door.md`). Design: `docs/design/quickstart-zero-config.md`, D5 and C4. Code:
`src/detent_agent/producer.{hh,cc}`, `cmd_set`, `check_set_args` and `load_set` in
`src/detent_agent/main.cc`.

## The process

`detent set` runs in `detent-agent set`, its producer mode, which holds the HTTPS client (D252):
`detent` links no TLS, so `detent get` pays nothing for it. `detent` resolves its own executable
(`/proc/self/exe`, `_NSGetExecutablePath` or `KERN_PROC_PATHNAME`, links resolved), never `argv[0]`
or `PATH`, and execs the `detent-agent` in that directory with `set` and its own arguments; every
package installs the two side by side. A missing or unrunnable agent exits 1 naming its path.
`NAME` and `DEFINITION` are the two words that start no flag; `--system` and `--config PATH` may
come before, between or after them, and a third word is refused by name.

## The credential

The first source that names a file wins; flags never name it.

| Source | Where |
|---|---|
| `DETENT_PRODUCER_CONFIG` | the environment |
| `producer_path` | `detent-agent.json` (`--config`, `--system`'s, or the user file under `XDG_CONFIG_HOME` or `HOME`), relative to that file |
| `S/founded/producer.json` | founding's credential, present only in an `S` the door reads as the caller's own |

None: exit 1 naming the three, and under `--system` `sudo -u` the service account. Root is refused
with R1's line before any of them is read. The file is read as `managed.json` is (private, single
link, at most 1 MiB): `cluster`, `group`, `epoch`, `token`, `ca` (relative to the file), and
`address` (an IP), `port`, `hostname` with managed.json's defaults.

## The state file

`S/producer` is created relative to the descriptor `provision_state_dir` returns, private to the
caller as the configuration reference's File Permissions table states, and must be the caller's own with no group or other write. `S/producer/<cluster>` is
opened relative to it with `O_NOFOLLOW`, everything the command creates private to its owner, and
must be a regular single-link file of the caller's with no group or other access. It holds JSON: `generation` (0: no session), `sequence` (the last one the authority
consumed), `open` (an open in flight: `expected_generation`, `nonce`) and `request` (a transaction
in flight: `sequence`, `body`, the exact bytes sent).

One `detent set` at a time holds the file under `flock(LOCK_EX)`. A save writes `<cluster>.new`,
locks it, syncs it, renames it over the name and syncs `S/producer`, then keeps the new descriptor;
a waiter that locked the replaced inode sees the name moved and opens again, so the lock follows
the name. A kill or power loss leaves the old file or the new one, whole.

## Lifecycle

Each row is what the state file holds when an event arrives; each cell what is saved, and the exit.
A consuming status (`applied`, `no_change`, `conflict`, `capacity`, `exhausted`) is one with which the
authority takes the sequence as its high-water mark (`state.cc`); a diverged one (`unknown_session`,
`session_fenced`, `out_of_order`, `result_unavailable`, `identity_conflict`) leaves that mark where it
was, so the state file's `sequence` stays too.

| State \ event | start | consuming status | diverged status | 400 or 413 (refused before proposal) | unknown (5xx, 429, transport) at the deadline | TLS trust or other 4xx |
|---|---|---|---|---|---|---|
| no session | save `open`, send it | `generation` from the answer, `sequence` 0, `open` cleared (`capacity`, `exhausted`: no session; exit 1) | `open` cleared; exit 1 naming the remedy | `open` cleared; exit 1 | `open` kept; exit 75 | `open` kept; exit 1 |
| `open` in flight | send the saved `open` again | as above | as above | as above | as above | as above |
| session, idle | save `request` (`sequence + 1`), send it | `sequence` = the request's, `request` cleared; exit 0 (`applied`, `no_change`) or 1 | `request` cleared, `sequence` unchanged; exit 1 naming the remedy | `request` cleared, `sequence` unchanged; exit 1 (413 names `request_bytes`) | `request` kept; exit 75 | `request` kept; exit 1 |
| `request` in flight | send it first, report its outcome on stderr, then the new one | as above, then idle | as above, then idle | as above, then idle | kept; exit 75 | kept; exit 1 |

The remedy a diverged status names (the state was lost, or another state publishes with the
credential) is a new producer name in the authority's secrets file. 400 and 413 refuse the body
before it is parsed into a proposal, as they would on every resend, so keeping the request would
wedge every later `detent set`.

## Checks

`tests/detent_agent/test_set.py` (ctest `test_set`, with detent-agent's test-only twin that stops or
holds at a phase): set then get, a kill at `persisted` and `answered` resent once, exit 75 and the
resend, a removed `S/producer`, the three credential sources and their order, flags before, between
and after the words and the refusal's printed command run as printed, the planted-`S` check, a 413
cleared and each diverged status leaving `sequence`, and the agent found beside detent's own
executable (a copy alone, a link beside a decoy, a `PATH` decoy). The mutants
`test_set_mutant_retry_dropped.patch`, `test_set_mutant_state_by_path.patch`,
`test_set_mutant_name_first.patch`, `test_set_mutant_413_kept.patch` and
`test_set_mutant_any_status_consumes.patch` each fail it. `tests/detent_agent/test_set_linkage.sh`
(ctest `test_set_linkage`) checks that detent names no libssl, libcrypto or OpenSSL entry point;
`test_set_mutant_reader_tls.patch` fails it. `tests/detent_agent/test_set_container.sh` (rpm.yml's
`producer` job): root, `--system` as a login user and its printed `sudo -u detent` command run as
printed, a second user's `S`.
