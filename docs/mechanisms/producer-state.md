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
`detent get` starts its agent the same way, through the same lookup: the `detent-agent` beside
`detent`, run by its path with no `PATH` search.
`NAME` and `DEFINITION` are the two words that start no flag; `--system` and `--config PATH` may
come before, between or after them, and a third word is refused by name.

## The credential

The first source that names a file wins; flags never name it.

| Source | Where |
|---|---|
| `DETENT_PRODUCER_CONFIG` | the environment |
| `producer_path` | `detent-agent.json`: `--config`'s, `--system`'s, or the user file under `XDG_CONFIG_HOME` or `HOME`, relative to that file; a user with none never reads the system file |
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
locks it, orders it ahead of the rename, renames it over the name and syncs `S/producer` durably,
then keeps the new descriptor; a waiter that locked the replaced inode sees the name moved and opens
again, so the lock follows the name. Each save is durable when it returns, and a kill or power loss
leaves the old file or the new one, whole.

| Platform | The file, before the rename | `S/producer`, after it | Device flushes per save |
|---|---|---|---|
| macOS | `F_BARRIERFSYNC` (`F_FULLFSYNC` where the filesystem lacks it) | `F_FULLFSYNC` | 1 |
| Linux, elsewhere | `fsync` | `fsync` | |

On macOS the barrier puts the file's data on the device ahead of the rename, and the directory's
full flush drains the device cache, the file's data with it: completion's `OrderFiles` order. A
`detent set` saves twice with a session (the request before it is sent, the settled answer after),
so it issues two device flushes of its own; ctest `test_producer_sync` checks each save's calls
(the test-only twin's `DETENT_SET_SYNC_LOG`).

## The bound

Before `S` is touched, `detent set` builds its transaction at the widest generation and sequence and
refuses it when it is over the authority's default `request_bytes` (262144, `kRequestBytes`; ctest
`test_set_bound` pins it to `Limits` in `src/detent_authority/state.hh`): exit 1 naming
`request_bytes`, nothing saved or sent. The authority refuses a larger body at its headers with a
413, without reading it, and then discards what the producer still sends until it closes (http's
lingering close), so the 413 is read on every platform at every body size.

## Answers

Every answer is one row of `producer.cc`'s table. A request is cleared only on a `status`, from its
own resend or from `/result`, and kept only when `/result` gives none.

| Answer to `/transactions` | Outcome | The request | Exit |
|---|---|---|---|
| `applied`, `no_change` | consumed | cleared, `sequence` the request's | 0 |
| `conflict`, `capacity`, `exhausted` | consumed | cleared, `sequence` the request's | 1 |
| `unknown_session`, `session_fenced`, `out_of_order`, `result_unavailable`, `identity_conflict` | diverged | cleared with the session (`generation`, `sequence` 0); the remedy named | 1 |
| no status: 409, 429, 5xx; a connect, handshake, write or read failure; the attempt's deadline | retry | the same bytes again until the deadline, then kept | 75 |
| no status: any other 4xx | ask `/result` for the request's (`generation`, `sequence`, `digest`) | its answer's row below | |
| then the request's own receipt (`applied`, `no_change`, `conflict`, `capacity`, `exhausted`) | consumed: the receipt printed | cleared, `sequence` the request's | 0 or 1 |
| then `out_of_order` | refused: the sequence is open, the 4xx printed (a 413 named `request_bytes`) | cleared, `sequence` unchanged | 1 |
| then `unknown_session`, `session_fenced`, `result_unavailable`, `identity_conflict` (the sequence's receipt is another request's) | diverged | cleared with the session (`generation`, `sequence` 0); the remedy named | 1 |
| then no status, or a status no row names | kept: both answers printed | kept, sent first by the next `detent set` | 1, or 75 when `/result`'s answer retries |
| TLS trust; a reply that is no HTTP response or over the reply bound; any other status or code | kept | kept, sent first by the next `detent set` | 1 |

A 4xx without a status refuses one attempt; it says nothing of the sequence, which an earlier
attempt may have consumed. `POST /result` answers for the request from the state machine, behind
the quorum barrier, limited to the credential's session and with no grants check, so a request
whose earlier attempt applied gets its receipt even when its resend is refused. A receipt keeps its
request's `digest`, the SHA-256 of the `/transactions` body the authority applied, and `/result`
answers it only for that digest; another request's receipt at the sequence answers
`identity_conflict`, as a `/transactions` resend with other bytes does. So a state file restored
behind the authority's mark, whose next sequence another state already used, never takes that
state's receipt as its own, even for a body the authority refused unread (a 413). The producer
computes the digest from the bytes it sends, which the resend repeats exactly.

A request is its bytes at (producer, generation, sequence): the same bytes issued twice at one
sequence are one request with one receipt, and a resend in other bytes is `identity_conflict`. So a
state restored behind the mark that issues the bytes its next sequence already carried gets that
receipt (exit 0), and its divergence shows at its first set in other bytes. Exactly once rests on the
sequence: one at or below the mark never applies again. And it holds across producer names, because
an open issues the generation after every one the authority has issued to any producer (D262): a
body names (generation, sequence) and no producer, so a state file can address only a session it
opened, never another name's. The body of
`/result` is the credential's `cluster`, `group` and `epoch`, two integers and the digest, so
nothing in the kept request can make it refuse: what keeps a request is the token, the endpoint or
availability, which the operator changes, and the same bytes then get an answer.

`/result`'s `out_of_order` is a read, not a fence: the sequence was open at the read index, the
commit index at the read's admission (consensus `core.h:1271`). The producer takes it as "never" on
the assumption that the 4xx came from the process the earlier attempt reached, which decides it
from the bytes, the credential and start-time configuration before the task is queued. A refusal
from elsewhere (a voter with another secrets file, a middlebox) may be followed by the request
applying; the next set in other bytes then meets `identity_conflict`.

A consuming status makes the request's sequence the authority's high-water mark (`state.cc`). A
diverged one leaves the mark alone and says the file holds no session the authority accepts, so the
file forgets its session with the request: it is then the lost state file. The next set opens a
session at expected generation 0, which the authority answers `session_fenced` while it knows the
producer name, a closed session included (an open cannot take it), until the remedy every diverged
status names, a new producer name. The new name's session has a generation no state file held: the
first state of the credential to run under the new name takes it, and every other one (a copy, a
backup, a removed file put back) meets `unknown_session` or `session_fenced` and forgets its
session. The rename separates them, and a request one of them kept never applies again.

`/open` has its own identity, the saved nonce, which the state machine replays: a 4xx without a
status keeps `open`, and the same nonce is sent again. Each open draws a fresh nonce, so a file
that never sent the live session's open cannot replay it into that session. The file is keyed by
the credential's cluster, and the authority refuses another cluster's, group's or epoch's request
(`foreign request authority`), so a re-founded authority's sessions stay apart from the old ones.

## Lifecycle

Each row is what the state file holds when an event arrives; each cell what is saved, and the exit.
The events are the outcomes above; a 4xx without a status is no event of its own, and nothing is
saved between it and `/result`'s answer, so a kill there repeats the same exchange.

| State \ event | start | consumed | diverged | refused (`/result`: `out_of_order`) | retry, at the deadline | kept |
|---|---|---|---|---|---|---|
| no session | save `open`, send it | `generation` from the answer, `sequence` 0, `open` cleared (`capacity`, `exhausted`: no session; exit 1) | `open` cleared; exit 1 naming the remedy | never: `/open` asks no `/result` | `open` kept; exit 75 | `open` kept (a 4xx without a status too); exit 1 |
| `open` in flight | send the saved `open` again | as above | as above | as above | as above | as above |
| session, idle | save `request` (`sequence + 1`), send it | `sequence` = the request's, `request` cleared; exit 0 (`applied`, `no_change`) or 1 | `request` cleared, `generation` and `sequence` 0: no session; exit 1 naming the remedy | `request` cleared, `sequence` unchanged; exit 1 | `request` kept; exit 75 | `request` kept; exit 1 |
| `request` in flight | send it first, report its outcome on stderr, then the new one | as above, then idle | as above, then no session (its open follows) | as above, then idle | kept; exit 75 | kept; exit 1 |

## Checks

`tests/detent_agent/test_set.py` (ctest `test_set`, with detent-agent's test-only twin that stops or
holds at a phase): set then get, a kill at `persisted` and `answered` resent once, exit 75 and the
resend, a removed `S/producer`, the three credential sources and their order, flags before, between
and after the words and the refusal's printed command run as printed, the planted-`S` check, the
founded authority's diverged statuses forgetting the session, every row of the Answers table from a
stand-in endpoint that answers by path (each 4xx without a status with each of `/result`'s answers;
a reply that is no HTTP, a 413 at the head with its 200 KB body unread followed by the lingering
close (cleared through `/result` on every platform), and a reset with no answer through `detent`,
exit 75, then applied by the authority), the founded authority's own 4xx answers (an applied request
resent with the grants narrowed or the token rotated, a namespace the credential lacks, an applied
request resent to another service of its CA, an applied open resent with the epoch wrong), the bound
(a 262 KB name and definition, and on macOS a 600 KB definition), an authority founded with
`request_bytes` 4096 (each body of 5, 30, 100, 200 and 250 KB, three times, and a kept request
resent over it: the 413 read, refused through `/result`, cleared, the next set publishing), a copy
carrying a kept request whose sequence another state took (`kept_carried`: identity_conflict,
granted and through `/result`), a restored state reissuing identical bytes (`same_bytes`: the
earlier receipt, exit 0), the remedy from a state with a session (`remedy`: forgotten,
session_fenced, then published under a new producer name), exactly once across the rename
(`renamed` and `lost_reopens`: a kept request applied under the old name meets `session_fenced`;
`copy_joins`: a copy that never diverged does not join the new name's session), and the agent found beside detent's own
executable (a copy alone, a link beside a decoy, a `PATH` decoy). Each
`tests/detent_agent/test_set_mutant_*.patch` but `reader_tls` and `bound_raised` fails it:
`retry_dropped`, `state_by_path`, `name_first`, `any_status_consumes`, `bound_dropped`,
`conflict_cleared`, `unlisted_consumed`, `transport_cleared`, `framing_retried`, `fate_skipped`,
`fate_kept`, `open_cleared`, `lowered_kept`, `result_order`, `result_retry_kept`,
`producer_digest_wrong` and `resend_reencoded` (`refusals`), `diverged_kept` and
`open_diverged_kept` (`remedy`), `nonce_constant` (`remedy`, `lost_reopens`) and `state_unkeyed`
(`planted_state`); `renamed`, `lost_reopens` and `copy_joins` each fail
`tests/detent_authority/test_state_mutant_application_generation_per_name.patch`;
`kept_carried` fails `tests/detent_authority/test_state_mutant_lookup_unbound.patch` and
`same_bytes` its `apply_unbound`; `TEST_SET_CASES` (comma-separated case names) runs only those
cases. `bound_raised` fails `test_set_bound`. `tests/detent_agent/test_set_linkage.sh` (ctest
`test_set_linkage`) checks that detent names no libssl, libcrypto or OpenSSL entry point;
`test_set_mutant_reader_tls.patch` fails it. `tests/detent_agent/test_set_container.sh` (rpm.yml's
`producer` job): root, `--system` as a login user and its printed `sudo -u detent` command run as
printed, a second user's `S`.
